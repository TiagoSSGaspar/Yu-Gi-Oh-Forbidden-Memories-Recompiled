/* Host test of umi.c:
 * cc -std=c99 -Wall -Wextra -Werror -I mods/3d-fields mods/3d-fields/terrain_mesh.c mods/3d-fields/board.c \
 *    mods/3d-fields/umi.c mods/3d-fields/tests/test_umi.c -o tmp/fields3d/test_umi && tmp/fields3d/test_umi */
#include "umi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static int same(const unsigned char uv[2], TerrainTexture t)
{
    return uv[0] == t.u && uv[1] == t.v;
}

/* 1 when the quad shows one of the page's pictures whole. */
static int on_page(const TerrainQuad *q)
{
    static const TerrainTexture all[] = {UMI_TEX_WATER, UMI_TEX_FAR,  UMI_TEX_FOAM, UMI_TEX_WET,   UMI_TEX_CRAG,
                                         UMI_TEX_ROCK,  UMI_TEX_TURF, UMI_TEX_SAND, UMI_TEX_CLIFF, UMI_TEX_PINE};
    size_t i;
    for (i = 0; i < sizeof(all) / sizeof(all[0]); i++) {
        if (same(q->uv[0], all[i]) && q->uv[3][0] == all[i].u + all[i].w - 1 &&
            q->uv[3][1] == all[i].v + all[i].h - 1) {
            return 1;
        }
    }
    return 0;
}

/* Every rule a sea keeps, whatever its seed: quads on the page, the water
 * flat, nothing on the mat, near the board or at the player's end, every
 * foot in the water ringed with surf, stacks and cliffs standing tall. Built
 * with the water at 64. */
static void check_sea(const TerrainMesh *m)
{
    static unsigned char tall[TERRAIN_MAX_OBJECTS + 1], surf[TERRAIN_MAX_OBJECTS + 1];
    int i, j, k, stacks = 0, ringed = 0;

    memset(tall, 0, sizeof(tall));
    memset(surf, 0, sizeof(surf));
    CHECK(m->count > 0 && m->count <= UMI_MAX_QUADS);
    for (i = 0; i < m->count; i++) {
        const TerrainQuad *q = &m->quads[i];
        CHECK(on_page(q));
        for (j = 0; j < 4; j++) {
            if (q->object == 0) {
                /* The water: flat at its height, all of it water. */
                CHECK(q->layer == TERRAIN_GROUND);
                CHECK(q->p[j].y == 64);
                CHECK(same(q->uv[0], UMI_TEX_WATER) || same(q->uv[0], UMI_TEX_FAR));
                continue;
            }
            CHECK(q->layer == TERRAIN_OBJECT);
            /* Nothing on the mat: everything stands in the water, well clear
             * of the board and of the camera's end, inside the sea's edge. */
            CHECK(q->p[j].y <= 64);
            CHECK(q->p[j].z >= UMI_OPEN_Z);
            CHECK(abs(q->p[j].x) >= BOARD_MAT_HALF_X + UMI_CLEAR || abs(q->p[j].z) >= BOARD_MAT_HALF_Z + UMI_CLEAR);
            CHECK(abs(q->p[j].x) <= 2250 && abs(q->p[j].z) <= 2250);
            if (q->p[j].y < 64 - 150) tall[q->object] = 1;
        }
        if (q->object && same(q->uv[0], UMI_TEX_FOAM)) surf[q->object] = 1;
    }
    for (k = 1; k <= m->objects; k++) {
        stacks += tall[k];
        ringed += surf[k];
    }
    /* Sea stacks and cliffs, and every foot in the water ringed with surf. */
    CHECK(stacks >= 8);
    CHECK(ringed == m->objects);
}

int main(void)
{
    static TerrainQuad a[2048], b[2048];
    static TerrainMesh ma, mb;
    int made, k;

    TerrainMesh_Init(&ma, a, 2048);
    made = Umi_Build(&ma, 1, 64);
    CHECK(made > 0 && made == ma.count);
    printf("umi: %d quads, %d objects\n", made, ma.objects);
    check_sea(&ma);

    /* Repeatable, and the seed matters. */
    TerrainMesh_Init(&mb, b, 2048);
    CHECK(Umi_Build(&mb, 1, 64) == made);
    CHECK(memcmp(a, b, sizeof(TerrainQuad) * (size_t)made) == 0);
    TerrainMesh_Init(&mb, b, 2048);
    Umi_Build(&mb, 2, 64);
    CHECK(mb.count != made || memcmp(a, b, sizeof(TerrainQuad) * (size_t)made) != 0);

    /* Every seed keeps the rules. */
    for (k = 1; k <= 200; k++) {
        TerrainMesh_Init(&mb, b, 2048);
        CHECK(Umi_Build(&mb, (unsigned)k, 64) == mb.count);
        check_sea(&mb);
    }

    /* Too little room: 0, and nothing kept. */
    TerrainMesh_Init(&mb, b, 100);
    CHECK(Umi_Build(&mb, 1, 64) == 0);
    CHECK(mb.count == 0);

    printf("%d failures\n", failures);
    return failures != 0;
}
