/* Host test of arena_dk.c (tools/pc/test_fields_3d.py builds it with the
 * mod's other host sources). */
#include "arena_dk.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static int kept_out(int x, int z)
{
    int k;
    for (k = 0; k < ARENA_DK_KEEP_OUT_COUNT; k++) {
        const ArenaDkBox *b = &ARENA_DK_KEEP_OUT[k];
        if (x >= b->x0 && x <= b->x1 && z >= b->z0 && z <= b->z1) return 1;
    }
    return 0;
}

int main(void)
{
    static TerrainQuad a[2048], b[2048];
    static TerrainMesh ma, mb;
    TerrainQuad portrait;
    int made, i, j, v, glows = 0, pod_top = 32767, pod_x0 = 32767, pod_x1 = -32768, pod_z0 = 32767, pod_z1 = -32768, blue_top = 32767, blue_z1 = -32768;

    TerrainMesh_Init(&ma, a, 2048);
    made = ArenaDk_Build(&ma, 0);
    CHECK(made > 0 && made == ma.count);
    CHECK(made == ARENA_DK_FACE_COUNT + ARENA_DK_FLAME_COUNT * ARENA_DK_FLAME_SIDES);
    CHECK(made <= ARENA_DK_MAX_QUADS);
    CHECK(ma.objects == ARENA_DK_GROUP_COUNT - 1 + ARENA_DK_FLAME_COUNT);
    printf("arena_dk: %d quads, %d objects\n", made, ma.objects);

    for (i = 0; i < ma.count; i++) {
        const TerrainQuad *q = &ma.quads[i];
        int flat = 1;
        glows += q->layer == TERRAIN_GLOW;
        for (j = 0; j < 4; j++) {
            int x = q->p[j].x, y = q->p[j].y, z = q->p[j].z;
            /* Over the mat's footprint only ground: the platform's top, or the table just over it. */
            if (abs(x) < BOARD_MAT_HALF_X && abs(z) < BOARD_MAT_HALF_Z) CHECK(q->object == 0 && y >= ARENA_DK_TABLE_Y);
            /* Every object stands where the sceneries keep out. */
            if (q->object) CHECK(kept_out(x, z));
            CHECK(y <= ARENA_DK_RISE);
            flat = flat && y == 0;
            if (q->object == ARENA_DK_POD_BLUE) {
                if (y < blue_top) blue_top = y;
                if (z > blue_z1) blue_z1 = z;
            }
            if (q->object == ARENA_DK_POD) {
                if (y < pod_top) pod_top = y;
                if (x < pod_x0) pod_x0 = x;
                if (x > pod_x1) pod_x1 = x;
                if (z < pod_z0) pod_z0 = z;
                if (z > pod_z1) pod_z1 = z;
            }
        }
        if (q->layer == TERRAIN_GROUND && flat) {
            /* The platform's top faces up: cross(p1 - p0, p2 - p0) points down, into it. */
            int ux = q->p[1].x - q->p[0].x, uz = q->p[1].z - q->p[0].z;
            int wx = q->p[2].x - q->p[0].x, wz = q->p[2].z - q->p[0].z;
            CHECK(uz * wx - ux * wz > 0);
        }
    }
    CHECK(glows == ARENA_DK_FLAME_COUNT * ARENA_DK_FLAME_SIDES);
    CHECK(pod_top < -50);                    /* tall: it fades when it stands in the camera's way */
    CHECK(pod_z0 > BOARD_MAT_HALF_Z);        /* behind the opponent's end of the mat */
    CHECK(blue_top < -50);                   /* tall: it fades when it stands in the camera's way */
    CHECK(blue_z1 < -BOARD_MAT_HALF_Z);      /* behind the player's end of the mat */

    for (v = 0; v < 2; v++) {
        const ArenaDkPanel *p = &ARENA_DK_VISORS[v];
        CHECK(p->p[0].x == p->p[1].x && p->p[0].x == p->p[2].x && p->p[0].x == p->p[3].x);
        CHECK(p->p[0].y == p->p[1].y && p->p[0].y < p->p[2].y);
        CHECK(p->shade > 0);
    }
    ArenaDk_PortraitQuad(&portrait, 0, 1);
    CHECK(portrait.object == ARENA_DK_POD && portrait.layer == TERRAIN_OBJECT && portrait.cull == 1);
    CHECK(portrait.uv[0][0] == 0 && portrait.uv[0][1] == 0 && portrait.uv[3][0] == 47 && portrait.uv[3][1] == 47);
    for (j = 0; j < 4; j++) {
        CHECK(portrait.p[j].x >= pod_x0 && portrait.p[j].x <= pod_x1);
        CHECK(portrait.p[j].z >= pod_z0 && portrait.p[j].z <= pod_z1);
        CHECK(portrait.shade[j] == 128);
    }
    CHECK(ArenaDk_OnPlatform(0, 0) && ArenaDk_OnPlatform(ARENA_DK_HALF_X, -ARENA_DK_HALF_Z));
    ArenaDk_PortraitQuad(&portrait, 0, 0);
    CHECK(portrait.object == ARENA_DK_POD_BLUE && portrait.cull == 1);
    CHECK(portrait.uv[0][0] == 64 && portrait.uv[0][1] == 0 && portrait.uv[3][0] == 111 && portrait.uv[3][1] == 47);
    for (j = 0; j < 4; j++) CHECK(portrait.p[j].z < -BOARD_MAT_HALF_Z);
    CHECK(!ArenaDk_OnPlatform(ARENA_DK_HALF_X + 1, 0) && !ArenaDk_OnPlatform(0, ARENA_DK_HALF_Z + 1));

    /* Repeatable; no room, nothing. */
    TerrainMesh_Init(&mb, b, 2048);
    CHECK(ArenaDk_Build(&mb, 0) == made);
    CHECK(memcmp(a, b, sizeof(TerrainQuad) * (size_t)made) == 0);
    TerrainMesh_Init(&mb, b, 100);
    CHECK(ArenaDk_Build(&mb, 0) == 0 && mb.count == 0);

    printf("%d failures\n", failures);
    return failures != 0;
}
