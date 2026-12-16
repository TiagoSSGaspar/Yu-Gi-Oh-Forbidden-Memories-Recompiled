/* The field's floor on the Duelist Kingdom table (arena_dk_floor.c): which piece of the game's floor each row
 * shows, the texels at each corner, which zone a point or a quad of the built table lies in, when a zone shows the
 * floor, and which field's floor the game has loaded. */
#include "../arena_dk.h"
#include "../arena_dk_floor.h"
#include "../arena_dk_mesh.h"
#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)
/* The texels one corner reads: row, column, at its +x edge, at its +z edge, the whole centre picture. */
#define CHECK_UV(row, column, right, far, whole, want_u, want_v) do { \
        unsigned char u_, v_; \
        ArenaDkFloor_Uv(row, column, right, far, whole, &u_, &v_); \
        if (u_ != (want_u) || v_ != (want_v)) { \
            printf("FAIL %s:%d: row %d column %d right %d far %d whole %d reads u %d v %d, not u %d v %d\n", \
                   __FILE__, __LINE__, row, column, right, far, whole, u_, v_, want_u, want_v); \
            failures++; \
        } \
    } while (0)

static void test_pieces(void)
{
    /* row: v, h, clut x, clut y, turned; the palettes are the column's rows 254 and 255, in VRAM from y 256 */
    static const int want[ARENA_DK_ROWS][5] = {
        {208, 46, 640, 511, 1}, {156, 52, 688, 510, 0}, {104, 52, 672, 510, 0}, {208, 46, 640, 511, 1},
        {208, 46, 640, 511, 0}, {52, 52, 656, 510, 0},  {0, 52, 640, 510, 0},   {208, 46, 640, 511, 0},
    };
    int r;
    for (r = 0; r < ARENA_DK_ROWS; r++) {
        const ArenaDkFloorPiece *p = ArenaDkFloor_Piece(r);
        CHECK(p->v == want[r][0] && p->h == want[r][1]);
        CHECK(p->clut_x == want[r][2] && p->clut_y == want[r][3]);
        CHECK(p->turned == want[r][4]);
    }
    CHECK(ArenaDkFloor_Piece(-1) == 0 && ArenaDkFloor_Piece(ARENA_DK_ROWS) == 0);
}

static void test_uv_stays_in_its_piece_and_turns_round(void)
{
    int r, c, right, far, whole;
    for (whole = 0; whole < 2; whole++) {
        for (r = 0; r < ARENA_DK_ROWS; r++) {
            const ArenaDkFloorPiece *p = ArenaDkFloor_Piece(r);
            int turned = p->turned && !whole;   /* the whole centre picture is never turned round */
            for (c = 0; c < ARENA_DK_COLUMNS; c++) {
                unsigned char u[2][2], v[2][2];
                for (right = 0; right < 2; right++)
                    for (far = 0; far < 2; far++)
                        ArenaDkFloor_Uv(r, c, right, far, whole, &u[right][far], &v[right][far]);
                for (right = 0; right < 2; right++)
                    for (far = 0; far < 2; far++) CHECK(v[right][far] >= p->v && v[right][far] <= p->v + p->h - 1);
                /* the far edge reads the piece's top unless the row is turned round; left and right swap with it */
                CHECK(turned ? v[0][1] > v[0][0] : v[0][1] < v[0][0]);
                CHECK(turned ? u[1][0] < u[0][0] : u[1][0] > u[0][0]);
                CHECK(u[0][0] == u[0][1] && u[1][0] == u[1][1]);
            }
        }
    }
}

/* The texels measured on the mat's own polygons: x -175..175 reads u 0..255, the far side the piece's top,
 * and the centre strip's near half turned round both ways. */
static void test_uv_measured(void)
{
    int c, right, far;
    CHECK_UV(2, 0, 0, 0, 0, 0, 155);      /* the player's monster row: left, near */
    CHECK_UV(2, 0, 1, 1, 0, 51, 104);     /* ...right, far */
    CHECK_UV(2, 4, 1, 0, 0, 255, 155);    /* ...its last zone's right edge */
    CHECK_UV(6, 0, 0, 1, 0, 0, 0);        /* the opponent's back row: far */
    CHECK_UV(6, 0, 0, 0, 0, 0, 51);       /* ...near */
    CHECK_UV(3, 0, 0, 0, 0, 255, 208);    /* the middle's near half, turned round: left reads the right end, near the top */
    CHECK_UV(3, 4, 1, 0, 0, 0, 208);      /* ...its last zone's right edge the left end */
    CHECK_UV(3, 0, 0, 1, 0, 255, 253);    /* ...its far edge, at the middle line, the strip's bottom */
    CHECK_UV(4, 0, 0, 0, 0, 0, 253);      /* the middle's far half: near, at the middle line, the strip's bottom too */
    CHECK_UV(4, 0, 0, 1, 0, 0, 208);      /* ...far, the top */
    for (c = 0; c < ARENA_DK_COLUMNS; c++) {
        for (right = 0; right < 2; right++) {
            for (far = 0; far < 2; far++) {
                unsigned char u0, v0, u1, v1;
                /* the ends show the centre strip as the middle row beside them does */
                ArenaDkFloor_Uv(0, c, right, far, 0, &u0, &v0);
                ArenaDkFloor_Uv(3, c, right, far, 0, &u1, &v1);
                CHECK(u0 == u1 && v0 == v1);
                ArenaDkFloor_Uv(7, c, right, far, 0, &u0, &v0);
                ArenaDkFloor_Uv(4, c, right, far, 0, &u1, &v1);
                CHECK(u0 == u1 && v0 == v1);
            }
        }
    }
}

/* A mod's field with "mirror": false: the mat reads its centre picture once across the middle (fields.c,
 * Fields_UnmirrorQuadUV), the far half the picture's top half, the near half its bottom half, neither turned. */
static void test_uv_whole_centre(void)
{
    int c, right, far;
    CHECK_UV(4, 0, 0, 1, 1, 0, 208);      /* the far half: left, far, the picture's top */
    CHECK_UV(4, 0, 1, 0, 1, 51, 230);     /* ...right, near, at the middle line, the top half's last row */
    CHECK_UV(3, 0, 0, 1, 1, 0, 231);      /* the near half: left, at the middle line, the bottom half's first row */
    CHECK_UV(3, 0, 0, 0, 1, 0, 253);      /* ...near, the picture's bottom */
    CHECK_UV(3, 4, 1, 0, 1, 255, 253);    /* ...its last zone's right edge, not turned round */
    CHECK_UV(2, 0, 0, 0, 1, 0, 155);      /* the other rows are as without it */
    CHECK_UV(2, 0, 1, 1, 1, 51, 104);
    CHECK_UV(6, 0, 0, 1, 1, 0, 0);
    for (c = 0; c < ARENA_DK_COLUMNS; c++) {
        for (right = 0; right < 2; right++) {
            for (far = 0; far < 2; far++) {
                unsigned char u0, v0, u1, v1;
                ArenaDkFloor_Uv(0, c, right, far, 1, &u0, &v0);
                ArenaDkFloor_Uv(3, c, right, far, 1, &u1, &v1);
                CHECK(u0 == u1 && v0 == v1);
                ArenaDkFloor_Uv(7, c, right, far, 1, &u0, &v0);
                ArenaDkFloor_Uv(4, c, right, far, 1, &u1, &v1);
                CHECK(u0 == u1 && v0 == v1);
            }
        }
    }
}

static void test_columns_tile_the_piece(void)
{
    /* every row's five zones read the piece side by side: each one's right edge is the next one's left, from one
     * end of the piece to the other, u growing with x, or falling on a row turned round */
    int r, c, far, whole;
    unsigned char u0, v0, u1, v1;
    for (whole = 0; whole < 2; whole++) {
        for (r = 0; r < ARENA_DK_ROWS; r++) {
            int turned = ArenaDkFloor_Piece(r)->turned && !whole;
            for (far = 0; far < 2; far++) {
                for (c = 0; c + 1 < ARENA_DK_COLUMNS; c++) {
                    ArenaDkFloor_Uv(r, c, 1, far, whole, &u0, &v0);
                    ArenaDkFloor_Uv(r, c + 1, 0, far, whole, &u1, &v1);
                    CHECK(u0 == u1 && v0 == v1);
                }
                ArenaDkFloor_Uv(r, 0, 0, far, whole, &u0, &v0);
                ArenaDkFloor_Uv(r, ARENA_DK_COLUMNS - 1, 1, far, whole, &u1, &v1);
                CHECK(turned ? (u0 == 255 && u1 == 0) : (u0 == 0 && u1 == 255));
            }
        }
    }
}

static void test_zone_at(void)
{
    int row, column;
    CHECK(ArenaDkFloor_ZoneAt(-140, -161, &row, &column) && row == 1 && column == 0);
    CHECK(ArenaDkFloor_ZoneAt(0, -95, &row, &column) && row == 2 && column == 2);
    CHECK(ArenaDkFloor_ZoneAt(140, 161, &row, &column) && row == 6 && column == 4);
    CHECK(ArenaDkFloor_ZoneAt(0, -230, &row, &column) && row == 0);
    CHECK(ArenaDkFloor_ZoneAt(0, 230, &row, &column) && row == 7);
    CHECK(!ArenaDkFloor_ZoneAt(190, 0, &row, &column));      /* the grid's border, beyond the outer columns */
    CHECK(!ArenaDkFloor_ZoneAt(0, 300, &row, &column));      /* past the table's end */
}

/* The zones of the table as the arena builds it (arena_dk.c), at the platform's top terrain.c uses and at another
 * height: each of the 40 exactly once, and nothing at the wrong height. */
static void test_zone_of_the_built_table(void)
{
    static TerrainQuad buf[ARENA_DK_MAX_QUADS];
    static TerrainMesh m;
    static const int grounds[2] = {0, 7};
    int g, i, r, c, row, column;
    for (g = 0; g < 2; g++) {
        int seen[ARENA_DK_ROWS][ARENA_DK_COLUMNS], zones = 0, elsewhere = 0;
        memset(seen, 0, sizeof(seen));
        TerrainMesh_Init(&m, buf, ARENA_DK_MAX_QUADS);
        CHECK(ArenaDk_Build(&m, grounds[g]) > 0);
        for (i = 0; i < m.count; i++) {
            if (ArenaDkFloor_ZoneOf(&m.quads[i], grounds[g], &row, &column)) {
                CHECK(row >= 0 && row < ARENA_DK_ROWS && column >= 0 && column < ARENA_DK_COLUMNS);
                if (row >= 0 && row < ARENA_DK_ROWS && column >= 0 && column < ARENA_DK_COLUMNS) seen[row][column]++;
                zones++;
            }
            elsewhere += ArenaDkFloor_ZoneOf(&m.quads[i], grounds[1 - g], &row, &column);   /* the other height */
        }
        CHECK(zones == ARENA_DK_ROWS * ARENA_DK_COLUMNS);
        CHECK(elsewhere == 0);
        for (r = 0; r < ARENA_DK_ROWS; r++)
            for (c = 0; c < ARENA_DK_COLUMNS; c++) CHECK(seen[r][c] == 1);
    }
}

static void test_zone_of_a_quad(void)
{
    TerrainQuad q;
    int j, row = -1, column = -1;
    static const short corners[4][2] = {{-35, -127}, {35, -127}, {-35, -63}, {35, -63}};   /* row 2, column 2 */
    memset(&q, 0, sizeof(q));
    for (j = 0; j < 4; j++) {
        q.p[j].x = corners[j][0];
        q.p[j].y = ARENA_DK_TABLE_Y;
        q.p[j].z = corners[j][1];
    }
    CHECK(ArenaDkFloor_ZoneOf(&q, 0, &row, &column) && row == 2 && column == 2);
    q.object = 3;                                            /* part of an object, not the table */
    CHECK(!ArenaDkFloor_ZoneOf(&q, 0, &row, &column));
    q.object = 0;
    q.p[3].y = ARENA_DK_TABLE_Y + 1;                         /* one corner off the zones' height */
    CHECK(!ArenaDkFloor_ZoneOf(&q, 0, &row, &column));
    q.p[3].y = ARENA_DK_TABLE_Y;
    for (j = 0; j < 4; j++) q.p[j].x = (short)(q.p[j].x + 200);   /* its middle on the grid's border */
    CHECK(!ArenaDkFloor_ZoneOf(&q, 0, &row, &column));
}

static void test_shows(void)
{
    CHECK(!ArenaDkFloor_Shows(0, 0, -1, 0));          /* the plain board keeps the table's own look */
    CHECK(ArenaDkFloor_Shows(1, 1, -1, 300));         /* the Forest, no switch running: every zone */
    CHECK(!ArenaDkFloor_Shows(1, 0, -1, 0));          /* the Forest shown, its floor not loaded yet */
    CHECK(ArenaDkFloor_Shows(5, 5, 200, 150));        /* inside the scan ring */
    CHECK(!ArenaDkFloor_Shows(5, 5, 200, 250));       /* outside it */
    CHECK(!ArenaDkFloor_Shows(5, 5, 0, 0));           /* a ring of no size covers nothing */
    CHECK(ArenaDkFloor_Shows(9, 9, -1, 0));           /* a mod's field shows its floor too */
}

static void test_state(void)
{
    ArenaDkFloorState s;
    int i;
    ArenaDkFloor_Start(&s, 0, 0);
    CHECK(s.floor == 0);
    ArenaDkFloor_Step(&s, 0, 0, 0);
    CHECK(s.floor == 0);
    /* a field card: the terrain changes first; a "loaded" already up is stale and does not count */
    ArenaDkFloor_Step(&s, 1, 1, 0);
    CHECK(s.floor == 0);
    ArenaDkFloor_Step(&s, 1, 0, 0);
    CHECK(s.floor == 0);
    ArenaDkFloor_Step(&s, 1, 1, 0);                   /* the transfer is done */
    CHECK(s.floor == 1);
    ArenaDkFloor_Step(&s, 1, 0, 0);
    CHECK(s.floor == 1);
    /* the field effect never says so: after ARENA_DK_FLOOR_WAIT frames the floor is taken as loaded */
    for (i = 0; i < ARENA_DK_FLOOR_WAIT; i++) ArenaDkFloor_Step(&s, 5, 0, 0);
    CHECK(s.floor == 5);
    /* a duel shown from scratch: its whole package is loaded */
    ArenaDkFloor_Start(&s, 3, 0);
    CHECK(s.floor == 3);
}

static void test_state_loaded_during_the_field_effect(void)
{
    /* the field effect has set the terrain but not read its floor into VRAM yet: nothing shows until it has */
    ArenaDkFloorState s;
    ArenaDkFloor_Start(&s, 1, 1);
    CHECK(!ArenaDkFloor_Shows(1, s.floor, -1, 0));
    ArenaDkFloor_Step(&s, 1, 0, 0);
    CHECK(!ArenaDkFloor_Shows(1, s.floor, -1, 0));
    ArenaDkFloor_Step(&s, 1, 0, 1);                   /* the floor being read */
    CHECK(!ArenaDkFloor_Shows(1, s.floor, -1, 0));
    ArenaDkFloor_Step(&s, 1, 1, 0);                   /* read */
    CHECK(s.floor == 1);
    CHECK(ArenaDkFloor_Shows(1, s.floor, -1, 0));
    ArenaDkFloor_Start(&s, 3, 0);
    CHECK(s.floor == 3);
}

static void test_state_read_while_the_old_scenery_sinks(void)
{
    /* a long sink: the old floor shows under the sinking scenery until the game starts reading the new floor over
     * it; from then on neither is whole in VRAM, so nothing shows until the read is done */
    ArenaDkFloorState s;
    ArenaDkFloor_Start(&s, 1, 0);
    ArenaDkFloor_Step(&s, 5, 0, 0);                   /* the Sea played: the Forest sinks */
    CHECK(s.floor == 1);
    CHECK(ArenaDkFloor_Shows(1, s.floor, 300, 0));
    ArenaDkFloor_Step(&s, 5, 0, 1);                   /* the Sea's floor read over the Forest's */
    CHECK(!ArenaDkFloor_Shows(1, s.floor, 300, 0) && !ArenaDkFloor_Shows(5, s.floor, 300, 0));
    ArenaDkFloor_Step(&s, 5, 0, 1);
    CHECK(!ArenaDkFloor_Shows(1, s.floor, 300, 0) && !ArenaDkFloor_Shows(5, s.floor, 300, 0));
    ArenaDkFloor_Step(&s, 5, 1, 0);                   /* read */
    CHECK(s.floor == 5);
    /* reading said with nothing waited for (another effect's bit): the floor stays */
    ArenaDkFloor_Step(&s, 5, 0, 1);
    CHECK(s.floor == 5);
}

int main(void)
{
    test_pieces();
    test_uv_stays_in_its_piece_and_turns_round();
    test_uv_measured();
    test_uv_whole_centre();
    test_columns_tile_the_piece();
    test_zone_at();
    test_zone_of_the_built_table();
    test_zone_of_a_quad();
    test_shows();
    test_state();
    test_state_loaded_during_the_field_effect();
    test_state_read_while_the_old_scenery_sinks();
    if (failures) {
        printf("test_arena_dk_floor: %d failures\n", failures);
        return 1;
    }
    puts("test_arena_dk_floor: OK");
    return 0;
}
