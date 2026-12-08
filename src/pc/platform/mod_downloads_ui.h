#ifndef MEMORIES_PC_PLATFORM_MOD_DOWNLOADS_UI_H
#define MEMORIES_PC_PLATFORM_MOD_DOWNLOADS_UI_H
/* The player's side of a mod's "downloads" (pc/mods/mod_downloads.h), in the
 * menu's notices (menu.h): the question (Download, Not now), the progress
 * with Stop while the job runs, and one notice that says how it went.
 *
 * A question is never put over a notice that is not this module's, over an
 * open menu, or under a second window or a panel (the Mods window on a
 * desktop, the Mods and Controls panels on a phone: the player is looking
 * at it, and a panel would hide the notice and leave it the controller's
 * presses): it waits for them to go. Not now asks again only at the next
 * start, or when the mod is turned off and on again. When every picture is
 * in, the end offers Restart now (Platform_RestartGame) or Later: the cards
 * take their pictures as the game starts. A job this module did not start
 * (the Mods window's, mods_window.c, which downloads a mod's pictures as it
 * is switched on) is left to that window; one it left ended is put back to
 * idle without a word once nothing covers the game. Game thread only. */

/* A mod the player has just turned on (the Mods window's Apply): it is asked
 * about at the first chance, if it has files missing and its own job is not
 * running. 1 when the question is to come. */
int ModDownloadsUi_Offer(int mod);
/* At the start, once the menu is up (sdl.c): the first applied mod with
 * files missing is asked about, at the first frame nothing else is up. Not
 * in a scripted or headless run (MEMORIES_HEADLESS, MEMORIES_INPUT,
 * MEMORIES_SDL_SCRIPT, MEMORIES_DUMP_FRAME), nor while a replay plays or is
 * recorded (MEMORIES_PLAY, MEMORIES_RECORD, recorder.h). */
void ModDownloadsUi_OfferEnabled(void);
/* Whether a second window or a panel covers the game's window now (sdl.c);
 * none set: nothing does. */
void ModDownloadsUi_SetCovered(int (*covered)(void));
/* Each frame (Menu_TakeChanged, once the menu is up): the question when it
 * can show, the progress (at most once a second) and the end. */
void ModDownloadsUi_Tick(void);

#endif
