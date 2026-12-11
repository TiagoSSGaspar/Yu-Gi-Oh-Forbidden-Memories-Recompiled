/* Host test of wasteland.c (tools/pc/test_fields_3d.py builds it with the
 * mod's other host C):
 * cc -std=c99 -Wall -Wextra -Werror -I mods/3d-fields mods/3d-fields/terrain_mesh.c mods/3d-fields/board.c \
 *    mods/3d-fields/wasteland.c mods/3d-fields/tests/test_wasteland.c -o tmp/fields3d/test_wasteland && \
 *    tmp/fields3d/test_wasteland */
#include "wasteland.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static int on_mat(int x, int z)
{
    return abs(x) < BOARD_MAT_HALF_X && abs(z) < BOARD_MAT_HALF_Z;
}

/* Every rule a scenery keeps, for one seed and ground; the number of tall
 * things (reaching 150 above the ground) into *tall_out. */
static void check_rules(const TerrainMesh *m, int ground_y, int *tall_out, int *on_mat_out)
{
    static unsigned char tall[TERRAIN_MAX_OBJECTS + 1];
    int i, j, k;
    memset(tall, 0, sizeof(tall));
    for (i = 0; i < m->count; i++) {
        const TerrainQuad *q = &m->quads[i];
        if (q->object == 0) {
            /* The ground: flat at its height, none under the mat's middle. */
            CHECK(q->layer == TERRAIN_GROUND);
            for (j = 0; j < 4; j++) CHECK(q->p[j].y == ground_y);
            continue;
        }
        CHECK(q->layer == TERRAIN_OBJECT);
        CHECK(q->object <= m->objects);
        for (j = 0; j < 4; j++) {
            const TerrainPoint *p = &q->p[j];
            CHECK(p->z >= WASTELAND_OPEN_Z);
            if (on_mat(m->ox[q->object], m->oz[q->object])) {
                /* On the mat: low, in the band between the sides, no corner
                 * over a card and none on the rail. */
                CHECK(p->y <= 0 && p->y >= -WASTELAND_TUFT_MAX_HEIGHT);
                CHECK(abs(p->z) < 63);
                CHECK(!Board_InZone(p->x, p->z, 0));
                CHECK(abs(p->x) < BOARD_FLAT_HALF_X);
            } else {
                /* Round the board: standing on the ground, off the mat. */
                CHECK(p->y <= ground_y + 4);
                CHECK(abs(p->x) >= BOARD_MAT_HALF_X || abs(p->z) >= BOARD_MAT_HALF_Z);
                if (p->y < ground_y - 150) tall[q->object] = 1;
            }
        }
    }
    *tall_out = 0;
    *on_mat_out = 0;
    for (k = 1; k <= m->objects; k++) {
        *tall_out += tall[k];
        *on_mat_out += on_mat(m->ox[k], m->oz[k]);
    }
}

int main(void)
{
    static TerrainQuad a[2048], b[2048];
    static TerrainMesh ma, mb;
    int made, tall, mat_things, seed, ground;

    TerrainMesh_Init(&ma, a, 2048);
    made = Wasteland_Build(&ma, 1, 64);
    CHECK(made > 0 && made == ma.count);
    CHECK(made <= WASTELAND_MAX_QUADS);
    printf("wasteland: %d quads, %d objects\n", made, ma.objects);
    check_rules(&ma, 64, &tall, &mat_things);
    CHECK(tall >= 12);
    CHECK(mat_things >= 4);

    /* The rules hold for any seed and ground. */
    for (seed = 1; seed <= 200; seed++) {
        for (ground = 0; ground <= 64; ground += 64) {
            TerrainMesh_Init(&mb, b, 2048);
            CHECK(Wasteland_Build(&mb, (unsigned)seed, ground) > 0);
            CHECK(mb.count <= WASTELAND_MAX_QUADS);
            check_rules(&mb, ground, &tall, &mat_things);
            CHECK(tall >= 10);
        }
    }

    /* Repeatable, and the seed matters. */
    TerrainMesh_Init(&mb, b, 2048);
    CHECK(Wasteland_Build(&mb, 1, 64) == made);
    CHECK(memcmp(a, b, sizeof(TerrainQuad) * (size_t)made) == 0);
    TerrainMesh_Init(&mb, b, 2048);
    Wasteland_Build(&mb, 2, 64);
    CHECK(mb.count != made || memcmp(a, b, sizeof(TerrainQuad) * (size_t)made) != 0);

    /* Too little room: 0, and the mesh as it was. */
    TerrainMesh_Init(&mb, b, 300);
    CHECK(Wasteland_Build(&mb, 1, 64) == 0);
    CHECK(mb.count == 0 && mb.objects == 0);

    printf("%d failures\n", failures);
    return failures != 0;
}
