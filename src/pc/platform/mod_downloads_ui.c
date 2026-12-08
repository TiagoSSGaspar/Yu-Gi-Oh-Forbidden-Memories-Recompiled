/* A mod's "downloads" for the player (mod_downloads_ui.h): the job is
 * mod_downloads.c's, on its own thread; this asks, shows how far it is and
 * how it ended, from the game thread, in the menu's notices. A notice of
 * this module's is told from another by its title as shown (Menu_NoticeTitle),
 * as the replay copy's progress is (menu.c). */
#define _POSIX_C_SOURCE 200809L
#include "pc/compat/fs.h"
#include "mod_downloads_ui.h"
#include "menu.h"
#include "platform.h"
#include "ui_text.h"
#include "pc/debug/recorder.h"
#include "pc/mods/json.h"
#include "pc/mods/mod_downloads.h"
#include "pc/mods/mods.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define ASK_TITLE "Download pictures"
#define PROGRESS_TITLE "Downloading pictures"
#define PROGRESS_EVERY_MS 1000

static int start_pending;               /* ModDownloadsUi_OfferEnabled: the start's question is to come */
static unsigned char offered[MODS_MAX]; /* ModDownloadsUi_Offer: mods turned on, each asked about once */
static int offered_count;
static int asked = -1;                  /* the mod the question shown is about */
static int (*covered_by)(void);
static int progress_shown = -1;         /* the count the progress notice says, -1 before the first */
static uint64_t progress_at;            /* when it was shown, in ms */
static int stopping;                    /* Stop was pressed: nothing is shown until the job has ended */
static int own_job;                     /* the job running is this module's (the question's), not the Mods window's */

static uint64_t now_ms(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (uint64_t)now.tv_sec * 1000u + (uint64_t)now.tv_nsec / 1000000u;
}

void ModDownloadsUi_SetCovered(int (*covered)(void)) { covered_by = covered; }

static int covered(void) { return covered_by && covered_by(); }

/* Whether the notice up is this module's `title` (as UI() gives it). */
static int ours(const char *title) { return Menu_NoticeShown() && !strcmp(Menu_NoticeTitle(), UI(title)); }

/* Nothing of the player's would be replaced or hidden: no notice, no menu
 * open, no second window or panel over the game's. */
static int free_to_show(void) { return !Menu_NoticeShown() && !Menu_IsOpen() && !covered(); }

/* A replay plays, or the pads are recorded: the file does not hold a notice,
 * so the game must not show one of its own accord (title_menu.c). */
static int replay_on(void) { return Recorder_PadsInReplay() || Recorder_PlayingReplay() || Mods_ReplayHeld(); }

/* Where the pictures come from, as the manifest says it: "downloads"'s
 * "source", else its first file's, else the internet. */
static const char *source_of(const JsonValue *downloads)
{
    const char *source = Json_String(Json_Member(downloads, "source"), NULL);
    if (!source || !*source)
        source = Json_String(Json_Member(Json_At(Json_Member(downloads, "files"), 0), "source"), NULL);
    return source && *source ? source : UI("the internet");
}

static void show_progress(void);
static void show_end(const char *title, const char *text);

static void ask_chosen(int button, int *quit)
{
    int mod = asked, missing;
    const JsonValue *downloads;
    (void)quit;
    asked = -1;
    if (button != 0 || mod < 0 || mod >= Mods_Count()) return; /* Not now: asked again at the next start */
    downloads = Mods_Downloads(mod);
    fprintf(stderr, "memories-pc: mod downloads: %s: the player asked for the pictures\n", Mods_Id(mod));
    if (ModDownloads_Start(Mods_Id(mod), downloads)) {
        own_job = 1;
        stopping = 0;
        progress_shown = -1;
        show_progress();
        return;
    }
    /* Nothing to fetch any more, or the job could not start. */
    if ((missing = ModDownloads_Missing(Mods_Id(mod), downloads)) > 0) {
        char text[600];
        snprintf(text, sizeof(text),
                 UI("%d of %d pictures could not be downloaded (%s). The game asks again at the next start."),
                 missing, missing, UI("the download could not start"));
        show_end("Some pictures are missing", text);
    }
}

/* The question for `mod`: 1 when it is shown. */
static int ask(int mod)
{
    static const char *const buttons[] = {"Download", "Not now"};
    const JsonValue *downloads = Mods_Downloads(mod);
    const char *name;
    char text[600];
    int missing;
    /* Switched on but not running (refused at the start, beside a mod it does not work with): nothing to show. */
    if (!downloads || !Mods_Enabled(mod) || !Mods_Active(mod) ||
        (missing = ModDownloads_Missing(Mods_Id(mod), downloads)) <= 0)
        return 0;
    name = Mods_Name(mod);
    /* 135 KB a picture: a YGOPRODeck cropped card picture (624x624 JPEG) measured 133,569 bytes. */
    snprintf(text, sizeof(text), UI("%s needs the pictures of %d cards (about %d MB, from %s). Download them now?"),
             name && *name ? name : Mods_Id(mod), missing, missing * 135 / 1024 + 1, source_of(downloads));
    asked = mod;
    fprintf(stderr, "memories-pc: mod downloads: %s: %d pictures missing, the player is asked\n", Mods_Id(mod),
            missing);
    Menu_ShowNotice(ASK_TITLE, text, buttons, 2, 1, ask_chosen);
    return 1;
}

int ModDownloadsUi_Offer(int mod)
{
    const JsonValue *downloads;
    if (mod < 0 || mod >= MODS_MAX || mod >= Mods_Count() || !(downloads = Mods_Downloads(mod))) return 0;
    if (ModDownloads_State() != MOD_DL_IDLE && !strcmp(ModDownloads_Id(), Mods_Id(mod))) return 0; /* its job runs */
    if (ModDownloads_Missing(Mods_Id(mod), downloads) <= 0) return 0;
    if (!offered[mod]) {
        offered[mod] = 1;
        offered_count++;
    }
    return 1;
}

void ModDownloadsUi_OfferEnabled(void)
{
    static const char *const scripted[] = {"MEMORIES_HEADLESS",   "MEMORIES_INPUT", "MEMORIES_SDL_SCRIPT",
                                           "MEMORIES_DUMP_FRAME", "MEMORIES_PLAY",  "MEMORIES_RECORD"};
    size_t i;
    for (i = 0; i < sizeof(scripted) / sizeof(scripted[0]); i++) {
        const char *value = getenv(scripted[i]);
        if (value && *value) return; /* a test or a replay: nobody to ask, or a file that does not hold it */
    }
    if (replay_on()) return;
    start_pending = 1;
}

/* --- while the job runs, and its end ----------------------------------- */

static void progress_chosen(int button, int *quit)
{
    (void)button, (void)quit;
    stopping = 1;
    ModDownloads_Cancel();
    fprintf(stderr, "memories-pc: mod downloads: %s: stopped by the player\n", ModDownloads_Id());
}

static void show_progress(void)
{
    static const char *const stop[] = {"Stop"};
    char text[160];
    int done = 0, total = 0;
    ModDownloads_Progress(&done, NULL, &total);
    snprintf(text, sizeof(text), UI("%d of %d pictures."), done, total);
    Menu_ShowNotice(PROGRESS_TITLE, text, stop, 1, 0, progress_chosen);
    progress_shown = done;
    progress_at = now_ms();
}

static void update_progress(void)
{
    int done = 0;
    if (stopping || covered()) return;
    if (ours(PROGRESS_TITLE)) {
        ModDownloads_Progress(&done, NULL, NULL);
        if (done == progress_shown || now_ms() - progress_at < PROGRESS_EVERY_MS) return;
    } else if (!free_to_show()) {
        return; /* another notice first (its title as shown), or the player's menu */
    }
    show_progress();
}

static void show_end(const char *title, const char *text)
{
    static const char *const ok[] = {"OK"};
    Menu_ShowNotice(title, text, ok, 1, 0, NULL);
}

/* Every picture is in: the cards have their base's until the game starts again (the cards are made at the start,
 * cards.c), so the player may restart now. */
static void restart_chosen(int button, int *quit)
{
    (void)quit;
    if (button == 0 && Platform_RestartGame() < 0)
        show_end("Pictures downloaded",
                 UI("The game could not restart itself. The cards show their pictures the next time it starts."));
}

static void finish(void)
{
    char text[700];
    const char *title;
    int done = 0, failed = 0, total = 0, in, stopped;
    if (covered() || (Menu_NoticeShown() ? !ours(PROGRESS_TITLE) : Menu_IsOpen())) return; /* waits its turn */
    ModDownloads_Progress(&done, &failed, &total);
    in = done - failed;
    stopped = ModDownloads_Cancelled();
    if (stopped) {
        title = "Download stopped";
        snprintf(text, sizeof(text), UI("%d of %d pictures are in. The rest is asked for at the next start."), in,
                 total);
    } else if (failed) {
        title = "Some pictures are missing";
        snprintf(text, sizeof(text),
                 UI("%d of %d pictures could not be downloaded (%s). The game asks again at the next start."),
                 failed, total, UI(ModDownloads_LastWhy()));
    } else {
        title = "Pictures downloaded";
        snprintf(text, sizeof(text),
                 UI("%d of %d pictures are in. The cards show them when the game starts again. Restart now? "
                    "Progress since your last save is lost."),
                 in, total);
    }
    fprintf(stderr, "memories-pc: mod downloads: %s: %d of %d pictures in, %d failed%s%s%s\n", ModDownloads_Id(), in,
            total, failed, stopped ? ", stopped" : "", failed ? "; last: " : "",
            failed ? ModDownloads_LastWhy() : "");
    ModDownloads_Reset();
    own_job = 0;
    stopping = 0;
    progress_shown = -1;
    if (!failed && !stopped) {
        static const char *const buttons[] = {"Restart now", "Later"};
        Menu_ShowNotice(title, text, buttons, 2, 0, restart_chosen);
    } else {
        show_end(title, text);
    }
}

void ModDownloadsUi_Tick(void)
{
    int state = ModDownloads_State(), i;
    if (asked >= 0 && !ours(ASK_TITLE)) {
        /* Another notice took the question's place (an update's, which does not wait): asked again after it. */
        if (!offered[asked]) offered[asked] = 1, offered_count++;
        asked = -1;
    }
    if (state != MOD_DL_IDLE && !own_job) {
        /* The Mods window's job (mods_window.c): it shows how far it is and how it ended. One the window left ended
         * (it was closed meanwhile) is put back to idle once nothing covers the game, so that another can start. */
        if (state == MOD_DL_DONE && !covered()) ModDownloads_Reset();
        return;
    }
    if (state == MOD_DL_DONE) {
        finish();
        return;
    }
    if (state == MOD_DL_RUNNING) {
        update_progress();
        return;
    }
    if ((!start_pending && !offered_count) || !free_to_show()) return;
    if (start_pending) {
        start_pending = 0;
        if (replay_on()) return; /* a replay began (from boot): never asked in this run */
        for (i = 0; i < Mods_Count() && i < MODS_MAX; i++)
            if (ask(i)) {
                if (offered[i]) offered[i] = 0, offered_count--;
                return;
            }
    }
    if (Recorder_PadsInReplay()) return; /* the mods turned on wait for the recording's end */
    for (i = 0; i < MODS_MAX && offered_count; i++) {
        if (!offered[i]) continue;
        offered[i] = 0;
        offered_count--;
        if (i < Mods_Count() && ask(i)) return;
    }
}
