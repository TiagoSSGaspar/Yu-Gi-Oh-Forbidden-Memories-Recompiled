/* Compile for i386: Magical Hats (Duelist Kingdom rules, hats.c), against
 * stand-ins for the game and the host. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../mods/modern-rules/hats.c"

#define HATS 729
#define HAT 730
ModernRulesState gModernRules_State;
u8 gDuel_bActiveSide, gDuel_bSelectedTrapSlot;
s16 gDuel_wSelectedTrapCardId;
DisplayObjectWorkSlots gDisplayObject_apWorkSlots;
DuelCardRecord gDuel_aCardRecords[DUEL_CARD_RECORD_COUNT];
DuelDeckCardRecord gDuel_aDeckCardRecords[80];
static DisplayObject attacked;
static int trap_result = 1, moved_from = -1, moved_to = -1, removed;

s32 Duel_SelectAttackTrap(const struct DisplayObject *record) { (void)record; return trap_result; }
int DuelCard_CanActThisTurn(DuelCardRecord *card) { return (card->status.f.flags & DUEL_CARD_FLAG_OCCUPIED) != 0; }
void Duel_SetupFieldCardFromDeck(s32 slot, s32 deck)
{
    DuelCardRecord *card = &gDuel_aCardRecords[slot];
    memset(card, 0, sizeof *card);
    card->data = &gDuel_aDeckCardRecords[deck];
    card->card_id = (s16)gDuel_aDeckCardRecords[deck].id;
    card->status.f.flags = DUEL_CARD_FLAG_OCCUPIED;
}
void DuelCard_RemoveFromField(DuelCardRecord *card) { card->status.f.flags = 0; removed++; }
void Duel_ApplyCardObjectFlags(DisplayObject *object) { (void)object; }
void SD_SEPlayFull(u32 id) { (void)id; }
void MonsterEffects_Placed(int record, int equip) { (void)record; (void)equip; }
void Spells_Move(int from, int to)
{
    gDuel_aCardRecords[to] = gDuel_aCardRecords[from];
    gDuel_aCardRecords[from].status.f.flags = 0;
    moved_from = from; moved_to = to;
}

static int hats_setting = 1;
static void *select_hooked, *act_hooked;
static int fake_setting(const MemoriesModHost *h, const char *key, int fallback)
{ (void)h; return !strcmp(key, "magical_hats") ? hats_setting : fallback; }
static int fake_applied(const MemoriesModHost *h) { (void)h; return 1; }
static int fake_hook(const MemoriesModHost *h, void *function, void *replacement, void **original)
{
    (void)h;
    *original = function;
    if (function == (void *)Duel_SelectAttackTrap) select_hooked = replacement;
    else if (function == (void *)DuelCard_CanActThisTurn) act_hooked = replacement;
    else assert(0);
    return 1;
}
static int fake_card_id(const MemoriesModHost *h, const char *identity)
{
    (void)h;
    return !strcmp(identity, "modern-rules:magical_hats:1") ? HATS : !strcmp(identity, "modern-rules:magical_hat:1") ? HAT : -1;
}
static MemoriesModCallback on_fusion, on_equip;
static int fake_subscribe(const MemoriesModHost *h, unsigned type, int priority, MemoriesModCallback cb)
{
    (void)h; (void)priority;
    if (type == MEMORIES_EVENT_FUSION) on_fusion = cb;
    else if (type == MEMORIES_EVENT_EQUIP) on_equip = cb;
    else assert(0);
    return 1;
}
static MemoriesModHost fake_host;

static void put(int r, int id, int deck)
{
    gDuel_aDeckCardRecords[deck].id = (u16)id;
    gDuel_aDeckCardRecords[deck].deck_index = (u8)deck;
    Duel_SetupFieldCardFromDeck(r, deck);
}
static int count(int side, int id)
{
    int col, n = 0;
    for (col = 0; col < DUEL_FIELD_ROW_SIZE; col++)
        if ((gDuel_aCardRecords[MONSTER_RECORD(side, col)].status.f.flags & DUEL_CARD_FLAG_OCCUPIED) &&
            gDuel_aCardRecords[MONSTER_RECORD(side, col)].card_id == id)
            n++;
    return n;
}
static int find(int side, int id)
{
    int col;
    for (col = 0; col < DUEL_FIELD_ROW_SIZE; col++)
        if ((gDuel_aCardRecords[MONSTER_RECORD(side, col)].status.f.flags & DUEL_CARD_FLAG_OCCUPIED) &&
            gDuel_aCardRecords[MONSTER_RECORD(side, col)].card_id == id)
            return MONSTER_RECORD(side, col);
    return -1;
}

int main(void)
{
    int round, r;
    fake_host.api = 36;
    fake_host.setting = fake_setting;
    fake_host.applied = fake_applied;
    fake_host.hook = fake_hook;
    fake_host.card_id = fake_card_id;
    fake_host.subscribe = fake_subscribe;
    assert(Hats_Install(&fake_host) && select_hooked == (void *)select_trap && act_hooked == (void *)can_act);
    assert(Hats_IsDecoy(HAT) && !Hats_IsDecoy(HATS) && !Hats_IsDecoy(2));
    /* A decoy fuses with nothing and takes no equip, either way round;
     * other cards are left to the game. */
    {
        MemoriesModEvent e = {MEMORIES_EVENT_FUSION, MEMORIES_BEFORE, HAT, 2, 0, 0, 0};
        on_fusion(&e);
        assert(e.handled && e.result == 0);
        e.a = 2; e.b = HAT; e.handled = 0; e.result = 7;
        on_fusion(&e);
        assert(e.handled && e.result == 0);
        e.a = 2; e.b = 3; e.handled = 0;
        on_fusion(&e);
        assert(!e.handled);
        e.type = MEMORIES_EVENT_EQUIP; e.a = 301; e.b = HAT;
        on_equip(&e);
        assert(e.handled && e.result == 0);
    }

    for (round = 0; round < 8; round++) {
        /* The CPU (side 1) attacks the player's Mystical Elf (record 7);
         * the player's Magical Hats (record 10, deck card 3) springs as
         * Fake Trap. Three hats: the Elf in one of the four zones. */
        memset(gDuel_aCardRecords, 0, sizeof gDuel_aCardRecords);
        memset(&T, 0, sizeof T);
        put(7, 2, 1);
        put(9, 26, 2);
        put(10, HATS, 3);
        gDuel_bActiveSide = 1;
        gDuel_wSelectedTrapCardId = FAKE_TRAP;
        gDuel_bSelectedTrapSlot = 10;
        attacked.kind_index.card_record_index = 7;
        gDisplayObject_apWorkSlots.slots[1] = &attacked;
        select_trap(0);
        gDuel_aCardRecords[10].status.f.flags = 0;   /* the trap leaves the field */
        assert(T.pending && !Hats_Hold() && T.active);
        assert(count(0, HAT) == 3 && count(0, 2) == 1 && count(0, 26) == 1);
        r = find(0, 2);
        assert((gDuel_aCardRecords[r].status.f.flags & (DUEL_CARD_FLAG_FACE_DOWN | DUEL_CARD_FLAG_DEFENSE_POSITION)) ==
               (DUEL_CARD_FLAG_FACE_DOWN | DUEL_CARD_FLAG_DEFENSE_POSITION));
        /* The decoys are made from the trap's deck card, face down in
         * defense, and cannot act. */
        {
            int h = find(0, HAT);
            assert(gDuel_aCardRecords[h].data == &gDuel_aDeckCardRecords[3] && gDuel_aDeckCardRecords[3].id == HAT);
            assert(gDuel_aCardRecords[h].status.f.flags & DUEL_CARD_FLAG_FACE_DOWN && !can_act(&gDuel_aCardRecords[h]) && can_act(&gDuel_aCardRecords[r]));
            /* A decoy destroyed: the others stay. */
            gDuel_aCardRecords[h].status.f.flags = 0;
            assert(!Hats_Hold() && count(0, HAT) == 2);
        }
        /* The Elf leaves: the hats go. */
        removed = 0;
        gDuel_aCardRecords[r].status.f.flags = 0;
        assert(!Hats_Hold() && count(0, HAT) == 0 && removed == 2 && !T.active);
    }

    /* Only one free zone: one hat. */
    memset(gDuel_aCardRecords, 0, sizeof gDuel_aCardRecords);
    memset(&T, 0, sizeof T);
    put(5, 26, 4); put(6, 26, 5); put(7, 2, 1); put(8, 26, 6); put(10, HATS, 3);
    select_trap(0);
    Hats_Hold();
    assert(count(0, HAT) == 1 && count(0, 2) == 1);
    /* No free zone: the trap only stopped the attack. */
    memset(gDuel_aCardRecords, 0, sizeof gDuel_aCardRecords);
    memset(&T, 0, sizeof T);
    put(5, 26, 4); put(6, 26, 5); put(7, 2, 1); put(8, 26, 6); put(9, 26, 7); put(10, HATS, 3);
    select_trap(0);
    Hats_Hold();
    assert(count(0, HAT) == 0 && !T.active);
    /* A direct attack: nothing more. */
    memset(gDuel_aCardRecords, 0, sizeof gDuel_aCardRecords);
    memset(&T, 0, sizeof T);
    put(10, HATS, 3);
    gDisplayObject_apWorkSlots.slots[1] = 0;
    select_trap(0);
    Hats_Hold();
    assert(!T.active);
    /* Another trap, or the setting off: nothing. */
    put(7, 2, 1);
    gDisplayObject_apWorkSlots.slots[1] = &attacked;
    gDuel_wSelectedTrapCardId = 686;
    select_trap(0);
    assert(!T.pending);
    gDuel_wSelectedTrapCardId = FAKE_TRAP;
    hats_setting = 0;
    select_trap(0);
    assert(!T.pending);
    puts("Magical Hats: decoys fuse with nothing, the hats up from the trap's deck card, the monster hidden face down among them, decoys idle and going with it, fewer zones, none, a direct attack, other traps, off");
    return 0;
}
