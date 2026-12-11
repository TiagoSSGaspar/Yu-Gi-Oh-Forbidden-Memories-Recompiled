/* The Mountain (mountain.h). Everything is placed from one seeded sequence,
 * so a seed is a mountain. Jagged peaks stand off the mat down each side,
 * a foothill nearest the player's end, a second row of bigger ones behind
 * them and three beyond the opponent's end; a range of great peaks rings
 * the far half of the horizon. Boulders and small pines stand at their
 * feet. The player's end is left open, because the duel's own camera sits
 * above it. On the mat only pebbles and rock shards, in the free band
 * between the two sides, lower than a card, none over one and none on the
 * mat's sloping rail.
 *
 * A peak is a column: a frustum from one ring to the next, each ring with
 * its own middle, height and radius, so it narrows, wanders and stands
 * rough as it rises. TerrainMesh_Prism makes each piece round one middle;
 * column() then moves the piece's top corners onto the next ring's middle
 * and pushes every corner in or out, the same way for the piece above, so
 * the pieces still meet. A piece keeps the shade of the upright one. */
#include "mountain.h"
#include <stdlib.h>

#define MAX_RINGS 6
#define MAX_SIDES 8
#define CLEAR 4        /* how far off the mat everything standing round it keeps */
#define BAND_Z 52      /* things on the mat keep within |z| < this: the band between the two sides */
#define SNOW_LINE 220  /* a peak this tall has snow on it */

typedef struct {
    int x, z, y, r;
} Ring;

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
 * MOUNTAIN_OPEN_Z. 1 when it stays. */
static int clear_of_board(TerrainMesh *mesh, int first)
{
    int i, j;
    for (i = first; i < mesh->count; i++) {
        for (j = 0; j < 4; j++) {
            const TerrainPoint *p = &mesh->quads[i].p[j];
            if (p->z < MOUNTAIN_OPEN_Z ||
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

/* A peak `h` tall on a foot `r` round: four pieces narrowing to a point,
 * its middle wandering as it rises and every corner rough, so its ridges
 * are jagged. A tall one is rock under snow higher up and snow on top. 1
 * placed or left out, 0 when it does not fit. */
static int peak(TerrainMesh *mesh, unsigned *state, int x, int z, int y, int h, int r, int sides)
{
    static const unsigned char HEIGHT[5] = {0, 30, 56, 80, 100};  /* percent of h, ring by ring */
    static const unsigned char WIDTH[5] = {100, 68, 42, 20, 0};   /* percent of r */
    TerrainTexture picture[4];
    Ring ring[5];
    int t, dx = 0, dz = 0, wander = r * 14 / 100, first = mesh->count;
    z = max_of(z, MOUNTAIN_OPEN_Z + r * 5 / 4 + 2);
    if (!TerrainMesh_BeginObject(mesh, x, z)) return 0;
    for (t = 0; t < 5; t++) {
        if (t) {
            dx += pick(state, -wander, wander);
            dz += pick(state, -wander, wander);
        }
        ring[t] = (Ring){x + dx, z + dz, y - h * HEIGHT[t] / 100, r * WIDTH[t] / 100};
        if (t > 0 && t < 4) {
            ring[t].y -= h * pick(state, -5, 5) / 100;
            ring[t].r += r * pick(state, -8, 8) / 100;
        }
    }
    picture[0] = picture[1] = MOUNTAIN_TEX_CLIFF;
    picture[2] = h >= SNOW_LINE ? MOUNTAIN_TEX_SNOWROCK : MOUNTAIN_TEX_CLIFF;
    picture[3] = h >= SNOW_LINE ? MOUNTAIN_TEX_SNOW : MOUNTAIN_TEX_CLIFF;
    if (!column(mesh, state, ring, 5, sides, 30, picture, 0)) return 0;
    clear_of_board(mesh, first);
    return 1;
}

/* One of the range on the horizon, broad and fogged: three pieces, rock,
 * rock under snow and snow. */
static int far_peak(TerrainMesh *mesh, unsigned *state, int x, int z, int y)
{
    TerrainTexture picture[3];
    Ring ring[4];
    int h = pick(state, 320, 420), r = pick(state, 300, 420), first = mesh->count;
    if (!TerrainMesh_BeginObject(mesh, x, z)) return 0;
    ring[0] = (Ring){x, z, y, r};
    ring[1] = (Ring){x + pick(state, -40, 40), z + pick(state, -40, 40), y - h * 40 / 100, r * 52 / 100};
    ring[2] = (Ring){ring[1].x + pick(state, -40, 40), ring[1].z + pick(state, -40, 40), y - h * 68 / 100,
                     r * 24 / 100};
    ring[3] = (Ring){ring[2].x + pick(state, -30, 30), ring[2].z + pick(state, -30, 30), y - h, 0};
    picture[0] = MOUNTAIN_TEX_CLIFF;
    picture[1] = MOUNTAIN_TEX_SNOWROCK;
    picture[2] = MOUNTAIN_TEX_SNOW;
    if (!column(mesh, state, ring, 4, 5, 22, picture, 0)) return 0;
    clear_of_board(mesh, first);
    return 1;
}

static int boulder(TerrainMesh *mesh, unsigned *state, int x, int z, int y)
{
    const TerrainTexture granite[1] = {MOUNTAIN_TEX_GRANITE};
    Ring ring[2];
    int r = pick(state, 14, 30), h = r * pick(state, 60, 100) / 100, first = mesh->count;
    if (!TerrainMesh_BeginObject(mesh, x, z)) return 0;
    ring[0] = (Ring){x, z, y + 2, r};
    ring[1] = (Ring){x + pick(state, -5, 5), z + pick(state, -5, 5), y - h, r * pick(state, 40, 65) / 100};
    if (!column(mesh, state, ring, 2, pick(state, 4, 5), 25, granite, 1)) return 0;
    clear_of_board(mesh, first);
    return 1;
}

/* A small mountain pine: a trunk and two tiers of needles. */
static int pine(TerrainMesh *mesh, unsigned *state, int x, int z, int y)
{
    int h = pick(state, 80, 130), r = pick(state, 22, 32), yaw = pick(state, 0, 4095), first = mesh->count;
    if (!TerrainMesh_BeginObject(mesh, x, z)) return 0;
    if (!TerrainMesh_Prism(mesh, x, z, 3, 5, 4, y, y - h * 30 / 100, yaw, MOUNTAIN_TEX_BARK, 0) ||
        !TerrainMesh_Prism(mesh, x, z, 4, r, 0, y - h * 20 / 100, y - h * 70 / 100, yaw, MOUNTAIN_TEX_PINE, 0) ||
        !TerrainMesh_Prism(mesh, x, z, 4, r * 70 / 100, 0, y - h * 50 / 100, y - h, yaw + 512, MOUNTAIN_TEX_PINE,
                           0)) {
        return 0;
    }
    clear_of_board(mesh, first);
    return 1;
}

/* On the mat: a pebble or a shard of rock, lower than a card. */
static int low_thing(TerrainMesh *mesh, unsigned *state, int x, int z)
{
    int yaw = pick(state, 0, 4095), first = mesh->count, made;
    if (!TerrainMesh_BeginObject(mesh, x, z)) return 0;
    if (pick(state, 0, 1)) {
        int r = pick(state, 6, 10), h = pick(state, 4, 8);
        made = TerrainMesh_Prism(mesh, x, z, 4, r, r * 60 / 100, 0, -h, yaw, MOUNTAIN_TEX_GRANITE, 1);
    } else {
        int r = pick(state, 5, 8), h = pick(state, 9, MOUNTAIN_SHARD_MAX_HEIGHT);
        made = TerrainMesh_Prism(mesh, x, z, 3, r, 0, 0, -h, yaw, MOUNTAIN_TEX_CLIFF, 0);
    }
    if (!made) return 0;
    clear_of_cards(mesh, first);
    return 1;
}

int Mountain_Build(TerrainMesh *mesh, unsigned seed, int ground_y)
{
    /* The near ring down each side, from the foothill by the player's end. */
    static const short SIDE_Z[4] = {-90, 130, 350, 580};
    /* The middle ring: two down each side and three behind the far end. */
    static const short MIDDLE[7][2] = {{-720, 80}, {-760, 520}, {720, 80}, {760, 520}, {-520, 950}, {20, 1060},
                                       {560, 960}};
    /* The range on the horizon, round the far half of it. */
    static const short FAR[6][2] = {{-1750, 300}, {-1450, 1100}, {-600, 1700}, {450, 1750}, {1350, 1200},
                                    {1750, 350}};
    unsigned state = seed ? seed * 2654435761u : 1u;
    int start = mesh->count, objects = mesh->objects, side, i, x, z;

    /* Ground: scree, none under the mat (which is drawn over it anyway). */
    TerrainMesh_EndObject(mesh);
    if (!TerrainMesh_Ground(mesh, -750, -750, 750, 750, ground_y, 250, MOUNTAIN_TEX_SCREE, BOARD_MAT_HALF_X,
                            BOARD_MAT_HALF_Z) ||
        !TerrainMesh_Ground(mesh, -2250, -2250, 2250, 2250, ground_y, 750, MOUNTAIN_TEX_SCREE, 750, 750)) {
        goto full;
    }

    /* Peaks, none much taller than the camera stands above the ground, so
     * the duel's views show their summits against the sky: a near ring down
     * each side and beyond the opponent's end... */
    for (side = -1; side <= 1; side += 2) {
        for (i = 0; i < 4; i++) {
            int r = i ? pick(&state, 95, 130) : pick(&state, 70, 90);
            int h = i ? pick(&state, 200, 285) : pick(&state, 140, 190);
            x = side * (pick(&state, 250, 290) + r * 5 / 4);
            if (!peak(mesh, &state, x, SIDE_Z[i] + pick(&state, -25, 25), ground_y, h, r, 5)) goto full;
        }
    }
    for (x = -280; x <= 280; x += 280) {
        if (!peak(mesh, &state, x + pick(&state, -30, 30), pick(&state, 440, 560), ground_y, pick(&state, 190, 280),
                  pick(&state, 100, 135), 5)) {
            goto full;
        }
    }
    /* ...broad ones farther out... */
    for (i = 0; i < 7; i++) {
        if (!peak(mesh, &state, MIDDLE[i][0] + pick(&state, -60, 60), MIDDLE[i][1] + pick(&state, -60, 60), ground_y,
                  pick(&state, 250, 300), pick(&state, 180, 250), 5)) {
            goto full;
        }
    }
    /* ...and the range on the horizon. */
    for (i = 0; i < 6; i++) {
        if (!far_peak(mesh, &state, FAR[i][0] + pick(&state, -100, 100), FAR[i][1] + pick(&state, -100, 100),
                      ground_y)) {
            goto full;
        }
    }

    /* Boulders and pines at their feet, beside the board and beyond its far
     * end. */
    for (i = 0; i < 7; i++) {
        side = i & 1 ? 1 : -1;
        if (i < 5) {
            x = side * pick(&state, 225, 300);
            z = pick(&state, -180, 640);
        } else {
            x = pick(&state, -200, 200);
            z = pick(&state, 260, 360);
        }
        if (!boulder(mesh, &state, x, z, ground_y)) goto full;
    }
    for (i = 0; i < 6; i++) {
        side = i & 1 ? 1 : -1;
        if (i < 4) {
            x = side * pick(&state, 235, 275);
            z = pick(&state, -120, 600);
        } else {
            x = side * pick(&state, 120, 200);
            z = pick(&state, 300, 380);
        }
        if (!pine(mesh, &state, x, z, ground_y)) goto full;
    }
    TerrainMesh_EndObject(mesh);

    /* On the mat: the band between the two sides, where the mat is flat
     * (BOARD_FLAT_HALF_X): its rail, beyond, slopes down. */
    for (x = -140; x <= 140; x += 70) {
        if (!low_thing(mesh, &state, x + pick(&state, -20, 20), pick(&state, -BAND_Z + 12, -14)) ||
            !low_thing(mesh, &state, x + pick(&state, -20, 20), pick(&state, 14, BAND_Z - 12))) {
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
