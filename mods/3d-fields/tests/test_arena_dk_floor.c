/* The field's floor on the Duelist Kingdom table (arena_dk_floor.c): which piece of the game's floor each row
 * shows, the texels at each corner, which zone a point lies in, when a zone shows the floor, and which field's
 * floor the game has loaded. */
#include "../arena_dk_floor.h"
#include "../arena_dk_mesh.h"
#include <stdio.h>

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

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
    int r, c, right, far;
    for (r = 0; r < ARENA_DK_ROWS; r++) {
        const ArenaDkFloorPiece *p = ArenaDkFloor_Piece(r);
        for (c = 0; c < ARENA_DK_COLUMNS; c++) {
            unsigned char u[2][2], v[2][2];
            for (right = 0; right < 2; right++)
                for (far = 0; far < 2; far++) ArenaDkFloor_Uv(r, c, right, far, &u[right][far], &v[right][far]);
            for (right = 0; right < 2; right++)
                for (far = 0; far < 2; far++) CHECK(v[right][far] >= p->v && v[right][far] <= p->v + p->h - 1);
            /* the far edge reads the piece's top unless the row is turned round; left and right swap with it */
            CHECK(p->turned ? v[0][1] > v[0][0] : v[0][1] < v[0][0]);
            CHECK(p->turned ? u[1][0] < u[0][0] : u[1][0] > u[0][0]);
            CHECK(u[0][0] == u[0][1] && u[1][0] == u[1][1]);
        }
    }
}

static void test_columns_tile_the_piece(void)
{
    /* the row's five zones read the piece side by side: each one's right edge is the next one's left */
    int c;
    unsigned char u0, v0, u1, v1;
    for (c = 0; c + 1 < ARENA_DK_COLUMNS; c++) {
        ArenaDkFloor_Uv(2, c, 1, 0, &u0, &v0);
        ArenaDkFloor_Uv(2, c + 1, 0, 0, &u1, &v1);
        CHECK(u0 == u1);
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
    test_columns_tile_the_piece();
    test_zone_at();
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
