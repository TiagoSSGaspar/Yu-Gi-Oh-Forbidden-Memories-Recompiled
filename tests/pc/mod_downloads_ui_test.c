/* The player's side of a mod's downloads (src/pc/platform/mod_downloads_ui.h)
 * against a fake menu, fake mods and a fake job: when the question shows and
 * when it waits, what Download, Not now and Stop do, the progress and the
 * notice at the end. */
#define _POSIX_C_SOURCE 200809L
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "pc/compat/fs.h" /* setenv, unsetenv on Windows */
#include "pc/platform/mod_downloads_ui.h"
#include "pc/platform/menu.h"
#include "pc/platform/ui_text.h"
#include "pc/debug/recorder.h"
#include "pc/mods/json.h"
#include "pc/mods/mod_downloads.h"
#include "pc/mods/mods.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* --- the menu's notice ---------------------------------------------------- */
static int shown, menu_open, shows;
static char title[128], text[1024], buttons[MENU_NOTICE_BUTTONS][48];
static int count, focus;
static void (*chosen)(int, int *);
const char *UI(const char *english) { return english; }
void Menu_ShowNotice(const char *t, const char *x, const char *const *b, int n, int f, void (*c)(int, int *))
{
    snprintf(title, sizeof(title), "%s", t);
    snprintf(text, sizeof(text), "%s", x);
    for (int i = 0; i < n; i++)
        snprintf(buttons[i], sizeof(buttons[i]), "%s", b[i]);
    count = n;
    focus = f;
    chosen = c;
    shown = 1;
    shows++;
}
int Menu_NoticeShown(void) { return shown; }
const char *Menu_NoticeTitle(void) { return shown ? title : ""; }
int Menu_IsOpen(void) { return menu_open; }
static void press(int button)
{
    int quit = 0;
    void (*c)(int, int *) = chosen;
    assert(shown && button < count);
    shown = 0;
    if (c) c(button, &quit);
}
static void other_notice(void)
{
    Menu_ShowNotice("Settings not saved", "...", NULL, 0, 0, NULL);
    count = 1;
}

/* --- the recorder and the mods ------------------------------------------- */
static int pads_in_replay, playing_replay;
int Recorder_PadsInReplay(void) { return pads_in_replay; }
int Recorder_PlayingReplay(void) { return playing_replay; }
int Mods_ReplayHeld(void) { return 0; }
static const char *ids[] = {"plain", "anime", "other"};
static int enabled[3];
static JsonDocument *manifests[3];
int Mods_Count(void) { return 3; }
const char *Mods_Id(int mod) { return ids[mod]; }
const char *Mods_Name(int mod) { return mod == 1 ? "Anime monsters" : ids[mod]; }
int Mods_Enabled(int mod) { return enabled[mod]; }
static int inactive[3]; /* switched on but refused at the start */
int Mods_Active(int mod) { return enabled[mod] && !inactive[mod]; }
const struct JsonValue *Mods_Downloads(int mod)
{
    return manifests[mod] ? Json_Member(Json_Root(manifests[mod]), "downloads") : NULL;
}

/* --- the job ------------------------------------------------------------- */
static int state = MOD_DL_IDLE, done, failed, total, cancelled, missing[3], starts, start_ok = 1, resets;
static char job_id[64], last_why[64];
static int index_of(const char *id)
{
    for (int i = 0; i < 3; i++)
        if (!strcmp(ids[i], id)) return i;
    assert(0);
    return -1;
}
int ModDownloads_Missing(const char *id, const JsonValue *downloads) { return downloads ? missing[index_of(id)] : 0; }
int ModDownloads_Start(const char *id, const JsonValue *downloads)
{
    starts++;
    if (!start_ok || state != MOD_DL_IDLE || !downloads) return 0;
    snprintf(job_id, sizeof(job_id), "%s", id);
    state = MOD_DL_RUNNING;
    total = missing[index_of(id)];
    done = failed = cancelled = 0;
    return 1;
}
int ModDownloads_State(void) { return state; }
void ModDownloads_Progress(int *d, int *f, int *t)
{
    if (d) *d = done;
    if (f) *f = failed;
    if (t) *t = total;
}
const char *ModDownloads_Id(void) { return job_id; }
const char *ModDownloads_LastWhy(void) { return last_why; }
int ModDownloads_Cancelled(void) { return cancelled; }
void ModDownloads_Cancel(void) { cancelled = 1; }
void ModDownloads_Reset(void)
{
    resets++;
    state = MOD_DL_IDLE;
}

static int covered_now;
static int covered(void) { return covered_now; }

/* --- the restart --------------------------------------------------------- */
static int restarts, restart_result;
int Platform_RestartGame(void)
{
    restarts++;
    return restart_result;
}

static void nap_ms(long ms)
{
    struct timespec t = {ms / 1000, (ms % 1000) * 1000000L};
    nanosleep(&t, NULL);
}

int main(void)
{
    char error[200];
    manifests[1] = Json_Parse("{\"downloads\":{\"source\":\"YGOPRODeck\",\"files\":[{\"url\":\"https://a/1.jpg\","
                              "\"path\":\"art/1.png\"}]}}",
                              error, sizeof(error));
    manifests[2] = Json_Parse("{\"downloads\":{\"files\":[{\"url\":\"https://a/2.jpg\",\"path\":\"art/2.png\"}]}}",
                              error, sizeof(error));
    assert(manifests[1] && manifests[2]);
    enabled[0] = enabled[1] = 1;
    missing[1] = 100;
    missing[2] = 3;
    ModDownloadsUi_SetCovered(covered);

    /* A headless or scripted run is never asked. */
    setenv("MEMORIES_SDL_SCRIPT", "10:key:escape", 1);
    ModDownloadsUi_OfferEnabled();
    ModDownloadsUi_Tick();
    assert(!shown && !shows);
    unsetenv("MEMORIES_SDL_SCRIPT");
    setenv("MEMORIES_HEADLESS", "1", 1);
    ModDownloadsUi_OfferEnabled();
    ModDownloadsUi_Tick();
    assert(!shows);
    unsetenv("MEMORIES_HEADLESS");
    /* Switched on but refused at the start (beside a mod it does not work with): not asked. */
    inactive[1] = 1;
    ModDownloadsUi_OfferEnabled();
    ModDownloadsUi_Tick();
    assert(!shows);
    inactive[1] = 0;

    /* The start's question waits for another notice, an open menu and a panel. */
    ModDownloadsUi_OfferEnabled();
    other_notice();
    shows = 0;
    ModDownloadsUi_Tick();
    assert(!shows);
    press(0);
    menu_open = 1;
    ModDownloadsUi_Tick();
    assert(!shows);
    menu_open = 0;
    covered_now = 1;
    ModDownloadsUi_Tick();
    assert(!shows);
    covered_now = 0;
    ModDownloadsUi_Tick();
    assert(shows == 1 && shown && !strcmp(title, "Download pictures"));
    assert(!strcmp(text, "Anime monsters needs the pictures of 100 cards (about 14 MB, from YGOPRODeck). "
                         "Download them now?"));
    assert(count == 2 && !strcmp(buttons[0], "Download") && !strcmp(buttons[1], "Not now") && focus == 1);
    /* Another notice that does not wait takes its place: the question comes back after it. */
    other_notice();
    ModDownloadsUi_Tick();
    assert(!strcmp(title, "Settings not saved"));
    press(0);
    shows = 0;
    ModDownloadsUi_Tick();
    assert(shows == 1 && !strcmp(title, "Download pictures"));
    /* Not now: nothing more this run. */
    press(1);
    ModDownloadsUi_Tick();
    assert(shows == 1 && !starts);

    /* Turned on in the Mods window: asked once that is closed (covered), from "the internet". */
    enabled[2] = 1;
    covered_now = 1;
    assert(ModDownloadsUi_Offer(2) == 1);
    assert(ModDownloadsUi_Offer(0) == 0); /* no "downloads" */
    ModDownloadsUi_Tick();
    assert(shows == 1);
    covered_now = 0;
    ModDownloadsUi_Tick();
    assert(shows == 2 && !strcmp(text, "other needs the pictures of 3 cards (about 1 MB, from the internet). "
                                       "Download them now?"));
    /* Download: the job starts and its progress shows at once, with Stop. */
    press(0);
    assert(starts == 1 && !strcmp(job_id, "other") && state == MOD_DL_RUNNING);
    assert(shown && !strcmp(title, "Downloading pictures") && !strcmp(text, "0 of 3 pictures.") &&
           !strcmp(buttons[0], "Stop"));
    /* At most once a second. */
    done = 1;
    ModDownloadsUi_Tick();
    assert(shows == 3 && !strcmp(text, "0 of 3 pictures."));
    nap_ms(1100);
    ModDownloadsUi_Tick();
    assert(shows == 4 && !strcmp(text, "1 of 3 pictures."));
    /* Another notice is not replaced: the progress comes back after it. */
    other_notice();
    done = 2;
    nap_ms(1100);
    ModDownloadsUi_Tick();
    assert(!strcmp(title, "Settings not saved"));
    press(0);
    ModDownloadsUi_Tick();
    assert(shown && !strcmp(text, "2 of 3 pictures."));
    /* The end: one notice, and the job is reset. */
    done = 3;
    failed = 1;
    snprintf(last_why, sizeof(last_why), "the server sent nothing");
    state = MOD_DL_DONE;
    ModDownloadsUi_Tick();
    assert(resets == 1 && state == MOD_DL_IDLE && !strcmp(title, "Some pictures are missing"));
    assert(!strcmp(text, "1 of 3 pictures could not be downloaded (the server sent nothing). The game asks again at "
                         "the next start."));
    press(0);
    ModDownloadsUi_Tick();
    assert(!shown);

    /* Stop: nothing until the job ends, then what is in. */
    covered_now = 0;
    assert(ModDownloadsUi_Offer(1) == 1);
    ModDownloadsUi_Tick();
    assert(shown && !strcmp(title, "Download pictures"));
    press(0);
    assert(state == MOD_DL_RUNNING && !strcmp(title, "Downloading pictures"));
    done = 4;
    press(0); /* Stop */
    assert(cancelled);
    nap_ms(1100);
    ModDownloadsUi_Tick();
    assert(!shown);
    state = MOD_DL_DONE;
    other_notice(); /* the end waits for a notice that is not ours */
    ModDownloadsUi_Tick();
    assert(resets == 1);
    press(0);
    ModDownloadsUi_Tick();
    assert(resets == 2 && !strcmp(title, "Download stopped") &&
           !strcmp(text, "4 of 100 pictures are in. The rest is asked for at the next start."));
    press(0);

    /* All in: the cards show them from the next start, which the player may make now (Restart now) or later. */
    missing[2] = 2;
    assert(ModDownloadsUi_Offer(2));
    ModDownloadsUi_Tick();
    press(0);
    done = 2;
    state = MOD_DL_DONE;
    ModDownloadsUi_Tick();
    assert(!strcmp(title, "Pictures downloaded") &&
           !strcmp(text, "2 of 2 pictures are in. The cards show them when the game starts again. Restart now? "
                         "Progress since your last save is lost."));
    assert(count == 2 && !strcmp(buttons[0], "Restart now") && !strcmp(buttons[1], "Later") && focus == 0);
    press(1); /* Later */
    assert(!restarts && !shown);
    assert(ModDownloadsUi_Offer(2));
    ModDownloadsUi_Tick();
    press(0);
    done = 2;
    state = MOD_DL_DONE;
    ModDownloadsUi_Tick();
    restart_result = 0;
    press(0); /* Restart now */
    assert(restarts == 1 && !shown);
    /* A restart that fails says so; the pictures show the next time the game starts. */
    assert(ModDownloadsUi_Offer(2));
    ModDownloadsUi_Tick();
    press(0);
    done = 2;
    state = MOD_DL_DONE;
    ModDownloadsUi_Tick();
    restart_result = -1;
    press(0);
    assert(restarts == 2 && shown && !strcmp(title, "Pictures downloaded") &&
           !strcmp(text, "The game could not restart itself. The cards show their pictures the next time it starts."));
    press(0);

    /* A job this module did not start (the Mods window's, mod_downloads_ui.h): no progress and no end shown, and
     * one left ended once nothing covers the game is put back to idle without a word. */
    shows = 0;
    snprintf(job_id, sizeof(job_id), "anime");
    state = MOD_DL_RUNNING;
    total = 100;
    done = 50;
    nap_ms(1100);
    ModDownloadsUi_Tick();
    assert(!shows);
    covered_now = 1;
    state = MOD_DL_DONE;
    ModDownloadsUi_Tick();
    assert(!shows && state == MOD_DL_DONE); /* the window that started it reads how it went */
    covered_now = 0;
    resets = 0;
    ModDownloadsUi_Tick();
    assert(!shows && resets == 1 && state == MOD_DL_IDLE);

    /* A replay that plays: the start is not asked, and a mod turned on waits for the recording's end. */
    playing_replay = 1;
    ModDownloadsUi_OfferEnabled();
    playing_replay = 0;
    shows = 0;
    ModDownloadsUi_Tick();
    assert(!shows);
    pads_in_replay = 1;
    assert(ModDownloadsUi_Offer(2));
    ModDownloadsUi_Tick();
    assert(!shows);
    pads_in_replay = 0;
    ModDownloadsUi_Tick();
    assert(shows == 1 && !strcmp(title, "Download pictures"));
    press(1);

    /* Its own job running: not asked again. */
    assert(ModDownloadsUi_Offer(1));
    ModDownloadsUi_Tick();
    press(0);
    assert(state == MOD_DL_RUNNING);
    assert(ModDownloadsUi_Offer(1) == 0);
    puts("mod_downloads_ui: ok");
    Json_Free(manifests[1]);
    Json_Free(manifests[2]);
    return 0;
}
