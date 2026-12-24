/* Compile for i386: drives the Extra hand plays mod's hooks through a
 * turn with stand-ins for the game's scene states, checking where each
 * state hands over and what the rebuilt hand leaves alone. The stand-ins
 * only do what the hooks depend on: the draw's turn-level work and hand
 * compaction, the hand state's five-slot colouring, and the scene flags. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define D_800EAE88_VISIBLE
#define D_800EAE88_AS_BYTES
/* One translation unit: big_hand.c first, for the declarations it asks of
 * unmatched.h; discard.c's own helpers renamed apart from the engine's. */
#include "../../mods/extra-hand-plays/big_hand.c"
#include "../../mods/extra-hand-plays/extra_hand_plays.c"
#define human discard_human
#define hand_record discard_hand_record
#define lp_left discard_lp_left
#include "../../mods/extra-hand-plays/discard.c"
#undef human
#undef hand_record
#undef lp_left
#define human phases_human
#include "../../mods/extra-hand-plays/phases.c"
#undef human

u16 gDuel_wSceneStateFlags;
u16 gDuel_wDisplayTransitionFlags;
u16 gDuel_wOutcomeFlags;
u8 gDuel_bSceneSubStep;
DuelSelectionRecord *gDuel_pActiveSelectionRecord;
u8 gDuel_bActiveSide;
s8 gDuel_bSide0ControllerSelector[2];
DuelSelectionSide gDuel_abSelectionSides[2];
DuelSideState gDuel_aSideStates[2];
DuelHandSlot gDuelHand_aSlots[HAND_SIZE];
DuelCardRecord gDuel_aCardRecords[DUEL_CARD_RECORD_COUNT];
FileStagingBuffer gFile_StagingBuffer;
u8 gAiScript_abFieldScript[16];
AiScriptState gAiScript_State;
u8 gDuel_bEffectState;
u8 gDuel_bQuitDialogState;
volatile u16 gInput_awPadPressed[INPUT_PAD_COUNT];
volatile u16 gInput_awPadRepeat[INPUT_PAD_COUNT];
DuelSideState *gDuel_pActiveSideState;
u8 gDuel_bDrawStepCountdown;
u8 gDuel_abHandCardRecordIndices[2 * HAND_SIZE + 2] = {0, 1, 2, 3, 4, 0x80, 0x81, 0x82, 0x83, 0x84};
u8 gDuel_bWinnerSide;
DuelDeckCardRecord gDuel_aDeckCardRecords[80];
#define deck gDuel_aDeckCardRecords
static DuelCardDisplayObject drawn_objects[1024];
static int drawn;
/* What big_hand.c and discard.c reach of the game. */
DuelFieldGrid gDuel_abFieldGridCardRecordIndices;
DisplayObject *G32 gDuel_pFlipLeftMarker, *G32 gDuel_pFlipRightMarker;
u8 gDuel_bCardMoveSlot, gDuelCursor_PickFlags;
u16 gDuel_wTrapPresentationMode;
u8 D_800E9F2C[DUEL_SELECTION_SIDE_SIZE * 2], D_800E9F48[DUEL_SELECTION_SIDE_SIZE * 2];
DuelCardStagingBuffer gDuel_abCardStagingBuffer;
DisplayObjectWorkSlots gDisplayObject_apWorkSlots;
s32 gDuel_adwCardStats[900];
u8 gDuel_bCardViewerYOffset;
u16 gDuel_wViewerCardID;
volatile u16 gInput_awPadHeld[INPUT_PAD_COUNT];
AiSelection gAi_Selection;
u16 gDuel_wActionSubstate;
static DisplayObject sprites[256];
static int sprite_count, switches, setup_seen, info_record = -1;
int Cards_ExodiaPiece(int id) { (void)id; return 1; }
void *DisplayObject_AcquireSlot(s32 index, s32 key)
{
    (void)index; (void)key;
    assert(sprite_count < 256);
    return &sprites[sprite_count++];
}
s32 DisplayObject_FindFreeGeneralSlot(void) { return 0; }
struct DisplayObject *DisplayObject_ConfigureScreenSprite(struct DisplayObject *object, s32 x, s32 y, s32 height,
                                                          s32 width, s32 a, s32 b, s32 c, s32 d, s32 e)
{
    (void)x; (void)y; (void)height; (void)width; (void)a; (void)b; (void)c; (void)d; (void)e;
    return object;
}
void DisplayObject_ConfigureSpriteAtPosition(void *object, s32 x, s32 y, s32 a, s32 b, s32 c, s32 color, s32 texture)
{
    (void)object; (void)x; (void)y; (void)a; (void)b; (void)c; (void)color; (void)texture;
}
void *DisplayObject_ConfigureSpriteResource(struct DisplayObject *object, s32 a, s32 b, s32 c, s32 color, s32 texture)
{
    (void)a; (void)b; (void)c; (void)color; (void)texture;
    return object;
}
void DisplayObject_InterpolatePositionCosine(DisplayObject *object, s32 x, s32 y, s32 step)
{
    (void)object; (void)x; (void)y; (void)step;
}
void DisplayObject_ReleaseIfPresent(struct DisplayObject *object) { (void)object; }
void DisplayObject_SavePosition(DisplayObject *object) { (void)object; }
void DisplayObject_SelectOrderingTable1(DisplayObject *object) { (void)object; }
s32 DisplayObject_SetDepthOffset(DisplayObject *object, s8 value) { object->depth_offset = value; return 0; }
void DuelCard_DeactivateRecord(DuelCardRecord *record) { (void)record; }
void DuelScene_UpdateTurnSwitch(void) { switches++; }
void DuelSelection_LinkDisplayObject(DuelSelectionRecord *parent, volatile DisplayObject *object)
{
    (void)parent; (void)object;
}
s32 Duel_CheckQuitInput(void) { return 0; }
void Duel_ClearHandSlots(void) { memset(gDuelHand_aSlots, 0, sizeof gDuelHand_aSlots); }
s32 Duel_GetCardViewerRequestId(DuelCardRecord *card) { (void)card; return 0; }
DisplayObject *Duel_CreateCardDisplayObject(DuelCardRecord *card, s32 x, s32 y) { (void)card; (void)x; (void)y; return 0; }
void DuelHand_PositionSelectionCursor(DuelSelectionRecord *state) { (void)state; }
/* The pick number onto the cursor's card, past the fifth slot too, as the
 * game does with this mod's hook in place. */
void DuelHand_CreateSelectionOrderMarker(DuelSelectionRecord *state)
{
    state->ordered_pick_count++;
    Ehp_Slot((s8)state->hand_cursor_slot)->selection_order = state->ordered_pick_count;
}
void Duel_BeginFieldPlacementSelection(DuelSelectionRecord *selection) { (void)selection; }
void DuelField_CreateCardInfoTextBox(DuelSelectionRecord *source, s32 index) { (void)source; info_record = index; }
s32 Duel_UpdateDisplayTransition(void) { return 0; }
s32 DuelCursor_UpdateFromInput(DuelSelectionRecord *object) { (void)object; return 1; }
/* A side's snapshot as the disc writes it: an empty field, the hand packed,
 * the upcoming deck with its deck indices, then a terminator. */
void Ai_ExportSideSnapshot(AiActiveCard *out, s32 who)
{
    int i;
    memset(out, 0, 2 * DUEL_FIELD_ROW_SIZE * sizeof *out);
    out += 2 * DUEL_FIELD_ROW_SIZE;
    for (i = 0; i < HAND_SIZE; i++)
        if (gDuel_aSideStates[who].hand[i] >= 0) (out++)->card_id = deck[gDuel_aSideStates[who].hand[i]].id;
    for (i = gDuel_aSideStates[who].deck_draw_cursor; i < DECK_SIZE; i++, out++) {
        out->card_id = deck[who * DECK_SIZE + i].id;
        out->deck_index = (u8)(who * DECK_SIZE + i);
    }
    out->card_id = 0;
}

static DisplayObject objects[HAND_SIZE];
static int draws, resolutions, hands, fields, dims, applied;
static int monsters_setting = 2, sides_setting;
static u16 seen_repeat, seen_pressed;
/* What the stand-in hand state does on its next started step: send the
 * cards down to placement, or make the CPU's decision (its substate 0 to 1). */
static int to_placement, decide;

void DuelScene_UpdateDrawPhase(void)
{
    DuelSideState *side = &gDuel_aSideStates[gDuel_bActiveSide];
    int i, n = 0;
    s8 kept[HAND_SIZE];
    draws++;
    if (gDuel_wSceneStateFlags & STATE_STARTED) {
        if (!gDuel_wDisplayTransitionFlags) gDuel_wSceneStateFlags = 3;
        return;
    }
    gDuel_wSceneStateFlags |= STATE_STARTED;
    if (side->swords_turns_remaining) side->swords_turns_remaining--;
    side->rank.turns_taken++;
    for (i = 0; i < DUEL_CARD_RECORD_COUNT; i++)
        gDuel_aCardRecords[i].status.f.flags &= ~DUEL_CARD_FLAG_USED_THIS_TURN;
    for (i = 0; i < HAND_SIZE; i++) {
        kept[i] = side->hand[i];
        side->hand[i] = -1;
        gDuelHand_aSlots[i].object = 0;
    }
    for (i = 0; i < HAND_SIZE; i++)
        if (kept[i] >= 0) {
            side->hand[n] = kept[i];
            gDuelHand_aSlots[n].object = (void *)&objects[n];
            n++;
        }
    gDuel_wDisplayTransitionFlags = 2;
}
void DuelScene_UpdateDrawResolution(void) { resolutions++; gDuel_wSceneStateFlags = STATE_HAND; }
static int startups;
void DuelScene_UpdateStartup(void) { startups++; }
void DuelScene_UpdateHandActions(void)
{
    int i;
    hands++;
    if (!(gDuel_wSceneStateFlags & STATE_STARTED)) {
        gDuel_wSceneStateFlags |= STATE_STARTED;
        gDuel_bSceneSubStep = gDuel_bSide0ControllerSelector[gDuel_bActiveSide] < 0 ? HAND_IDLE : 2;
        return;
    }
    seen_pressed = gInput_awPadPressed[0];
    if (to_placement) {
        to_placement = 0;
        gDuel_wSceneStateFlags = STATE_PLACEMENT;
        return;
    }
    if (decide) {
        decide = 0;
        gDuel_wActionSubstate = 1;
        return;
    }
    /* The retail idle step colours all five slots on its first frame. */
    if ((gDuel_bSceneSubStep & 0xF) == HAND_IDLE && !(gDuel_bSceneSubStep & HAND_STEP_DONE)) {
        gDuel_bSceneSubStep |= HAND_STEP_DONE;
        for (i = 0; i < HAND_SIZE; i++) {
            assert(gDuelHand_aSlots[i].object);
            ((DisplayObject *)gDuelHand_aSlots[i].object)->rgb.word = DUEL_DISPLAY_COLOR_NORMAL;
        }
    }
    seen_repeat = gInput_awPadRepeat[0];
}
void DuelScene_UpdateFieldActions(void)
{
    fields++;
    gDuel_wSceneStateFlags |= STATE_STARTED;
}
void DuelHand_RefreshSelectionColors(DuelSelectionRecord *side) { (void)side; dims++; }
s32 Ai_GetHandSearchCount(void) { return 20; }
void Duel_ApplyCardObjectFlags(DisplayObject *object) { (void)object; applied++; }
/* The disc's record setup, as far as the position goes: a second-side record
 * takes a position below 40 as that side's deck. With this mod installed
 * the game's calls reach it through the mod's hook (setup in big_hand.c). */
static u8 *setup_record(s32 index, s32 position)
{
    int record = index & 0x80 ? (index & 0x7F) + DUEL_CARD_SIDE_RECORD_COUNT : index;
    setup_seen = position;
    if (index >= DUEL_CARD_SIDE_RECORD_COUNT && position < DECK_SIZE) position += DECK_SIZE;
    if (position & 0x80) position = (position & 0x7F) + DECK_SIZE;
    assert(position >= 0 && position < 2 * DECK_SIZE);
    deck[position].deck_index = (s8)position;
    gDuel_aCardRecords[record].data = (void *)&deck[position];
    gDuel_aCardRecords[record].card_id = deck[position].id;
    gDuel_aCardRecords[record].status.f.flags = DUEL_CARD_FLAG_OCCUPIED;
    return (u8 *)&gDuel_aCardRecords[record];
}
DuelCardRecord *Duel_SetupCardRecord(s32 index, s32 position) { return (DuelCardRecord *)setup(index, position); }
DisplayObject *Duel_CreateHandCardDisplayObject(DuelCardRecord *record, s32 x, s32 y)
{
    (void)record; (void)x; (void)y;
    assert(drawn < 1024);
    return (DisplayObject *)&drawn_objects[drawn++];
}
void Duel_UpdateDrawCardSlide(DisplayObject *object) { (void)object; }
void *DisplayObject_FindAllocatedByTag(s32 tag) { (void)tag; return 0; }
void SD_SEPlayFull(u32 id) { (void)id; }
s32 Duel_HasAllExodiaPieces(void) { return 0; }

static int fake_setting(const MemoriesModHost *h, const char *key, int fallback)
{
    (void)h;
    if (!strcmp(key, "monsters")) return monsters_setting;
    if (!strcmp(key, "sides")) return sides_setting;
    return fallback;
}
static int fake_hook(const MemoriesModHost *h, void *fn, void *replacement, void **previous)
{
    (void)h; assert(replacement);
    *previous = fn == (void *)Duel_SetupCardRecord ? (void *)setup_record : fn;
    return 1;
}
static int fake_state(const MemoriesModHost *h, void *data, size_t size, unsigned version)
{
    (void)h; (void)data; (void)size; (void)version; return 1;
}
static const ExtraHandApi *provided;
static int fake_provide(const MemoriesModHost *h, const char *name, void *pointer)
{
    (void)h; assert(!strcmp(name, "api")); provided = pointer; return 1;
}
/* The port's View > Fusion helper, found by name (fusion_helper.h). */
static const void *(*helper_hand)(int index);
static void set_helper_hand(const void *(*slot)(int index)) { helper_hand = slot; }
static void *fake_symbol(const MemoriesModHost *h, const char *name)
{
    (void)h;
    return !strcmp(name, "FusionHelper_SetHand") ? (void *)set_helper_hand : NULL;
}
/* The host's clock, which the hand-full notice runs by: held still while
 * the notice is checked, then a notice's length on at every reading, so a
 * later full hand's notice is gone by the time the overlay is drawn. */
static uint64_t fake_clock;
static int clock_runs;
static uint64_t fake_now_us(const MemoriesModHost *h)
{
    (void)h;
    if (clock_runs) fake_clock += 4000000;
    return fake_clock;
}
/* The overlay: a 1280x960 window at the port's scale 2; the hints' boxes. */
static struct { int x, y, w, h; } boxes[256];
static int box_count;
static void fake_overlay_size(const MemoriesModHost *h, int *width, int *height, int *scale)
{ (void)h; *width = 1280; *height = 960; *scale = 2; }
static int fake_text_width(const MemoriesModHost *h, const char *text, int scale)
{ (void)h; return (int)strlen(text) * 6 * scale; }
static void fake_fill(const MemoriesModHost *h, int x, int y, int w, int hh, uint32_t rgb, unsigned alpha)
{
    (void)h; (void)rgb; (void)alpha;
    assert(box_count < 256);
    boxes[box_count].x = x; boxes[box_count].y = y; boxes[box_count].w = w; boxes[box_count++].h = hh;
}
static char texts[12][64];
static int text_count, text_middle[12], text_x[12];
static void fake_draw_text(const MemoriesModHost *h, int x, int middle, const char *text, uint32_t rgb, int scale)
{
    (void)h; (void)rgb; (void)scale;
    assert(text_count < 12);
    text_middle[text_count] = middle;
    text_x[text_count] = x;
    snprintf(texts[text_count++], sizeof texts[0], "%s", text);
}
/* The overlay's lines this frame, after `mod_overlay` drew them. */
static void (*mod_overlay)(void);
static void overlay_lines(void) { box_count = text_count = 0; mod_overlay(); }
static int drew_at(const char *text)
{
    int i;
    for (i = 0; i < text_count; i++) if (!strcmp(texts[i], text)) return i;
    return -1;
}
static int drew(const char *text) { return drew_at(text) >= 0; }
/* The texts drawn that are a number alone: the hand's arrows' counts. */
static int numbers_drawn(void)
{
    int i, n = 0;
    for (i = 0; i < text_count; i++) n += texts[i][0] && strspn(texts[i], "0123456789") == strlen(texts[i]);
    return n;
}
/* The phase menu's panel: the biggest box drawn. */
static int menu_box(void)
{
    int i, best = 0;
    for (i = 1; i < box_count; i++) if (boxes[i].w * boxes[i].h > boxes[best].w * boxes[best].h) best = i;
    return best;
}
/* A box inside the panel, narrower but more than half as wide, behind the
 * text: the bar (the frame's sides are thin). */
static int on_bar(const char *text)
{
    int i, p = menu_box(), y = text_middle[drew_at(text)];
    for (i = 0; i < box_count; i++)
        if (i != p && boxes[i].w < boxes[p].w && boxes[i].w > boxes[p].w / 2 && boxes[i].h > 4 && boxes[i].x > boxes[p].x &&
            boxes[i].y < y && boxes[i].y + boxes[i].h > y)
            return 1;
    return 0;
}
static int optional;
static int optional_answer(void) { return optional; }
static int phases_on;
static int phases_answer(void) { return phases_on; }
static int draw_one(int side, int turn, int room)
{
    (void)side; (void)room;
    return turn == 1 ? HAND_SIZE : 1;
}
static void limits_forty(int side, int *max, int *keep)
{
    (void)side;
    *max = 99;      /* held to 40 */
    *keep = 0;
}
static int draw_many(int side, int turn, int room)
{
    (void)side; (void)turn;
    return room;
}
static void limits_forty_keep6(int side, int *max, int *keep)
{
    (void)side;
    *max = 40;
    *keep = 6;
}
static int draw_three(int side, int turn, int room)
{
    (void)side; (void)turn; (void)room;
    return 3;
}
static void limits_ten(int side, int *max, int *keep)
{
    (void)side;
    *max = 10;
    *keep = 6;
}
/* The host's words in the player's language (API 36), as a lang file of
 * the mod's would give them; what it does not have stays English. */
static const char *fake_text(const MemoriesModHost *h, const char *english)
{
    (void)h;
    if (!strcmp(english, "End turn")) return "Passar a vez";
    if (!strcmp(english, "Main Phase 1")) return "Fase Principal 1";
    if (!strcmp(english, "%s   START: phases")) return "%s   START: fases";
    if (!strcmp(english, "Hand limit: discard %u cards")) return "Limite da m\xC3\xA3o: descarte %u cartas";
    return english;
}
/* The picture as the host places it (API 36): a 16:9 window, 1706 wide,
 * the picture 4:3 in its middle. */
static void fake_picture_point(const MemoriesModHost *h, int x, int y, int *cx, int *cy)
{
    (void)h;
    *cx = 213 + x * 4;
    *cy = y * 4;
}
static MemoriesModHost fake_host;
typedef void (*Step)(void);
static Step step_startup, step_draw, step_resolution, step_hand, step_field;
static void (*step_dim)(DuelSelectionRecord *);
static s32 (*step_window)(void);

/* A new turn for `side` with a full hand; the scene enters the draw. */
static void new_turn(int side, int cpu)
{
    int i;
    memset(gDuelHand_aSlots, 0, sizeof gDuelHand_aSlots);
    memset(gDuel_aCardRecords, 0, sizeof gDuel_aCardRecords);
    gDuel_bActiveSide = side;
    gDuel_pActiveSideState = &gDuel_aSideStates[side];
    gDuel_bSide0ControllerSelector[side] = cpu ? 1 : -1;
    for (i = 0; i < HAND_SIZE; i++) gDuel_aSideStates[side].hand[i] = i;
    gDuel_aSideStates[0].life_points.signed_value = gDuel_aSideStates[1].life_points.signed_value = 8000;
    gDuel_wSceneStateFlags = STATE_DRAW;
    gDuel_wDisplayTransitionFlags = 0;
    draws = resolutions = hands = fields = 0;
}
/* Run the scene from the draw to the hand's first idle frame. */
static void to_hand(void)
{
    step_draw();
    assert(gDuel_wSceneStateFlags == (STATE_DRAW | STATE_STARTED));
    gDuel_wDisplayTransitionFlags = 0;                      /* the panel has slid in */
    step_draw();
    assert(gDuel_wSceneStateFlags == 3);
    for (int frames = 0; (gDuel_wSceneStateFlags & STATE_MASK) == 3; frames++) {
        assert(frames < 200);
        step_resolution();
    }
    assert(gDuel_wSceneStateFlags == STATE_HAND);
    step_hand();                         /* the hand state's setup */
    step_hand();                         /* its first idle step */
}
/* The draw and its resolution, for draws longer than to_hand() waits for. */
static void draw_through(void)
{
    step_draw();
    gDuel_wDisplayTransitionFlags = 0;
    step_draw();
    for (int frames = 0; (gDuel_wSceneStateFlags & STATE_MASK) == 3; frames++) {
        assert(frames < 1000);
        step_resolution();
    }
}
/* The hand panel the window lays its cards on. */
static DisplayObject panel_object;
/* The player's turn with a hand of `count` (the five, then hand cards from
 * deck position 5 up), up to its first idle frame. */
static void player_hand(int count)
{
    int k;
    memset(&S, 0, sizeof S);
    memset(S.xhand, -1, sizeof S.xhand);
    new_turn(0, 0);
    memset(hand_record(), 0, DUEL_SELECTION_SIDE_SIZE);        /* as the hand state's setup leaves it */
    memset(drawn_objects, 0, sizeof drawn_objects);              /* the last hand's objects are gone */
    drawn = sprite_count = 0;
    hand_record()->info_panel = &panel_object;
    for (k = HAND_SIZE; k < count; k++) S.xhand[0][k - HAND_SIZE] = (s8)k;
    gDuel_aSideStates[0].deck_draw_cursor = (u8)count;
    to_hand();
}
static void press(u16 pressed, u16 held, u16 repeat)
{
    gInput_awPadPressed[0] = pressed; gInput_awPadHeld[0] = held; gInput_awPadRepeat[0] = repeat;
    step_hand();
    gInput_awPadPressed[0] = gInput_awPadHeld[0] = gInput_awPadRepeat[0] = 0;
}
#define PAD_LEFT 0x8000
#define PAD_UP 0x1000

/* The play: the hand puts card `slot` down -- a monster, through
 * placement, when the hand state is up -- and the field starts. */
static DisplayObject placed;
static void play(int slot)
{
    placed.kind_index.card_record_index = (u8)Ehp_Record(gDuel_bActiveSide, slot);
    if (!gDuel_aCardRecords[placed.kind_index.card_record_index].card_id) gDuel_aCardRecords[placed.kind_index.card_record_index].card_id = 1;
    gDisplayObject_apWorkSlots.slots[0] = &placed;
    gDisplayObject_apWorkSlots.slots[1] = 0;
    if ((gDuel_wSceneStateFlags & (STATE_MASK | STATE_STARTED)) == (STATE_HAND | STATE_STARTED)) {
        to_placement = 1;
        step_hand();
    }
    memset(gDuelHand_aSlots, 0, sizeof gDuelHand_aSlots);
    gDuel_aSideStates[gDuel_bActiveSide].hand[slot] = -1;
    gDuel_wSceneStateFlags = STATE_FIELD;
    step_field();
}

int main(void)
{
    MemoriesMod mod = {0};
    DuelSelectionRecord *side;
    fake_host.api = 4; fake_host.setting = fake_setting; fake_host.hook = fake_hook;
    fake_host.register_state = fake_state;
    fake_host.provide = fake_provide;
    fake_host.symbol = fake_symbol;
    fake_host.overlay_size = fake_overlay_size; fake_host.text_width = fake_text_width;
    fake_host.fill = fake_fill; fake_host.draw_text = fake_draw_text;
    fake_host.now_us = fake_now_us;
    assert(MemoriesModInit(&fake_host, &mod));
    mod_overlay = mod.overlay;
    assert(helper_hand && helper_hand(0) == &gDuelHand_aSlots[0] && helper_hand(4) == &gDuelHand_aSlots[4] && !helper_hand(5));
    for (int i = 0; i < 80; i++) deck[i].id = (s16)(100 + i);     /* monsters (their stats say type 0) */
    step_startup = (Step)startup;
    step_draw = (Step)draw; step_resolution = (Step)resolution;
    step_hand = (Step)hand; step_field = (Step)field;
    step_dim = dim; step_window = window;

    /* The player's turn: the first play sends the field back to the draw. */
    new_turn(0, 0);
    gDuel_aSideStates[0].swords_turns_remaining = 2;
    to_hand();
    assert(S.plays == 1 && gDuel_aSideStates[0].rank.turns_taken == 1 && gDuel_aSideStates[0].swords_turns_remaining == 1);
    gDuel_aCardRecords[6].status.f.flags = DUEL_CARD_FLAG_OCCUPIED | DUEL_CARD_FLAG_USED_THIS_TURN;
    gDuel_aCardRecords[6].object = (DisplayObject *)&objects[0];
    play(1);
    assert(fields == 0 && gDuel_wSceneStateFlags == STATE_DRAW && S.redraw);

    /* The rebuilt hand: no turn, no Swords tick, no draw, used marks kept. */
    applied = resolutions = 0;
    to_hand();
    assert(resolutions == 0 && !S.redraw && S.plays == 2);
    assert(gDuel_aSideStates[0].rank.turns_taken == 1 && gDuel_aSideStates[0].swords_turns_remaining == 1);
    assert(gDuel_aCardRecords[6].status.f.flags & DUEL_CARD_FLAG_USED_THIS_TURN);
    assert(applied == 1);
    assert(gDuelHand_aSlots[3].object && !gDuelHand_aSlots[4].object);   /* compacted to four */

    /* The cursor cannot step right off the last card; it can elsewhere. */
    side = hand_record();
    side->hand_cursor_slot = 3;
    gInput_awPadRepeat[0] = PAD_RIGHT;
    step_hand();
    assert(!(seen_repeat & PAD_RIGHT) && gInput_awPadRepeat[0] == PAD_RIGHT);
    side->hand_cursor_slot = 2;
    step_hand();
    assert(seen_repeat & PAD_RIGHT);
    gInput_awPadRepeat[0] = 0;

    /* Dimming skips the empty slot. */
    dims = 0;
    side->ordered_pick_count = 0;
    step_dim(side);
    assert(dims == 0 && objects[2].rgb.word == DUEL_DISPLAY_COLOR_NORMAL &&
           objects[0].rgb.word == DUEL_DISPLAY_COLOR_DIMMED);

    /* START: the panel slides away, then the field, with no third hand. */
    gInput_awPadPressed[0] = PAD_BUTTON_START;
    step_hand();
    gInput_awPadPressed[0] = 0;
    assert(S.skipping && S.done && gDuel_wDisplayTransitionFlags == PANEL_SLIDE_OUT);
    assert(gDuel_pActiveSelectionRecord == (DuelSelectionRecord *)side);
    hands = 0;
    step_hand();
    assert(hands == 0 && gDuel_wSceneStateFlags == (STATE_HAND | STATE_STARTED));
    gDuel_wDisplayTransitionFlags = 0;
    step_hand();
    assert(gDuel_wSceneStateFlags == STATE_FIELD);
    step_field();
    assert(fields == 1 && !S.pending);

    /* The limit: two plays, then the field. */
    new_turn(1, 1);
    to_hand();
    play(0);
    to_hand();
    play(0);
    assert(fields == 1 && gDuel_wSceneStateFlags == (STATE_FIELD | STATE_STARTED));
    /* A battle later in the turn returns to a field that stays a field. */
    gDuel_wSceneStateFlags = STATE_FIELD;
    step_field();
    assert(fields == 2);

    /* The CPU's extra hand keeps its window to the cards in hand. */
    new_turn(1, 1);
    gAiScript_State.script_base = gFile_StagingBuffer.bytes;
    to_hand();
    assert(step_window() == 20);
    play(4);
    to_hand();
    assert(step_window() == 4);
    gAiScript_State.script_base = gAiScript_abFieldScript;   /* the field script: untouched */
    assert(step_window() == 20);

    /* START does nothing in the first hand. */
    new_turn(0, 0);
    to_hand();
    gInput_awPadPressed[0] = PAD_BUTTON_START;
    step_hand();
    assert(!S.skipping);
    gInput_awPadPressed[0] = 0;
    /* Unless another mod makes playing a card optional: then START ends the
     * first hand too, and no other hand follows this turn. */
    provided->set_optional_play(optional_answer);
    optional = 1;
    new_turn(0, 0);
    to_hand();
    gInput_awPadPressed[0] = PAD_BUTTON_START;
    step_hand();
    gInput_awPadPressed[0] = 0;
    assert(S.skipping && S.done && gDuel_wDisplayTransitionFlags == PANEL_SLIDE_OUT);
    gDuel_wDisplayTransitionFlags = 0;
    step_hand();
    assert(gDuel_wSceneStateFlags == STATE_FIELD);
    step_field();
    assert(fields == 1);
    optional = 0;
    new_turn(0, 0);
    to_hand();
    gInput_awPadPressed[0] = PAD_BUTTON_START;
    step_hand();
    gInput_awPadPressed[0] = 0;
    assert(!S.skipping);
    provided->set_optional_play(0);

    /* "Player only" leaves the CPU at one play; an empty hand ends it too;
     * so does a side out of life points; one monster a turn, with nothing
     * but monsters in hand, is the original game. */
    sides_setting = 1;
    new_turn(1, 1);
    to_hand();
    play(0);
    assert(fields == 1);
    sides_setting = 0;
    new_turn(0, 0);
    to_hand();
    memset(gDuel_aSideStates[0].hand, -1, HAND_SIZE);
    gDuel_wSceneStateFlags = STATE_FIELD;
    step_field();
    assert(fields == 1);
    new_turn(0, 0);
    to_hand();
    gDuel_aSideStates[1].life_points.signed_value = 0;
    play(0);
    assert(fields == 1);
    monsters_setting = 1;
    new_turn(0, 0);
    to_hand();
    play(0);
    assert(fields == 1);

    /* A settling panel delays the return to the hand by a frame. */
    monsters_setting = 3;
    new_turn(0, 0);
    to_hand();
    gDuel_aSideStates[0].hand[0] = -1;
    gDuel_wSceneStateFlags = STATE_FIELD;
    gDuel_wDisplayTransitionFlags = 3;
    step_field();
    assert(gDuel_wSceneStateFlags == STATE_FIELD && fields == 0);
    gDuel_wDisplayTransitionFlags = 0;
    step_field();
    assert(gDuel_wSceneStateFlags == STATE_DRAW);
    to_hand();
    play(1);
    assert(gDuel_wSceneStateFlags == STATE_DRAW && S.plays == 2);
    to_hand();
    assert(S.plays == 3 && gDuelHand_aSlots[2].object && !gDuelHand_aSlots[3].object);

    /* A panel move that never ends does not hold the hand back for good. */
    monsters_setting = 2;
    new_turn(0, 0);
    to_hand();
    gDuel_aSideStates[0].hand[0] = -1;
    gDuel_wSceneStateFlags = STATE_FIELD;
    gDuel_wDisplayTransitionFlags = 3;
    for (int frame = 0; frame < SETTLE_FRAMES; frame++) {
        step_field();
        assert(gDuel_wSceneStateFlags == STATE_FIELD);
    }
    step_field();
    assert(gDuel_wSceneStateFlags == STATE_DRAW && fields == 0);
    gDuel_wDisplayTransitionFlags = 0;
    to_hand();                                 /* the extra hand comes up */
    assert(S.hands == 2);

    /* Another mod's turn draws: one card, into the first empty slot. */
    assert(provided && provided->version == EXTRA_HAND_API_VERSION);
    /* API 9: the slots on screen, the five's own first. */
    assert(provided->screen_slot(0) == (const void *)&gDuelHand_aSlots[0] && provided->screen_slot(4) == (const void *)&gDuelHand_aSlots[4]);
    assert(!provided->screen_slot(-1) && !provided->screen_slot(40));
    provided->set_turn_draws(draw_one);
    monsters_setting = 1;
    new_turn(0, 0);
    gDuel_aSideStates[0].rank.turns_taken = 4;
    gDuel_aSideStates[0].deck_draw_cursor = 10;
    gDuel_aSideStates[0].hand[1] = gDuel_aSideStates[0].hand[3] = -1;    /* three cards kept */
    to_hand();
    assert(gDuel_aSideStates[0].deck_draw_cursor == 11 && gDuel_aSideStates[0].hand[3] == 10);
    assert(gDuel_aSideStates[0].hand[4] < 0 && gDuelHand_aSlots[3].object && !gDuelHand_aSlots[4].object);
    /* A full hand has no room: the turn's card waits instead, and a notice
     * says it was drawn, for three seconds. */
    fake_clock = 1000000;
    new_turn(0, 0);
    to_hand();
    assert(gDuel_aSideStates[0].deck_draw_cursor == 11 && provided->queued(0) == 1);
    assert(hint_signature() & 1u << 26);
    overlay_lines();
    assert(drew_at("Hand full (5 cards)") >= 0);
    fake_clock += FULL_NOTICE_US;
    assert(!(hint_signature() & 1u << 26));
    clock_runs = 1;

    /* A bonus hand (a draw-two card used from the hand): it draws the two and
     * the waiting card as far as there is room, and is not counted as a play. */
    play(0);                                   /* plays = 1: no extra hand */
    assert(fields == 1);
    provided->bonus_hand(2);
    gDuel_wSceneStateFlags = STATE_FIELD;      /* the card's use returns to the field */
    step_field();
    assert(gDuel_wSceneStateFlags == STATE_DRAW && fields == 1);
    gDuel_aSideStates[0].hand[2] = -1;                /* stand-in: the card was used */
    to_hand();
    assert(S.plays == 1 && S.hands == 2);
    assert(gDuel_aSideStates[0].deck_draw_cursor == 13 && provided->queued(0) == 1 && hand_count() == 5);
    provided->bonus_hand(2);
    play(0);
    assert(gDuel_wSceneStateFlags == STATE_DRAW);
    to_hand();
    assert(gDuel_aSideStates[0].deck_draw_cursor == 14 && provided->queued(0) == 2);
    /* The next turn draws its card and the waiting ones as room allows. */
    gDuel_aSideStates[0].hand[0] = gDuel_aSideStates[0].hand[1] = -1;
    gDuel_wSceneStateFlags = STATE_DRAW;
    to_hand();
    assert(gDuel_aSideStates[0].deck_draw_cursor == 16 && provided->queued(0) == 1 && hand_count() == 5);
    /* The disc's refill again once nothing sets the draws. */
    provided->set_turn_draws(0);
    new_turn(0, 0);
    gDuel_aSideStates[0].hand[0] = -1;
    to_hand();
    assert(resolutions == 1);

    /* Drawing from an empty deck loses, as the turn's draw does. */
    provided->set_turn_draws(draw_one);
    new_turn(1, 1);
    gDuel_aSideStates[1].rank.turns_taken = 6;
    gDuel_aSideStates[1].deck_draw_cursor = DECK_SIZE;
    gDuel_aSideStates[1].hand[0] = -1;
    step_draw();
    gDuel_wDisplayTransitionFlags = 0;
    step_draw();
    for (int frames = 0; gDuel_wSceneStateFlags == 3 || gDuel_wSceneStateFlags == (3 | STATE_STARTED); frames++) {
        assert(frames < 50);
        step_resolution();
    }
    assert(gDuel_wSceneStateFlags == 0xC && gDuel_bWinnerSide == 0);

    /* The disc's refill, on a turn that starts with a full hand (the last
     * one was skipped with START, playing nothing): nothing to draw. The
     * retail draw resolution would deal past the fifth slot. */
    provided->set_turn_draws(0);
    new_turn(0, 0);
    gDuel_aSideStates[0].deck_draw_cursor = 12;
    to_hand();
    assert(resolutions == 0 && gDuel_aSideStates[0].deck_draw_cursor == 12 && hand_count() == HAND_SIZE);

    /* Another mod passes for the CPU (version 3), from inside its hand
     * script: the hand slides away as START's does, then the field, and no
     * other hand comes this turn. Outside a hand it does nothing. */
    assert(provided->version >= 3);
    monsters_setting = 3;
    new_turn(1, 1);
    to_hand();
    provided->pass_hand();
    assert(S.skipping && S.done && gDuel_wDisplayTransitionFlags == PANEL_SLIDE_OUT);
    assert(gDuel_pActiveSelectionRecord == (DuelSelectionRecord *)hand_record());
    hands = 0;
    step_hand();
    assert(hands == 0 && gDuel_wSceneStateFlags == (STATE_HAND | STATE_STARTED));
    gDuel_wDisplayTransitionFlags = 0;
    step_hand();
    assert(gDuel_wSceneStateFlags == STATE_FIELD);
    step_field();
    assert(fields == 1 && !S.pending);
    S.skipping = S.done = 0;
    provided->pass_hand();
    assert(!S.skipping && !S.done && gDuel_wDisplayTransitionFlags == 0);
    monsters_setting = 2;

    /* A new duel starts with nothing left over from the last one: the side
     * that goes first never passes through the draw, which resets a turn. */
    S.queued[0] = 2; S.queued[1] = 1; S.bonus = 1; S.bonus_draws = 2; S.plays = 2; S.hands = 3;
    S.pending = S.done = S.custom = 1; S.to_draw = 3; S.settle = 4;
    gDuel_wSceneStateFlags = 1;
    startups = 0;
    step_startup();
    assert(startups == 1);
    {
        EhpState fresh;                        /* every slot past the fifth empty */
        memset(&fresh, 0, sizeof fresh);
        memset(fresh.xhand, -1, sizeof fresh.xhand);
        assert(!memcmp(&S, &fresh, sizeof S));
    }
    S.queued[0] = 1;                           /* its later frames leave the turn alone */
    gDuel_wSceneStateFlags = 1 | STATE_STARTED;
    step_startup();
    assert(startups == 2 && S.queued[0] == 1);


    /* Past five cards: another mod's limits (ten, six kept at the end of a
     * turn) let the turn's card go past the fifth slot, into a record
     * borrowed from the other side's hand. */
    gDuel_wSceneStateFlags = 1;
    step_startup();
    for (int i = 0; i < 80; i++) deck[i].id = (s16)(100 + i);
    for (int i = 0; i < 900; i++) gDuel_adwCardStats[i] = 50;     /* monsters, 500/0 */
    provided->set_turn_draws(draw_one);
    provided->set_hand_limits(limits_ten);
    monsters_setting = 1;
    drawn = 0;
    new_turn(0, 0);
    gDuel_aSideStates[0].rank.turns_taken = 4;
    gDuel_aSideStates[0].deck_draw_cursor = 10;
    to_hand();
    assert(gDuel_aSideStates[0].deck_draw_cursor == 11 && Ehp_Count(0) == 6 && Ehp_Extras(0) == 1);
    assert(S.xhand[0][0] == 10 && Ehp_Record(0, 5) == 15 && gDuel_aCardRecords[15].data == (void *)&deck[10]);
    assert(S.layout == 6 && S.xslot[0].object && provided->hand_slots() == 6 && provided->hand_card(5) == 110);
    assert(helper_hand(4) == &gDuelHand_aSlots[4] && helper_hand(5) == &S.xslot[0] && !helper_hand(6));
    assert(Ehp_Record(1, 7) == 2);                       /* the second side borrows the first's */
    /* The next turn packs: gaps in the five fill from past the fifth, in order. */
    gDuel_aSideStates[0].hand[1] = gDuel_aSideStates[0].hand[3] = -1;
    S.xhand[0][1] = 11;
    gDuel_aSideStates[0].deck_draw_cursor = 12;
    gDuel_wSceneStateFlags = STATE_DRAW;
    gDuel_wDisplayTransitionFlags = 0;
    to_hand();
    {
        static const s8 packed[5] = {0, 2, 4, 10, 11};
        assert(!memcmp(gDuel_aSideStates[0].hand, packed, 5) && S.xhand[0][0] == 12 && S.xhand[0][1] < 0);
        assert(Ehp_Count(0) == 6 && S.layout == 6);
    }
    /* Without limits the hand stays at five: the card waits. */
    provided->set_hand_limits(0);
    new_turn(0, 0);
    memset(S.xhand, -1, sizeof S.xhand);
    to_hand();
    assert(Ehp_Count(0) == 5 && !Ehp_Extras(0) && provided->queued(0) == 1 && S.layout == 5);
    provided->set_hand_limits(limits_ten);
    S.queued[0] = 0;

    /* Record setup: during the first side's turn, a borrowed record (15-19)
     * with a position below 40 reaches the disc 40 short, for its addition
     * to give the first side's card back; anything else passes as is. */
    gDuel_bActiveSide = 0;
    setup(15, 7);
    assert(setup_seen == 7 - DECK_SIZE && gDuel_aCardRecords[15].data == (void *)&deck[7]);
    setup(0x80 | 4, 9);
    assert(setup_seen == 9 - DECK_SIZE && gDuel_aCardRecords[19].data == (void *)&deck[9]);
    setup(15, 45);
    assert(setup_seen == 45);
    setup(5, 7);
    assert(setup_seen == 7);
    setup(20, 7);
    assert(setup_seen == 7);                             /* a field record of the second side */
    gDuel_bActiveSide = 1;
    setup(15, 7);
    assert(setup_seen == 7 && gDuel_aCardRecords[15].data == (void *)&deck[47]);
    setup(2, 45);
    assert(setup_seen == 45 && gDuel_aCardRecords[2].data == (void *)&deck[45]);

    /* The CPU's snapshot: the cards past the fifth right after the hand,
     * numbered like deck cards, the deck and its terminator moved down. */
    {
        AiActiveCard out[60];
        static const s8 five[5] = {40, 41, 42, 43, 44};
        memset(out, 0x55, sizeof out);
        memcpy(gDuel_aSideStates[1].hand, five, 5);
        memset(S.xhand[1], -1, EHP_EXTRA);
        S.xhand[1][0] = 45; S.xhand[1][1] = 46;
        gDuel_aSideStates[1].deck_draw_cursor = 7;
        snapshot(out, 1);
        assert(out[10].card_id == 140 && out[14].card_id == 144);
        assert(out[15].card_id == 145 && out[15].deck_index == 45 && out[16].card_id == 146 && out[16].deck_index == 46);
        assert(out[15].attack == 500 && out[15].flags == 0);
        assert(out[17].card_id == 147 && out[17].deck_index == 47);
        assert(out[17 + 32].card_id == 179 && out[17 + 33].card_id == 0);
        memset(S.xhand[1], -1, EHP_EXTRA);
        snapshot(out, 1);                                /* none past the fifth: the disc's */
        assert(out[15].card_id == 147 && out[15].deck_index == 47);
    }

    /* The hand script's window takes in the cards past the fifth. */
    gDuel_bActiveSide = 1;
    S.xhand[1][0] = 45; S.xhand[1][1] = 46;
    gAiScript_State.script_base = gFile_StagingBuffer.bytes;
    gDuel_wSceneStateFlags = STATE_HAND | STATE_STARTED;
    assert(step_window() == 22);
    gAiScript_State.script_base = gAiScript_abFieldScript;
    assert(step_window() == 20);

    /* The layout: five as the disc spaces them, more spread over the same width. */
    assert(Ehp_LayoutX(0, 5) == 14 && Ehp_LayoutX(4, 5) == 254 && Ehp_LayoutX(3, 3) == 194);
    assert(Ehp_LayoutX(0, 8) == 14 && Ehp_LayoutX(7, 8) == 254 && Ehp_LayoutX(4, 8) == 14 + 4 * 240 / 7);

    /* The end of the CPU's turn with eight cards: its two weakest go at
     * once, the rest packed, and the turn switch runs the same frame. */
    {
        static const s8 five[5] = {40, 41, 42, 43, 44}, kept[5] = {40, 41, 43, 44, 45};
        gDuel_bActiveSide = 1;
        gDuel_bSide0ControllerSelector[1] = 1;
        memcpy(gDuel_aSideStates[1].hand, five, 5);
        memset(S.xhand[1], -1, EHP_EXTRA);
        S.xhand[1][0] = 45; S.xhand[1][1] = 46; S.xhand[1][2] = 47;
        gDuel_adwCardStats[deck[42].id - 1] = 1;          /* 10/0 */
        gDuel_adwCardStats[deck[46].id - 1] = 2 << CARD_STAT_DEFENSE_SHIFT;   /* 0/20 */
        gDuel_wSceneStateFlags = 10;
        switches = 0;
        turn_switch();
        assert(switches == 1 && !S.discard && Ehp_Count(1) == 6);
        assert(!memcmp(gDuel_aSideStates[1].hand, kept, 5) && S.xhand[1][0] == 47 && S.xhand[1][1] < 0);
    }
    /* The player's: the hand comes up, two cards are marked (one past the
     * fifth), a confirm with too few is refused, then they go with the panel. */
    {
        static const s8 five[5] = {0, 1, 2, 3, 4}, kept[5] = {1, 2, 3, 4, 5};
        DuelSelectionRecord *record = (DuelSelectionRecord *)gDuel_abSelectionSides;
        gDuel_bActiveSide = 0;
        gDuel_bSide0ControllerSelector[0] = -1;
        drawn = sprite_count = 0;
        memcpy(gDuel_aSideStates[0].hand, five, 5);
        memset(S.xhand[0], -1, EHP_EXTRA);
        S.xhand[0][0] = 5; S.xhand[0][1] = 6; S.xhand[0][2] = 7;
        gDuel_wSceneStateFlags = 10;
        switches = 0;
        turn_switch();
        assert(switches == 0 && S.discard && S.discard_left == 2 && S.layout == 8);
        assert(gDuel_wDisplayTransitionFlags == 2 && gDuel_pActiveSelectionRecord == (DuelSelectionRecord *)record && record->hand == gDuelHand_aSlots);
        assert(gDuelHand_aSlots[4].object && S.xslot[2].object && gDuel_aCardRecords[17].data == (void *)&deck[7]);
        turn_switch();                                   /* the panel still sliding in */
        assert(switches == 0 && !record->cursor_object);
        gDuel_wDisplayTransitionFlags = 0;
        turn_switch();
        assert(record->cursor_object && info_record == 0);
        gInput_awPadPressed[0] = 0x1000;                    /* UP: the first card */
        turn_switch();
        gInput_awPadPressed[0] = PAD_BUTTON_CROSS;          /* one of two: refused */
        turn_switch();
        assert(switches == 0 && gDuel_wDisplayTransitionFlags == 0 && record->ordered_pick_count == 1);
        gInput_awPadPressed[0] = 0;
        gInput_awPadRepeat[0] = PAD_RIGHT;
        for (int i = 0; i < 6; i++) turn_switch();
        gInput_awPadRepeat[0] = 0;
        assert(record->hand_cursor_slot == 6 && info_record == Ehp_Record(0, 6));
        gInput_awPadPressed[0] = 0x1000;
        turn_switch();
        gInput_awPadPressed[0] = PAD_BUTTON_CROSS;
        turn_switch();
        gInput_awPadPressed[0] = 0;
        assert(gDuel_wDisplayTransitionFlags == 8 && switches == 0 && Ehp_Count(0) == 6);
        turn_switch();                                   /* the panel sliding away */
        assert(switches == 0);
        gDuel_wDisplayTransitionFlags = 0;
        turn_switch();
        assert(switches == 1 && !S.discard && !S.layout);
        assert(!memcmp(gDuel_aSideStates[0].hand, kept, 5) && S.xhand[0][0] == 7 && S.xhand[0][1] < 0);
        /* Six or fewer: no discard. */
        switches = 0;
        gDuel_wSceneStateFlags = 10;
        turn_switch();
        assert(switches == 1 && !S.discard);
    }

    /* Exodia over every slot: three pieces in the five, two past them. */
    {
        static const s8 five[5] = {0, 1, 2, 3, 4};
        gDuel_bActiveSide = 0;
        gDuel_pActiveSideState = &gDuel_aSideStates[0];
        for (int i = 0; i < 7; i++) deck[i].id = (s16)(200 + i);
        deck[1].id = EXODIA_FIRST_CARD_ID; deck[3].id = EXODIA_FIRST_CARD_ID + 1; deck[4].id = EXODIA_FIRST_CARD_ID + 2;
        deck[5].id = EXODIA_FIRST_CARD_ID + 3; deck[6].id = EXODIA_FIRST_CARD_ID + 4;
        memcpy(gDuel_aSideStates[0].hand, five, 5);
        memset(S.xhand[0], -1, EHP_EXTRA);
        S.xhand[0][0] = 5; S.xhand[0][1] = 6;
        assert(exodia() == 1);
        deck[6].id = 206;
        assert(exodia() == 0);
        deck[6].id = EXODIA_FIRST_CARD_ID + 4;
        S.xhand[0][1] = 3;                               /* the same piece twice is not two */
        assert(exodia() == 0);
    }

    /* Monster plays: one a turn by default; magic, trap and equip cards are
     * free, and the hand comes back while it holds one. Once the monster is
     * down the player's confirm of another is refused, a magic card's is
     * not; the CPU passes when its decision holds a monster. */
    {
        DuelSelectionRecord *me;
        int magic = 600;
        gDuel_adwCardStats[magic - 1] = CARD_TYPE_MAGIC << CARD_STAT_TYPE_SHIFT;
        provided->set_turn_draws(0);
        provided->set_hand_limits(0);
        monsters_setting = 1;
        new_turn(0, 0);
        deck[2].id = (s16)magic;
        to_hand();
        play(0);                                   /* the turn's monster */
        assert(S.monsters == 1 && gDuel_wSceneStateFlags == STATE_DRAW);    /* a magic card is left */
        to_hand();
        me = hand_record();
        me->ordered_pick_count = 0;
        me->hand_cursor_slot = 0;                          /* a monster */
        gInput_awPadPressed[0] = PAD_BUTTON_CROSS;
        step_hand();
        assert(!(seen_pressed & PAD_BUTTON_CROSS) && gInput_awPadPressed[0] == PAD_BUTTON_CROSS);
        me->hand_cursor_slot = 1;                          /* the magic card */
        step_hand();
        assert(seen_pressed & PAD_BUTTON_CROSS);
        me->hand_cursor_slot = 0;                          /* marked: the monster with the magic card */
        me->ordered_pick_count = 2;
        gDuelHand_aSlots[0].selection_order = 1;
        gDuelHand_aSlots[1].selection_order = 2;
        step_hand();
        assert(!(seen_pressed & PAD_BUTTON_CROSS));
        gDuelHand_aSlots[0].selection_order = gDuelHand_aSlots[1].selection_order = 0;
        me->ordered_pick_count = 0;
        gInput_awPadPressed[0] = 0;
        gDuel_aSideStates[0].hand[1] = -1;                /* the magic card used: monsters only now */
        gDuel_wSceneStateFlags = STATE_FIELD;
        step_field();
        assert(fields == 1 && S.monsters == 1);
        /* The CPU: a monster picked once its monster is down ends its hands. */
        new_turn(1, 1);
        to_hand();
        play(0);
        assert(gDuel_wSceneStateFlags == STATE_DRAW);
        to_hand();
        gDuel_wActionSubstate = 0x8000;
        memset(gAi_Selection.bytes, 0, sizeof gAi_Selection.bytes);
        gAi_Selection.bytes[0] = AI_HAND_SLOT_FIRST;        /* slot 0: a monster */
        decide = 1;
        step_hand();
        assert(S.skipping && S.done && gDuel_wDisplayTransitionFlags == PANEL_SLIDE_OUT);
        S.skipping = S.done = 0;
        gDuel_wDisplayTransitionFlags = 0;
        gDuel_wActionSubstate = 0x8000;
        gAi_Selection.bytes[0] = AI_HAND_SLOT_FIRST + 1;    /* slot 1: the magic card */
        decide = 1;
        step_hand();
        assert(!S.skipping && !S.done);
        deck[2].id = 102;
    }

    /* Phases (set_phases): START in a hand opens the phase menu, which
     * holds the hand state while open; UP/DOWN move, circle closes, X takes.
     * Main Phase 1 goes to the Battle Phase (the field) or the End Phase
     * (the turn switch, with no field). Off, START slides the hand away at
     * once; the CPU never gets the menu. */
    {
        int items[2];
        provided->set_hand_limits(0);
        memset(S.xhand, -1, sizeof S.xhand);
        S.queued[0] = S.queued[1] = 0;
        phases_on = 1;
        optional = 1;
        provided->set_optional_play(optional_answer);
        provided->set_phases(phases_answer);
        new_turn(0, 0);
        to_hand();
        side = hand_record();
        side->ordered_pick_count = 0;
        hands = 0;
        gInput_awPadPressed[0] = PAD_BUTTON_START; step_hand();
        assert(S.menu == 1 && !S.skipping && hands == 0);
        assert(provided->version >= 7 && provided->menu_open());   /* the menu says it is open */
        assert(Ehp_PhaseItems(0, items) == 2 && items[0] == PHASE_BATTLE && items[1] == PHASE_END);
        gInput_awPadPressed[0] = PAD_DIRECTION_DOWN; step_hand(); assert(S.menu == 2);
        gInput_awPadPressed[0] = PAD_DIRECTION_UP; step_hand(); assert(S.menu == 1);
        gInput_awPadPressed[0] = PAD_BUTTON_CIRCLE; step_hand(); assert(S.menu == 0 && !S.skipping);
        assert(!provided->menu_open());
        gInput_awPadPressed[0] = PAD_BUTTON_START; step_hand();
        gInput_awPadPressed[0] = PAD_BUTTON_CROSS; step_hand();
        gInput_awPadPressed[0] = 0;
        assert(!S.menu && S.skipping && !S.to_end && gDuel_wDisplayTransitionFlags == PANEL_SLIDE_OUT && hands == 0);
        gDuel_wDisplayTransitionFlags = 0; step_hand();
        assert(gDuel_wSceneStateFlags == STATE_FIELD);

        new_turn(0, 0);
        to_hand();
        gInput_awPadPressed[0] = PAD_BUTTON_START; step_hand();
        gInput_awPadPressed[0] = PAD_DIRECTION_DOWN; step_hand();
        gInput_awPadPressed[0] = PAD_BUTTON_CROSS; step_hand();
        gInput_awPadPressed[0] = 0;
        assert(S.skipping && S.to_end);
        gDuel_wDisplayTransitionFlags = 0; step_hand();
        assert(gDuel_wSceneStateFlags == STATE_TURN_SWITCH && !S.to_end);

        phases_on = 0;
        new_turn(0, 0);
        to_hand();
        gInput_awPadPressed[0] = PAD_BUTTON_START; step_hand(); gInput_awPadPressed[0] = 0;
        assert(!S.menu && S.skipping);
        phases_on = 1;
        new_turn(1, 1);
        assert(!Ehp_Phases());
        new_turn(0, 0);
        assert(Ehp_Phases());
    }

    /* The Battle Phase: START on the idle field opens the menu, which holds
     * the field state. Main Phase 2 closes the field as START does (step
     * 0xB); at the turn switch the hand comes back through the draw instead,
     * with the turn's monsters kept, and its menu has the End Phase only.
     * Main Phase 2 shows only while a card can be played; a play that
     * leaves none ends the turn, with no field after it. */
    {
        int items[2];
        phases_on = 1;
        new_turn(0, 0);
        to_hand();
        gInput_awPadPressed[0] = PAD_BUTTON_START; step_hand();
        gInput_awPadPressed[0] = PAD_BUTTON_CROSS; step_hand();
        gInput_awPadPressed[0] = 0;
        gDuel_wDisplayTransitionFlags = 0; step_hand();
        assert(gDuel_wSceneStateFlags == STATE_FIELD);
        step_field();
        assert(gDuel_wSceneStateFlags == (STATE_FIELD | STATE_STARTED));
        gDuel_bSceneSubStep = 3 | 0x80;                             /* the player walks the field */
        fields = 0;
        gInput_awPadPressed[0] = PAD_BUTTON_START; step_field();
        assert(S.menu == 1 && fields == 0);
        assert(Ehp_PhaseItems(1, items) == 2 && items[0] == PHASE_MAIN2 && items[1] == PHASE_END);
        gInput_awPadPressed[0] = PAD_BUTTON_CROSS; step_field();
        gInput_awPadPressed[0] = 0;
        assert(!S.menu && S.main2 == 1 && gDuel_bSceneSubStep == 0xB && fields == 0);
        step_field();
        assert(fields == 1);                               /* the field closes itself */
        S.monsters = 1;
        gDuel_wSceneStateFlags = STATE_TURN_SWITCH;
        switches = 0;
        turn_switch();
        assert(switches == 0 && gDuel_wSceneStateFlags == STATE_DRAW && S.redraw && S.main2 == 2);
        resolutions = 0;
        to_hand();
        assert(resolutions == 0 && S.monsters == 1 && S.main2 == 2);
        assert(Ehp_PhaseItems(0, items) == 1 && items[0] == PHASE_END);
        gInput_awPadPressed[0] = PAD_BUTTON_START; step_hand();
        gInput_awPadPressed[0] = PAD_BUTTON_CROSS; step_hand();
        gInput_awPadPressed[0] = 0;
        assert(S.to_end);
        gDuel_wDisplayTransitionFlags = 0; step_hand();
        assert(gDuel_wSceneStateFlags == STATE_TURN_SWITCH);

        /* As in the GX games a phase lasts until the player leaves it: with
         * the turn's monster down and only monsters left, a play in Main
         * Phase 1 or 2 still brings the hand back, and the field's menu
         * offers Main Phase 2 while the hand holds a card. Only an empty
         * hand ends Main Phase 2 at once; the field's menu then has the End
         * Phase alone. */
        new_turn(0, 0);
        to_hand();
        S.monsters = 1;
        assert(Ehp_PhaseItems(1, items) == 2 && items[0] == PHASE_MAIN2);
        fields = 0;
        play(0);
        assert(gDuel_wSceneStateFlags == STATE_DRAW && S.redraw && fields == 0);
        to_hand();
        S.main2 = 2;
        play(0);
        assert(gDuel_wSceneStateFlags == STATE_DRAW && S.redraw && fields == 0);
        to_hand();
        for (int i = 1; i < HAND_SIZE; i++) gDuel_aSideStates[0].hand[i] = -1;
        play(0);
        assert(gDuel_wSceneStateFlags == STATE_TURN_SWITCH && fields == 0);
        assert(Ehp_PhaseItems(1, items) == 1 && items[0] == PHASE_END);
        S.main2 = 0;
    }

    /* On screen, in phases: the phase and START's use, then the menu under
     * it, the entry under the cursor marked; the old skip hint is not shown.
     * On the field, the Battle Phase alone. */
    {
        unsigned before;
        phases_on = 1;
        new_turn(0, 0);
        to_hand();
        overlay_lines();
        assert(drew("Main Phase 1   START: phases") && !drew("START: play no card this turn"));
        gInput_awPadPressed[0] = PAD_BUTTON_START; step_hand(); gInput_awPadPressed[0] = 0;
        overlay_lines();
        /* The menu: a panel in the middle of the screen, as in the GX
         * games, the phase on top, the entry under the cursor on a bar,
         * the buttons at its foot. */
        assert(drew("Main Phase 1   START: phases") && drew("Main Phase 1"));
        assert(drew("Attack") && drew("End turn") && drew("X: confirm   O: close"));
        {
            int p = menu_box(), cx = boxes[p].x + boxes[p].w / 2, cy = boxes[p].y + boxes[p].h / 2;
            assert(cx > 600 && cx < 680 && cy > 420 && cy < 540);
            assert(boxes[p].y < text_middle[drew_at("Attack")] &&
                   boxes[p].y + boxes[p].h > text_middle[drew_at("X: confirm   O: close")]);
        }
        assert(on_bar("Attack") && !on_bar("End turn"));
        /* The duel's first turn: no attack, so the entry is the field. */
        gDuel_wOutcomeFlags = 0x1000;
        overlay_lines();
        assert(drew("Go to the field") && !drew("Attack") && on_bar("Go to the field"));
        gDuel_wOutcomeFlags = 0;
        before = hint_signature();
        gInput_awPadPressed[0] = PAD_DIRECTION_DOWN; step_hand(); gInput_awPadPressed[0] = 0;
        assert(hint_signature() != before);
        overlay_lines();
        assert(!on_bar("Attack") && on_bar("End turn"));
        gInput_awPadPressed[0] = PAD_BUTTON_CIRCLE; step_hand(); gInput_awPadPressed[0] = 0;
        gInput_awPadPressed[0] = PAD_BUTTON_START; step_hand();
        gInput_awPadPressed[0] = PAD_BUTTON_CROSS; step_hand(); gInput_awPadPressed[0] = 0;
        gDuel_wDisplayTransitionFlags = 0; step_hand();
        step_field();
        gDuel_bSceneSubStep = 3 | 0x80;
        overlay_lines();
        assert(text_count == 1 && drew("Battle Phase   START: phases"));
        phases_on = 0;
        new_turn(0, 0);
        to_hand();
        overlay_lines();
        assert(drew("START: play no card this turn") && !drew("Main Phase 1   START: phases"));
        phases_on = 1;
    }

    /* The hints sit under the strip above the FIELD box (the picture's
     * lines 0-23), where View > Fusion helper draws, centred between the
     * FIELD box (to x 67) and the life points (from x 248). */
    gDuel_bActiveSide = 0; gDuel_bSide0ControllerSelector[0] = -1;
    S.discard = 1; S.discard_left = 1;
    box_count = 0;
    mod.overlay();
    assert(box_count == 2);
    for (int i = 0; i < box_count; i++) {
        assert(boxes[i].y >= 960 * 24 / 240);
        assert(boxes[i].x > 1280 * 67 / 320 && boxes[i].x + boxes[i].w < 1280 * 248 / 320);
        assert(!i || boxes[i].y >= boxes[i - 1].y + boxes[i - 1].h);
    }
    S.discard = 0;

    /* A hand of up to 40: the CPU draws to 40, past the window's ten with
     * nothing on screen; its snapshot takes the 35 past the fifth ahead of
     * the deck; Exodia is found anywhere in the 40. */
    {
        static const int pieces[5] = {0, 12, 20, 30, 39};
        AiActiveCard out[80];
        int k;
        memset(&S, 0, sizeof S);
        memset(S.xhand, -1, sizeof S.xhand);
        provided->set_hand_limits(limits_forty);
        provided->set_turn_draws(draw_many);
        new_turn(1, 1);
        for (k = 0; k < HAND_SIZE; k++) gDuel_aSideStates[1].hand[k] = (s8)(DECK_SIZE + k);
        gDuel_aSideStates[1].deck_draw_cursor = HAND_SIZE;
        drawn = 0;
        draw_through();
        assert(gDuel_wSceneStateFlags == STATE_HAND);
        assert(Ehp_Count(1) == EHP_HAND && S.queued[1] == 0 && S.layout == EHP_VIEW && S.view == 0);
        assert(gDuel_aSideStates[1].deck_draw_cursor == DECK_SIZE);
        for (k = 0; k < EHP_EXTRA; k++) assert(S.xhand[1][k] == DECK_SIZE + HAND_SIZE + k);
        for (k = 0; k < EHP_BORROWED; k++) assert(S.xslot[k].object);
        assert(drawn == EHP_BORROWED);             /* cards 6-10 made; nothing past the tenth */
        snapshot(out, 1);
        for (k = 0; k < EHP_EXTRA; k++)
            assert(out[2 * DUEL_FIELD_ROW_SIZE + HAND_SIZE + k].card_id == deck[DECK_SIZE + HAND_SIZE + k].id &&
                   out[2 * DUEL_FIELD_ROW_SIZE + HAND_SIZE + k].deck_index == DECK_SIZE + HAND_SIZE + k);
        assert(out[2 * DUEL_FIELD_ROW_SIZE + EHP_HAND].card_id == 0);   /* no deck left: the terminator */
        for (k = 0; k < 5; k++) deck[DECK_SIZE + pieces[k]].id = (s16)(EXODIA_FIRST_CARD_ID + k);
        assert(exodia());
        deck[DECK_SIZE + pieces[4]].id = 1;
        assert(!exodia());
        for (k = 0; k < 80; k++) deck[k].id = (s16)(100 + k);
        /* The CPU's discard down to six, over all forty. */
        gDuel_aSideStates[1].hand[3] = -1;
        cpu_discard(1, Ehp_Count(1) - 6);
        assert(Ehp_Count(1) == 6 && gDuel_aSideStates[1].hand[3] >= 0 && S.xhand[1][1] < 0);
        provided->set_hand_limits(NULL);
        provided->set_turn_draws(NULL);
        memset(S.xhand, -1, sizeof S.xhand);
    }

    /* The player's hand of 23: ten on screen; the cursor past either end
     * moves the window one card; a marked card keeps its mark off screen. */
    {
        int k;
        provided->set_hand_limits(limits_forty);
        player_hand(23);
        side = hand_record();
        assert(Ehp_Count(0) == 23 && S.layout == EHP_VIEW && S.view == 0);
        assert(helper_hand(9) == &S.xslot[4] && !helper_hand(10));
        press(PAD_UP, PAD_UP, 0);                                   /* hand card 0 marked */
        assert(S.mark[0] == 1 && Ehp_Mark(0) == 1 && gDuelHand_aSlots[0].selection_order == 1 && side->ordered_pick_count == 1);
        side->hand_cursor_slot = 9;
        press(0, 0, PAD_RIGHT);
        assert(S.view == 1 && (s8)side->hand_cursor_slot == 9 && Ehp_Cursor() == 10);
        assert(gDuel_aCardRecords[Ehp_Record(0, 9)].card_id == deck[10].id);  /* hand card 10 at the right end */
        assert(gDuel_aCardRecords[Ehp_Record(0, 0)].card_id == deck[1].id);   /* hand card 1 at the left */
        assert(gDuelHand_aSlots[0].selection_order == 0 && S.mark[0] == 1);         /* the mark kept off screen */
        for (k = 0; k < 20; k++) press(0, 0, PAD_RIGHT);
        assert(S.view == 13 && Ehp_Cursor() == 22);                     /* stops at the last card */
        side->hand_cursor_slot = 0;
        for (k = 0; k < 13; k++) press(0, 0, PAD_LEFT);
        assert(S.view == 0 && gDuelHand_aSlots[0].selection_order == 1);            /* back: its number again */
        press(0, 0, PAD_LEFT);
        assert(S.view == 0 && (s8)side->hand_cursor_slot == 0);
        /* Unmarking renumbers by hand card, off the window too. */
        side->hand_cursor_slot = 4;
        press(PAD_UP, PAD_UP, 0);                                   /* hand card 4: 2 */
        side->hand_cursor_slot = 9;
        press(0, 0, PAD_RIGHT);
        press(0, 0, PAD_RIGHT);
        press(PAD_UP, PAD_UP, 0);                                   /* hand card 11: 3 */
        assert(S.mark[4] == 2 && S.mark[11] == 3 && side->ordered_pick_count == 3);
        side->hand_cursor_slot = 2;                                          /* hand card 4 */
        press(0x4000, 0x4000, 0);                                    /* DOWN */
        assert(S.mark[0] == 1 && S.mark[4] == 0 && S.mark[11] == 2 && side->ordered_pick_count == 2);
        assert(Ehp_Slot(9)->selection_order == 2 && Ehp_Mark(11) == 2);

        /* A draw past the window moves it on to the card coming in. */
        player_hand(10);
        provided->set_turn_draws(draw_three);
        new_turn(0, 0);
        hand_record()->info_panel = &panel_object;
        draw_through();
        assert(Ehp_Count(0) == 13 && S.view == 3 && S.layout == EHP_VIEW);
        assert(Ehp_Get(0, 12) == 12 && gDuel_aCardRecords[Ehp_Record(0, 9)].card_id == deck[12].id);
        provided->set_turn_draws(NULL);
        provided->set_hand_limits(NULL);
        memset(S.xhand, -1, sizeof S.xhand);
    }

    /* The play: marked cards go down in mark order from anywhere in the
     * hand; one off the window takes an unmarked slot's place on screen. */
    {
        int k, id0, id15, magic = CARD_TYPE_MAGIC << CARD_STAT_TYPE_SHIFT;
        provided->set_hand_limits(limits_forty);
        player_hand(23);
        side = hand_record();
        press(PAD_UP, PAD_UP, 0);                                   /* hand card 0: 1 */
        side->hand_cursor_slot = 9;
        for (k = 0; k < 6; k++) press(0, 0, PAD_RIGHT);
        assert(S.view == 6);
        press(PAD_UP, PAD_UP, 0);                                   /* hand card 15: 2 */
        assert(S.mark[0] == 1 && S.mark[15] == 2 && side->ordered_pick_count == 2);
        assert(confirm_has_monster(side));
        gDuel_adwCardStats[deck[0].id - 1] = gDuel_adwCardStats[deck[15].id - 1] = magic;
        assert(!confirm_has_monster(side));
        gDuel_adwCardStats[deck[0].id - 1] = gDuel_adwCardStats[deck[15].id - 1] = 50;
        id0 = Ehp_CardId(Ehp_Get(0, 0));
        id15 = Ehp_CardId(Ehp_Get(0, 15));
        memset(gDuel_abFieldGridCardRecordIndices.flat, DUEL_CARD_SIDE_RECORD_COUNT - 1, sizeof gDuel_abFieldGridCardRecordIndices);   /* empty zones */
        gDuel_aCardRecords[DUEL_CARD_SIDE_RECORD_COUNT - 1].status.f.flags = 0;
        gDuel_pActiveSelectionRecord = SIDE_RECORD(2);
        gDuel_pActiveSelectionRecord->row = 2;
        gDuel_pActiveSelectionRecord->col = 0;
        confirm(side, Ehp_Slot((s8)side->hand_cursor_slot));
        assert(gDuel_bSceneSubStep == 6 && !gDisplayObject_apWorkSlots.slots[2]);
        assert(gDisplayObject_apWorkSlots.slots[0] == (DisplayObject *)Ehp_Slot(0)->object && Ehp_Slot(0)->selection_order == 1);
        assert(gDuel_aCardRecords[Ehp_Record(0, 0)].card_id == id0);           /* hand card 0, in hand card 6's place */
        assert(gDisplayObject_apWorkSlots.slots[1] == (DisplayObject *)Ehp_Slot(9)->object && Ehp_Slot(9)->selection_order == 2);
        assert(gDuel_aCardRecords[Ehp_Record(0, 9)].card_id == id15);
        assert(Ehp_Get(0, 0) < 0 && Ehp_Get(0, 15) < 0 && Ehp_Count(0) == 21);

        /* No mark: the card under the cursor, in the window. */
        player_hand(23);
        side = hand_record();
        side->hand_cursor_slot = 9;
        for (k = 0; k < 6; k++) press(0, 0, PAD_RIGHT);
        side->hand_cursor_slot = 2;
        assert(Ehp_Cursor() == 8 && confirm_has_monster(side));
        confirm(side, Ehp_Slot(2));
        assert(gDisplayObject_apWorkSlots.slots[0] == (DisplayObject *)Ehp_Slot(2)->object && !gDisplayObject_apWorkSlots.slots[1]);
        assert(Ehp_Get(0, 8) < 0 && Ehp_Count(0) == 22);
        provided->set_hand_limits(NULL);
        memset(S.xhand, -1, sizeof S.xhand);
    }

    /* The end-of-turn discard of a hand of 23 down to six: its window
     * scrolls, marks past five only raise the card, and the marked cards go
     * from anywhere in the hand. */
    {
        int k, steps;
        provided->set_hand_limits(limits_forty_keep6);
        player_hand(23);
        assert(Ehp_Discard() && S.discard == DISCARD_PANEL_IN && S.discard_left == 17);
        assert(S.layout == EHP_VIEW && S.view == 0 && S.xslot[4].object);
        gDuel_wDisplayTransitionFlags = 0;
        assert(Ehp_Discard() && S.discard == DISCARD_PICK);
        side = hand_record();
        for (k = 0; k < 17; k++) {
            gInput_awPadPressed[0] = PAD_UP;
            assert(Ehp_Discard());
            gInput_awPadPressed[0] = 0;
            gInput_awPadRepeat[0] = PAD_RIGHT;
            assert(Ehp_Discard());
            gInput_awPadRepeat[0] = 0;
        }
        assert(side->ordered_pick_count == 17 && S.view == 8 && S.mark[16] == 17 && !S.mark[17]);
        gInput_awPadPressed[0] = PAD_UP;                               /* no more than 17 */
        Ehp_Discard();
        gInput_awPadPressed[0] = 0;
        assert(side->ordered_pick_count == 17 && !S.mark[18]);
        /* The window back to the start shows the first marks' numbers. */
        side->hand_cursor_slot = 0;
        for (k = 0; k < 8; k++) {
            gInput_awPadRepeat[0] = PAD_LEFT;
            Ehp_Discard();
        }
        gInput_awPadRepeat[0] = 0;
        assert(S.view == 0 && gDuelHand_aSlots[2].selection_order == 3 && gDuelHand_aSlots[2].order_marker && S.xslot[4].selection_order == 10 &&
               !S.xslot[4].order_marker);
        gInput_awPadPressed[0] = PAD_BUTTON_CONFIRM_MASK;
        Ehp_Discard();
        gInput_awPadPressed[0] = 0;
        assert(S.discard == DISCARD_PANEL_OUT);
        gDuel_wDisplayTransitionFlags = 0;
        for (steps = 0; Ehp_Discard(); steps++) assert(steps < 4);
        assert(Ehp_Count(0) == 6 && S.discard == DISCARD_NONE);
        for (k = 0; k < 6; k++) assert(Ehp_Get(0, k) == 17 + k);
        provided->set_hand_limits(NULL);
        memset(S.xhand, -1, sizeof S.xhand);
    }

    /* A long hand's cards off the window: an arrow beside each end that has
     * some, the number of them under it, beside the hand, below the hints;
     * they blink. */
    {
        unsigned sig;
        provided->set_hand_limits(limits_forty);
        player_hand(23);
        side = hand_record();
        overlay_lines();
        assert(drew("13") && !drew("0") && text_x[drew_at("13")] > 1180 && text_middle[drew_at("13")] > 600);
        for (int i = 0; i < text_count; i++) assert(strncmp(texts[i], "Cards ", 6));
        sig = hint_signature();
        side->hand_cursor_slot = 9;
        press(0, 0, PAD_RIGHT);
        assert(hint_signature() != sig);
        overlay_lines();
        assert(drew("1") && drew("12") && !drew("13") && text_x[drew_at("1")] < 100);
        clock_runs = 0;
        fake_clock = (fake_clock / 1000000 + 1) * 1000000;
        sig = overlay_signature();
        fake_clock += 500000;
        assert(overlay_signature() != sig);
        fake_clock += 500000;
        assert(overlay_signature() == sig);
        /* 40 cards at the end of the window: the largest place there is. */
        player_hand(40);
        side = hand_record();
        side->hand_cursor_slot = 9;
        for (int k = 0; k < 30; k++) press(0, 0, PAD_RIGHT);
        assert(S.view == 30);
        overlay_lines();
        assert(drew("30") && text_x[drew_at("30")] < 100 && numbers_drawn() == 1);
        /* Ten fit: no arrows, and nothing blinks. */
        player_hand(10);
        overlay_lines();
        assert(!numbers_drawn());
        sig = overlay_signature();
        fake_clock += 500000;
        assert(overlay_signature() == sig);
        clock_runs = 1;
        provided->set_hand_limits(NULL);
        memset(S.xhand, -1, sizeof S.xhand);
    }

    /* The API counts hand cards (version 6), and says which one is under
     * the cursor. */
    {
        int k;
        assert(provided->version >= 6);
        provided->set_hand_limits(limits_forty);
        player_hand(23);
        side = hand_record();
        side->hand_cursor_slot = 9;
        for (k = 0; k < 6; k++) press(0, 0, PAD_RIGHT);
        press(PAD_UP, PAD_UP, 0);                                   /* hand card 15 */
        assert(provided->hand_slots() == 23 && provided->hand_card(22) == deck[22].id && !provided->hand_card(23));
        assert(provided->hand_mark(15) == 1 && !provided->hand_mark(9));
        side->hand_cursor_slot = 2;
        assert(provided->hand_cursor() == 8);
        player_hand(HAND_SIZE);
        assert(provided->hand_slots() == HAND_SIZE && provided->hand_cursor() == 0);
        provided->set_hand_limits(NULL);
        memset(S.xhand, -1, sizeof S.xhand);
    }

    /* The mod's words in the player's language, from a host that has them
     * (API 36); a host before it keeps them English, as every check above. */
    {
        fake_host.api = 36;
        fake_host.text = fake_text;
        fake_host.picture_point = fake_picture_point;
        provided->set_hand_limits(limits_forty);
        phases_on = 1;
        provided->set_phases(phases_answer);
        player_hand(23);
        overlay_lines();
        assert(drew("13") && text_x[drew_at("13")] > 213 + 1180 && drew("Fase Principal 1   START: fases"));
        gInput_awPadPressed[0] = PAD_BUTTON_START; step_hand(); gInput_awPadPressed[0] = 0;
        overlay_lines();
        assert(drew("Passar a vez") && !drew("End turn"));
        gInput_awPadPressed[0] = PAD_BUTTON_CIRCLE; step_hand(); gInput_awPadPressed[0] = 0;
        S.discard = 1;
        S.discard_left = 3;
        overlay_lines();
        assert(drew("Limite da m\xC3\xA3o: descarte 3 cartas") && drew("UP: mark   X: discard the marked cards"));
        S.discard = 0;
        S.discard_left = 0;
        fake_host.api = 4;
        overlay_lines();
        assert(drew("13") && text_x[drew_at("13")] > 1180 && text_x[drew_at("13")] < 1280);
        provided->set_hand_limits(NULL);
        memset(S.xhand, -1, sizeof S.xhand);
    }

    printf("Extra hand plays: rebuilt hands, limits, monster plays, sides, START, CPU window, optional first play, turn draws, bonus hands, queued draws, hands past five and up to 40 (draws, packing, records, snapshot, window, scrolling, marks off screen, discard, Exodia, fusion helper, API 6), phases (menu, Main Phase 2, on screen), the hand's arrows, words in the player's language passed\n");
    return 0;
}
