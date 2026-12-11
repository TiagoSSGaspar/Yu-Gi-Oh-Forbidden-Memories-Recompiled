/* The Yami (yami.h). Everything is placed from one seeded sequence, so a
 * seed is a Yami. Twisted dead trees and clusters of black and purple
 * crystal stand off the mat down each side and beyond the opponent's end,
 * none much taller than the duel's cameras stand, black stones between
 * them; the player's end is left open, because the duel's own camera sits
 * above it. On the mat only small violet shards, in the free band between
 * the two sides, lower than a card, none over one and none on the mat's
 * sloping rail.
 *
 * Trunks, limbs and crystals are columns: a frustum from one ring to the
 * next, each ring with its own middle, height and radius, so a trunk
 * twists and a limb reaches out. TerrainMesh_Prism makes each piece round
 * one middle; column() then moves the piece's top corners onto the next
 * ring's middle and pushes every corner in or out, the same way for the
 * piece above, so the pieces still meet. A piece keeps the shade of the
 * upright one. */
#include "yami.h"
#include <stdlib.h>

#define MAX_RINGS 6
#define MAX_SIDES 8
#define CLEAR 4      /* how far off the mat everything standing round it keeps */
#define BAND_Z 52    /* things on the mat keep within |z| < this: the band between the two sides */

typedef struct {
    int x, z, y, r;
} Ring;

/* Eight ways round, times 100: x then z. */
static const signed char WAY[8][2] = {{100, 0}, {71, 71}, {0, 100}, {-71, 71}, {-100, 0}, {-71, -71}, {0, -100},
                                      {71, -71}};

/* A number in lo..hi from the sequence. */
static int pick(unsigned *state, int lo, int hi)
{
    return lo + (int)(TerrainMesh_Random(state) % (unsigned)(hi - lo + 1));
}

static int max_of(int a, int b)
{
    return a > b ? a : b;
}

/* A corner made round ring `from`'s middle, moved onto ring `to`'s and
 * pushed out from it by `percent`. */
static void bend(TerrainPoint *p, const Ring *from, const Ring *to, int percent)
{
    int dx = p->x - from->x, dz = p->z - from->z;
    p->x = (short)(to->x + dx * percent / 100);
    p->z = (short)(to->z + dz * percent / 100);
}

/* A column up through rings 0..n-1 (n <= MAX_RINGS): `sides` faces (<=
 * MAX_SIDES) a piece, each corner pushed in or out by up to `rough`
 * percent, the same corner of a ring the same in the pieces above and below
 * it. Piece t shows picture[t]; a cap closes the last ring when it has a
 * radius and `cap`. 1, or 0 when it does not fit. */
static int column(TerrainMesh *mesh, unsigned *state, const Ring *ring, int n, int sides, int rough,
                  const TerrainTexture *picture, int cap)
{
    int out[MAX_RINGS][MAX_SIDES], yaw = pick(state, 0, 4095), t, i;
    for (t = 0; t < n; t++) {
        for (i = 0; i < sides; i++) out[t][i] = 100 + pick(state, -rough, rough);
    }
    for (t = 0; t + 1 < n; t++) {
        const Ring *a = &ring[t], *b = &ring[t + 1];
        int last = t + 2 == n, first = mesh->count;
        if (!TerrainMesh_Prism(mesh, a->x, a->z, sides, a->r, b->r, a->y, b->y, yaw, picture[t], last && cap)) {
            return 0;
        }
        /* The sides: p0 p1 corners i and i + 1 of the top ring, p2 p3 of
         * the bottom one (terrain_mesh.c). */
        for (i = 0; i < sides; i++) {
            TerrainQuad *q = &mesh->quads[first + i];
            int j = (i + 1) % sides;
            bend(&q->p[0], a, b, out[t + 1][i]);
            bend(&q->p[1], a, b, out[t + 1][j]);
            bend(&q->p[2], a, a, out[t][i]);
            bend(&q->p[3], a, a, out[t][j]);
        }
        /* The cap: the middle, then corners i + 1 and i. */
        for (i = 0; i < mesh->count - first - sides; i++) {
            TerrainQuad *q = &mesh->quads[first + sides + i];
            bend(&q->p[0], a, b, 100);
            bend(&q->p[1], a, b, out[t + 1][(i + 1) % sides]);
            bend(&q->p[2], a, b, out[t + 1][i]);
            q->p[3] = q->p[2];
        }
    }
    return 1;
}

/* Takes back the object begun at quad `first` (the last one begun) when a
 * corner of it stands on the mat or nearer the camera's end than
 * YAMI_OPEN_Z. 1 when it stays. */
static int clear_of_board(TerrainMesh *mesh, int first)
{
    int i, j;
    for (i = first; i < mesh->count; i++) {
        for (j = 0; j < 4; j++) {
            const TerrainPoint *p = &mesh->quads[i].p[j];
            if (p->z < YAMI_OPEN_Z ||
                (abs(p->x) < BOARD_MAT_HALF_X + CLEAR && abs(p->z) < BOARD_MAT_HALF_Z + CLEAR)) {
                mesh->count = first;
                mesh->objects--;
                TerrainMesh_EndObject(mesh);
                return 0;
            }
        }
    }
    return 1;
}

/* The same for a thing on the mat: every corner over the flat of it, in the
 * band between the two sides and clear of every card zone. */
static int clear_of_cards(TerrainMesh *mesh, int first)
{
    int i, j;
    for (i = first; i < mesh->count; i++) {
        for (j = 0; j < 4; j++) {
            const TerrainPoint *p = &mesh->quads[i].p[j];
            if (abs(p->x) >= BOARD_FLAT_HALF_X - 2 || abs(p->z) >= BAND_Z + 8 || Board_InZone(p->x, p->z, 2)) {
                mesh->count = first;
                mesh->objects--;
                TerrainMesh_EndObject(mesh);
                return 0;
            }
        }
    }
    return 1;
}

/* A dead tree, `h` tall: a trunk flaring into roots at its foot and
 * twisting one way and the other as it rises to a broken point, two bare
 * limbs reaching out of it and up, crooked at the elbow, and a short
 * straight one. 1 placed or left out, 0 when it does not fit. */
static int dead_tree(TerrainMesh *mesh, unsigned *state, int x, int z, int y, int h)
{
    static const unsigned char HEIGHT[5] = {0, 12, 42, 72, 100};  /* percent of h, ring by ring */
    static const unsigned char WIDTH[5] = {190, 100, 80, 52, 0};  /* percent of r */
    const TerrainTexture bark[4] = {YAMI_TEX_BARK, YAMI_TEX_BARK, YAMI_TEX_BARK, YAMI_TEX_BARK};
    Ring trunk[5];
    int r = pick(state, 17, 23), way = pick(state, 0, 7), crook = h * pick(state, 5, 8) / 100, t, k;
    int first = mesh->count;
    z = max_of(z, YAMI_OPEN_Z + r * 2 + 4);
    if (!TerrainMesh_BeginObject(mesh, x, z)) return 0;
    for (t = 0; t < 5; t++) {
        /* each ring off the trunk's line, the way turning by three
         * eighths a ring: a crooked, twisting rise */
        int w = (way + t * 3) & 7, off = t ? crook : 0;
        trunk[t] = (Ring){x + WAY[w][0] * off / 100, z + WAY[w][1] * off / 100, y - h * HEIGHT[t] / 100,
                          r * WIDTH[t] / 100};
    }
    trunk[0].y += 2;
    if (!column(mesh, state, trunk, 5, 4, 18, bark, 0)) return 0;
    for (k = 0; k < 3; k++) {
        const Ring *from = &trunk[k == 2 ? 2 : 3];
        int w = (way + 1 + k * 3) & 7, bent = (w + (pick(state, 0, 1) ? 1 : 7)) & 7;
        int reach = h * pick(state, 26, 40) / 100, rise = reach * pick(state, 30, 70) / 100;
        Ring limb[3];
        limb[0] = (Ring){from->x, from->z, from->y + h * 4 / 100, r * 50 / 100};
        limb[1] = (Ring){from->x + WAY[w][0] * reach * 55 / 10000, from->z + WAY[w][1] * reach * 55 / 10000,
                         from->y - rise * 45 / 100, r * 32 / 100};
        limb[2] = (Ring){limb[1].x + WAY[bent][0] * reach * 50 / 10000, limb[1].z + WAY[bent][1] * reach * 50 / 10000,
                         from->y - rise, 0};
        if (k == 2) limb[1] = limb[2];
        if (!column(mesh, state, limb, k == 2 ? 2 : 3, 3, 0, bark, 0)) return 0;
    }
    clear_of_board(mesh, first);
    return 1;
}

/* A crystal of `sides` faces, its foot at x, z, `h` tall and `r` round,
 * leaning by lean_x, lean_z at its point: a body of dark crystal and a
 * paler point. */
static int crystal(TerrainMesh *mesh, unsigned *state, int x, int z, int y, int h, int r, int lean_x, int lean_z,
                   int sides)
{
    const TerrainTexture picture[2] = {YAMI_TEX_CRYSTAL, YAMI_TEX_POINT};
    Ring ring[3];
    ring[0] = (Ring){x, z, y + 4, r};
    ring[1] = (Ring){x + lean_x * 76 / 100, z + lean_z * 76 / 100, y - h * 76 / 100, r * 92 / 100};
    ring[2] = (Ring){x + lean_x, z + lean_z, y - h, 0};
    return column(mesh, state, ring, 3, sides, 8, picture, 0);
}

/* A cluster of crystals: a tall one in the middle, `h`, and two smaller
 * ones at its foot leaning away from it. */
static int crystals(TerrainMesh *mesh, unsigned *state, int x, int z, int y, int h)
{
    int r = h * pick(state, 10, 13) / 100, way = pick(state, 0, 7), k, first = mesh->count;
    z = max_of(z, YAMI_OPEN_Z + r * 3 + 4);
    if (!TerrainMesh_BeginObject(mesh, x, z)) return 0;
    if (!crystal(mesh, state, x, z, y, h, r, pick(state, -h / 12, h / 12), pick(state, -h / 12, h / 12), 5)) {
        return 0;
    }
    for (k = 0; k < 2; k++) {
        int w = (way + k * 3 + pick(state, 0, 1)) & 7, hk = h * pick(state, 35, 62) / 100, rk = r * 70 / 100;
        int fx = x + WAY[w][0] * r * 12 / 1000, fz = z + WAY[w][1] * r * 12 / 1000;
        if (!crystal(mesh, state, fx, fz, y, hk, rk, WAY[w][0] * hk * 30 / 10000, WAY[w][1] * hk * 30 / 10000, 4)) {
            return 0;
        }
    }
    clear_of_board(mesh, first);
    return 1;
}

static int stone(TerrainMesh *mesh, unsigned *state, int x, int z, int y)
{
    const TerrainTexture picture[1] = {YAMI_TEX_STONE};
    Ring ring[2];
    int r = pick(state, 14, 30), h = r * pick(state, 50, 90) / 100, first = mesh->count;
    if (!TerrainMesh_BeginObject(mesh, x, z)) return 0;
    ring[0] = (Ring){x, z, y + 2, r};
    ring[1] = (Ring){x + pick(state, -5, 5), z + pick(state, -5, 5), y - h, r * pick(state, 35, 60) / 100};
    if (!column(mesh, state, ring, 2, pick(state, 4, 5), 28, picture, 1)) return 0;
    clear_of_board(mesh, first);
    return 1;
}

/* On the mat: a small violet shard, lower than a card. */
static int shard(TerrainMesh *mesh, unsigned *state, int x, int z)
{
    int r = pick(state, 4, 7), h = pick(state, 8, YAMI_SHARD_MAX_HEIGHT), first = mesh->count;
    if (!TerrainMesh_BeginObject(mesh, x, z)) return 0;
    if (!TerrainMesh_Prism(mesh, x, z, 4, r, 0, 0, -h, pick(state, 0, 4095), YAMI_TEX_SHARD, 0)) return 0;
    clear_of_cards(mesh, first);
    return 1;
}

int Yami_Build(TerrainMesh *mesh, unsigned seed, int ground_y)
{
    unsigned state = seed ? seed * 2654435761u : 1u;
    int start = mesh->count, objects = mesh->objects, side, i, x, z;

    /* Ground: black-violet, none under the mat (which is drawn over it
     * anyway). */
    TerrainMesh_EndObject(mesh);
    if (!TerrainMesh_Ground(mesh, -750, -750, 750, 750, ground_y, 250, YAMI_TEX_GLOOM, BOARD_MAT_HALF_X,
                            BOARD_MAT_HALF_Z) ||
        !TerrainMesh_Ground(mesh, -2250, -2250, 2250, 2250, ground_y, 750, YAMI_TEX_GLOOM, 750, 750)) {
        goto full;
    }

    /* Down each side, trees and crystals by turns in a near row and a
     * farther one, from level with the player's end to well past the
     * opponent's... */
    for (side = -1; side <= 1; side += 2) {
        for (i = 0, z = -170; z <= 650; z += 205, i++) {
            x = side * pick(&state, 290, 350);
            if (i & 1 ? !crystals(mesh, &state, x, z + pick(&state, -25, 25), ground_y, pick(&state, 150, 250))
                      : !dead_tree(mesh, &state, x, z + pick(&state, -25, 25), ground_y, pick(&state, 170, 250))) {
                goto full;
            }
        }
        for (i = 0, z = 60; z <= 650; z += 340, i++) {
            x = side * pick(&state, 490, 620);
            if (i & 1 ? !dead_tree(mesh, &state, x, z + pick(&state, -40, 40), ground_y, pick(&state, 200, 280))
                      : !crystals(mesh, &state, x, z + pick(&state, -40, 40), ground_y, pick(&state, 190, 280))) {
                goto full;
            }
        }
    }
    /* ...and beyond the opponent's end, a great cluster between two trees. */
    if (!crystals(mesh, &state, pick(&state, -40, 40), pick(&state, 470, 540), ground_y, pick(&state, 240, 285)) ||
        !dead_tree(mesh, &state, -pick(&state, 160, 220), pick(&state, 330, 420), ground_y, pick(&state, 170, 230)) ||
        !dead_tree(mesh, &state, pick(&state, 160, 220), pick(&state, 330, 420), ground_y, pick(&state, 170, 230))) {
        goto full;
    }

    /* Black stones between, beside the board and beyond its far end. */
    for (i = 0; i < 6; i++) {
        side = i & 1 ? 1 : -1;
        if (i < 4) {
            x = side * pick(&state, 230, 600);
            z = pick(&state, -190, 650);
        } else {
            x = side * pick(&state, 40, 220);
            z = pick(&state, 340, 470);
        }
        if (!stone(mesh, &state, x, z, ground_y)) goto full;
    }
    TerrainMesh_EndObject(mesh);

    /* On the mat: the band between the two sides, where the mat is flat
     * (BOARD_FLAT_HALF_X): its rail, beyond, slopes down. */
    for (x = -140; x <= 140; x += 70) {
        if (!shard(mesh, &state, x + pick(&state, -20, 20), pick(&state, -BAND_Z + 10, -12)) ||
            !shard(mesh, &state, x + pick(&state, -20, 20), pick(&state, 12, BAND_Z - 10))) {
            goto full;
        }
    }
    TerrainMesh_EndObject(mesh);
    return mesh->count - start;

full:
    mesh->count = start;
    mesh->objects = objects;
    TerrainMesh_EndObject(mesh);
    return 0;
}
