/* Host test of forest.c:
 * cc -std=c99 -Wall -Wextra -Werror -I mods/3d-fields mods/3d-fields/terrain_mesh.c mods/3d-fields/board.c mods/3d-fields/forest.c \
 *    mods/3d-fields/tests/test_forest.c -o tmp/fields3d/test_forest && tmp/fields3d/test_forest */
#include "forest.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static int on_mat(int x, int z)
{
    return abs(x) < BOARD_MAT_HALF_X && abs(z) < BOARD_MAT_HALF_Z;
}

int main(void)
{
    static TerrainQuad a[2048], b[2048];
    static TerrainMesh ma, mb;
    int made, i, k, on_mat_objects = 0, trees = 0;

    /* Zones: the middle of each is in, the gap between two columns is not. */
    CHECK(Board_InZone(-140, -95, 0));
    CHECK(Board_InZone(70, 161, 0));
    CHECK(Board_InZone(0 + BOARD_ZONE_HALF_X - 1, 95, 0));
    CHECK(!Board_InZone(35, 95, 0));
    CHECK(!Board_InZone(0, 0, 4));
    CHECK(!Board_InZone(300, 0, 4));

    TerrainMesh_Init(&ma, a, 2048);
    made = Forest_Build(&ma, 1, 0);
    CHECK(made > 0 && made == ma.count);
    CHECK(made <= FOREST_MAX_QUADS);
    printf("forest: %d quads, %d objects\n", made, ma.objects);

    for (k = 1; k <= ma.objects; k++) {
        CHECK(!Board_InZone(ma.ox[k], ma.oz[k], 4));
        if (on_mat(ma.ox[k], ma.oz[k])) {
            on_mat_objects++;
        } else {
            trees++;
        }
    }
    CHECK(on_mat_objects >= 8);
    CHECK(trees >= 20);

    for (i = 0; i < ma.count; i++) {
        const TerrainQuad *q = &ma.quads[i];
        int j;
        if (q->object == 0) {
            CHECK(q->layer == TERRAIN_GROUND);
            continue;
        }
        CHECK(q->layer == TERRAIN_OBJECT);
        if (!on_mat(ma.ox[q->object], ma.oz[q->object])) {
            continue;
        }
        /* On the mat: low, no corner over a card, and none on the rail. */
        for (j = 0; j < 4; j++) {
            CHECK(q->p[j].y >= -FOREST_TUFT_MAX_HEIGHT);
            CHECK(!Board_InZone(q->p[j].x, q->p[j].z, 0));
            CHECK(abs(q->p[j].x) < BOARD_FLAT_HALF_X);
        }
    }

    /* Repeatable, and the seed matters. */
    TerrainMesh_Init(&mb, b, 2048);
    CHECK(Forest_Build(&mb, 1, 0) == made);
    CHECK(memcmp(a, b, sizeof(TerrainQuad) * (size_t)made) == 0);
    TerrainMesh_Init(&mb, b, 2048);
    Forest_Build(&mb, 2, 0);
    CHECK(mb.count != made || memcmp(a, b, sizeof(TerrainQuad) * (size_t)made) != 0);

    /* Too little room: 0. */
    TerrainMesh_Init(&mb, b, 100);
    CHECK(Forest_Build(&mb, 1, 0) == 0);

    printf("%d failures\n", failures);
    return failures != 0;
}
