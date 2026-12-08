/* The "downloads" of a mod (mod_downloads.h). The job's thread writes the
 * progress counters and the state with __atomic_* (the game thread reads them
 * the same way); the one string it writes, last_why, is under `lock`. */
#define _POSIX_C_SOURCE 200809L
#include "pc/compat/fs.h"
#include "mod_downloads.h"
#include "art_convert.h"
#include "pc/platform/paths.h"
#include "pc/platform/update_net.h"
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <signal.h>
#include <time.h>
#endif

#define MAX_BYTES (8u * 1024u * 1024u)
#define TIMEOUT_SECONDS 60

static ModDownloadsGet get_fn;
static int pause_ms = 150;

static struct {
    int state;     /* atomic */
    int done, failed, total; /* atomic */
    int cancel;    /* atomic */
    int threaded;  /* a thread was started and not joined */
    pthread_t thread;
    char id[128];
    char **urls, **paths;
    char last_why[200];
} job;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

static int load(const int *at) { return __atomic_load_n(at, __ATOMIC_ACQUIRE); }

void ModDownloads_SetGet(ModDownloadsGet get) { get_fn = get; }
void ModDownloads_SetPause(int milliseconds) { pause_ms = milliseconds < 0 ? 0 : milliseconds; }

const char *ModDownloads_Check(const JsonValue *downloads)
{
    static char reason[160];
    const JsonValue *files, *file;
    int i = 0;
    if (!downloads) return NULL;
    if (Json_TypeOf(downloads) != JSON_OBJECT) return "downloads is not an object";
    files = Json_Member(downloads, "files");
    if (!files || Json_TypeOf(files) != JSON_ARRAY) return "downloads.files is not an array";
    if (Json_Count(files) > MOD_DOWNLOADS_MAX) {
        snprintf(reason, sizeof(reason), "downloads.files has more than %d files", MOD_DOWNLOADS_MAX);
        return reason;
    }
    for (file = Json_At(files, 0); file; file = Json_Next(file), i++) {
        const JsonValue *url, *path, *source;
        const char *u, *p;
        size_t n;
        if (Json_TypeOf(file) != JSON_OBJECT) {
            snprintf(reason, sizeof(reason), "downloads.files[%d] is not an object", i);
            return reason;
        }
        url = Json_Member(file, "url");
        path = Json_Member(file, "path");
        source = Json_Member(file, "source");
        u = url && Json_TypeOf(url) == JSON_STRING ? Json_String(url, "") : NULL;
        if (!u || strncmp(u, "https://", 8) != 0 || !u[8]) {
            snprintf(reason, sizeof(reason), "downloads.files[%d].url is not an https:// address", i);
            return reason;
        }
        p = path && Json_TypeOf(path) == JSON_STRING ? Json_String(path, "") : NULL;
        if (!p || !Paths_Contained(p)) {
            snprintf(reason, sizeof(reason), "downloads.files[%d].path is outside the mod", i);
            return reason;
        }
        n = strlen(p);
        if (n < 5 || strcmp(p + n - 4, ".png") != 0) {
            snprintf(reason, sizeof(reason), "downloads.files[%d].path does not end in .png", i);
            return reason;
        }
        if (source && Json_TypeOf(source) != JSON_STRING) {
            snprintf(reason, sizeof(reason), "downloads.files[%d].source is not a string", i);
            return reason;
        }
    }
    return NULL;
}

int ModDownloads_Path(const char *id, const char *path, char *out, size_t size)
{
    char relative[1024];
    if (!id || !path || !id[0] || !Paths_Contained(id) || strchr(id, '/') || !Paths_Contained(path)) return 0;
    if (snprintf(relative, sizeof(relative), "mod-files/%s/%s", id, path) >= (int)sizeof(relative)) return 0;
    return Paths_User(out, size, relative) == 0;
}

static int exists(const char *path)
{
    struct stat info;
    return stat(path, &info) == 0;
}

static int file_missing(const char *id, const JsonValue *file)
{
    char dest[1400];
    return ModDownloads_Path(id, Json_String(Json_Member(file, "path"), ""), dest, sizeof(dest)) && !exists(dest);
}

int ModDownloads_Missing(const char *id, const JsonValue *downloads)
{
    const JsonValue *files = downloads ? Json_Member(downloads, "files") : NULL, *file;
    int missing = 0;
    if (!files) return 0;
    for (file = Json_At(files, 0); file; file = Json_Next(file))
        if (file_missing(id, file)) missing++;
    return missing;
}

int ModDownloads_Declared(const JsonValue *downloads, const char *path)
{
    const JsonValue *files = downloads ? Json_Member(downloads, "files") : NULL, *file;
    if (!files || !path) return 0;
    for (file = Json_At(files, 0); file; file = Json_Next(file))
        if (strcmp(Json_String(Json_Member(file, "path"), ""), path) == 0) return 1;
    return 0;
}

typedef struct {
    unsigned char *data;
    size_t size, capacity;
} Body;

static int collect(const void *data, size_t size, void *context)
{
    Body *body = context;
    if (size > MAX_BYTES - body->size) return 1; /* too big: stop the transfer */
    if (body->size + size > body->capacity) {
        size_t capacity = body->capacity ? body->capacity : 65536;
        unsigned char *grown;
        while (capacity < body->size + size) capacity *= 2;
        grown = realloc(body->data, capacity);
        if (!grown) return 1;
        body->data = grown;
        body->capacity = capacity;
    }
    memcpy(body->data + body->size, data, size);
    body->size += size;
    return 0;
}

static void set_why(const char *why)
{
    pthread_mutex_lock(&lock);
    snprintf(job.last_why, sizeof(job.last_why), "%s", why);
    pthread_mutex_unlock(&lock);
}

static void nap(int milliseconds)
{
    if (milliseconds <= 0) return;
#ifdef _WIN32
    Sleep((DWORD)milliseconds);
#else
    struct timespec t;
    t.tv_sec = milliseconds / 1000;
    t.tv_nsec = (long)(milliseconds % 1000) * 1000000L;
    nanosleep(&t, NULL);
#endif
}

/* 1 when the file is in place. */
static int fetch_one(const char *url, const char *path)
{
    char dest[1400], part[1410], why[200] = "";
    Body body = {NULL, 0, 0};
    ModDownloadsGet get = get_fn ? get_fn : UpdateNet_Get;
    char folder[1410], *slash;
    int ok = 0;
    if (!ModDownloads_Path(job.id, path, dest, sizeof(dest)) ||
        snprintf(part, sizeof(part), "%s.part", dest) >= (int)sizeof(part)) {
        set_why("the file's path is too long");
        return 0;
    }
    snprintf(folder, sizeof(folder), "%s", dest);
    slash = strrchr(folder, '/');
    if (slash) {
        *slash = 0;
        if (Paths_MakeDirs(folder) != 0) {
            set_why("the folder could not be made");
            return 0;
        }
    }
    if (get(url, TIMEOUT_SECONDS, collect, &body, why, sizeof(why)) != 0) {
        set_why(why[0] ? why : (body.size >= MAX_BYTES ? "the picture is too big" : "the download failed"));
    } else if (!body.size) {
        set_why("the server sent nothing");
    } else if (!ArtConvert_JpegToPng(body.data, body.size, part, ART_CONVERT_WIDTH, ART_CONVERT_HEIGHT, why,
                                     sizeof(why))) {
        set_why(why);
    } else if (rename(part, dest) != 0) {
        remove(part);
        set_why("the picture could not be saved");
    } else {
        ok = 1;
    }
    free(body.data);
    return ok;
}

static void *run(void *unused)
{
    int i, total = load(&job.total);
    (void)unused;
    for (i = 0; i < total && !load(&job.cancel); i++) {
        if (!fetch_one(job.urls[i], job.paths[i])) __atomic_add_fetch(&job.failed, 1, __ATOMIC_ACQ_REL);
        __atomic_add_fetch(&job.done, 1, __ATOMIC_ACQ_REL);
        if (i + 1 < total && !load(&job.cancel)) nap(pause_ms);
    }
    __atomic_store_n(&job.state, MOD_DL_DONE, __ATOMIC_RELEASE);
    return NULL;
}

static void release_lists(void)
{
    int i;
    for (i = 0; i < job.total; i++) {
        free(job.urls ? job.urls[i] : NULL);
        free(job.paths ? job.paths[i] : NULL);
    }
    free(job.urls);
    free(job.paths);
    job.urls = job.paths = NULL;
}

int ModDownloads_Start(const char *id, const JsonValue *downloads)
{
    const JsonValue *files = downloads ? Json_Member(downloads, "files") : NULL, *file;
    int missing, n = 0, started;
#ifndef _WIN32
    sigset_t all, previous;
#endif
    if (load(&job.state) != MOD_DL_IDLE || !id || !files || strlen(id) >= sizeof(job.id)) return 0;
    missing = ModDownloads_Missing(id, downloads);
    if (missing <= 0) return 0;
    job.urls = calloc((size_t)missing, sizeof(char *));
    job.paths = calloc((size_t)missing, sizeof(char *));
    job.total = 0; /* so release_lists on a failure frees only what is set */
    if (!job.urls || !job.paths) {
        free(job.urls); free(job.paths);
        job.urls = job.paths = NULL;
        return 0;
    }
    for (file = Json_At(files, 0); file && n < missing; file = Json_Next(file)) {
        if (!file_missing(id, file)) continue;
        job.urls[n] = strdup(Json_String(Json_Member(file, "url"), ""));
        job.paths[n] = strdup(Json_String(Json_Member(file, "path"), ""));
        n++;
        job.total = n;
        if (!job.urls[n - 1] || !job.paths[n - 1]) {
            release_lists();
            job.total = 0;
            return 0;
        }
    }
    snprintf(job.id, sizeof(job.id), "%s", id);
    set_why("");
    __atomic_store_n(&job.done, 0, __ATOMIC_RELEASE);
    __atomic_store_n(&job.failed, 0, __ATOMIC_RELEASE);
    __atomic_store_n(&job.cancel, 0, __ATOMIC_RELEASE);
    __atomic_store_n(&job.total, n, __ATOMIC_RELEASE);
    __atomic_store_n(&job.state, MOD_DL_RUNNING, __ATOMIC_RELEASE);
#ifndef _WIN32
    /* Blocked from its first instruction, as every thread of the port's: the
     * game's clock signal may come to the whole process (platform_common.c's
     * setitimer), and update_net.c counts on it. */
    sigfillset(&all);
    pthread_sigmask(SIG_BLOCK, &all, &previous);
#endif
    started = pthread_create(&job.thread, NULL, run, NULL) == 0;
#ifndef _WIN32
    pthread_sigmask(SIG_SETMASK, &previous, NULL);
#endif
    if (!started) {
        set_why("the download could not start");
        release_lists();
        job.total = 0;
        __atomic_store_n(&job.state, MOD_DL_IDLE, __ATOMIC_RELEASE);
        return 0;
    }
    job.threaded = 1;
    return 1;
}

int ModDownloads_State(void) { return load(&job.state); }

void ModDownloads_Progress(int *done, int *failed, int *total)
{
    if (done) *done = load(&job.done);
    if (failed) *failed = load(&job.failed);
    if (total) *total = load(&job.total);
}

const char *ModDownloads_Id(void) { return job.id; }

const char *ModDownloads_LastWhy(void)
{
    static char copy[200];
    pthread_mutex_lock(&lock);
    snprintf(copy, sizeof(copy), "%s", job.last_why);
    pthread_mutex_unlock(&lock);
    return copy;
}

int ModDownloads_Cancelled(void) { return load(&job.cancel); }
void ModDownloads_Cancel(void) { __atomic_store_n(&job.cancel, 1, __ATOMIC_RELEASE); }

void ModDownloads_Reset(void)
{
    if (job.threaded) {
        pthread_join(job.thread, NULL);
        job.threaded = 0;
    }
    release_lists();
    job.total = 0;
    __atomic_store_n(&job.state, MOD_DL_IDLE, __ATOMIC_RELEASE);
}
