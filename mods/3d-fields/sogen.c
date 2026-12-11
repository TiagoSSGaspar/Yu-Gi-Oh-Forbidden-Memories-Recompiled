/* The Sogen (sogen.h): open grassland round the board, as far as the eye
 * goes. Everything is placed from one seeded sequence, so a seed is a
 * meadow. The ground is grass, some tiles of it strewn with wild flowers;
 * low grassy mounds stand at the sides and beyond the opponent's end, one
 * with a lone tree on top and three more trees far apart; drifts of tall
 * grass, flower clumps and a few boulders lie between them, and rolling hills
 * close the horizon. The player's end is left open, because the duel's own
 * camera sits above it. On the mat itself only a few small flowers stand, in
 * the free band between the two sides, lower than a card, none over one and
 * none on the mat's sloping rail. */
#include "sogen.h"
#include <stdlib.h>

#define FINE 250      /* the near ground's tiles */
#define COARSE 750    /* the far ground's */
#define MAX_TAKEN 96
#define CROWN_MAX 100 /* a lone tree's crown at its widest */
/* The grass, flowers and stones stop at this many quads, which leaves room
 * for the flowers on the mat. */
#define DECOR_BUDGET (SOGEN_MAX_QUADS - 40)

typedef struct {
    short x, z, r, h;
} Place;

/* Low grassy mounds within sight of the board; the first carries a tree. */
static const Place MOUNDS[] = {
    {-560, 700, 210, 64}, {600, 900, 230, 80}, {-860, 140, 240, 70}, {980, 120, 250, 64}, {-60, 1140, 300, 90},
};
/* Rolling hills along the horizon, in the haze. */
static const Place HILLS[] = {
    {-1700, 1450, 460, 190}, {-860, 1740, 420, 160}, {240, 1760, 400, 150}, {1100, 1650, 460, 210},
    {1740, 1000, 420, 170},  {-1740, 540, 400, 150}, {1760, 320, 380, 130},
};
/* The lone trees that do not stand on a mound. */
static const Place TREES[] = {
    {560, 420, 0, 0}, {420, 1380, 0, 0}, {-1150, 900, 0, 0},
};
/* Where the drifts of tall grass lie. */
static const Place DRIFTS[] = {
    {-520, -100, 0, 0}, {520, 40, 0, 0},  {-480, 400, 0, 0}, {120, 560, 0, 0}, {720, 580, 0, 0},
    {-700, 880, 0, 0},  {500, -150, 0, 0}, {-240, 660, 0, 0}, {340, 480, 0, 0},
};

typedef struct {
    int x[MAX_TAKEN], z[MAX_TAKEN], r[MAX_TAKEN];
    int n;
} Taken;

/* A number in lo..hi from the sequence. */
static int pick(unsigned *state, int lo, int hi)
{
    return lo + (int)(TerrainMesh_Random(state) % (unsigned)(hi - lo + 1));
}

/* 1 when a footprint of radius r at x, z is clear of the mat (by
 * SOGEN_CLEAR), of the player's end and of everything taken so far. */
static int room(const Taken *taken, int x, int z, int r)
{
    int i;
    if (abs(x) - r < BOARD_MAT_HALF_X + SOGEN_CLEAR && abs(z) - r < BOARD_MAT_HALF_Z + SOGEN_CLEAR) return 0;
    if (z - r < SOGEN_OPEN_Z) return 0;
    for (i = 0; i < taken->n; i++) {
        int dx = x - taken->x[i], dz = z - taken->z[i], reach = r + taken->r[i];
        if (dx * dx + dz * dz < reach * reach) return 0;
    }
    return 1;
}

static void take(Taken *taken, int x, int z, int r)
{
    if (taken->n < MAX_TAKEN) {
        taken->x[taken->n] = x;
        taken->z[taken->n] = z;
        taken->r[taken->n] = r;
        taken->n++;
    }
}

/* Ground tiles over -half..half each way, `tile` a side, none wholly inside
 * |x| <= hole_x, |z| <= hole_z; near tiles plain grass or flowered by the
 * sequence. 0 when they do not fit. */
static int ground(TerrainMesh *mesh, unsigned *state, int half, int tile, int y, int hole_x, int hole_z)
{
    int x, z;
    for (z = -half; z < half; z += tile) {
        for (x = -half; x < half; x += tile) {
            TerrainTexture t = SOGEN_TEX_FAR;
            if (x >= -hole_x && x + tile <= hole_x && z >= -hole_z && z + tile <= hole_z) continue;
            if (tile == FINE) t = pick(state, 0, 9) < 4 ? SOGEN_TEX_FLOWERS : SOGEN_TEX_MEADOW;
            if (!TerrainMesh_Ground(mesh, x, z, x + tile, z + tile, y, tile, t, 0, 0)) return 0;
        }
    }
    return 1;
}

/* A rounded hill of radius r and height h standing at x, z on the ground at
 * y: a wide course, a narrower one and a flat top, `sides` faces round. */
static int hill(TerrainMesh *mesh, int x, int z, int y, int r, int h, int sides, int yaw, TerrainTexture t)
{
    return TerrainMesh_Prism(mesh, x, z, sides, r, r * 60 / 100, y, y - h * 55 / 100, yaw, t, 0) &&
           TerrainMesh_Prism(mesh, x, z, sides, r * 60 / 100, r * 22 / 100, y - h * 55 / 100, y - h, yaw, t, 1);
}

/* A lone broad tree standing at x, z on y: a stout trunk and a wide round
 * crown. */
static int lone_tree(TerrainMesh *mesh, unsigned *state, int x, int z, int y)
{
    int h = pick(state, 200, 250), r = pick(state, 78, CROWN_MAX), yaw = pick(state, 0, 4095);
    return TerrainMesh_Prism(mesh, x, z, 4, 15, 10, y, y - h * 52 / 100, yaw, SOGEN_TEX_BARK, 0) &&
           TerrainMesh_Prism(mesh, x, z, 6, r * 45 / 100, r, y - h * 42 / 100, y - h * 62 / 100, yaw,
                             SOGEN_TEX_CROWN, 0) &&
           TerrainMesh_Prism(mesh, x, z, 6, r, r * 78 / 100, y - h * 62 / 100, y - h * 84 / 100, yaw,
                             SOGEN_TEX_CROWN, 0) &&
           TerrainMesh_Prism(mesh, x, z, 6, r * 78 / 100, r * 30 / 100, y - h * 84 / 100, y - h, yaw,
                             SOGEN_TEX_CROWN, 1);
}

/* A clump of tall grass at x, z: a sheaf of three long blades of different
 * heights. */
static int clump(TerrainMesh *mesh, unsigned *state, int x, int z, int y)
{
    int i;
    for (i = 0; i < 3; i++) {
        int dx = i ? pick(state, -15, 15) : 0, dz = i ? pick(state, -15, 15) : 0;
        if (!TerrainMesh_Prism(mesh, x + dx, z + dz, 3, pick(state, 9, 13), 0, y, y - pick(state, 50, 88),
                               pick(state, 0, 4095), SOGEN_TEX_TALL, 0)) {
            return 0;
        }
    }
    return 1;
}

/* A clump of wild flowers at x, z: low, round and flat-topped, flowers all
 * over. */
static int flower_clump(TerrainMesh *mesh, unsigned *state, int x, int z, int y)
{
    int r = pick(state, 12, 20), h = pick(state, 8, 16);
    return TerrainMesh_Prism(mesh, x, z, 4, r, r * 60 / 100, y, y - h, pick(state, 0, 4095), SOGEN_TEX_BLOOM, 1);
}

/* A boulder half sunk in the grass. */
static int boulder(TerrainMesh *mesh, unsigned *state, int x, int z, int y, int r)
{
    int h = r * pick(state, 55, 80) / 100, yaw = pick(state, 0, 4095);
    return TerrainMesh_Prism(mesh, x, z, 5, r, r * 80 / 100, y, y - h * 60 / 100, yaw, SOGEN_TEX_STONE, 0) &&
           TerrainMesh_Prism(mesh, x, z, 5, r * 80 / 100, r * 40 / 100, y - h * 60 / 100, y - h, yaw, SOGEN_TEX_STONE,
                             1);
}

/* On the mat: a small flower or a tuft of grass (a three-sided cone), its
 * whole footprint clear of every zone; nothing when there is no room. */
static int mat_flower(TerrainMesh *mesh, unsigned *state, int x, int z)
{
    int r = pick(state, 5, 7), h = pick(state, 8, SOGEN_TUFT_MAX_HEIGHT), yaw = pick(state, 0, 4095);
    TerrainTexture t = pick(state, 0, 2) < 2 ? SOGEN_TEX_BLOOM : SOGEN_TEX_TALL;
    if (Board_InZone(x, z, r + 1)) return 1;
    if (!TerrainMesh_BeginObject(mesh, x, z)) return 0;
    return TerrainMesh_Prism(mesh, x, z, 3, r, 0, 0, -h, yaw, t, 0);
}

int Sogen_Build(TerrainMesh *mesh, unsigned seed, int ground_y)
{
    unsigned state = seed ? seed * 2654435761u : 1u;
    int start = mesh->count, i, k, x, z, y = ground_y;
    Taken taken;
    taken.n = 0;

    /* Ground: fine tiles near the board, coarse ones out to the horizon, none
     * under the mat (which is drawn over them anyway). */
    TerrainMesh_EndObject(mesh);
    if (!ground(mesh, &state, 750, FINE, y, BOARD_MAT_HALF_X, BOARD_MAT_HALF_Z) ||
        !ground(mesh, &state, 2250, COARSE, y, 750, 750)) {
        goto full;
    }

    /* The hills on the horizon, then the mounds near by: the first with its
     * tree on top. */
    for (i = 0; i < (int)(sizeof(HILLS) / sizeof(HILLS[0])); i++) {
        const Place *p = &HILLS[i];
        x = p->x + pick(&state, -80, 80);
        z = p->z + pick(&state, -80, 80);
        if (!TerrainMesh_BeginObject(mesh, x, z) ||
            !hill(mesh, x, z, y, p->r, p->h * pick(&state, 85, 115) / 100, 6, pick(&state, 0, 4095),
                  SOGEN_TEX_FAR_HILL)) {
            goto full;
        }
    }
    for (i = 0; i < (int)(sizeof(MOUNDS) / sizeof(MOUNDS[0])); i++) {
        const Place *p = &MOUNDS[i];
        int h = p->h * pick(&state, 85, 115) / 100;
        x = p->x + pick(&state, -40, 40);
        z = p->z + pick(&state, -40, 40);
        if (!room(&taken, x, z, p->r)) continue;
        if (!TerrainMesh_BeginObject(mesh, x, z) ||
            !hill(mesh, x, z, y, p->r, h, 7, pick(&state, 0, 4095), SOGEN_TEX_HILL)) {
            goto full;
        }
        if (i == 0 && !lone_tree(mesh, &state, x, z, y - h)) goto full;
        take(&taken, x, z, p->r);
    }
    for (i = 0; i < (int)(sizeof(TREES) / sizeof(TREES[0])); i++) {
        x = TREES[i].x + pick(&state, -40, 40);
        z = TREES[i].z + pick(&state, -40, 40);
        if (!room(&taken, x, z, CROWN_MAX)) continue;
        if (!TerrainMesh_BeginObject(mesh, x, z) || !lone_tree(mesh, &state, x, z, y)) goto full;
        take(&taken, x, z, CROWN_MAX);
    }

    /* Drifts of tall grass, flowers at their edges. */
    for (i = 0; i < (int)(sizeof(DRIFTS) / sizeof(DRIFTS[0])) && mesh->count - start <= DECOR_BUDGET - 26; i++) {
        for (k = 0; k < 3; k++) {
            x = DRIFTS[i].x + pick(&state, -90, 90);
            z = DRIFTS[i].z + pick(&state, -90, 90);
            if (k < 2) {
                if (!room(&taken, x, z, 28)) continue;
                if (!TerrainMesh_BeginObject(mesh, x, z) || !clump(mesh, &state, x, z, y)) goto full;
                take(&taken, x, z, 26);
            } else {
                if (!room(&taken, x, z, 22)) continue;
                if (!TerrainMesh_BeginObject(mesh, x, z) || !flower_clump(mesh, &state, x, z, y)) goto full;
                take(&taken, x, z, 20);
            }
        }
    }

    /* Flowers along the sides of the board and beyond the opponent's end. */
    for (i = 0; i < 8 && mesh->count - start <= DECOR_BUDGET - 8; i++) {
        int side = i % 2 ? 1 : -1;
        if (i < 6) {
            x = side * pick(&state, BOARD_MAT_HALF_X + SOGEN_CLEAR + 24, 560);
            z = pick(&state, -200, 500);
        } else {
            x = pick(&state, -380, 380);
            z = pick(&state, BOARD_MAT_HALF_Z + SOGEN_CLEAR + 24, 560);
        }
        if (!room(&taken, x, z, 22)) continue;
        if (!TerrainMesh_BeginObject(mesh, x, z) || !flower_clump(mesh, &state, x, z, y)) goto full;
        take(&taken, x, z, 20);
    }

    /* A few boulders. */
    for (i = 0, k = 0; i < 12 && k < 3 && mesh->count - start <= DECOR_BUDGET - 15; i++) {
        int r = pick(&state, 18, 30);
        x = (pick(&state, 0, 1) ? 1 : -1) * pick(&state, 440, 800);
        z = pick(&state, -150, 900);
        if (!room(&taken, x, z, r + 10)) continue;
        if (!TerrainMesh_BeginObject(mesh, x, z) || !boulder(mesh, &state, x, z, y, r)) goto full;
        take(&taken, x, z, r + 10);
        k++;
    }
    TerrainMesh_EndObject(mesh);

    /* On the mat: the band between the two sides, over the columns, where the
     * mat is flat (BOARD_FLAT_HALF_X), and only here and there. */
    for (x = -140; x <= 140; x += 70) {
        for (k = -1; k <= 1; k += 2) {
            if (pick(&state, 0, 9) < 5) continue;
            if (!mat_flower(mesh, &state, x + pick(&state, -8, 8), k * pick(&state, 14, 40))) goto full;
        }
    }
    TerrainMesh_EndObject(mesh);
    return mesh->count - start;

full:
    mesh->count = start;
    TerrainMesh_EndObject(mesh);
    return 0;
}
