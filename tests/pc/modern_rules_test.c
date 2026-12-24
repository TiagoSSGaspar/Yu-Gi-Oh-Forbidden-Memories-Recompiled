/* Compile for i386: the Duelist Kingdom rules mod's turn draws, hand limits
 * and fusion-chain guard, against stand-ins for the game and for Extra hand
 * plays' table. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../mods/modern-rules/modern_rules.c"

/* Petit Moth's evolution is tested on its own (moth_evolution_test.c). */
int Moth_Install(const MemoriesModHost *h, MemoriesMod *m) { (void)h; (void)m; return 1; }
int Moth_Hold(void) { return 0; }
/* The equips are tested on their own too (equips_test.c): here, how many
 * stay and how many zones are free, as each test sets them. */
static int equips_on, equips_kept, equips_free = 5, equips_in_zone = -1;
int Equips_Install(const MemoriesModHost *h, MemoriesMod *m) { (void)h; (void)m; return 1; }
int Swamp_Install(const MemoriesModHost *h, MemoriesMod *m) { (void)h; (void)m; return 1; }
int Multiply_Install(const MemoriesModHost *h, MemoriesMod *m) { (void)h; (void)m; return 1; }
int Multiply_Hold(void) { return 0; }
int Multiply_CpuBreak(void) { return 0; }
int Multiply_CpuRaise(void) { return 0; }
/* The CPU's level and plays are tested in multiply_test.c. */
void Cpu_Install(const MemoriesModHost *h) { (void)h; }
void Cpu_Attack(void) {}
int Cpu_Brothers(void) { return 0; }
int Cpu_LightCastle(void) { return 0; }
/* Living Arrow is tested on its own (arrow_test.c). */
static int arrow_turns[2];
int Arrow_Install(const MemoriesModHost *h, MemoriesMod *m, const ExtraHandApi *a) { (void)h; (void)m; (void)a; return 1; }
int Arrow_Hand(void) { return 0; }
int Arrow_Cpu(void) { return 0; }
void Arrow_TurnStarts(int side) { arrow_turns[side & 1]++; }
/* Mai's harpies are tested on their own (harpies_test.c). */
int Harpies_Install(const MemoriesModHost *h) { (void)h; return 1; }
void Harpies_Update(void) {}
/* Castle of Dark Illusions too (castle_test.c): here, the column in the dark. */
static int castle_dark_col = -1;
int Castle_Install(const MemoriesModHost *h, MemoriesMod *m) { (void)h; (void)m; return 1; }
int Castle_Refuses(int row, int col) { return row == 1 && col == castle_dark_col; }
/* Mirror Force too (mirror_test.c). */
int Mirror_Install(const MemoriesModHost *h) { (void)h; return 1; }
int Mirror_Hold(void) { return 0; }
static int mirrors_forgotten;
void Mirror_DuelStarts(void) { mirrors_forgotten++; }
/* Change of Heart and Monster Reborn too (spells_test.c). */
int Spells_Install(const MemoriesModHost *h, MemoriesMod *m, const ExtraHandApi *a) { (void)h; (void)m; (void)a; return 1; }
int Spells_Refuses(int card, int side) { (void)card; (void)side; return 0; }
void Spells_TurnStarts(int side) { (void)side; }
static int duels_started;
void Spells_DuelStarts(void) { duels_started++; }
int Spells_Hold(void) { return 0; }
int Spells_Cpu(void) { return 0; }
/* Magical Hats too (hats_test.c). */
int Hats_Install(const MemoriesModHost *h) { (void)h; return 1; }
/* No Guardian Stars too (nostars_test.c). */
int NoStars_Install(const MemoriesModHost *h) { (void)h; return 1; }
int Position_Install(const MemoriesModHost *h, MemoriesMod *m) { (void)h; (void)m; return 1; }
int Hats_Hold(void) { return 0; }
/* Card 6 stands for Multiply when multiply_up says the side's wall is up. */
static int multiply_up;
int Multiply_Up(int side) { (void)side; return multiply_up; }
int Multiply_InChain(const int *ids, int count)
{
    int i;
    for (i = 0; i < count; i++) if (ids[i] == 6) return 1;
    return 0;
}
int Equips_On(void) { return equips_on; }
int Equips_Hold(void) { return 0; }
int Equips_Kept(int first, const int *ids, int count) { (void)first; (void)ids; (void)count; return equips_kept; }
int Equips_FreeZones(int side) { (void)side; return equips_free; }
int Equips_InZone(int side, int col) { (void)side; return equips_on && col == equips_in_zone; }

u16 gDuel_wSceneStateFlags;
u8 gDuel_bSceneSubStep;
u8 gDuel_bActiveSide;
s8 gDuel_bSide0ControllerSelector[2];
DuelSelectionSide gDuel_abSelectionSides[2];
DuelSideState gDuel_aSideStates[2];
DuelHandSlot gDuelHand_aSlots[HAND_SIZE];
DuelCardRecord gDuel_aCardRecords[DUEL_CARD_RECORD_COUNT];
u8 gDuel_abHandCardRecordIndices[2 * HAND_SIZE + 2] = {0, 1, 2, 3, 4, 0x80, 0x81, 0x82, 0x83, 0x84};
FileStagingBuffer gFile_StagingBuffer;
u8 gAiScript_abFieldScript[16];
AiScriptState gAiScript_State;
u8 gDuel_bEffectState;
u8 gDuel_bQuitDialogState;
volatile u16 gInput_awPadPressed[INPUT_PAD_COUNT], gInput_awPadRepeat[INPUT_PAD_COUNT], gInput_awPadHeld[INPUT_PAD_COUNT];
AiSelection gAi_Selection;
DuelSelectionRecord *gDuel_pActiveSelectionRecord;
/* Side 0's grid: rows of five, the monsters (row 2) on records 5-9. */
DuelFieldGrid gDuel_abFieldGridCardRecordIndices = {{
    20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14}};
static DuelSelectionRecord field_cursor;

static int sounds, seen_pressed, bonus_draws, bonus_calls, applied_flag = 1;
static ExtraHandTurnDraws registered;

/* Cards 1 + 2 fuse into 3; 3 + 4 into 5; 6 equips onto any monster. */
s32 Duel_CheckFusion(s32 a, s32 b)
{
    if ((a == 1 && b == 2) || (a == 2 && b == 1)) return 3;
    if ((a == 3 && b == 4) || (a == 4 && b == 3)) return 5;
    return 0;
}
s32 Duel_CheckEquip(s32 equip, s32 monster)
{
    if (equip == 8) return monster == 1 ? monster : 0;      /* 8 equips 1 only */
    return equip == 6 && monster != 6 ? monster : 0;
}
void SD_SEPlayFull(u32 id) { (void)id; sounds++; }
void DuelScene_UpdateHandActions(void) { seen_pressed = gInput_awPadPressed[0]; }
static int startups;
void DuelScene_UpdateStartup(void) { startups++; }
void DuelScene_UpdateFieldActions(void) { seen_pressed = gInput_awPadPressed[0]; }
/* The CPU's hand decision the stand-in script makes: picks, then [6] the
 * zone (1-5 the monster zones), [8] face down. */
static unsigned char ai_choice[12] = {13, 0, 0, 0, 0, 0, 2};
static s32 ai_result = 1;   /* 1 a hand decision, 2 a field card used */
s32 AiScript_Run(void) { memcpy(gAi_Selection.bytes, ai_choice, 12); return ai_result; }
AiActiveCard gDuel_aActiveCards[80];
s32 gDuel_adwCardStats[900];
static int passes, guard_setting = 1, optional_setting = 1;

static void set_turn_draws(ExtraHandTurnDraws fn) { registered = fn; }
static void bonus_hand(int draws) { bonus_calls++; bonus_draws += draws; }
static int queued(int side) { (void)side; return 0; }
static ExtraHandOptionalPlay registered_optional;
static void set_optional_play(ExtraHandOptionalPlay fn) { registered_optional = fn; }
static void pass_hand(void) { passes++; }
/* The hand past the fifth card, as Extra hand plays keeps it: ids and marks
 * of slots 6 to 10. */
static int extra_ids[5], extra_marks[5], slot_count = HAND_SIZE;
static ExtraHandLimits registered_limits;
static void set_hand_limits(ExtraHandLimits fn) { registered_limits = fn; }
static int hand_slots_api(void) { return slot_count; }
static int hand_card_api(int slot)
{
    if (slot >= HAND_SIZE) return extra_ids[slot - HAND_SIZE];
    return gDuel_aSideStates[gDuel_bActiveSide].hand[slot] >= 0 ? gDuel_aCardRecords[slot].card_id : 0;
}
static int hand_mark_api(int slot) { return slot >= HAND_SIZE ? extra_marks[slot - HAND_SIZE] : gDuelHand_aSlots[slot].selection_order; }
static ExtraHandPhases registered_phases;
static void set_phases(ExtraHandPhases fn) { registered_phases = fn; }
/* The test's hands fit on screen: the cursor's slot is its card. */
static int hand_cursor_api(void)
{
    return (s8)((DuelSelectionRecord *)(gDuel_abSelectionSides + gDuel_bActiveSide * DUEL_SELECTION_SIDE_SIZE))->hand_cursor_slot;
}
static int menu_is_open;
static int menu_open_api(void) { return menu_is_open; }
/* The slots on screen: the five's own here. */
static const void *screen_slot_api(int slot) { return slot >= 0 && slot < HAND_SIZE ? (const void *)&gDuelHand_aSlots[slot] : 0; }
static const ExtraHandApi fake_api = {EXTRA_HAND_API_VERSION, set_turn_draws, bonus_hand, queued, set_optional_play,
                                      pass_hand, set_hand_limits, hand_slots_api, hand_card_api, hand_mark_api,
                                      set_phases, hand_cursor_api, menu_open_api, 0, screen_slot_api};
static int draw_one_setting = 1, phases_setting = 1;

static int fake_setting(const MemoriesModHost *h, const char *key, int fallback)
{
    (void)h;
    if (!strcmp(key, "fusion_guard")) return guard_setting;
    if (!strcmp(key, "optional_play")) return optional_setting;
    if (!strcmp(key, "draw_one")) return draw_one_setting;
    if (!strcmp(key, "gx_phases")) return phases_setting;
    return fallback;
}
static int fake_applied(const MemoriesModHost *h) { (void)h; return applied_flag; }
static int fake_card_id(const MemoriesModHost *h, const char *identity)
{
    (void)h; (void)identity; return 0;
}
static void *fake_find(const MemoriesModHost *h, const char *name)
{
    (void)h; return !strcmp(name, "extra-hand-plays:api") ? (void *)&fake_api : 0;
}
static int fake_subscribe(const MemoriesModHost *h, unsigned event, int priority, MemoriesModCallback fn)
{
    (void)h; (void)event; (void)priority; (void)fn; assert(!"the mod subscribes to no event"); return 0;
}
static int fake_hook(const MemoriesModHost *h, void *fn, void *replacement, void **previous)
{
    (void)h; assert(replacement); *previous = fn; return 1;
}
static void fake_log(const MemoriesModHost *h, const char *format, ...) { (void)h; (void)format; }

/* The player's hand: card ids by slot, marks in pick order (0 unmarked). */
static void deal(const int *ids, const int *marks)
{
    DuelSelectionRecord *side = (DuelSelectionRecord *)gDuel_abSelectionSides;
    int i, marked = 0;
    for (i = 0; i < HAND_SIZE; i++) {
        gDuel_aSideStates[0].hand[i] = ids[i] ? (s8)i : -1;
        gDuel_aCardRecords[i].card_id = (s16)ids[i];
        gDuelHand_aSlots[i].selection_order = (u8)marks[i];
        marked += marks[i] != 0;
    }
    side->ordered_pick_count = (u8)marked;
}
static int confirm(void)
{
    gInput_awPadPressed[0] = PAD_BUTTON_CROSS;
    seen_pressed = -1;
    sounds = 0;
    hand();
    assert(gInput_awPadPressed[0] == PAD_BUTTON_CROSS);
    return seen_pressed == PAD_BUTTON_CROSS;
}

int main(void)
{
    MemoriesModHost h = {0};
    MemoriesMod mod = {0};
    MemoriesModEvent event;
    h.api = 4; h.setting = fake_setting; h.applied = fake_applied; h.card_id = fake_card_id;
    h.find = fake_find; h.subscribe = fake_subscribe; h.hook = fake_hook; h.log = fake_log;
    assert(MemoriesModInit(&h, &mod) && registered);
    gDuel_pActiveSelectionRecord = &field_cursor;              /* on the opponent's row: nothing to check */

    /* Playing a card is optional while the mod is applied. */
    assert(registered_optional && registered_optional());
    applied_flag = 0;
    assert(!registered_optional());
    applied_flag = 1;

    /* The turn in phases, as in the GX games, while the setting is on and
     * the mod applied. */
    assert(registered_phases && registered_phases());
    phases_setting = 0;
    assert(!registered_phases());
    phases_setting = 1;
    applied_flag = 0;
    assert(!registered_phases());
    applied_flag = 1;

    /* One card a turn after the opening; the disc's when removed. The
     * opening is a side's draw with nothing drawn yet: the side that goes
     * first has its five dealt before the duel's first turn, which has no
     * draw and is not counted, so its next turn is still counted as 1; the
     * other side's opening is its five and its turn's card. */
    assert(registered(1, 1, 10) == 6);
    gDuel_aSideStates[0].deck_draw_cursor = 5;
    assert(registered(0, 1, 3) == 1);
    gDuel_aSideStates[0].deck_draw_cursor = 6;
    gDuel_aSideStates[1].deck_draw_cursor = 5;
    assert(registered(0, 2, 1) == 1 && registered(1, 9, 3) == 1);
    applied_flag = 0;
    assert(registered(0, 4, 2) == -1);
    applied_flag = 1;

    /* Up to ten in hand and no limit at the end of a turn (the Battle City's
     * six is not the Duelist Kingdom's); the disc's five without one card a
     * turn. */
    {
        int max = HAND_SIZE, keep = 6;
        assert(registered_limits);
        registered_limits(0, &max, &keep);
        assert(max == 40 && keep == 0);
        keep = 6;
        registered_limits(1, &max, &keep);
        assert(max == 40 && keep == 0);
        draw_one_setting = 0;
        max = HAND_SIZE; keep = 0;
        registered_limits(0, &max, &keep);
        assert(max == HAND_SIZE && keep == 0 && registered(0, 2, 1) == -1);
        draw_one_setting = 1;
    }

    /* The player's confirm of marked cards. */
    gDuel_bActiveSide = 0;
    gDuel_bSide0ControllerSelector[0] = -1;
    gDuel_wSceneStateFlags = STATE_HAND | STATE_STARTED;
    gDuel_bSceneSubStep = HAND_IDLE | HAND_STEP_DONE;
    {
        static const int fuse_twice[5] = {1, 2, 4, 9, 0}, fuse_marks[5] = {1, 2, 3, 0, 0};
        static const int equip_after[5] = {1, 2, 6, 0, 0}, equip_marks[5] = {1, 2, 3, 0, 0};
        static const int equip_first[5] = {6, 7, 0, 0, 0}, equip_first_marks[5] = {1, 2, 0, 0, 0};
        static const int broken[5] = {1, 2, 9, 4, 0}, broken_marks[5] = {1, 2, 3, 4, 0};
        static const int order[5] = {2, 4, 1, 0, 0}, order_marks[5] = {1, 2, 3, 0, 0};
        static const int single[5] = {9, 1, 2, 0, 0}, single_marks[5] = {0, 1, 0, 0, 0};
        deal(fuse_twice, fuse_marks);                   /* 1+2 -> 3, 3+4 -> 5 */
        assert(confirm() && sounds == 0);
        deal(equip_after, equip_marks);                 /* the fusion, then an equip on it */
        assert(confirm());
        deal(equip_first, equip_first_marks);           /* an equip onto the monster after it */
        assert(confirm());
        deal(broken, broken_marks);                     /* 3 + 9 would throw one away */
        assert(!confirm() && sounds == 1);
        deal(order, order_marks);                       /* 2 + 4 do not fuse, whatever comes after */
        assert(!confirm());
        deal(single, single_marks);                     /* one marked card is not a chain */
        assert(confirm());
        /* Past the fifth card: marks on slots 6 to 10 count in their order. */
        {
            static const int five[5] = {9, 9, 9, 9, 9}, unmarked[5] = {0, 0, 0, 0, 0};
            deal(five, unmarked);
            slot_count = 8;
            extra_ids[0] = 2; extra_ids[1] = 1; extra_ids[2] = 4;
            extra_marks[1] = 1; extra_marks[0] = 2; extra_marks[2] = 3;  /* 1 + 2 -> 3, 3 + 4 -> 5 */
            ((DuelSelectionRecord *)gDuel_abSelectionSides)->ordered_pick_count = 3;
            assert(confirm() && sounds == 0);
            extra_marks[2] = 0;
            gDuelHand_aSlots[4].selection_order = 3;                                 /* 3 + 9 throws one away */
            assert(!confirm() && sounds == 1);
            memset(extra_ids, 0, sizeof extra_ids);
            memset(extra_marks, 0, sizeof extra_marks);
            slot_count = HAND_SIZE;
        }
        /* Only the player's idle hand is guarded. */
        deal(broken, broken_marks);
        gDuel_bSide0ControllerSelector[0] = 1;
        assert(confirm());
        gDuel_bSide0ControllerSelector[0] = -1;
        gDuel_bSceneSubStep = 4 | HAND_STEP_DONE;
        assert(confirm());
        gDuel_bSceneSubStep = HAND_IDLE | HAND_STEP_DONE;
    }

    /* Putting cards onto one of the player's monsters (a full monster row,
     * or by choice): they must fuse with it or equip it. */
    {
        static const int hand_ids[5] = {2, 4, 9, 6, 0}, none[5] = {0, 0, 0, 0, 0};
        static const int two[5] = {0, 1, 0, 0, 0};
        DuelSelectionRecord *side = (DuelSelectionRecord *)gDuel_abSelectionSides;
        gDuel_pActiveSelectionRecord = &field_cursor;
        gDuel_bSceneSubStep = HAND_PLACING | HAND_STEP_DONE;
        gDuel_aCardRecords[7].status.f.flags = DUEL_CARD_FLAG_OCCUPIED;
        gDuel_aCardRecords[7].card_id = 1;               /* monster 1 at row 2, column 2 */
        field_cursor.row = MONSTER_ROW;
        field_cursor.col = 2;
        deal(hand_ids, none);
        side->hand_cursor_slot = 0;                      /* 2 onto 1: they fuse */
        assert(confirm());
        side->hand_cursor_slot = 3;                      /* 6 equips onto 1 */
        assert(confirm());
        side->hand_cursor_slot = 2;                      /* 9 would take 1's place */
        assert(!confirm() && sounds == 1);
        deal(hand_ids, two);                     /* 1 + 4 do not fuse */
        side->ordered_pick_count = 2;
        gDuelHand_aSlots[1].selection_order = 1;
        gDuelHand_aSlots[0].selection_order = 2;             /* marked 4, then 2 */
        assert(!confirm());
        gDuelHand_aSlots[0].selection_order = 1;
        gDuelHand_aSlots[1].selection_order = 2;             /* 1 + 2 -> 3, 3 + 4 -> 5 */
        assert(confirm());
        side->ordered_pick_count = 0;
        side->hand_cursor_slot = 2;
        field_cursor.col = 3;                    /* an empty zone */
        assert(confirm());
        field_cursor.col = 2;
        field_cursor.row = 3;                    /* the spell row is not checked */
        assert(confirm());
        field_cursor.row = MONSTER_ROW;
        gDuel_bSceneSubStep = HAND_PLACING | HAND_STEP_DONE | HAND_PLACING_MOVING;
        assert(confirm());                       /* the cursor is still moving */
        /* The equips that would stay on the field need free magic and trap
         * zones. */
        gDuel_bSceneSubStep = HAND_PLACING | HAND_STEP_DONE;
        side->hand_cursor_slot = 3;                      /* 6 equips onto 1 */
        equips_on = 1; equips_kept = 1; equips_free = 0;
        assert(!confirm() && sounds == 1);
        menu_is_open = 1;                        /* the phase menu's X is the menu's */
        assert(confirm());
        menu_is_open = 0;
        equips_free = 1;
        assert(confirm());
        field_cursor.col = 3;                    /* onto an empty zone too */
        equips_free = 0;
        assert(!confirm());
        field_cursor.row = 3;                    /* a card set in the spell row */
        assert(confirm());
        field_cursor.row = MONSTER_ROW;
        field_cursor.col = 2;
        equips_on = 0;
        assert(confirm());
        /* A magic or trap card needs a free zone: one already there is not
         * put over (which would free its zone), and with the row full none
         * is played. */
        equips_on = 1; equips_kept = 0; equips_free = 4;
        field_cursor.row = 3;
        gDuel_aCardRecords[12].status.f.flags = DUEL_CARD_FLAG_OCCUPIED;   /* spell row, column 2 */
        gDuel_aCardRecords[12].card_id = 6;
        assert(!confirm() && sounds == 1);
        field_cursor.col = 3;                    /* a free one */
        assert(confirm());
        equips_on = 0;                           /* equips gone: the disc's way */
        field_cursor.col = 2;
        assert(confirm());
        gDuel_aCardRecords[12].status.f.flags = 0;
        /* A magic card raised face up is used straight from the hand (state
         * 3 to 5, no zone picked): with the row full it is refused too. */
        {
            static const int raised[5] = {10, 11, 12, 0, 0};
            int i;
            gDuel_adwCardStats[10 - 1] = CARD_TYPE_MAGIC << CARD_STAT_TYPE_SHIFT;
            gDuel_adwCardStats[11 - 1] = CARD_TYPE_EQUIP << CARD_STAT_TYPE_SHIFT;
            gDuel_adwCardStats[12 - 1] = 0;                  /* a monster */
            deal(raised, none);
            equips_on = 1;
            for (i = 10; i < 15; i++) gDuel_aCardRecords[i].status.f.flags = DUEL_CARD_FLAG_OCCUPIED;
            gDuel_bSceneSubStep = HAND_RAISED | HAND_STEP_DONE;
            side->hand_cursor_slot = 0;                      /* the magic card */
            assert(!confirm() && sounds == 1);
            gDuel_bSceneSubStep = HAND_RAISED | HAND_STEP_DONE | 0x40;   /* still rising: not yet */
            assert(confirm());
            gDuel_bSceneSubStep = HAND_RAISED | HAND_STEP_DONE;
            side->hand_cursor_slot = 1;                      /* an equip goes onto a monster */
            assert(confirm());
            side->hand_cursor_slot = 2;                      /* a monster */
            assert(confirm());
            side->hand_cursor_slot = 0;
            gDuel_aCardRecords[13].status.f.flags = 0;                /* one zone free */
            assert(confirm());
            gDuel_aCardRecords[13].status.f.flags = DUEL_CARD_FLAG_OCCUPIED;
            equips_on = 0;                           /* the disc's way */
            assert(confirm());
            for (i = 10; i < 15; i++) gDuel_aCardRecords[i].status.f.flags = 0;
            for (i = 10; i <= 12; i++) gDuel_adwCardStats[i - 1] = 0;
            deal(hand_ids, none);
            side->hand_cursor_slot = 3;
            gDuel_bSceneSubStep = HAND_PLACING | HAND_STEP_DONE;
        }
        field_cursor.row = MONSTER_ROW;
        equips_kept = 0; equips_free = 5;
        /* A second Multiply (card 6 here) while the wall is up: refused,
         * the equips setting on or off. */
        multiply_up = 1;
        assert(!confirm() && sounds == 1);
        multiply_up = 0;
        assert(confirm());
        gDuel_bSceneSubStep = HAND_IDLE | HAND_STEP_DONE;
    }

    /* An equip used from the field (the field state's step 6, the monster it
     * goes onto): it must equip that monster, or fuse with it -- the disc
     * throws it away otherwise. The field cursor is on the equip, in the
     * spell row; the target cursor on one of the player's monsters. */
    {
        DuelSelectionRecord *spell = (DuelSelectionRecord *)gDuel_abSelectionSides + 2;
        DuelSelectionRecord *target = (DuelSelectionRecord *)gDuel_abSelectionSides + 3;
        int i;
        for (i = 5; i < 15; i++) gDuel_aCardRecords[i].status.f.flags = 0;
        gDuel_adwCardStats[8 - 1] = CARD_TYPE_EQUIP << CARD_STAT_TYPE_SHIFT;
        gDuel_aCardRecords[11].status.f.flags = DUEL_CARD_FLAG_OCCUPIED;   /* equip 8 at row 3, column 1 */
        gDuel_aCardRecords[11].card_id = 8;
        gDuel_aCardRecords[7].status.f.flags = DUEL_CARD_FLAG_OCCUPIED;    /* monster 1 at row 2, column 2 */
        gDuel_aCardRecords[7].card_id = 1;
        gDuel_aCardRecords[8].status.f.flags = DUEL_CARD_FLAG_OCCUPIED;    /* monster 9 at column 3 */
        gDuel_aCardRecords[8].card_id = 9;
        spell->row = 3; spell->col = 1;
        target->row = MONSTER_ROW; target->col = 2;
        gDuel_bActiveSide = 0;
        gDuel_bSide0ControllerSelector[0] = -1;
        gDuel_wSceneStateFlags = STATE_FIELD | STATE_STARTED;
        gDuel_bSceneSubStep = FIELD_TARGETING;
        gInput_awPadPressed[0] = PAD_BUTTON_CROSS;
        sounds = 0;
        field();
        assert(seen_pressed == PAD_BUTTON_CROSS && sounds == 0);            /* 8 equips 1 */
        target->col = 3;
        field();
        assert(seen_pressed == 0 && sounds == 1 && gInput_awPadPressed[0] == PAD_BUTTON_CROSS);  /* not 9 */
        guard_setting = 0;
        field();
        assert(seen_pressed == PAD_BUTTON_CROSS);
        guard_setting = 1;
        gDuel_bSide0ControllerSelector[0] = 1;                                                  /* the CPU's own path */
        field();
        assert(seen_pressed == PAD_BUTTON_CROSS);
        gDuel_bSide0ControllerSelector[0] = -1;
        gDuel_aCardRecords[11].card_id = 2;                                         /* not an equip */
        field();
        assert(seen_pressed == PAD_BUTTON_CROSS);
        gDuel_aCardRecords[11].card_id = 8;
        gDuel_bSceneSubStep = FIELD_TARGETING | FIELD_TARGET_LEAVING;               /* going back */
        field();
        assert(seen_pressed == PAD_BUTTON_CROSS);
        /* An attack into the castle's darkness: refused; elsewhere not. */
        gDuel_bSceneSubStep = FIELD_TARGETING;
        target->row = 1; target->col = 4;
        castle_dark_col = 4;
        sounds = 0;
        field();
        assert(seen_pressed == 0 && sounds == 1 && gInput_awPadPressed[0] == PAD_BUTTON_CROSS);
        castle_dark_col = 2;
        field();
        assert(seen_pressed == PAD_BUTTON_CROSS);
        castle_dark_col = -1;
        target->row = MONSTER_ROW; target->col = 2;
        /* An equip in use is not used again: the player's confirm on it,
         * walking the field, is refused. */
        gDuel_bSceneSubStep = FIELD_IDLE;
        equips_on = 1; equips_in_zone = 1;
        sounds = 0;
        field();
        assert(seen_pressed == 0 && sounds == 1 && gInput_awPadPressed[0] == PAD_BUTTON_CROSS);
        menu_is_open = 1;                                                   /* the phase menu's X */
        field();
        assert(seen_pressed == PAD_BUTTON_CROSS);
        menu_is_open = 0;
        equips_in_zone = 2;                                                 /* another zone */
        field();
        assert(seen_pressed == PAD_BUTTON_CROSS);
        equips_in_zone = 1;
        gDuel_bSide0ControllerSelector[0] = 1;                                                  /* the CPU's own path */
        field();
        assert(seen_pressed == PAD_BUTTON_CROSS);
        gDuel_bSide0ControllerSelector[0] = -1;
        equips_on = 0;
        field();
        assert(seen_pressed == PAD_BUTTON_CROSS);
        equips_in_zone = -1;
        /* A trap set on the field springs on its own: the player's confirm
         * on it is refused. A magic card set there is still used. */
        gDuel_adwCardStats[13 - 1] = CARD_TYPE_TRAP << CARD_STAT_TYPE_SHIFT;
        gDuel_adwCardStats[14 - 1] = CARD_TYPE_MAGIC << CARD_STAT_TYPE_SHIFT;
        gDuel_aCardRecords[11].status.f.flags = DUEL_CARD_FLAG_OCCUPIED | DUEL_CARD_FLAG_FACE_DOWN;
        gDuel_aCardRecords[11].card_id = 13;                                        /* column 1 */
        sounds = 0;
        field();
        assert(seen_pressed == 0 && sounds == 1 && gInput_awPadPressed[0] == PAD_BUTTON_CROSS);
        menu_is_open = 1;                                                   /* the phase menu's X */
        field();
        assert(seen_pressed == PAD_BUTTON_CROSS);
        menu_is_open = 0;
        gDuel_aCardRecords[11].card_id = 14;                                        /* a magic card */
        field();
        assert(seen_pressed == PAD_BUTTON_CROSS);
        applied_flag = 0;                                                   /* the mod off: the disc's way */
        gDuel_aCardRecords[11].card_id = 13;
        field();
        assert(seen_pressed == PAD_BUTTON_CROSS);
        applied_flag = 1;
        gDuel_adwCardStats[13 - 1] = gDuel_adwCardStats[14 - 1] = 0;
        gDuel_aCardRecords[11].status.f.flags = 0;
        gDuel_bSceneSubStep = HAND_IDLE | HAND_STEP_DONE;
        gDuel_wSceneStateFlags = STATE_HAND | STATE_STARTED;
        for (i = 5; i < 15; i++) gDuel_aCardRecords[i].status.f.flags = 0;
    }

    /* The CPU's own decision stands when it keeps every card; the field
     * script is left alone. */
    {
        static const int without[5] = {1, 7, 2, 0, 0}, none[5] = {0, 0, 0, 0, 0};
        gDuel_bActiveSide = 0;
        gAiScript_State.script_base = gFile_StagingBuffer.bytes;
        gDuel_wSceneStateFlags = STATE_HAND | STATE_STARTED;
        deal(without, none);
        assert(run() == 1 && gAi_Selection.bytes[0] == 13 && gAi_Selection.bytes[6] == 2);
        deal(without, none);
        gAiScript_State.script_base = gAiScript_abFieldScript;
        assert(run() == 1 && gAi_Selection.bytes[0] == 13);
    }

    /* The CPU is held to the same rule as the player: cards it puts onto
     * one of its monsters must fuse with it or equip it, and a chain from
     * its hand must not throw a card away. Its zone moves to one that
     * keeps every card; with none, it plays no card (playing is optional). */
    {
        static const int field_ids[5] = {7, 7, 1, 7, 7};
        static const int hand_ids[5] = {1, 7, 2, 0, 0}, none[5] = {0, 0, 0, 0, 0};
        int i;
        gDuel_bActiveSide = 0;
        deal(hand_ids, none);
        gAiScript_State.script_base = gFile_StagingBuffer.bytes;
        gDuel_wSceneStateFlags = STATE_HAND | STATE_STARTED;
        gDuel_adwCardStats[6 - 1] = CARD_TYPE_EQUIP << CARD_STAT_TYPE_SHIFT;
        for (i = 5; i < 10; i++) gDuel_aCardRecords[i].status.f.flags = 0;
        gDuel_aCardRecords[7].status.f.flags = DUEL_CARD_FLAG_OCCUPIED;     /* monster 1, column 2 */
        gDuel_aCardRecords[7].card_id = 1;
        gDuel_aActiveCards[11].card_id = 9;
        gDuel_aActiveCards[12].card_id = 2;
        gDuel_aActiveCards[13].card_id = 6;
        gDuel_aActiveCards[16].card_id = 4;              /* a deck card the script may pick */
        memset(ai_choice, 0, sizeof ai_choice);
        ai_choice[0] = 11; ai_choice[6] = 3; ai_choice[8] = 1;
        assert(run() == 1 && gAi_Selection.bytes[0] == 11 && gAi_Selection.bytes[6] == 1);   /* 9 onto 1: to column 0 */
        ai_choice[0] = 12;
        assert(run() == 1 && gAi_Selection.bytes[6] == 3);                          /* 2 onto 1 fuses: kept */
        ai_choice[0] = 12; ai_choice[1] = 16;
        assert(run() == 1 && gAi_Selection.bytes[1] == 16 && gAi_Selection.bytes[6] == 3);   /* 1+2 -> 3, 3+4 -> 5 */
        ai_choice[0] = 12; ai_choice[1] = 11; ai_choice[6] = 1;
        assert(run() == 1 && gAi_Selection.bytes[0] == 12 && gAi_Selection.bytes[1] == 0);   /* 2 + 9 break: 2 alone */
        ai_choice[0] = 13; ai_choice[1] = 0; ai_choice[6] = 1;
        assert(run() == 1 && gAi_Selection.bytes[6] == 3);                          /* an equip needs a monster */
        for (i = 0; i < 5; i++) {                                          /* a full monster row */
            gDuel_aCardRecords[5 + i].status.f.flags = DUEL_CARD_FLAG_OCCUPIED;
            gDuel_aCardRecords[5 + i].card_id = (s16)field_ids[i];
        }
        ai_choice[0] = 12; ai_choice[6] = 1;
        assert(run() == 1 && gAi_Selection.bytes[6] == 3);                          /* onto the 1 it fuses with */
        ai_choice[0] = 11;
        passes = 0;
        assert(run() == 1 && passes == 1 && gAi_Selection.bytes[0] == 0);           /* 9 fits nowhere: no card */
        optional_setting = 0;                                              /* a play is required */
        assert(run() == 1 && passes == 1 && gAi_Selection.bytes[0] == 11 && gAi_Selection.bytes[6] == 1);
        optional_setting = 1;
        guard_setting = 0;
        assert(run() == 1 && passes == 1 && gAi_Selection.bytes[0] == 11 && gAi_Selection.bytes[6] == 1);
        guard_setting = 1;
        ai_choice[0] = AI_ENEMY_SLOT_FIRST + 4;                            /* not its card: left alone */
        assert(run() == 1 && gAi_Selection.bytes[0] == AI_ENEMY_SLOT_FIRST + 4 && gAi_Selection.bytes[6] == 1);
        /* An equip with no free zone to stay in: the CPU plays it
         * elsewhere, or no card. */
        ai_choice[0] = 13; ai_choice[6] = 3;                              /* 6 onto 1 */
        equips_on = 1; equips_kept = 1; equips_free = 0; passes = 0;
        assert(run() == 1 && passes == 1 && gAi_Selection.bytes[0] == 0);
        equips_free = 1;
        assert(run() == 1 && gAi_Selection.bytes[0] == 13 && gAi_Selection.bytes[6] == 3);
        guard_setting = 0; equips_free = 0; passes = 0;                    /* without the fusion guard too */
        assert(run() == 1 && passes == 1);
        guard_setting = 1; equips_kept = 0; equips_free = 5;
        /* A magic or trap card to a zone already taken (the disc's pick
         * with no free one, at random): to a free zone, or no card. */
        gDuel_adwCardStats[8 - 1] = CARD_TYPE_MAGIC << CARD_STAT_TYPE_SHIFT;
        gDuel_aActiveCards[14].card_id = 8;
        memset(ai_choice, 0, sizeof ai_choice);
        ai_choice[0] = 14; ai_choice[6] = AI_SPELL_SLOT + 2; ai_choice[AI_FACE_DOWN] = 1;   /* set */
        for (i = 10; i < 15; i++) gDuel_aCardRecords[i].status.f.flags = DUEL_CARD_FLAG_OCCUPIED;
        gDuel_aCardRecords[13].status.f.flags = 0;                                          /* column 3 free */
        assert(run() == 1 && gAi_Selection.bytes[0] == 14 && gAi_Selection.bytes[6] == AI_SPELL_SLOT + 3);
        ai_choice[6] = AI_SPELL_SLOT + 3;
        assert(run() == 1 && gAi_Selection.bytes[6] == AI_SPELL_SLOT + 3);         /* its own pick free: kept */
        ai_choice[AI_FACE_DOWN] = 0;                                       /* used from the hand, */
        assert(run() == 1 && gAi_Selection.bytes[0] == 14);                         /* a zone free: played */
        gDuel_aCardRecords[13].status.f.flags = DUEL_CARD_FLAG_OCCUPIED;                    /* the row full */
        passes = 0;
        assert(run() == 1 && passes == 1 && gAi_Selection.bytes[0] == 0);
        ai_choice[AI_FACE_DOWN] = 1; passes = 0;                           /* set: refused as well */
        assert(run() == 1 && passes == 1 && gAi_Selection.bytes[0] == 0);
        equips_on = 0; passes = 0;                                         /* the disc's way */
        assert(run() == 1 && passes == 0 && gAi_Selection.bytes[0] == 14);
        ai_choice[AI_FACE_DOWN] = 0;
        assert(run() == 1 && passes == 0 && gAi_Selection.bytes[0] == 14);
        equips_on = 1;
        for (i = 10; i < 15; i++) gDuel_aCardRecords[i].status.f.flags = 0;
        memset(ai_choice, 0, sizeof ai_choice);
        ai_choice[0] = 13; ai_choice[6] = 3;
        /* Its field script picking an equip in use: its field turn ends. */
        gAiScript_State.script_base = gAiScript_abFieldScript;
        gDuel_wSceneStateFlags = STATE_FIELD | STATE_STARTED;
        ai_result = 2; ai_choice[9] = AI_SPELL_SLOT + 1; equips_in_zone = 1;
        assert(run() == AI_END_FIELD);
        equips_in_zone = 2;
        assert(run() == 2);
        equips_on = 0; equips_in_zone = 1;
        assert(run() == 2);
        ai_result = 1; equips_in_zone = -1;
        gAiScript_State.script_base = gFile_StagingBuffer.bytes;
        gDuel_wSceneStateFlags = STATE_HAND | STATE_STARTED;
        for (i = 5; i < 10; i++) gDuel_aCardRecords[i].status.f.flags = 0;
        memset(ai_choice, 0, sizeof ai_choice);
        ai_choice[0] = 13; ai_choice[6] = 2;
    }

    /* A duel's start (state 1, its first frame): what the last duel left
     * is forgotten (spells.c), before the disc's startup runs; not on the
     * startup's later frames, nor applied or not. */
    gDuel_wSceneStateFlags = 1;
    startup();
    assert(duels_started == 1 && mirrors_forgotten == 1 && startups == 1);
    gDuel_wSceneStateFlags = 1 | STATE_STARTED;
    startup();
    assert(duels_started == 1 && mirrors_forgotten == 1 && startups == 2);
    applied_flag = 0;
    gDuel_wSceneStateFlags = 1;
    startup();
    assert(duels_started == 2 && mirrors_forgotten == 2 && startups == 3);
    applied_flag = 1;

    printf("Duelist Kingdom rules: optional play, turn draws, hand limits, fusion guard on the hand, the field and the CPU, the equips' zones and equips in use, phases passed, a duel's start\n");
    return 0;
}
