/* Compile for i386: no Guardian Stars (Duelist Kingdom rules, nostars.c),
 * against stand-ins for the game and the host. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../mods/modern-rules/nostars.c"

u8 gDuel_bActiveSide;
s8 gDuel_bSide0ControllerSelector[2] = {-1, 0};
u16 gDuel_wTrapPresentationMode;
DisplayObjectWorkSlots gDisplayObject_apWorkSlots;
DuelCardRecord gDuel_aCardRecords[DUEL_CARD_RECORD_COUNT];
static DisplayObject rising;
static int released, ritual_calls, ritual_next;

/* The game's matchup: Mars over Jupiter, +500, as the disc. */
s32 Duel_CalcGuardianStarMatchup(s32 a, s32 b) { return a == 1 && b == 2 ? 500 : a == 2 && b == 1 ? -500 : 0; }
/* The game's ritual: each call leaves the step the test asks for. */
void DuelEffect_ApplyRitual(void) { ritual_calls++; gDuel_wTrapPresentationMode = (u16)ritual_next; }
void DisplayObject_ReleaseIfPresent(struct DisplayObject *object) { if (object) released++; }   /* the PC's form */

static int stars_setting = 1, applied = 1, hooks;
static int fake_setting(const MemoriesModHost *h, const char *key, int fallback)
{ (void)h; return !strcmp(key, "no_guardian_stars") ? stars_setting : fallback; }
static int fake_applied(const MemoriesModHost *h) { (void)h; return applied; }
static int fake_hook(const MemoriesModHost *h, void *function, void *replacement, void **original)
{ (void)h; (void)replacement; *original = function; hooks++; return 1; }
static MemoriesModHost fake_host;

int main(void)
{
    fake_host.api = 36;
    fake_host.setting = fake_setting;
    fake_host.applied = fake_applied;
    fake_host.hook = fake_hook;
    assert(NoStars_Install(&fake_host) && hooks == 2);

    /* On: no pair gives anything, either way round. */
    assert(matchup(1, 2) == 0 && matchup(2, 1) == 0);
    /* Off, or the mod not applied: the disc's. */
    stars_setting = 0;
    assert(matchup(1, 2) == 500 && matchup(2, 1) == -500);
    stars_setting = 1;
    applied = 0;
    assert(matchup(1, 2) == 500 && !NoStars_On());
    applied = 1;
    assert(NoStars_On());

    /* The player's ritual: as the box's step begins (0x84) the card is put
     * down with its first star, the rising card let go: step 5. */
    rising.kind_index.card_record_index = 7;
    gDisplayObject_apWorkSlots.slots[1] = &rising;
    gDuel_aCardRecords[7].status.f.flags = DUEL_CARD_FLAG_OCCUPIED | DUEL_CARD_FLAG_USE_GUARDIAN_STAR_2;
    ritual_next = 0x84;
    ritual();
    assert(ritual_calls == 1 && gDuel_wTrapPresentationMode == 5 && released == 1);
    assert(!(gDuel_aCardRecords[7].status.f.flags & DUEL_CARD_FLAG_USE_GUARDIAN_STAR_2));
    /* Any other step is the game's. */
    ritual_next = 0xC4;
    ritual();
    assert(gDuel_wTrapPresentationMode == 0xC4 && released == 1);
    /* The CPU's ritual never asks: nothing to do. */
    gDuel_bActiveSide = 1;
    ritual_next = 0x84;
    ritual();
    assert(gDuel_wTrapPresentationMode == 0x84 && released == 1);
    gDuel_bActiveSide = 0;
    /* Off: the box comes. */
    stars_setting = 0;
    ritual();
    assert(gDuel_wTrapPresentationMode == 0x84 && released == 1);
    puts("No Guardian Stars: no bonus, no box for the player's ritual");
    return 0;
}
