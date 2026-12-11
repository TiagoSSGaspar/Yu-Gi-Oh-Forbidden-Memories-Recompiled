/* Host test of sogen.c:
 * cc -std=c99 -Wall -Wextra -Werror -I mods/3d-fields mods/3d-fields/terrain_mesh.c mods/3d-fields/board.c \
 *    mods/3d-fields/sogen.c mods/3d-fields/tests/test_sogen.c -o tmp/fields3d/test_sogen && tmp/fields3d/test_sogen */
#include "sogen.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static int on_mat(int x, int z)
{
    return abs(x) < BOARD_MAT_HALF_X && abs(z) < BOARD_MAT_HALF_Z;
}

static int same(const unsigned char uv[2], TerrainTexture t)
{
    return uv[0] == t.u && uv[1] == t.v;
}

/* 1 when the quad shows one of the page's pictures whole. */
static int on_page(const TerrainQuad *q)
{
    static const TerrainTexture all[] = {SOGEN_TEX_MEADOW, SOGEN_TEX_FLOWERS, SOGEN_TEX_FAR,      SOGEN_TEX_HILL,
                                         SOGEN_TEX_TALL,   SOGEN_TEX_BLOOM,   SOGEN_TEX_CROWN,    SOGEN_TEX_BARK,
                                         SOGEN_TEX_FAR_HILL, SOGEN_TEX_STONE};
    size_t i;
    for (i = 0; i < sizeof(all) / sizeof(all[0]); i++) {
        if (same(q->uv[0], all[i]) && q->uv[3][0] == all[i].u + all[i].w - 1 &&
            q->uv[3][1] == all[i].v + all[i].h - 1) {
            return 1;
        }
    }
    return 0;
}

/* Every rule a meadow keeps, whatever its seed: quads on the page, the
 * ground flat, nothing over a card or on the rail, nothing near the board
 * off the mat or at the player's end, four lone trees, hills, a few flowers
 * on the mat. Built with the ground at 64. */
static void check_meadow(const TerrainMesh *m)
{
    static unsigned char tall[TERRAIN_MAX_OBJECTS + 1], hilly[TERRAIN_MAX_OBJECTS + 1];
    int i, j, k, on_mat_objects = 0, trees = 0, hills = 0, plain = 0, flowered = 0;

    memset(tall, 0, sizeof(tall));
    memset(hilly, 0, sizeof(hilly));
    CHECK(m->count > 0 && m->count <= SOGEN_MAX_QUADS);
    for (i = 0; i < m->count; i++) {
        const TerrainQuad *q = &m->quads[i];
        CHECK(on_page(q));
        if (q->object == 0) {
            /* The ground: flat at its height, plain grass or flowered near by. */
            CHECK(q->layer == TERRAIN_GROUND);
            for (j = 0; j < 4; j++) CHECK(q->p[j].y == 64);
            plain += same(q->uv[0], SOGEN_TEX_MEADOW);
            flowered += same(q->uv[0], SOGEN_TEX_FLOWERS);
            continue;
        }
        CHECK(q->layer == TERRAIN_OBJECT);
        if (same(q->uv[0], SOGEN_TEX_CROWN)) tall[q->object] = 1;
        if (same(q->uv[0], SOGEN_TEX_HILL) || same(q->uv[0], SOGEN_TEX_FAR_HILL)) hilly[q->object] = 1;
        for (j = 0; j < 4; j++) {
            if (on_mat(m->ox[q->object], m->oz[q->object])) {
                /* On the mat: low, no corner over a card, and none on the rail. */
                CHECK(q->p[j].y >= -SOGEN_TUFT_MAX_HEIGHT && q->p[j].y <= 0);
                CHECK(!Board_InZone(q->p[j].x, q->p[j].z, 0));
                CHECK(abs(q->p[j].x) < BOARD_FLAT_HALF_X);
                CHECK(abs(q->p[j].z) < 63);
            } else {
                /* Off the mat, standing on the ground, well clear of the board
                 * and of the camera's end, and on the ground's own tiles. */
                CHECK(q->p[j].y <= 64);
                CHECK(q->p[j].z >= SOGEN_OPEN_Z);
                CHECK(abs(q->p[j].x) >= BOARD_MAT_HALF_X + SOGEN_CLEAR ||
                      abs(q->p[j].z) >= BOARD_MAT_HALF_Z + SOGEN_CLEAR);
                CHECK(abs(q->p[j].x) <= 2250 && abs(q->p[j].z) <= 2250);
            }
        }
    }
    CHECK(plain > 0 && flowered > 0);
    for (k = 1; k <= m->objects; k++) {
        CHECK(!Board_InZone(m->ox[k], m->oz[k], 4));
        on_mat_objects += on_mat(m->ox[k], m->oz[k]);
        trees += tall[k];
        hills += hilly[k];
    }
    /* Open land: a few lone trees, not a wood; hills; a few flowers on the mat. */
    CHECK(trees == 4);
    CHECK(hills >= 8);
    CHECK(on_mat_objects >= 1 && on_mat_objects <= 10);
}

int main(void)
{
    static TerrainQuad a[2048], b[2048];
    static TerrainMesh ma, mb;
    int made, k;

    TerrainMesh_Init(&ma, a, 2048);
    made = Sogen_Build(&ma, 1, 64);
    CHECK(made > 0 && made == ma.count);
    printf("sogen: %d quads, %d objects\n", made, ma.objects);
    check_meadow(&ma);

    /* Repeatable, and the seed matters. */
    TerrainMesh_Init(&mb, b, 2048);
    CHECK(Sogen_Build(&mb, 1, 64) == made);
    CHECK(memcmp(a, b, sizeof(TerrainQuad) * (size_t)made) == 0);
    TerrainMesh_Init(&mb, b, 2048);
    Sogen_Build(&mb, 2, 64);
    CHECK(mb.count != made || memcmp(a, b, sizeof(TerrainQuad) * (size_t)made) != 0);

    /* Every seed keeps the rules. */
    for (k = 1; k <= 200; k++) {
        TerrainMesh_Init(&mb, b, 2048);
        CHECK(Sogen_Build(&mb, (unsigned)k, 64) == mb.count);
        check_meadow(&mb);
    }

    /* Too little room: 0, and nothing kept. */
    TerrainMesh_Init(&mb, b, 100);
    CHECK(Sogen_Build(&mb, 1, 64) == 0);
    CHECK(mb.count == 0);

    printf("%d failures\n", failures);
    return failures != 0;
}
