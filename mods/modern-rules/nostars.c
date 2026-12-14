/* No Guardian Stars, as in the anime, which had none (the setting
 * "no_guardian_stars"):
 * - Duel_CalcGuardianStarMatchup gives 0 for every pair, either side. Every
 *   star the duel counts goes through it: Duel_CalcGuardianStarBonus (the
 *   battle, its +500 on screen, the field's battle order) ends in it, and the
 *   CPU's scripts (ai_script_find_killer.c, ai_script_find_best_attack.c)
 *   call it;
 * - the player is never asked for a star. The placement's box
 *   (DuelScene_UpdateCardMove) is position.c's, which owns that step; the ritual's
 *   (DuelEffect_ApplyRitual) is here: as its box's step begins (0x84, the
 *   card rising to it, the box not up yet) the card is put down with its
 *   first star, as the disc does for a card with one star (step 5). */
#include "types.h"
#include "game/display_object.h"
#include "game/display_object_system.h"
#include "game/display_object_work_slots.h"
#include "game/duel_scene.h"
#include "game/duel_card_stat_rules.h"
#include "game/duel_card.h"
#include "game/duel_card_layout.h"
#define D_8009B360_AS_SIDE_ARRAY
#include "game/ai_script.h"
#include "game/duel_session_controls.h"
#include "nostars.h"

#define RITUAL_BOX 0x84    /* DuelEffect_ApplyRitual's step 4, entered: the card rising to the box */
#define RITUAL_DOWN 5      /* its step 5: the card goes down */

static const MemoriesModHost *host;
static void *original_matchup, *original_ritual;

int NoStars_On(void)
{
    return host && host->applied(host) && host->setting(host, "no_guardian_stars", 1);
}

static s32 matchup(s32 attacker, s32 defender)
{
    if (NoStars_On()) return 0;
    return ((s32 (*)(s32, s32))original_matchup)(attacker, defender);
}

static void ritual(void)
{
    DisplayObject *object;
    ((void (*)(void))original_ritual)();
    if (!NoStars_On() || gDuel_bSide0ControllerSelector[gDuel_bActiveSide] >= 0 || gDuel_wTrapPresentationMode != RITUAL_BOX) return;
    object = gDisplayObject_apWorkSlots.slots[1];
    gDuel_aCardRecords[object->kind_index.card_record_index].status.f.flags &= ~DUEL_CARD_FLAG_USE_GUARDIAN_STAR_2;
    DisplayObject_ReleaseIfPresent(object);
    gDuel_wTrapPresentationMode = RITUAL_DOWN;
}

int NoStars_Install(const MemoriesModHost *from)
{
    host = from;
    return host->hook(host, (void *)Duel_CalcGuardianStarMatchup, (void *)matchup, &original_matchup) &&
        host->hook(host, (void *)DuelEffect_ApplyRitual, (void *)ritual, &original_ritual);
}
