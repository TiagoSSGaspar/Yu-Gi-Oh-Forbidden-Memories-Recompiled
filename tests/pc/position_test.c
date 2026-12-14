/* Compile for i386: the position chosen when placing (Duelist Kingdom
 * rules, position.c), against stand-ins for the game and the host. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../mods/modern-rules/position.c"

#define MONSTER 3
#define COCOON 72
#define RECORD 4          /* the hand's record the placement plays */

u16 gDuel_wSceneStateFlags;
u8 gDuel_bSceneSubStep;
u8 gDuel_bActiveSide;
s8 gDuel_bSide0ControllerSelector[2] = {-1, 0};
volatile u16 gInput_awPadPressed[INPUT_PAD_COUNT];
DisplayObjectWorkSlots gDisplayObject_apWorkSlots;
DuelCardRecord gDuel_aCardRecords[DUEL_CARD_RECORD_COUNT];
static DisplayObject card_object;
static int sounds[16], saved, no_stars = 1, landings;

void SD_SEPlayFull(u32 id) { if (id < 16) sounds[id]++; }
void DisplayObject_SavePosition(DisplayObject *o) { (void)o; saved++; }
void DisplayObject_InterpolatePositionCosine(DisplayObject *o, s32 x, s32 y, s32 t)
{ (void)o; (void)x; (void)y; (void)t; }
int NoStars_On(void) { return no_stars; }
int Moth_Defends(int card_id) { return card_id == COCOON; }
static int multiply_pending;
int Equips_MultiplyPending(void) { return multiply_pending; }

/* The game's landing, as far as these tests go: on entry the way the test
 * asks (1 the star box, 4 straight down); step 3 answered, 4; step 4, the
 * card in its zone: the field. */
static int entry_step = 4;
void DuelScene_UpdateCardMove(void)
{
    landings++;
    if (!(gDuel_wSceneStateFlags & DUEL_SCENE_FLAG_INITIALIZED)) {
        gDuel_wSceneStateFlags |= DUEL_SCENE_FLAG_INITIALIZED;
        gDuel_bSceneSubStep = (u8)entry_step;
        return;
    }
    if ((gDuel_bSceneSubStep & 0xF) == 2) { gDuel_bSceneSubStep = 3; return; }
    if ((gDuel_bSceneSubStep & 0xF) == 1) { gDuel_bSceneSubStep = 3; return; }
    if ((gDuel_bSceneSubStep & 0xF) == 3) { gDuel_bSceneSubStep = 4; return; }
    if ((gDuel_bSceneSubStep & 0xF) == 4) gDuel_wSceneStateFlags = 5;
}

static int position_setting = 1, applied = 1;
static int fake_setting(const MemoriesModHost *h, const char *key, int fallback)
{ (void)h; return !strcmp(key, "choose_position") ? position_setting : fallback; }
static int fake_applied(const MemoriesModHost *h) { (void)h; return applied; }
static int fake_hook(const MemoriesModHost *h, void *function, void *replacement, void **original)
{ (void)h; assert(function == (void *)DuelScene_UpdateCardMove && replacement == (void *)landing); *original = function; return 1; }
static char drawn[4][64];
static int drawn_count;
static void fake_overlay_size(const MemoriesModHost *h, int *w, int *hh, int *scale)
{ (void)h; *w = 1280; *hh = 960; *scale = 2; }
static int fake_text_width(const MemoriesModHost *h, const char *t, int scale) { (void)h; return (int)strlen(t) * 6 * scale; }
static void fake_fill(const MemoriesModHost *h, int x, int y, int w, int hh, uint32_t rgb, unsigned a)
{ (void)h; (void)x; (void)y; (void)w; (void)hh; (void)rgb; (void)a; }
static void fake_draw_text(const MemoriesModHost *h, int x, int middle, const char *t, uint32_t rgb, int scale)
{ (void)h; (void)x; (void)middle; (void)rgb; (void)scale; snprintf(drawn[drawn_count++ % 4], sizeof drawn[0], "%s", t); }
static void fake_picture_point(const MemoriesModHost *h, int x, int y, int *cx, int *cy)
{ (void)h; *cx = x * 4; *cy = y * 4; }
static const char *fake_text(const MemoriesModHost *h, const char *english)
{ (void)h; return !strcmp(english, "< DEFENSE >") ? "< DEFESA >" : english; }
static MemoriesModHost fake_host;
static MemoriesMod fake_mod;

/* A placement of `card` by `side`, face down or up, from the landing's
 * first frame. */
static void place(int side, int card, int face_down, int kind, u16 extra)
{
    memset(&card_object, 0, sizeof card_object);
    card_object.kind_index.card_record_index = RECORD;
    card_object.resource_branch_index = (u8)kind;
    gDisplayObject_apWorkSlots.slots[0] = &card_object;
    memset(&gDuel_aCardRecords[RECORD], 0, sizeof gDuel_aCardRecords[RECORD]);
    gDuel_aCardRecords[RECORD].card_id = (s16)card;
    gDuel_aCardRecords[RECORD].status.f.flags = (u16)(DUEL_CARD_FLAG_OCCUPIED | (face_down ? DUEL_CARD_FLAG_FACE_DOWN : 0));
    gDuel_bActiveSide = (u8)side;
    gDuel_wSceneStateFlags = (u16)(8 | extra);
    gDuel_bSceneSubStep = 0;
    gInput_awPadPressed[0] = 0;
}
static int step(void) { return gDuel_bSceneSubStep & 0xF; }
static int defends(void) { return (gDuel_aCardRecords[RECORD].status.f.flags & DUEL_CARD_FLAG_DEFENSE_POSITION) != 0; }
static u8 angle(void) { return card_object.field_20.b.rotation_z; }
static void frames(int n) { while (n--) landing(); }
static void press(u16 pad) { gInput_awPadPressed[0] = pad; landing(); gInput_awPadPressed[0] = 0; }

int main(void)
{
    fake_host.api = 36;
    fake_host.setting = fake_setting;
    fake_host.applied = fake_applied;
    fake_host.hook = fake_hook;
    fake_host.overlay_size = fake_overlay_size;
    fake_host.text_width = fake_text_width;
    fake_host.fill = fake_fill;
    fake_host.draw_text = fake_draw_text;
    fake_host.picture_point = fake_picture_point;
    fake_host.text = fake_text;
    assert(Position_Install(&fake_host, &fake_mod) && fake_mod.overlay == overlay);

    /* Face up, no box (no stars): the card rises (16 frames), then waits
     * upright, in attack, for the player. */
    place(0, MONSTER, 0, 1, 0);
    landing();
    assert(step() == STEP_RISE && saved == 1);
    frames(16);
    assert(step() == STEP_TURN && !defends() && angle() == 0);
    /* The game's landing is not called while it waits. */
    landings = 0;
    frames(30);
    assert(landings == 0 && step() == STEP_TURN);
    /* Right: defense, the cursor's sound; the card turns a quarter in 8
     * frames, drawn turned (CLIP_TEST). */
    press(PAD_DIRECTION_RIGHT);
    assert(defends() && sounds[6] == 1);
    frames(7);
    assert(angle() == TURN_DEFENSE && (card_object.flags & DISPLAY_OBJECT_FLAG_CLIP_TEST));
    /* The line says so. */
    drawn_count = 0;
    overlay();
    assert(drawn_count == 1 && !strcmp(drawn[0], "< DEFESA >"));
    /* Up: attack again, back upright, not turned any more. */
    press(PAD_DIRECTION_UP);
    assert(!defends());
    frames(8);
    assert(angle() == 0 && !(card_object.flags & DISPLAY_OBJECT_FLAG_CLIP_TEST));
    drawn_count = 0;
    overlay();
    assert(drawn_count == 1 && !strcmp(drawn[0], "< ATTACK >"));
    /* Left, then cross at once: defense, snapped to its angle, down to the
     * zone with the confirm sound. */
    press(PAD_DIRECTION_LEFT);
    press(PAD_BUTTON_CROSS);
    assert(defends() && angle() == TURN_DEFENSE && sounds[7] == 1 && step() == 4);
    landing();
    assert(gDuel_wSceneStateFlags == 5);
    drawn_count = 0;
    overlay();
    assert(drawn_count == 0);

    /* Face down: it starts in defense; cross keeps it. */
    place(0, MONSTER, 1, 1, 0);
    landing();
    frames(16);
    assert(step() == STEP_TURN && defends());
    press(PAD_BUTTON_CROSS);
    assert(defends() && step() == 4);

    /* The star box's way (1) with no stars: no box, the card's first star,
     * the turn as before. */
    entry_step = 1;
    place(0, MONSTER, 0, 1, 0);
    gDuel_aCardRecords[RECORD].status.f.flags |= DUEL_CARD_FLAG_USE_GUARDIAN_STAR_2;
    landing();
    assert(step() == STEP_RISE && !(gDuel_aCardRecords[RECORD].status.f.flags & DUEL_CARD_FLAG_USE_GUARDIAN_STAR_2));
    /* With the stars: the box first (the game's 1, 3), the turn after it. */
    no_stars = 0;
    place(0, MONSTER, 0, 1, 0);
    landing();
    assert(step() == 1);
    landing();
    assert(step() == 3);
    landing();
    assert(step() == STEP_TURN);
    press(PAD_BUTTON_CROSS);
    assert(step() == 4 && !defends());
    /* No stars, no turn: no box either, straight down. */
    no_stars = 1;
    position_setting = 0;
    place(0, MONSTER, 0, 1, 0);
    landing();
    assert(step() == 4);
    /* Both off: the game's way, the box. */
    no_stars = 0;
    place(0, MONSTER, 0, 1, 0);
    landing();
    assert(step() == 1);
    no_stars = 1;
    position_setting = 1;
    entry_step = 4;

    /* A card already in the middle (one star, or the star choice the mods
     * pick: the entry's step 4): no rise, the turn at once. */
    place(0, MONSTER, 0, 1, 0);
    card_object.xy.h.x = MIDDLE_X;
    card_object.xy.h.y = MIDDLE_Y;
    saved = 0;
    landing();
    assert(step() == STEP_TURN && !defends() && saved == 0);

    /* The game's step 2 (a single card from the hand, already in the middle
     * at its box), in both star modes: no stars, the turn at once; with the
     * stars, the box is answered first, and the turn after it. */
    entry_step = 2;
    no_stars = 1;
    place(0, MONSTER, 0, 1, 0);
    landing();
    assert(step() == STEP_TURN && !defends());
    press(PAD_BUTTON_CROSS);
    assert(step() == 4);
    no_stars = 0;
    place(0, MONSTER, 0, 1, 0);
    landing();
    assert(step() == 2);
    landing();
    assert(step() == 3);
    landing();
    assert(step() == STEP_TURN);
    press(PAD_BUTTON_CROSS);
    assert(step() == 4);
    no_stars = 1;
    entry_step = 4;

    /* Never turned: the CPU's monster, a magic card (kind 0x14 and up),
     * the monster that only took equips (0x4000), the rule's cocoon. */
    place(1, MONSTER, 0, 1, 0);
    landing();
    assert(step() == 4);
    place(0, MONSTER, 0, 0x14, 0);
    landing();
    assert(step() == 4);
    place(0, MONSTER, 0, 1, 0x4000);
    landing();
    assert(step() == 4);
    place(0, COCOON, 0, 1, 0);
    landing();
    assert(step() == 4);
    /* The Kuriboh the Multiply it was played with puts in defense. */
    multiply_pending = 1;
    place(0, MONSTER, 0, 1, 0);
    landing();
    assert(step() == 4);
    multiply_pending = 0;
    /* The setting off, or the mod not applied: straight down. */
    position_setting = 0;
    place(0, MONSTER, 0, 1, 0);
    landing();
    assert(step() == 4);
    position_setting = 1;
    applied = 0;
    place(0, MONSTER, 0, 1, 0);
    landing();
    assert(step() == 4);
    puts("Position when placing: the player's monster turns to attack or defense before it lands");
    return 0;
}
