/* No Guardian Stars, as in the anime, which had none (the setting
 * "no_guardian_stars"):
 * - Duel_CalcGuardianStarMatchup gives 0 for every pair, either side. Every
 *   star the duel counts goes through it: Duel_CalcGuardianStarBonus (the
 *   battle, its +500 on screen, the field's battle order) ends in it, and the
 *   CPU's scripts (ai_script_find_killer.c, ai_script_find_best_attack.c)
 *   call it;
 * - the player is never asked for a star. The placement's box
 *   (func_8001B170) is position.c's, which owns that step; the ritual's
 *   (DuelEffect_ApplyRitual) is here: as its box's step begins (0x84, the
 *   card rising to it, the box not up yet) the card is put down with its
 *   first star, as the disc does for a card with one star (step 5). */
#include "types.h"
#include "game/display_object.h"
#include "game/display_object_core.h"
#include "game/display_object_work_slots.h"
#include "game/duel_action_lock.h"
#include "game/duel_calc_guardian_star_matchup.h"
#include "game/duel_card.h"
#include "game/duel_card_layout.h"
#include "game/duel_ritual_effect.h"
#define D_8009B360_AS_SIDE_ARRAY
#include "game/duel_side_state.h"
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
    if (!NoStars_On() || D_8009B360[D_8009B1D5] >= 0 || D_8009B210 != RITUAL_BOX) return;
    object = D_800E9EF0[1];
    D_801A7AD8[object->field_6A].flags &= ~DUEL_CARD_FLAG_USE_GUARDIAN_STAR_2;
    DisplayObject_ReleaseIfPresent(object);
    D_8009B210 = RITUAL_DOWN;
}

int NoStars_Install(const MemoriesModHost *from)
{
    host = from;
    return host->hook(host, (void *)Duel_CalcGuardianStarMatchup, (void *)matchup, &original_matchup) &&
        host->hook(host, (void *)DuelEffect_ApplyRitual, (void *)ritual, &original_ritual);
}
