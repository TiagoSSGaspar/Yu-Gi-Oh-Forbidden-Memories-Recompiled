/* The Wasteland (wasteland.h). Everything is placed from one seeded
 * sequence, so a seed is a wasteland. Spires of banded sandstone stand off
 * the mat in a ragged double row down each side and a few beyond the
 * opponent's end, mesas on the horizon, boulders and dead shrubs between
 * them; the player's end is left open, because the duel's own camera sits
 * above it. On the mat only pebbles and dry tufts, in the free band between
 * the two sides, lower than a card, none over one and none on the mat's
 * sloping rail.
 *
 * The rock is built of columns: a frustum from one ring to the next, each
 * ring with its own middle, height and radius, so a spire narrows, leans and
 * stands rough. TerrainMesh_Prism makes each piece round one middle;
 * column() then moves the piece's top corners onto the next ring's middle
 * and pushes every corner in or out, the same way for the piece above, so
 * the pieces still meet. A piece keeps the shade of the upright one. */
#include "wasteland.h"
#include <stdlib.h>

#define MAX_RINGS 6
#define MAX_SIDES 8
#define CLEAR 4      /* how far off the mat everything standing round it keeps */
#define BAND_Z 52    /* things on the mat keep within |z| < this: the band between the two sides */
#define LAYERS 400   /* the height the sandstone's picture covers, its layers the same in every rock */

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

static int clampi(int v, int lo, int hi)
{
    return v < lo ? lo : v > hi ? hi : v;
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
 * radius and `cap`. With `span`, the sides show their
 * picture by height instead, its foot at ring 0 and its top `span` above:
 * the sandstone's layers run on from piece to piece, at the same heights
 * in every rock. 1, or 0 when it does not fit. */
static int column(TerrainMesh *mesh, unsigned *state, const Ring *ring, int n, int sides, int rough,
                  const TerrainTexture *picture, int cap, int span)
{
    int out[MAX_RINGS][MAX_SIDES], yaw = pick(state, 0, 4095), t, i, k;
    for (t = 0; t < n; t++) {
        for (i = 0; i < sides; i++) out[t][i] = 100 + pick(state, -rough, rough);
    }
    for (t = 0; t + 1 < n; t++) {
        const Ring *a = &ring[t], *b = &ring[t + 1];
        int last = t + 2 == n, first = mesh->count;
        TerrainTexture shown = picture[t];
        if (!TerrainMesh_Prism(mesh, a->x, a->z, sides, a->r, b->r, a->y, b->y, yaw, shown, last && cap)) {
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
            for (k = 0; span > 0 && k < 4; k++) {
                int up = (ring[0].y - q->p[k].y) * (shown.h - 1) / span;
                q->uv[k][1] = (unsigned char)(shown.v + shown.h - 1 - clampi(up, 0, shown.h - 1));
            }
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
 * WASTELAND_OPEN_Z. 1 when it stays. */
static int clear_of_board(TerrainMesh *mesh, int first)
{
    int i, j;
    for (i = first; i < mesh->count; i++) {
        for (j = 0; j < 4; j++) {
            const TerrainPoint *p = &mesh->quads[i].p[j];
            if (p->z < WASTELAND_OPEN_Z ||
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

/* A spire of banded sandstone, `h` tall on a foot `r` round, narrowing and
 * leaning a little as it rises: a hoodoo wears a slab of dark caprock, a
 * needle ends in a point. 1 placed or left out, 0 when it does not fit. */
static int spire(TerrainMesh *mesh, unsigned *state, int x, int z, int y, int h, int r, int sides)
{
    const TerrainTexture strata[3] = {WASTELAND_TEX_STRATA, WASTELAND_TEX_STRATA, WASTELAND_TEX_STRATA};
    Ring ring[4];
    int lean_x = pick(state, -h / 9, h / 9), lean_z = pick(state, -h / 9, h / 9), first = mesh->count;
    int hoodoo = pick(state, 0, 9) < 5, waist = pick(state, 46, 60);
    z = max_of(z, WASTELAND_OPEN_Z + r * 5 / 4 + 2);
    if (!TerrainMesh_BeginObject(mesh, x, z)) return 0;
    ring[0] = (Ring){x, z, y, r};
    ring[1] = (Ring){x + lean_x / 3, z + lean_z / 3, y - h * 30 / 100, r * waist / 100};
    if (hoodoo) {
        const TerrainTexture caprock[1] = {WASTELAND_TEX_CAPROCK};
        Ring slab[2];
        int top = y - h * 88 / 100, thick = h * 12 / 100;
        /* The slab starts inside the stem and flares out of it, so from
         * below it shows a closed underside. */
        ring[2] = (Ring){x + lean_x, z + lean_z, top, r * (waist - 12) / 100};
        slab[0] = (Ring){ring[2].x, ring[2].z, top + thick, r * (waist - 26) / 100};
        slab[1] = (Ring){ring[2].x + lean_x / 6, ring[2].z + lean_z / 6, top - thick, r * (waist + 14) / 100};
        if (!column(mesh, state, ring, 3, sides, 18, strata, 0, LAYERS) ||
            !column(mesh, state, slab, 2, sides, 12, caprock, 1, 0)) {
            return 0;
        }
    } else {
        ring[2] = (Ring){x + lean_x * 3 / 4, z + lean_z * 3 / 4, y - h * 72 / 100, r * (waist - 22) / 100};
        ring[3] = (Ring){x + lean_x, z + lean_z, y - h, 0};
        if (!column(mesh, state, ring, 4, sides, 20, strata, 0, LAYERS)) return 0;
    }
    clear_of_board(mesh, first);
    return 1;
}

/* A mesa on the horizon: a skirt of fallen rock round its foot, a cliff of
 * banded sandstone and a flat top. */
static int mesa(TerrainMesh *mesh, unsigned *state, int x, int z, int y)
{
    const TerrainTexture picture[2] = {WASTELAND_TEX_ROCK, WASTELAND_TEX_STRATA};
    Ring ring[3];
    int h = pick(state, 220, 400), r = pick(state, 170, 300), first = mesh->count;
    if (!TerrainMesh_BeginObject(mesh, x, z)) return 0;
    ring[0] = (Ring){x, z, y, r * 130 / 100};
    ring[1] = (Ring){x, z, y - h * 22 / 100, r * 104 / 100};
    ring[2] = (Ring){x + pick(state, -12, 12), z + pick(state, -12, 12), y - h, r * pick(state, 84, 94) / 100};
    if (!column(mesh, state, ring, 3, 7, 16, picture, 1, LAYERS)) return 0;
    clear_of_board(mesh, first);
    return 1;
}

static int boulder(TerrainMesh *mesh, unsigned *state, int x, int z, int y)
{
    const TerrainTexture rock[1] = {WASTELAND_TEX_ROCK};
    Ring ring[2];
    int r = pick(state, 16, 34), h = r * pick(state, 60, 110) / 100, first = mesh->count;
    if (!TerrainMesh_BeginObject(mesh, x, z)) return 0;
    ring[0] = (Ring){x, z, y + 2, r};
    ring[1] = (Ring){x + pick(state, -5, 5), z + pick(state, -5, 5), y - h, r * pick(state, 45, 70) / 100};
    if (!column(mesh, state, ring, 2, pick(state, 4, 5), 25, rock, 1, 0)) return 0;
    clear_of_board(mesh, first);
    return 1;
}

/* A dead shrub: three bare sticks of bleached wood splaying out of one root,
 * the first crooked. */
static int shrub(TerrainMesh *mesh, unsigned *state, int x, int z, int y)
{
    const TerrainTexture wood[2] = {WASTELAND_TEX_WOOD, WASTELAND_TEX_WOOD};
    int way = pick(state, 0, 7), k, first = mesh->count;
    if (!TerrainMesh_BeginObject(mesh, x, z)) return 0;
    for (k = 0; k < 3; k++) {
        Ring stick[3];
        int h = pick(state, 30, 52), lean = pick(state, 12, 26), w = (way + k * 3) & 7;
        int dx = WAY[w][0] * lean / 100, dz = WAY[w][1] * lean / 100;
        stick[0] = (Ring){x, z, y + 2, 4};
        stick[1] = (Ring){x + dx / 3 + pick(state, -6, 6), z + dz / 3 + pick(state, -6, 6), y - h * 55 / 100, 2};
        stick[2] = (Ring){x + dx, z + dz, y - h, 0};
        if (k > 0) stick[1] = stick[2];
        if (!column(mesh, state, stick, k ? 2 : 3, 3, 0, wood, 0, 0)) return 0;
    }
    clear_of_board(mesh, first);
    return 1;
}

/* On the mat: a pebble or a dry tuft, lower than a card. */
static int low_thing(TerrainMesh *mesh, unsigned *state, int x, int z)
{
    int yaw = pick(state, 0, 4095), first = mesh->count, made;
    if (!TerrainMesh_BeginObject(mesh, x, z)) return 0;
    if (pick(state, 0, 2) < 2) {
        int r = pick(state, 6, 10), h = pick(state, 4, 8);
        made = TerrainMesh_Prism(mesh, x, z, 4, r, r * 60 / 100, 0, -h, yaw, WASTELAND_TEX_ROCK, 1);
    } else {
        int r = pick(state, 5, 7), h = pick(state, 9, WASTELAND_TUFT_MAX_HEIGHT);
        made = TerrainMesh_Prism(mesh, x, z, 3, r, 0, 0, -h, yaw, WASTELAND_TEX_STRAW, 0);
    }
    if (!made) return 0;
    clear_of_cards(mesh, first);
    return 1;
}

int Wasteland_Build(TerrainMesh *mesh, unsigned seed, int ground_y)
{
    /* The mesas, round the far half of the horizon. */
    static const short MESA[5][2] = {{-1150, 650}, {-700, 1150}, {60, 1350}, {760, 1100}, {1200, 620}};
    unsigned state = seed ? seed * 2654435761u : 1u;
    int start = mesh->count, objects = mesh->objects, side, row, i, x, z;

    /* Ground: cracked clay near the board, dusty flats out to the horizon,
     * none under the mat (which is drawn over them anyway). */
    TerrainMesh_EndObject(mesh);
    if (!TerrainMesh_Ground(mesh, -750, -750, 750, 750, ground_y, 250, WASTELAND_TEX_EARTH, BOARD_MAT_HALF_X,
                            BOARD_MAT_HALF_Z) ||
        !TerrainMesh_Ground(mesh, -2250, -2250, 2250, 2250, ground_y, 750, WASTELAND_TEX_FLATS, 750, 750)) {
        goto full;
    }

    /* Spires: a near row and a farther one down each side, from level with
     * the player's end to well past the opponent's... */
    for (side = -1; side <= 1; side += 2) {
        for (row = 0; row < 2; row++) {
            for (z = row ? -60 : -170; z <= 700; z += row ? 260 : 210) {
                int h = row ? pick(&state, 200, 380) : pick(&state, 130, 290);
                int r = row ? pick(&state, 55, 78) : pick(&state, 44, 60);
                x = side * (row ? pick(&state, 470, 620) : pick(&state, 300, 350));
                if (!spire(mesh, &state, x, z + pick(&state, -25, 25), ground_y, h, r, row ? 4 : 5)) goto full;
            }
        }
    }
    /* ...a few beyond the opponent's end... */
    for (x = -230; x <= 230; x += 230) {
        if (!spire(mesh, &state, x + pick(&state, -40, 40), pick(&state, 400, 560), ground_y, pick(&state, 160, 280),
                   pick(&state, 45, 60), 5)) {
            goto full;
        }
    }
    /* ...and mesas on the horizon. */
    for (i = 0; i < 5; i++) {
        if (!mesa(mesh, &state, MESA[i][0] + pick(&state, -80, 80), MESA[i][1] + pick(&state, -80, 80), ground_y)) {
            goto full;
        }
    }

    /* Boulders and dead shrubs between, beside the board and beyond its far
     * end. */
    for (i = 0; i < 10; i++) {
        side = i & 1 ? 1 : -1;
        if (i < 8) {
            x = side * pick(&state, 235, 640);
            z = pick(&state, -190, 680);
        } else {
            x = pick(&state, -220, 220);
            z = pick(&state, 330, 460);
        }
        if (!boulder(mesh, &state, x, z, ground_y)) goto full;
    }
    for (i = 0; i < 5; i++) {
        side = i & 1 ? 1 : -1;
        if (i < 4) {
            x = side * pick(&state, 240, 560);
            z = pick(&state, -200, 600);
        } else {
            x = pick(&state, -190, 190);
            z = pick(&state, 290, 380);
        }
        if (!shrub(mesh, &state, x, z, ground_y)) goto full;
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
