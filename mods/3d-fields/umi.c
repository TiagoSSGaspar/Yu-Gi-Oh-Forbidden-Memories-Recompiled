/* The Umi (umi.h): the open sea round the board, which stands in it as on a
 * platform. Everything is placed from one seeded sequence, so a seed is a
 * sea. The ground is the water itself, flat at its height with rows of waves
 * drawn on it. Sea stacks of layered stone stand out of it at the sides and
 * beyond the opponent's end, some with a pine on their grassy tops; rocks
 * break the surface between them, every foot ringed with surf; two islands
 * and a line of cliffs close the horizon. The player's end is left open,
 * because the duel's own camera sits above it, and nothing stands on the
 * mat. */
#include "umi.h"
#include <stdlib.h>

#define MAX_TAKEN 64
/* The rocks stop at this many quads. */
#define ROCK_BUDGET (UMI_MAX_QUADS - 60)

typedef struct {
    short x, z, r, h;
} Place;

/* The sea stacks: the first ones nearest, at the sides; the tall ones carry
 * a pine. */
static const Place STACKS[] = {
    {-540, -100, 56, 180}, {560, -40, 62, 210},  {-600, 360, 84, 280}, {620, 460, 72, 240},
    {-300, 720, 60, 190},  {280, 860, 92, 300},  {-700, 900, 72, 240}, {-60, 1280, 74, 220},
};
/* Islands on the horizon. */
static const Place ISLANDS[] = {
    {-1350, 1500, 400, 120}, {420, 1750, 300, 90},
};
/* The headland: a line of cliffs off to the right. */
static const Place CLIFFS[] = {
    {1750, 500, 260, 330}, {1500, 900, 290, 420}, {1300, 1350, 300, 380}, {1100, 1800, 280, 330},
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
 * UMI_CLEAR), of the player's end and of everything taken so far. */
static int room(const Taken *taken, int x, int z, int r)
{
    int i;
    if (abs(x) - r < BOARD_MAT_HALF_X + UMI_CLEAR && abs(z) - r < BOARD_MAT_HALF_Z + UMI_CLEAR) return 0;
    if (z - r < UMI_OPEN_Z) return 0;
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

/* The surf round a foot of radius r standing in the water at y: a low ring
 * of foam, wider at the water. */
static int surf(TerrainMesh *mesh, int x, int z, int y, int r, int sides, int yaw)
{
    return TerrainMesh_Prism(mesh, x, z, sides, r + 6 + r / 6, r + 2, y, y - 4, yaw, UMI_TEX_FOAM, 0);
}

/* A windswept pine standing at x, z on y. */
static int pine(TerrainMesh *mesh, unsigned *state, int x, int z, int y)
{
    int h = pick(state, 60, 90), r = pick(state, 22, 30), yaw = pick(state, 0, 4095);
    return TerrainMesh_Prism(mesh, x, z, 3, 5, 4, y, y - h * 40 / 100, yaw, UMI_TEX_WET, 0) &&
           TerrainMesh_Prism(mesh, x, z, 5, r, 0, y - h * 25 / 100, y - h, yaw, UMI_TEX_PINE, 0);
}

/* A sea stack of radius r and height h out of the water at y: surf round a
 * wet, weedy foot, two courses of layered stone narrowing upward and a
 * grassy top, with a pine on it when `with_pine`. */
static int stack(TerrainMesh *mesh, unsigned *state, int x, int z, int y, int r, int h, int with_pine)
{
    int sides = r >= 70 ? 6 : 5, yaw = pick(state, 0, 4095), foot = h / 7, mid = y - foot - (h - foot) * 55 / 100;
    int top = y - h, narrow = pick(state, 58, 72);
    if (!surf(mesh, x, z, y, r, sides, yaw) ||
        !TerrainMesh_Prism(mesh, x, z, sides, r, r * 95 / 100, y, y - foot, yaw, UMI_TEX_WET, 0) ||
        !TerrainMesh_Prism(mesh, x, z, sides, r * 95 / 100, r * (95 + narrow) / 200, y - foot, mid, yaw, UMI_TEX_ROCK,
                           0) ||
        !TerrainMesh_Prism(mesh, x, z, sides, r * (95 + narrow) / 200, r * narrow / 100, mid, top, yaw, UMI_TEX_ROCK,
                           0) ||
        !TerrainMesh_Prism(mesh, x, z, sides, r * narrow / 100, r * narrow * 80 / 10000, top, top - 8, yaw,
                           UMI_TEX_TURF, 1)) {
        return 0;
    }
    return !with_pine || pine(mesh, state, x + pick(state, -r / 5, r / 5), z + pick(state, -r / 5, r / 5), top - 8);
}

/* A rock breaking the surface: dark basalt in a ring of surf. */
static int rock(TerrainMesh *mesh, unsigned *state, int x, int z, int y, int r)
{
    int h = r * pick(state, 50, 110) / 100, yaw = pick(state, 0, 4095);
    return surf(mesh, x, z, y, r, 5, yaw) &&
           TerrainMesh_Prism(mesh, x, z, 5, r, r * 55 / 100, y, y - h, yaw, UMI_TEX_CRAG, 1);
}

/* An island of radius r: a beach of sand in the surf, a grassy hump on it
 * and a pine or two. */
static int island(TerrainMesh *mesh, unsigned *state, int x, int z, int y, int r, int h)
{
    int yaw = pick(state, 0, 4095), i, n = pick(state, 1, 2);
    if (!surf(mesh, x, z, y, r, 7, yaw) ||
        !TerrainMesh_Prism(mesh, x, z, 7, r, r * 85 / 100, y, y - 10, yaw, UMI_TEX_SAND, 0) ||
        !TerrainMesh_Prism(mesh, x, z, 7, r * 85 / 100, r * 50 / 100, y - 10, y - h * 70 / 100, yaw, UMI_TEX_TURF, 0) ||
        !TerrainMesh_Prism(mesh, x, z, 7, r * 50 / 100, r * 20 / 100, y - h * 70 / 100, y - h, yaw, UMI_TEX_TURF, 1)) {
        return 0;
    }
    for (i = 0; i < n; i++) {
        int px = x + pick(state, -r / 4, r / 4), pz = z + pick(state, -r / 4, r / 4);
        if (!pine(mesh, state, px, pz, y - h * 80 / 100)) return 0;
    }
    return 1;
}

/* A cliff of the headland: a great block of grey stone with turf on top. */
static int cliff(TerrainMesh *mesh, unsigned *state, int x, int z, int y, int r, int h)
{
    int yaw = pick(state, 0, 4095);
    return surf(mesh, x, z, y, r, 5, yaw) &&
           TerrainMesh_Prism(mesh, x, z, 5, r, r * 85 / 100, y, y - h, yaw, UMI_TEX_CLIFF, 0) &&
           TerrainMesh_Prism(mesh, x, z, 5, r * 85 / 100, r * 70 / 100, y - h, y - h - 14, yaw, UMI_TEX_TURF, 1);
}

int Umi_Build(TerrainMesh *mesh, unsigned seed, int ground_y)
{
    unsigned state = seed ? seed * 2654435761u : 1u;
    int start = mesh->count, i, k, x, z, y = ground_y;
    Taken taken;
    taken.n = 0;

    /* The water: fine tiles near the board, coarse ones out to the horizon,
     * none under the mat (which is drawn over them anyway). */
    TerrainMesh_EndObject(mesh);
    if (!TerrainMesh_Ground(mesh, -750, -750, 750, 750, y, 250, UMI_TEX_WATER, BOARD_MAT_HALF_X, BOARD_MAT_HALF_Z) ||
        !TerrainMesh_Ground(mesh, -2250, -2250, 2250, 2250, y, 750, UMI_TEX_FAR, 750, 750)) {
        goto full;
    }

    /* The horizon: the headland's cliffs and the islands. */
    for (i = 0; i < (int)(sizeof(CLIFFS) / sizeof(CLIFFS[0])); i++) {
        const Place *p = &CLIFFS[i];
        x = p->x + pick(&state, -60, 60);
        z = p->z + pick(&state, -60, 60);
        if (!TerrainMesh_BeginObject(mesh, x, z) ||
            !cliff(mesh, &state, x, z, y, p->r, p->h * pick(&state, 85, 115) / 100)) {
            goto full;
        }
    }
    for (i = 0; i < (int)(sizeof(ISLANDS) / sizeof(ISLANDS[0])); i++) {
        const Place *p = &ISLANDS[i];
        x = p->x + pick(&state, -80, 80);
        z = p->z + pick(&state, -80, 80);
        if (!TerrainMesh_BeginObject(mesh, x, z) || !island(mesh, &state, x, z, y, p->r, p->h)) goto full;
    }

    /* The sea stacks, then rocks: some at the stacks' feet, some on their own
     * round the board. */
    for (i = 0; i < (int)(sizeof(STACKS) / sizeof(STACKS[0])); i++) {
        const Place *p = &STACKS[i];
        int h = p->h * pick(&state, 85, 115) / 100;
        x = p->x + pick(&state, -40, 40);
        z = p->z + pick(&state, -40, 40);
        if (!room(&taken, x, z, p->r + p->r / 6 + 8)) continue;
        if (!TerrainMesh_BeginObject(mesh, x, z) || !stack(mesh, &state, x, z, y, p->r, h, h >= 210)) goto full;
        take(&taken, x, z, p->r + p->r / 6 + 8);
    }
    for (i = 0, k = 0; i < 60 && k < 10 && mesh->count - start <= ROCK_BUDGET - 10; i++) {
        int r = pick(&state, 12, 30);
        if (k < 5) {
            /* beside a stack */
            const Place *p = &STACKS[pick(&state, 0, (int)(sizeof(STACKS) / sizeof(STACKS[0])) - 1)];
            int a = pick(&state, 0, 1) ? 1 : -1, b = pick(&state, 0, 1) ? 1 : -1;
            x = p->x + a * (p->r + pick(&state, 30, 70));
            z = p->z + b * (p->r + pick(&state, 30, 70));
        } else {
            x = (pick(&state, 0, 1) ? 1 : -1) * pick(&state, BOARD_MAT_HALF_X + UMI_CLEAR + 30, 800);
            z = pick(&state, -200, 900);
        }
        if (!room(&taken, x, z, r + r / 6 + 8)) continue;
        if (!TerrainMesh_BeginObject(mesh, x, z) || !rock(mesh, &state, x, z, y, r)) goto full;
        take(&taken, x, z, r + r / 6 + 12);
        k++;
    }
    TerrainMesh_EndObject(mesh);
    return mesh->count - start;

full:
    mesh->count = start;
    TerrainMesh_EndObject(mesh);
    return 0;
}
