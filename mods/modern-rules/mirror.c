/* Mirror Force (the setting "mirror_force"; the card is this mod's, a copy
 * of Widespread Ruin): set on the field, it springs on any attack of the
 * other side's, as Widespread Ruin does (the disc's attack traps,
 * Duel_SelectAttackTrap). The disc's trap destroys the attacker and stops
 * the attack; the mirror sends the attack back on all of them, so once the
 * battle is over every other monster of the attacker's in attack position
 * is destroyed too, one explosion at a time, while the hand or the field
 * waits (Mirror_Hold). As when Yugi turned Toon Summoned Skull's 2500 back
 * on Pegasus's whole line: the attacker's ATK strikes each of them as a
 * battle would, and its owner loses the difference over each one weaker
 * (Toon Mermaid's 1400: 1100; Ryu-Ran's 2200: 300); the attacker ties and
 * dies with no damage, one stronger dies with none either. The damage is
 * the port's (Mods_DamageLife), so other mods see it. Off, the card is a
 * Widespread Ruin. */
#include "types.h"
#include "game/display_object.h"
#include "game/duel_card.h"
#include "game/duel_card_layout.h"
#include "game/duel_scene.h"
#include "game/duel_effect_object_pool.h"
#include "game/ai_script.h"
#include "game/duel_session_controls.h"
#include "game/sound.h"
#include "pc/mods/mods.h"
#include "game/ai.h"
#include "game/main.h"
#include "game/file_transfer.h"
#include "game/main_mode_state.h"
#include "game/build_deck.h"
#include "game/duel_effect_text.h"
#include "game/text_stream_commands.h"
#include "game/game_over.h"
#include "game/mem_card.h"
#include "game/model.h"
#include "game/movie_pipeline.h"
#include "game/display_asset_banks.h"
#include "game/paired_player_name_glyphs.h"
#include "game/direct_polygon_renderers.h"
#include "game/shared_primitive_renderers.h"
#include "mirror.h"
#include "state.h"
#include <string.h>

#define M (gModernRules_State.mirror)
#define WIDESPREAD_RUIN 686
#define DESTROY_SOUND 0x1F
#define DESTROY_EFFECT 0xB
#define DESTROY_GAP 24
#define MONSTER_RECORD(side, col) ((side) * DUEL_CARD_SIDE_RECORD_COUNT + DUEL_FIELD_ROW_SIZE + (col))

static const MemoriesModHost *host;
static void *original_select;
static int mirror_id;

static int on(void) { return host && host->applied(host) && host->setting(host, "mirror_force", 1); }
static int is_mirror(int id)
{
    if (mirror_id <= 0 && host->card_id) mirror_id = host->card_id(host, "modern-rules:mirror_force:1");
    return mirror_id > 0 && id == mirror_id;
}

/* The attack's trap picked: the mirror's is Widespread Ruin's, and its
 * record holds the mirror. The attacker's side is the one whose turn it is. */
static s32 select_trap(u8 *attacker)
{
    s32 sprang = ((s32 (*)(u8 *))original_select)(attacker);
    int r = attacker ? ((DisplayObject *)attacker)->kind_index.card_record_index : -1;
    if (sprang && on() && gDuel_wSelectedTrapCardId == WIDESPREAD_RUIN && gDuel_bSelectedTrapSlot < DUEL_CARD_RECORD_COUNT &&
        is_mirror(gDuel_aCardRecords[gDuel_bSelectedTrapSlot].card_id)) {
        M.side = (s8)(gDuel_bActiveSide & 1);
        M.cooldown = DESTROY_GAP;   /* after the trap's own explosion */
        if (M.burned[M.side] < 255) M.burned[M.side]++;   /* the CPU learns (cpu.c) */
        /* The attack turned back: the attacker's ATK, as it attacked. */
        M.reflect = (u16)(r >= 0 && r < DUEL_CARD_RECORD_COUNT ? Duel_CalcCardStats(&gDuel_aCardRecords[r]) & 0xFFFF : 0);
    }
    return sprang;
}

static void destroy(DuelCardRecord *card)
{
    DisplayObject *object = (DisplayObject *)card->object;
    DuelEffectRequest *request = object ? DuelEffect_CreateRequest(DESTROY_EFFECT) : 0;
    if (request) {
        request->x = (s16)object->xy.h.x;
        request->y = (s16)object->xy.h.y;
        request->z = object->field_34.h.z;
        request->phase = (s16)Duel_GetCardEffectVariant((DisplayObject *)object);
    }
    DuelCard_RemoveFromField(card);
    SD_SEPlayFull(DESTROY_SOUND);
}

int Mirror_Hold(void)
{
    int col;
    if (M.side < 0) return 0;
    if (M.cooldown) {
        M.cooldown--;
        return 1;
    }
    for (col = 0; col < DUEL_FIELD_ROW_SIZE; col++) {
        DuelCardRecord *card = &gDuel_aCardRecords[MONSTER_RECORD(M.side, col)];
        if ((card->status.f.flags & DUEL_CARD_FLAG_OCCUPIED) && !(card->status.f.flags & DUEL_CARD_FLAG_DEFENSE_POSITION)) {
            int over = (int)M.reflect - (Duel_CalcCardStats(card) & 0xFFFF);
            if (over > 0) {
                DuelSideState *owner = &gDuel_aSideStates[(int)M.side];
                int life = Mods_DamageLife(M.side, owner->life_points.unsigned_value, over, 0);
                owner->life_points.unsigned_value = (u16)(life < 0 ? 0 : life);
            }
            destroy(card);
            M.cooldown = DESTROY_GAP;
            return 1;
        }
    }
    M.side = -1;
    return 0;
}

void Mirror_TurnStarts(void)
{
    /* A new duel: nothing learnt yet. */
    if (!gDuel_aSideStates[0].rank.turns_taken && !gDuel_aSideStates[1].rank.turns_taken && !gDuel_aSideStates[0].deck_draw_cursor &&
        !gDuel_aSideStates[1].deck_draw_cursor) {
        M.burned[0] = M.burned[1] = 0;
        M.wary_turn[0] = M.wary_turn[1] = 0;
    }
}

int Mirror_Install(const MemoriesModHost *from)
{
    host = from;
    mirror_id = 0;
    memset(&M, 0, sizeof M);
    M.side = -1;
    return host->hook(host, (void *)Duel_SelectAttackTrap, (void *)select_trap, &original_select);
}
