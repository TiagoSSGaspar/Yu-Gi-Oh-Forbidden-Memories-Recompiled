#define _POSIX_C_SOURCE 200809L /* before any header: nanosleep, setenv, mkdtemp, lstat, kill (scratch.h) */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "pc/mods/mod_downloads.h"
#include "pc/mods/art_convert.h"
#include "pc/mods/json.h"
#include "pc/platform/paths.h"
#include "pc/compat/fs.h"
#include "scratch.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>

static unsigned char *jpeg;
static size_t jpeg_size;
static int calls, in_get;

static void nap(int ms)
{
    struct timespec t;
    t.tv_sec = 0;
    t.tv_nsec = (long)ms * 1000000L;
    nanosleep(&t, NULL);
}

static int fake_get(const char *url, int timeout, ModDownloadsSink sink, void *context, char *why, size_t why_size)
{
    size_t n = strlen(url);
    (void)timeout;
    __atomic_add_fetch(&calls, 1, __ATOMIC_SEQ_CST);
    if (n >= 8 && !strcmp(url + n - 8, "down.jpg")) { snprintf(why, why_size, "offline"); return -1; }
    if (n >= 8 && !strcmp(url + n - 8, "junk.jpg")) return sink("0123456789abcdef0123", 20, context) ? -1 : 0;
    return sink(jpeg, jpeg_size, context) ? -1 : 0;
}

static int slow_get(const char *url, int timeout, ModDownloadsSink sink, void *context, char *why, size_t why_size)
{
    __atomic_store_n(&in_get, 1, __ATOMIC_SEQ_CST);
    nap(100);
    return fake_get(url, timeout, sink, context, why, why_size);
}

static JsonDocument *parse(const char *text)
{
    char error[200];
    JsonDocument *doc = Json_Parse(text, error, sizeof(error));
    assert(doc);
    return doc;
}

static void wait_done(void)
{
    int i;
    for (i = 0; i < 1000 && ModDownloads_State() != MOD_DL_DONE; i++) nap(10);
    assert(ModDownloads_State() == MOD_DL_DONE);
}

static int exists(const char *id, const char *path)
{
    char full[1400];
    struct stat info;
    assert(ModDownloads_Path(id, path, full, sizeof(full)));
    return stat(full, &info) == 0;
}

static void check_case(const char *text, const char *needle)
{
    JsonDocument *doc = parse(text);
    const char *reason = ModDownloads_Check(Json_Root(doc));
    if (needle) assert(reason && strstr(reason, needle));
    else assert(!reason);
    Json_Free(doc);
}

int main(int argc, char **argv)
{
    char root[1024], full[1400], *many;
    JsonDocument *doc;
    const JsonValue *downloads;
    int done, failed, total, i;
    FILE *f;
    unsigned char header[24];
    assert(argc == 2); /* the fixture */
    f = fopen(argv[1], "rb");
    assert(f);
    fseek(f, 0, SEEK_END); jpeg_size = (size_t)ftell(f); rewind(f);
    jpeg = malloc(jpeg_size);
    assert(jpeg && fread(jpeg, 1, jpeg_size, f) == jpeg_size);
    fclose(f);

    /* 1. The manifest's checks. */
    check_case("{\"files\":[{\"url\":\"https://a/ok.jpg\",\"path\":\"art/1.png\"}]}", NULL);
    check_case("{\"files\":[{\"url\":\"http://a/ok.jpg\",\"path\":\"art/1.png\"}]}", "url");
    check_case("{\"files\":[{\"url\":\"https://a/ok.jpg\",\"path\":\"../x.png\"}]}", "outside the mod");
    check_case("{\"files\":[{\"url\":\"https://a/ok.jpg\",\"path\":\"art/1.jpg\"}]}", ".png");
    check_case("{\"files\": 3}", "files");
    many = malloc(64 * 520 + 64);
    strcpy(many, "{\"files\":[");
    for (i = 0; i < 513; i++)
        snprintf(many + strlen(many), 64, "%s{\"url\":\"https://a/%d.jpg\",\"path\":\"a/%d.png\"}", i ? "," : "", i, i);
    strcat(many, "]}");
    check_case(many, "more than");
    free(many);
    assert(!ModDownloads_Check(NULL));

    /* 2. A job: one good, one that fails, one that is not a picture. */
    assert(scratch_dir(root, sizeof(root), "memories-moddl"));
    setenv("MEMORIES_USER_DIR", root, 1);
    ModDownloads_SetGet(fake_get);
    ModDownloads_SetPause(0);
    doc = parse("{\"files\":["
                "{\"url\":\"https://a/ok.jpg\",\"path\":\"art/1.png\"},"
                "{\"url\":\"https://a/down.jpg\",\"path\":\"art/2.png\"},"
                "{\"url\":\"https://a/junk.jpg\",\"path\":\"art/3.png\"}]}");
    downloads = Json_Root(doc);
    assert(ModDownloads_Missing("anime", downloads) == 3);
    assert(ModDownloads_Declared(downloads, "art/2.png") && !ModDownloads_Declared(downloads, "art/9.png"));
    assert(ModDownloads_Start("anime", downloads) == 1);
    assert(ModDownloads_Start("anime", downloads) == 0); /* busy */
    wait_done();
    ModDownloads_Progress(&done, &failed, &total);
    assert(done == 3 && failed == 2 && total == 3);
    assert(!strcmp(ModDownloads_Id(), "anime") && ModDownloads_LastWhy()[0]);
    assert(exists("anime", "art/1.png") && !exists("anime", "art/2.png") && !exists("anime", "art/3.png"));
    assert(!exists("anime", "art/1.png.part") && !exists("anime", "art/2.png.part") && !exists("anime", "art/3.png.part"));
    assert(ModDownloads_Path("anime", "art/1.png", full, sizeof(full)));
    f = fopen(full, "rb");
    assert(f && fread(header, 1, 24, f) == 24);
    fclose(f);
    /* The PNG header: width at 16, height at 20, big-endian. */
    assert(((header[16] << 24) | (header[17] << 16) | (header[18] << 8) | header[19]) == ART_CONVERT_WIDTH);
    assert(((header[20] << 24) | (header[21] << 16) | (header[22] << 8) | header[23]) == ART_CONVERT_HEIGHT);
    assert(ModDownloads_Missing("anime", downloads) == 2);

    /* 3. Again: only the two missing. */
    ModDownloads_Reset();
    assert(ModDownloads_State() == MOD_DL_IDLE);
    calls = 0;
    assert(ModDownloads_Start("anime", downloads) == 1);
    wait_done();
    assert(calls == 2);
    ModDownloads_Progress(&done, &failed, &total);
    assert(done == 2 && failed == 2 && total == 2);
    ModDownloads_Reset();
    Json_Free(doc);

    /* 4. Cancel: no more files after the current GET. */
    ModDownloads_SetGet(slow_get);
    doc = parse("{\"files\":["
                "{\"url\":\"https://a/ok.jpg\",\"path\":\"c/1.png\"},{\"url\":\"https://a/ok.jpg\",\"path\":\"c/2.png\"},"
                "{\"url\":\"https://a/ok.jpg\",\"path\":\"c/3.png\"},{\"url\":\"https://a/ok.jpg\",\"path\":\"c/4.png\"},"
                "{\"url\":\"https://a/ok.jpg\",\"path\":\"c/5.png\"}]}");
    calls = 0;
    assert(ModDownloads_Start("cancel", Json_Root(doc)) == 1);
    ModDownloads_Cancel();
    wait_done();
    assert(ModDownloads_Cancelled() && calls < 5);
    ModDownloads_Reset();
    Json_Free(doc);
    free(jpeg);
    puts("mod downloads: passed");
    return 0;
}
