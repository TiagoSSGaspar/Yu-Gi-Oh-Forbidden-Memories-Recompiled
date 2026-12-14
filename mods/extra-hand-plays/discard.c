/* The end-of-turn hand limit (set_hand_limits' keep): before the turn
 * switch (scene state 10) a side holding more cards discards down to it.
 *
 * The player's hand comes up on its panel as a draw puts it up, with the
 * hand cursor; past ten cards its window moves as the hand state's does
 * (Ehp_Show). UP marks a card to throw away (its pick number shows the
 * order, up to five; later marks only raise the card), DOWN or circle takes
 * the mark back, and X or square throws the marked cards away -- off the
 * window too -- once there are as many as the limit asks for; the panel
 * then slides away with them. The CPU throws away its weakest cards
 * at once: monsters by their better stat, any other card counted as 1500.
 * The game has no graveyard: a discarded card leaves the duel. */
#include "hand_internal.h"
#include "game/card_constants.h"
#include "game/display_object.h"
#include "game/display_object_system.h"
#include "game/display_object_work_slots.h"
#include "game/duel_card.h"
#include "game/duel_scene.h"
#include "game/duel_card_layout.h"
#define D_8009B360_AS_SIDE_ARRAY
#include "game/ai_script.h"
#include "game/duel_session_controls.h"
#include "game/input.h"
#include "game/sound.h"
#include "game/ai.h"
#include "game/main.h"
#include "game/file_transfer.h"
#include "game/duel_effect_object_pool.h"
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
#include <string.h>

void DuelScene_UpdateTurnSwitch(void);

#define STATE_STARTED 0x8000
#define PANEL_IN 2
#define PANEL_OUT 8
#define PANEL_Y 0xAE              /* the hand panel's y once in (the draw's) */
#define HIDDEN_Y 0x292            /* below the screen, where the draw makes the cards */
#define OTHER_CARD_VALUE 1500

enum { DISCARD_NONE, DISCARD_PANEL_IN, DISCARD_PICK, DISCARD_PANEL_OUT };

static void *original_switch;

static int human(void) { return gDuel_bSide0ControllerSelector[gDuel_bActiveSide] < 0; }
static DuelSelectionRecord *hand_record(void)
{
    return gDuel_abSelectionSides[gDuel_bActiveSide].records;
}
static int lp_left(void)
{
    return gDuel_aSideStates[0].life_points.signed_value && gDuel_aSideStates[1].life_points.signed_value;
}

static int value(int id)
{
    s32 stats = gDuel_adwCardStats[id - 1];
    int attack, defense;
    if (((stats >> CARD_STAT_TYPE_SHIFT) & CARD_STAT_TYPE_MASK) >= CARD_TYPE_MAGIC) return OTHER_CARD_VALUE;
    attack = (stats & CARD_STAT_VALUE_MASK) * CARD_STAT_SCALE;
    defense = ((stats >> CARD_STAT_DEFENSE_SHIFT) & CARD_STAT_VALUE_MASK) * CARD_STAT_SCALE;
    return attack > defense ? attack : defense;
}

static void cpu_discard(int side, int count)
{
    while (count-- > 0) {
        int slot, worst = -1;
        for (slot = 0; slot < EHP_HAND; slot++)
            if (Ehp_Get(side, slot) >= 0 &&
                (worst < 0 || value(Ehp_CardId(Ehp_Get(side, slot))) < value(Ehp_CardId(Ehp_Get(side, worst)))))
                worst = slot;
        if (worst < 0) break;
        Ehp_Set(side, worst, -1);
    }
    Ehp_Pack(side);
}

/* The hand up on its panel, as the draw puts it up (DuelScene_UpdateDrawPhase). */
static void spread(int side)
{
    DuelSelectionRecord *record = hand_record();
    int slot, count, card;
    Ehp_Pack(side);
    Duel_ClearHandSlots();
    memset(S.xslot, 0, sizeof S.xslot);
    Ehp_ClearBorrowed(side);
    count = Ehp_Count(side);
    if (count > EHP_VIEW) count = EHP_VIEW;   /* the window's ten; the rest come with it */
    S.view = 0;
    memset(S.mark, 0, sizeof S.mark);
    for (slot = 0; slot < count; slot++) {
        card = Ehp_Record(side, slot);
        Ehp_SetupRecord(card, Ehp_Get(side, slot));
        Ehp_Slot(slot)->object = (DisplayObject *)Duel_CreateHandCardDisplayObject(&gDuel_aCardRecords[card], Ehp_LayoutX(slot, HAND_SIZE), HIDDEN_Y);
    }
    record->hand = gDuelHand_aSlots;
    record->hand_cursor_slot = 0;
    record->ordered_pick_count = 0;
    record->panel_target_y = PANEL_Y;
    S.layout = (u8)count;
    S.focus = 0;
    gDuel_pActiveSelectionRecord = (DuelSelectionRecord *)record;
    gDuel_wDisplayTransitionFlags = PANEL_IN;
}

/* The hand cursor, as the hand state's first frame makes it. */
static void make_cursor(DuelSelectionRecord *record, int side)
{
    HandCardObject *obj = (HandCardObject *)DisplayObject_AcquireSlot(DisplayObject_FindFreeGeneralSlot(), 2);
    DisplayObject_ConfigureSpriteResource((DisplayObject *)obj, 3, 0, 2, 0xB, 0x20C);
    obj->flags |= 0x28;
    DisplayObject_SelectOrderingTable1((DisplayObject *)obj);
    DisplayObject_SetDepthOffset((DisplayObject *)obj, 0xA);
    record->cursor_object = (struct DisplayObject *)obj;
    DuelHand_PositionSelectionCursor((DuelSelectionRecord *)record);
    DuelField_CreateCardInfoTextBox((DuelSelectionRecord *)record, Ehp_Record(side, 0));
}

static void pick(DuelSelectionRecord *record, int side)
{
    int at = (s8)record->hand_cursor_slot, count = S.layout, value, n, v;
    DuelHandSlot *hand = Ehp_Slot(at), *slot;
    if (gInput_awPadRepeat[0] & 0xA000) {
        value = at + (gInput_awPadRepeat[0] & 0x2000 ? 1 : -1);
        /* Past either end of the window, the window moves one card. */
        if (value >= count) {
            if (S.view + count >= Ehp_Count(side)) return;
            Ehp_Show(S.view + 1);
            value = count - 1;
        } else if (value < 0) {
            if (!S.view) return;
            Ehp_Show(S.view - 1);
            value = 0;
        }
        record->hand_cursor_slot = (u8)value;
        DuelHand_PositionSelectionCursor((DuelSelectionRecord *)record);
        DuelField_CreateCardInfoTextBox((DuelSelectionRecord *)record, Ehp_Record(side, value));
        SD_SEPlayFull(6);
        return;
    }
    if ((gInput_awPadPressed[0] & 0xFFFF) == 0x1000) {
        if (hand->selection_order || record->ordered_pick_count >= S.discard_left) return;
        if (record->ordered_pick_count < HAND_SIZE) {
            DuelHand_CreateSelectionOrderMarker((DuelSelectionRecord *)record);
        } else {   /* past five there is no number: the card only goes up */
            record->ordered_pick_count++;
            ((DuelCardDisplayObject *)hand->object)->out_y -= 4;
            hand->selection_order = record->ordered_pick_count;
            SD_SEPlayFull(0x2F);
        }
        S.mark[S.view + at] = hand->selection_order;
        return;
    }
    if ((gInput_awPadPressed[0] & PAD_BUTTON_CIRCLE) || (gInput_awPadPressed[0] & 0xFFFF) == 0x4000) {
        if (!(value = hand->selection_order)) return;
        SD_SEPlayFull(0x2F);
        hand->selection_order = 0;
        S.mark[S.view + at] = 0;
        ((HandCardObject *)hand->object)->pos.xy.y += 4;
        DisplayObject_ReleaseIfPresent(hand->order_marker);
        hand->order_marker = 0;
        record->ordered_pick_count--;
        /* The later marks one down, off the window too. A mark that comes
         * down to five has no number yet: it shows when the window comes
         * back to it. */
        for (n = 0; n < EHP_HAND; n++) {
            if ((v = S.mark[n]) <= value) continue;
            S.mark[n] = (u8)(v - 1);
            if (n < S.view || n >= S.view + count) continue;
            slot = Ehp_Slot(n - S.view);
            slot->selection_order = (u8)(v - 1);
            if (slot->order_marker) ((HandCardObject *)slot->order_marker)->icon_state = (u8)((v - 2) * 0x10);
        }
        return;
    }
    if (gInput_awPadPressed[0] & PAD_BUTTON_CONFIRM_MASK) {
        if (record->ordered_pick_count != S.discard_left) {
            SD_SEPlayFull(8);
            return;
        }
        SD_SEPlayFull(7);
        for (n = 0; n < EHP_HAND; n++)
            if (S.mark[n]) Ehp_Set(side, n, -1);
        gDuel_pActiveSelectionRecord = (DuelSelectionRecord *)record;
        gDuel_wDisplayTransitionFlags = PANEL_OUT;
        S.discard = DISCARD_PANEL_OUT;
    }
}

int Ehp_Discard(void)
{
    int side = gDuel_bActiveSide, keep, count;
    DuelSelectionRecord *record = hand_record();
    switch (S.discard) {
    case DISCARD_NONE:
        keep = Ehp_HandKeep();
        count = Ehp_Count(side);
        if (!keep || count <= keep || !lp_left()) return 0;
        if (!human()) {
            cpu_discard(side, count - keep);
            return 0;
        }
        S.discard_left = (u8)(count - keep);
        S.discard = DISCARD_PANEL_IN;
        spread(side);
        return 1;
    case DISCARD_PANEL_IN:
        if (gDuel_wDisplayTransitionFlags) return 1;
        make_cursor(record, side);
        S.discard = DISCARD_PICK;
        return 1;
    case DISCARD_PICK:
        pick(record, side);
        return 1;
    default:
        if (gDuel_wDisplayTransitionFlags) return 1;
        Duel_ClearHandSlots();
        memset(S.xslot, 0, sizeof S.xslot);
        Ehp_Pack(side);
        S.discard = DISCARD_NONE;
        S.discard_left = 0;
        S.layout = 0;
        return 0;
    }
}

/* State 10. Before it starts: Main Phase 2 asked for on the field
 * (phases.c), then the discard; then the other side's hand records go back
 * empty, for its draw to rebuild. */
static void turn_switch(void)
{
    if (!(gDuel_wSceneStateFlags & STATE_STARTED)) {
        if (Ehp_MainTwo()) return;
        if (Ehp_Discard()) return;
        Ehp_ClearBorrowed(gDuel_bActiveSide);
        S.layout = 0;
    }
    ((void (*)(void))original_switch)();
}

int Ehp_DiscardInstall(void)
{
    return ehp_host->hook(ehp_host, (void *)DuelScene_UpdateTurnSwitch, (void *)turn_switch, &original_switch);
}
