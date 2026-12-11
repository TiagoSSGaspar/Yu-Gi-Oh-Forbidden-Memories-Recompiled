/* Host test of arena.c:
 * cc -std=c99 -Wall -Wextra -Werror -I mods/3d-fields mods/3d-fields/terrain_mesh.c mods/3d-fields/board.c \
 *    mods/3d-fields/arena.c mods/3d-fields/tests/test_arena.c -o tmp/fields3d/test_arena && tmp/fields3d/test_arena */
#include "arena.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

int main(void)
{
    static TerrainQuad a[2048], b[2048];
    static TerrainMesh ma, mb;
    static unsigned char tall[TERRAIN_MAX_OBJECTS + 1];
    int made, i, j, pillars = 0;

    TerrainMesh_Init(&ma, a, 2048);
    made = Arena_Build(&ma, 1, 64);
    CHECK(made > 0 && made == ma.count);
    CHECK(made <= ARENA_MAX_QUADS);
    printf("arena: %d quads, %d objects\n", made, ma.objects);

    for (i = 0; i < ma.count; i++) {
        const TerrainQuad *q = &ma.quads[i];
        for (j = 0; j < 4; j++) {
            if (q->object == 0) {
                /* The paving: flat at the ground's height. */
                CHECK(q->layer == TERRAIN_GROUND);
                CHECK(q->p[j].y == 64);
                continue;
            }
            CHECK(q->layer == TERRAIN_OBJECT);
            /* Off the mat, standing on the ground, and clear of the camera's end. */
            CHECK(abs(q->p[j].x) >= BOARD_MAT_HALF_X || abs(q->p[j].z) >= BOARD_MAT_HALF_Z);
            CHECK(q->p[j].y <= 64);
            CHECK(q->p[j].z >= ARENA_OPEN_Z);
            if (q->p[j].y < 64 - 200) tall[q->object] = 1;
        }
    }
    for (i = 1; i <= ma.objects; i++) pillars += tall[i];
    CHECK(pillars >= 10);

    /* Repeatable, and the seed matters. */
    TerrainMesh_Init(&mb, b, 2048);
    CHECK(Arena_Build(&mb, 1, 64) == made);
    CHECK(memcmp(a, b, sizeof(TerrainQuad) * (size_t)made) == 0);
    TerrainMesh_Init(&mb, b, 2048);
    Arena_Build(&mb, 2, 64);
    CHECK(mb.count != made || memcmp(a, b, sizeof(TerrainQuad) * (size_t)made) != 0);

    /* Too little room: 0. */
    TerrainMesh_Init(&mb, b, 100);
    CHECK(Arena_Build(&mb, 1, 64) == 0);

    printf("%d failures\n", failures);
    return failures != 0;
}
