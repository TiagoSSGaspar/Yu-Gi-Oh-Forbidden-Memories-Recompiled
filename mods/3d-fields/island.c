/* The Duelist Kingdom's island (island.h). From the middle out: the platform (the arena's, not built here)
 * stands on a grassy clearing, laid in rings of pieces about the size of the sea's fine tiles; a ring of
 * sand makes the beach, its shore wobbling by the seed; the sea runs from under it all to past the sky,
 * fine tiles near and coarse ones far, paler with distance; rocks sit along the shore; trees stand on the
 * grass at the sides and beyond the opponent's end, none between the duel's camera and Pegasus's castle,
 * which stands small on its crag far beyond that end; a ring of sky closes the view. The castle and the sky
 * are fixed (TerrainMesh_Fix): the player's end sees the open sea behind it, not a second castle. No tall
 * thing nearer the player's end than ISLAND_OPEN_Z, where the duel's camera sits. */
#include "island.h"
#include "island_castle_mesh.h"
#include "arena_dk.h"
#include <stdlib.h>

#define LAND_SEGMENTS 24      /* the clearing and the beach go round in this many pieces */
/* The clearing starts here, under the platform (ARENA_DK_HALF_X 221), and goes out in GRASS_RINGS rings:
 * one long piece from the middle out would pass by the camera, and part of it would not be drawn. */
#define GRASS_INNER 200
#define GRASS_RINGS 3
#define GRASS_OUTER 820       /* the grass ends about here, give or take the seed... */
#define GRASS_NEAR 1100       /* ...and farther toward the player's end, under the camera */
#define GRASS_WOBBLE 90       /* ...by up to this much either way */
#define SAND_WIDTH 150
#define SEA_NEAR 750          /* fine tiles out to here */
/* No fine tile lies wholly inside this square: the clearing covers it all (its edge never nearer than
 * GRASS_OUTER - GRASS_WOBBLE, 730, past the square's corner at 707), the platform the clearing's middle. */
#define SEA_HIDDEN 500
#define SEA_FAR 3000          /* coarse ones out to here, past the sky, which hides what lies beyond it */
#define SKY_BOTTOM 10         /* the sky's foot just under the water, so no gap shows between them */
/* The sky's lower band, from its foot up to SKY_LOW over the sea, is all of it a duel's camera sees: it
 * shows the page's rows from SKY_LOW_ROW down (the clouds and the haze), and the band above, up to SKY_TOP,
 * the rest, squeezed. */
#define SKY_LOW 150
#define SKY_LOW_ROW 55
#define SKY_TOP (-1700)
#define HAZE_FROM 1200        /* the sea pales from here... */
#define HAZE_SHADE 170        /* ...to this shade at the sky */
#define ROCKS 12
#define TREES 16
#define TREE_CROWN 46
#define TRUNK_SHADE 60        /* hundredths of its light a trunk keeps, in its crown's shadow: rock reads as bark */
#define MAX_TAKEN 48
#define CASTLE_ROOM (400 / ISLAND_CASTLE_SCALE)   /* its crag's footprint, with room round it */
/* Nothing stands within this of the line from the duel's camera to the castle, at the castle (and less,
 * in proportion, nearer the camera): the castle's half width with room to spare. */
#define CASTLE_SIGHT 90

typedef struct {
    int x[MAX_TAKEN], z[MAX_TAKEN], r[MAX_TAKEN];
    int n;
} Taken;

/* A number in lo..hi from the sequence. */
static int pick(unsigned *state, int lo, int hi)
{
    return lo + (int)(TerrainMesh_Random(state) % (unsigned)(hi - lo + 1));
}

static TerrainPoint point(int x, int y, int z)
{
    TerrainPoint p;
    p.x = (short)x;
    p.y = (short)y;
    p.z = (short)z;
    return p;
}

static int root(int v)
{
    int r = 0, bit = 1 << 30;
    if (v <= 0) return 0;
    while (bit > v) bit >>= 2;
    while (bit) {
        if (v >= r + bit) {
            v -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return r;
}

/* 1 when a footprint of radius r at x, z is clear of everything taken so far, and there is room to take
 * it. */
static int room(const Taken *taken, int x, int z, int r)
{
    int i;
    for (i = 0; i < taken->n; i++) {
        int dx = x - taken->x[i], dz = z - taken->z[i], reach = r + taken->r[i];
        if (dx * dx + dz * dz < reach * reach) return 0;
    }
    return taken->n < MAX_TAKEN;
}

static void take(Taken *taken, int x, int z, int r)
{
    taken->x[taken->n] = x;
    taken->z[taken->n] = z;
    taken->r[taken->n] = r;
    taken->n++;
}

/* 1 when a footprint of radius r at x, z stands between the duel's camera and the castle: within r and
 * CASTLE_SIGHT (in proportion to how far along) of the line from the one to the other. */
static int hides_castle(int x, int z, int r)
{
    int cx = ISLAND_CASTLE_X, cz = ISLAND_CASTLE_Z - ISLAND_EYE_Z, px = x, pz = z - ISLAND_EYE_Z;
    int length = root(cx * cx + cz * cz), along = (px * cx + pz * cz) / length;
    int across = abs(px * cz - pz * cx) / length;
    if (along <= 0 || along >= length) return 0;
    return across < r + CASTLE_SIGHT * along / length;
}

/* A flat piece at height y between angles a and b (4096 a turn, b > a, growing from +x toward +z), from
 * radius ia, ib (at a, b) out to oa, ob: p0 p1 the outer edge from b back to a, p2 p3 the inner one, so
 * cross(p1 - p0, p2 - p0) points down, into the ground, as a ground tile's does. */
static int ring_piece(TerrainMesh *mesh, int a, int b, int ia, int ib, int oa, int ob, int y, TerrainTexture t)
{
    TerrainPoint p[4];
    p[0] = point(ob * TerrainMesh_Cos(b) / 4096, y, ob * TerrainMesh_Sin(b) / 4096);
    p[1] = point(oa * TerrainMesh_Cos(a) / 4096, y, oa * TerrainMesh_Sin(a) / 4096);
    p[2] = point(ib * TerrainMesh_Cos(b) / 4096, y, ib * TerrainMesh_Sin(b) / 4096);
    p[3] = point(ia * TerrainMesh_Cos(a) / 4096, y, ia * TerrainMesh_Sin(a) / 4096);
    return TerrainMesh_Quad(mesh, p, t, TERRAIN_ON_GROUND, 1);
}

/* A band of the sky's wall between angles a and b, from height top down to bottom, seen from inside: p0 p1
 * along the top from b back to a, p2 p3 along the bottom, so cross(p1 - p0, p2 - p0) points out, away from
 * the middle, and the inside is the face. It shows columns u0..u1 and rows v0..v1 of the sky, unlit. */
static int sky_band(TerrainMesh *mesh, int a, int b, int top, int bottom, int u0, int u1, int v0, int v1)
{
    TerrainPoint p[4];
    TerrainQuad *q;
    int j, r = ISLAND_SKY_RADIUS;
    p[0] = point(r * TerrainMesh_Cos(b) / 4096, top, r * TerrainMesh_Sin(b) / 4096);
    p[1] = point(r * TerrainMesh_Cos(a) / 4096, top, r * TerrainMesh_Sin(a) / 4096);
    p[2] = point(r * TerrainMesh_Cos(b) / 4096, bottom, r * TerrainMesh_Sin(b) / 4096);
    p[3] = point(r * TerrainMesh_Cos(a) / 4096, bottom, r * TerrainMesh_Sin(a) / 4096);
    if (!TerrainMesh_Quad(mesh, p, ISLAND_TEX_SKY, TERRAIN_OBJECT, 1)) return 0;
    q = &mesh->quads[mesh->count - 1];
    q->uv[0][0] = (unsigned char)u1, q->uv[0][1] = (unsigned char)v0;
    q->uv[1][0] = (unsigned char)u0, q->uv[1][1] = (unsigned char)v0;
    q->uv[2][0] = (unsigned char)u1, q->uv[2][1] = (unsigned char)v1;
    q->uv[3][0] = (unsigned char)u0, q->uv[3][1] = (unsigned char)v1;
    for (j = 0; j < 4; j++) q->shade[j] = 128;
    return 1;
}

/* The sea's quads from `from` on pale toward the horizon: each corner's shade grows past HAZE_FROM, to
 * HAZE_SHADE at the sky. */
static void haze(TerrainMesh *mesh, int from)
{
    int i, j;
    for (i = from; i < mesh->count; i++) {
        TerrainQuad *q = &mesh->quads[i];
        for (j = 0; j < 4; j++) {
            int d = root(q->p[j].x * q->p[j].x + q->p[j].z * q->p[j].z);
            if (d > ISLAND_SKY_RADIUS) d = ISLAND_SKY_RADIUS;
            if (d > HAZE_FROM) {
                q->shade[j] = (unsigned char)(q->shade[j] + (HAZE_SHADE - q->shade[j]) * (d - HAZE_FROM) /
                                                                (ISLAND_SKY_RADIUS - HAZE_FROM));
            }
        }
    }
}

/* The quads from `from` on in their crown's shadow: TRUNK_SHADE hundredths of their light. */
static void shadow(TerrainMesh *mesh, int from)
{
    int i, j;
    for (i = from; i < mesh->count; i++) {
        for (j = 0; j < 4; j++) mesh->quads[i].shade[j] = (unsigned char)(mesh->quads[i].shade[j] * TRUNK_SHADE / 100);
    }
}

int Island_Build(TerrainMesh *mesh, unsigned seed, int ground_y)
{
    unsigned state = seed ? seed * 2654435761u : 1u;
    int start = mesh->count, y = ground_y, i, k, trees;
    int grass[LAND_SEGMENTS + 1];
    Taken taken;
    taken.n = 0;

    /* The sea, under everything. */
    TerrainMesh_EndObject(mesh);
    if (!TerrainMesh_Ground(mesh, -SEA_NEAR, -SEA_NEAR, SEA_NEAR, SEA_NEAR, y, 250, ISLAND_TEX_SEA, SEA_HIDDEN,
                            SEA_HIDDEN) ||
        !TerrainMesh_Ground(mesh, -SEA_FAR, -SEA_FAR, SEA_FAR, SEA_FAR, y, 750, ISLAND_TEX_FAR, SEA_NEAR, SEA_NEAR)) {
        goto full;
    }
    haze(mesh, start);

    /* The clearing and its beach, lying on the sea: the grass's edge wobbles by the seed, the same where two
     * pieces meet (and so the clearing's rings between); the sand a little lower, so the grass is drawn over
     * its inner edge. */
    for (i = 0; i < LAND_SEGMENTS; i++) {
        int a = i * 4096 / LAND_SEGMENTS + 4096 / LAND_SEGMENTS / 2;
        grass[i] = (TerrainMesh_Sin(a) < -1024 ? GRASS_NEAR : GRASS_OUTER) + pick(&state, -GRASS_WOBBLE, GRASS_WOBBLE);
    }
    grass[LAND_SEGMENTS] = grass[0];
    for (i = 0; i < LAND_SEGMENTS; i++) {
        int a = i * 4096 / LAND_SEGMENTS, b = (i + 1) * 4096 / LAND_SEGMENTS;
        if (!ring_piece(mesh, a, b, grass[i], grass[i + 1], grass[i] + SAND_WIDTH, grass[i + 1] + SAND_WIDTH, y + 2,
                        ISLAND_TEX_SAND)) {
            goto full;
        }
        for (k = 0; k < GRASS_RINGS; k++) {
            int ia = GRASS_INNER + (grass[i] - GRASS_INNER) * k / GRASS_RINGS;
            int ib = GRASS_INNER + (grass[i + 1] - GRASS_INNER) * k / GRASS_RINGS;
            int oa = GRASS_INNER + (grass[i] - GRASS_INNER) * (k + 1) / GRASS_RINGS;
            int ob = GRASS_INNER + (grass[i + 1] - GRASS_INNER) * (k + 1) / GRASS_RINGS;
            if (!ring_piece(mesh, a, b, ia, ib, oa, ob, y, ISLAND_TEX_GRASS)) goto full;
        }
    }

    /* The sky: a segment an object, so the ones out of the picture are left out whole. */
    for (i = 0; i < ISLAND_SKY_SEGMENTS; i++) {
        int a = i * 4096 / ISLAND_SKY_SEGMENTS, b = (i + 1) * 4096 / ISLAND_SKY_SEGMENTS, m = (a + b) / 2;
        int quarter = (ISLAND_TEX_SKY.w - 1) / 4, u0 = ISLAND_TEX_SKY.u + (i % 4) * quarter, u1 = u0 + quarter;
        int bottom = y + SKY_BOTTOM, v0 = ISLAND_TEX_SKY.v, v2 = ISLAND_TEX_SKY.v + ISLAND_TEX_SKY.h - 1;
        if (!TerrainMesh_BeginObject(mesh, ISLAND_SKY_RADIUS * TerrainMesh_Cos(m) / 4096,
                                     ISLAND_SKY_RADIUS * TerrainMesh_Sin(m) / 4096)) {
            goto full;
        }
        TerrainMesh_Fix(mesh);
        if (!sky_band(mesh, a, b, SKY_TOP, y - SKY_LOW, u0, u1, v0, SKY_LOW_ROW) ||
            !sky_band(mesh, a, b, y - SKY_LOW, bottom, u0, u1, SKY_LOW_ROW, v2)) {
            goto full;
        }
    }

    /* Pegasus's castle on its crag, at 1/ISLAND_CASTLE_SCALE of its model. The crag's foot under the sea
     * stops at the sea instead: objects are drawn over all the ground, so a part under the sea would be drawn
     * over the beach nearer the camera. */
    if (!TerrainMesh_BeginObject(mesh, ISLAND_CASTLE_X, ISLAND_CASTLE_Z)) goto full;
    TerrainMesh_Fix(mesh);
    for (i = 0; i < ISLAND_CASTLE_FACE_COUNT; i++) {
        TerrainQuad q = ISLAND_CASTLE_FACES[i];
        for (k = 0; k < 4; k++) {
            int over = q.p[k].y / ISLAND_CASTLE_SCALE;
            q.p[k].x = (short)(q.p[k].x / ISLAND_CASTLE_SCALE + ISLAND_CASTLE_X);
            q.p[k].y = (short)((over > 0 ? 0 : over) + y);
            q.p[k].z = (short)(q.p[k].z / ISLAND_CASTLE_SCALE + ISLAND_CASTLE_Z);
        }
        if (!TerrainMesh_Add(mesh, &q)) goto full;
    }
    take(&taken, ISLAND_CASTLE_X, ISLAND_CASTLE_Z, CASTLE_ROOM);

    /* Rocks along the shore: low ones anywhere, taller ones clear of the player's end; none in front of the
     * castle. */
    for (i = 0; i < ROCKS * 3 && taken.n < ROCKS + 1; i++) {
        int a = pick(&state, 0, 4095), piece = a * LAND_SEGMENTS / 4096;
        int edge = grass[piece] + SAND_WIDTH + pick(&state, -60, 60), r = pick(&state, 30, 70), h = pick(&state, 20, 60);
        int x = edge * TerrainMesh_Cos(a) / 4096, z = edge * TerrainMesh_Sin(a) / 4096;
        if ((h > 40 && z - r < ISLAND_OPEN_Z) || hides_castle(x, z, r) || !room(&taken, x, z, r)) continue;
        if (mesh->count - start + 10 > ISLAND_MAX_QUADS) break;
        if (!TerrainMesh_BeginObject(mesh, x, z) ||
            !TerrainMesh_Prism(mesh, x, z, 5, r, r * 6 / 10, y + 8, y - h, pick(&state, 0, 4095), ISLAND_TEX_ROCK, 1)) {
            goto full;
        }
        take(&taken, x, z, r);
    }

    /* Trees on the grass: at the sides and beyond the opponent's end, clear of the platform and out of the
     * castle's way. */
    for (i = 0, trees = 0; i < TREES * 4 && trees < TREES; i++) {
        int a = pick(&state, 0, 4095), piece = a * LAND_SEGMENTS / 4096, d = pick(&state, 330, grass[piece] - 60);
        int x = d * TerrainMesh_Cos(a) / 4096, z = d * TerrainMesh_Sin(a) / 4096, trunk;
        if (z - TREE_CROWN < ISLAND_OPEN_Z || (abs(x) <= 330 && z <= 480)) continue;
        if (abs(x) <= ARENA_DK_HALF_X + 60 + TREE_CROWN && abs(z) <= ARENA_DK_HALF_Z + 60 + TREE_CROWN) continue;
        if (hides_castle(x, z, TREE_CROWN) || !room(&taken, x, z, TREE_CROWN)) continue;
        if (mesh->count - start + 11 > ISLAND_MAX_QUADS) break;
        if (!TerrainMesh_BeginObject(mesh, x, z)) goto full;
        trunk = mesh->count;
        if (!TerrainMesh_Prism(mesh, x, z, 5, 9, 7, y, y - 70, 0, ISLAND_TEX_ROCK, 0)) goto full;
        shadow(mesh, trunk);
        if (!TerrainMesh_Prism(mesh, x, z, 6, TREE_CROWN, 0, y - 60, y - 170, pick(&state, 0, 4095), ISLAND_TEX_LEAVES,
                               0)) {
            goto full;
        }
        take(&taken, x, z, TREE_CROWN);
        trees++;
    }
    TerrainMesh_EndObject(mesh);
    if (mesh->count - start > ISLAND_MAX_QUADS) goto full;
    return mesh->count - start;

full:
    mesh->count = start;
    TerrainMesh_EndObject(mesh);
    return 0;
}
