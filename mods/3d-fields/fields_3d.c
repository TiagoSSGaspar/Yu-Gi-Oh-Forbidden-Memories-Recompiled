/* The 3D Fields mod (mod.json beside this file): the duel field's terrain in
 * 3D. The board's frame service, Duel_DrawFieldCards, is wrapped: the game
 * draws its board, then the terrain goes round it with the same camera
 * (terrain.c). This first version knows the Forest only. */
#include "types.h"
#include "pc/mods/modapi.h"
#include "terrain.h"

extern void Duel_DrawFieldCards(void);

static const MemoriesModHost *host;
static void *original_draw_field;

static void draw_field(void)
{
    ((void (*)(void))original_draw_field)();
    Terrain_Draw();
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
    return 1;
}
