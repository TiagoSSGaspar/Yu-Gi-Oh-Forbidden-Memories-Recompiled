/* The arena (arena.h). Paving out to the horizon and fourteen square stone
 * pillars: five down each side of the board, from level with the player's
 * end to well past the opponent's, and four beyond the opponent's end. Two of
 * them, picked by the seed, are broken off, with stones fallen round them.
 * The player's end is left open, because the duel's own camera sits above
 * it. */
#include "arena.h"

#define PLINTH 22    /* height of the base block */
#define COURSE 80    /* height of one piece of shaft: a stretch of the pillar picture */
#define COURSES 3
#define CAPITAL 26   /* the flared top and its slab */
#define SQUARE 512   /* a quarter of a quarter turn: a square's sides along x and z */

static const short SIDE_Z[5] = {-150, 50, 250, 450, 650};
static const short BACK_X[4] = {-300, -100, 100, 300};

/* A number in lo..hi from the sequence. */
static int pick(unsigned *state, int lo, int hi)
{
    return lo + (int)(TerrainMesh_Random(state) % (unsigned)(hi - lo + 1));
}

/* A pillar standing at x, z on the ground at y; `courses` of shaft, and a
 * capital when it is whole (COURSES), a broken top otherwise. */
static int pillar(TerrainMesh *mesh, int x, int z, int y, int courses)
{
    int top = y - PLINTH, c;
    if (!TerrainMesh_BeginObject(mesh, x, z)) return 0;
    if (!TerrainMesh_Prism(mesh, x, z, 4, 40, 38, y, top, SQUARE, ATLAS_PILLAR, 1)) return 0;
    for (c = 0; c < courses; c++) {
        int last = c == courses - 1 && courses < COURSES;
        if (!TerrainMesh_Prism(mesh, x, z, 4, 27, 27, top, top - COURSE, SQUARE, ATLAS_PILLAR, last)) return 0;
        top -= COURSE;
    }
    if (courses < COURSES) return 1;
    return TerrainMesh_Prism(mesh, x, z, 4, 28, 40, top, top - CAPITAL / 2, SQUARE, ATLAS_PILLAR, 0) &&
           TerrainMesh_Prism(mesh, x, z, 4, 42, 42, top - CAPITAL / 2, top - CAPITAL, SQUARE, ATLAS_PILLAR, 1);
}

/* A block fallen off a broken pillar, lying near x, z. */
static int rubble(TerrainMesh *mesh, unsigned *state, int x, int z, int y)
{
    int r = pick(state, 12, 20), h = pick(state, 10, 18);
    x += pick(state, -70, 70);
    z += pick(state, -70, 70);
    if (!TerrainMesh_BeginObject(mesh, x, z)) return 0;
    return TerrainMesh_Prism(mesh, x, z, 4, r, r * 85 / 100, y, y - h, pick(state, 0, 4095), ATLAS_PILLAR, 1);
}

int Arena_Build(TerrainMesh *mesh, unsigned seed, int ground_y)
{
    unsigned state = seed ? seed * 2654435761u : 1u;
    int start = mesh->count, broken[2], i, side, n = 0;

    /* Paving: fine tiles near the board, coarse ones out to the horizon, none
     * under the mat (which is drawn over them anyway). */
    TerrainMesh_EndObject(mesh);
    if (!TerrainMesh_Ground(mesh, -750, -750, 750, 750, ground_y, 250, ATLAS_PAVING, BOARD_MAT_HALF_X,
                            BOARD_MAT_HALF_Z) ||
        !TerrainMesh_Ground(mesh, -2250, -2250, 2250, 2250, ground_y, 750, ATLAS_PAVING, 750, 750)) {
        goto full;
    }

    /* Two broken pillars among the fourteen, none of the nearest pair. */
    broken[0] = pick(&state, 2, 13);
    do {
        broken[1] = pick(&state, 2, 13);
    } while (broken[1] == broken[0]);

    for (i = 0; i < 5; i++) {
        for (side = -1; side <= 1; side += 2, n++) {
            int x = side * 400, z = SIDE_Z[i], courses = (n == broken[0] || n == broken[1]) ? pick(&state, 1, 2) : COURSES;
            if (!pillar(mesh, x, z, ground_y, courses)) goto full;
            if (courses < COURSES && (!rubble(mesh, &state, x, z, ground_y) || !rubble(mesh, &state, x, z, ground_y))) {
                goto full;
            }
        }
    }
    for (i = 0; i < 4; i++, n++) {
        int x = BACK_X[i], z = 760, courses = (n == broken[0] || n == broken[1]) ? pick(&state, 1, 2) : COURSES;
        if (!pillar(mesh, x, z, ground_y, courses)) goto full;
        if (courses < COURSES && (!rubble(mesh, &state, x, z, ground_y) || !rubble(mesh, &state, x, z, ground_y))) {
            goto full;
        }
    }
    TerrainMesh_EndObject(mesh);
    return mesh->count - start;

full:
    mesh->count = start;
    TerrainMesh_EndObject(mesh);
    return 0;
}
