/* The 3D Fields mod (mod.json beside this file): the duel field's terrain in
 * 3D. Two game functions are wrapped. Duel_DrawFieldCards: the game draws its
 * board, then the terrain goes round it with the same camera (terrain.c).
 * Model_DrawSlot: while the board draws, model slot 2 (the gold mat) is drawn
 * without its unit when the Duelist Kingdom arena stands, its table taking the
 * mat's place. */
#include "types.h"
#include "pc/mods/modapi.h"
#include "game/model.h"
#include "terrain.h"

extern void Duel_DrawFieldCards(void);
extern void Model_DrawSlot(s32 index);

static const MemoriesModHost *host;
static void *original_draw_field;
static void *original_draw_slot;
static int in_board;   /* inside the game's Duel_DrawFieldCards */

static void draw_field(void)
{
    in_board = 1;
    ((void (*)(void))original_draw_field)();
    in_board = 0;
    Terrain_Draw();
}

/* The board's own draw of model slot 2, the mat: with the Duelist Kingdom arena its table stands there
 * instead, so the slot is drawn with no unit. It still sets the lights the cards are shaded with, and
 * stays active (3D Fields and 3D Monsters read that as "the board is up"). */
static void draw_slot(s32 index)
{
    if (index == 2 && in_board && Terrain_HidesMat()) {
        ModelSlot *slot = &gModel_aSlots[2];
        u8 units = slot->hmd_unit_count;
        slot->hmd_unit_count = 0;
        ((void (*)(s32))original_draw_slot)(index);
        slot->hmd_unit_count = units;
        return;
    }
    ((void (*)(s32))original_draw_slot)(index);
}

static void applied(int on)
{
    (void)on;
    Terrain_Reset();
}

int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    if (from->api < 4) {
        return 0;
    }
    host = from;
    mod->api = MEMORIES_MOD_API;
    mod->frame = Terrain_Tick;
    mod->applied = applied;
    mod->reset = Terrain_Reset;
    Terrain_Init(from);
    if (!original_draw_field &&
        !host->hook(host, (void *)Duel_DrawFieldCards, (void *)draw_field, &original_draw_field)) {
        host->log(host, "3d-fields: Duel_DrawFieldCards could not be hooked: no terrain\n");
        return 0;
    }
    if (!original_draw_slot && !host->hook(host, (void *)Model_DrawSlot, (void *)draw_slot, &original_draw_slot)) {
        host->log(host, "3d-fields: Model_DrawSlot could not be hooked: the mat stays under the arena\n");
    }
    return 1;
}
