/* The Forest (forest.h). Everything is placed from one seeded sequence, so a
 * seed is a forest. The trees stand off the mat, on both sides and beyond the
 * opponent's end; the player's end is left open, because the duel's own
 * camera sits above it. On the mat itself only tufts and stones stand, in the
 * free band between the two sides and in the strips beside the outer
 * columns, all lower than a card and none over one. */
#include "forest.h"
#include <stdlib.h>

static const short ZONE_X[5] = {-140, -70, 0, 70, 140};
static const short ZONE_Z[4] = {-161, -95, 95, 161};

int Forest_InZone(int x, int z, int margin)
{
    int c, r;
    for (r = 0; r < 4; r++) {
        for (c = 0; c < 5; c++) {
            if (abs(x - ZONE_X[c]) < FOREST_ZONE_HALF_X + margin && abs(z - ZONE_Z[r]) < FOREST_ZONE_HALF_Z + margin) {
                return 1;
            }
        }
    }
    return 0;
}

/* A number in lo..hi from the sequence. */
static int pick(unsigned *state, int lo, int hi)
{
    return lo + (int)(TerrainMesh_Random(state) % (unsigned)(hi - lo + 1));
}

static int pine(TerrainMesh *mesh, unsigned *state, int x, int z, int y)
{
    int h = pick(state, 170, 280), r = pick(state, 48, 70), yaw = pick(state, 0, 4095);
    if (!TerrainMesh_BeginObject(mesh, x, z)) return 0;
    return TerrainMesh_Prism(mesh, x, z, 3, 9, 7, y, y - h * 30 / 100, yaw, FOREST_TEX_BARK, 0) &&
           TerrainMesh_Prism(mesh, x, z, 5, r, 0, y - h * 22 / 100, y - h * 72 / 100, yaw, FOREST_TEX_PINE, 0) &&
           TerrainMesh_Prism(mesh, x, z, 5, r * 72 / 100, 0, y - h * 50 / 100, y - h, yaw + 400, FOREST_TEX_PINE, 0);
}

static int broadleaf(TerrainMesh *mesh, unsigned *state, int x, int z, int y)
{
    int h = pick(state, 150, 230), r = pick(state, 55, 80), yaw = pick(state, 0, 4095);
    if (!TerrainMesh_BeginObject(mesh, x, z)) return 0;
    return TerrainMesh_Prism(mesh, x, z, 3, 11, 8, y, y - h * 45 / 100, yaw, FOREST_TEX_BARK, 0) &&
           TerrainMesh_Prism(mesh, x, z, 5, r * 55 / 100, r, y - h * 35 / 100, y - h * 65 / 100, yaw,
                             FOREST_TEX_LEAVES, 0) &&
           TerrainMesh_Prism(mesh, x, z, 5, r, r * 45 / 100, y - h * 65 / 100, y - h, yaw, FOREST_TEX_LEAVES, 1);
}

static int tree(TerrainMesh *mesh, unsigned *state, int x, int z, int y)
{
    return pick(state, 0, 9) < 7 ? pine(mesh, state, x, z, y) : broadleaf(mesh, state, x, z, y);
}

/* On the mat: a tuft of grass (a three-sided cone) or a stone (a capped
 * frustum), its whole footprint clear of every zone. */
static int low_thing(TerrainMesh *mesh, unsigned *state, int x, int z)
{
    int yaw = pick(state, 0, 4095);
    if (pick(state, 0, 2) < 2) {
        int r = pick(state, 5, 7), h = pick(state, 10, FOREST_TUFT_MAX_HEIGHT);
        if (Forest_InZone(x, z, r + 1)) return 1; /* no room here: nothing, and no harm */
        if (!TerrainMesh_BeginObject(mesh, x, z)) return 0;
        return TerrainMesh_Prism(mesh, x, z, 3, r, 0, 0, -h, yaw, FOREST_TEX_TUFT, 0);
    } else {
        int r = pick(state, 8, 11), h = pick(state, 6, 10);
        if (Forest_InZone(x, z, r + 1)) return 1;
        if (!TerrainMesh_BeginObject(mesh, x, z)) return 0;
        return TerrainMesh_Prism(mesh, x, z, 5, r, r * 65 / 100, 0, -h, yaw, FOREST_TEX_ROCK, 1);
    }
}

int Forest_Build(TerrainMesh *mesh, unsigned seed, int ground_y)
{
    unsigned state = seed ? seed * 2654435761u : 1u;
    int start = mesh->count, side, x, z, row;

    /* Ground: fine tiles near the board, coarse ones out to the horizon, none
     * under the mat (which is drawn over them anyway). */
    TerrainMesh_EndObject(mesh);
    if (!TerrainMesh_Ground(mesh, -750, -750, 750, 750, ground_y, 250, FOREST_TEX_GRASS, FOREST_MAT_HALF_X,
                            FOREST_MAT_HALF_Z) ||
        !TerrainMesh_Ground(mesh, -2250, -2250, 2250, 2250, ground_y, 750, FOREST_TEX_GRASS, 750, 750)) {
        goto full;
    }

    /* Trees: two rows on each side, from level with the player's end to well
     * past the opponent's... */
    for (side = -1; side <= 1; side += 2) {
        for (row = 0; row < 2; row++) {
            for (z = -230; z <= 700; z += row ? 175 : 115) {
                x = side * (row ? pick(&state, 420, 520) : pick(&state, 280, 330));
                if (!tree(mesh, &state, x, z + pick(&state, -30, 30), ground_y)) goto full;
            }
        }
    }
    /* ...and two rows beyond the opponent's end. */
    for (row = 0; row < 2; row++) {
        for (x = -220; x <= 220; x += row ? 150 : 110) {
            z = row ? pick(&state, 560, 680) : pick(&state, 350, 420);
            if (!tree(mesh, &state, x + pick(&state, -25, 25), z, ground_y)) goto full;
        }
    }
    TerrainMesh_EndObject(mesh);

    /* On the mat: the band between the two sides, and the strips beside the
     * outer columns. */
    for (x = -175; x <= 175; x += 70) {
        if (!low_thing(mesh, &state, x + pick(&state, -8, 8), pick(&state, -40, -12)) ||
            !low_thing(mesh, &state, x + pick(&state, -8, 8), pick(&state, 12, 40))) {
            goto full;
        }
    }
    for (side = -1; side <= 1; side += 2) {
        for (z = -150; z <= 150; z += 100) {
            if (!low_thing(mesh, &state, side * pick(&state, 184, 192), z + pick(&state, -15, 15))) goto full;
        }
    }
    TerrainMesh_EndObject(mesh);
    return mesh->count - start;

full:
    mesh->count = start;
    TerrainMesh_EndObject(mesh);
    return 0;
}
