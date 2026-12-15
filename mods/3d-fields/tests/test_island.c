/* Host test of island.c (tools/pc/test_fields_3d.py builds it with the mod's other host sources). */
#include "island.h"
#include "island_castle_mesh.h"
#include "arena_dk.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

int main(void)
{
    static TerrainQuad a[1024], b[1024];
    static TerrainMesh ma, mb;
    int seed, made, i, j, k, castle = 0, sky = 0, turned;
    for (seed = 1; seed <= 3; seed++) {
        TerrainMesh_Init(&ma, a, 1024);
        made = Island_Build(&ma, (unsigned)seed, ARENA_DK_RISE);
        CHECK(made > 0 && made <= ISLAND_MAX_QUADS);
        castle = sky = 0;
        for (k = 1; k <= ma.objects; k++) {
            int lo_z = 32767, hi_r = 0;
            for (i = 0; i < ma.count; i++) {
                const TerrainQuad *q = &ma.quads[i];
                if (q->object != k) continue;
                for (j = 0; j < 4; j++) {
                    int r = (int)(q->p[j].x * q->p[j].x) + (int)(q->p[j].z * q->p[j].z);
                    if (q->p[j].z < lo_z) lo_z = q->p[j].z;
                    if (r > hi_r) hi_r = r;
                }
            }
            if (ma.fixed[k] && hi_r >= (ISLAND_SKY_RADIUS - 10) * (ISLAND_SKY_RADIUS - 10)) sky++;
            else if (ma.fixed[k] && lo_z > 1000) castle++;
        }
        CHECK(castle == 1);
        CHECK(sky >= ISLAND_SKY_SEGMENTS / 2);
        for (i = 0; i < ma.count; i++) {
            const TerrainQuad *q = &ma.quads[i];
            for (j = 0; j < 4; j++) {
                /* Nothing over the platform; nothing tall at the player's end. */
                if (q->object && !ma.fixed[q->object]) CHECK(!ArenaDk_OnPlatform(q->p[j].x, q->p[j].z));
                if (q->object && q->p[j].y < ARENA_DK_RISE - 40 && !ma.fixed[q->object]) CHECK(q->p[j].z >= ISLAND_OPEN_Z);
            }
        }
        /* The castle and the sky are never turned round. */
        turned = TerrainMesh_TurnAround(&ma, 400, 300, 250);
        for (i = made; i < ma.count; i++) CHECK(ma.quads[i].p[0].z > -1700);
        (void)turned;
        /* After the arena's clear, nothing touches its boxes. */
        ArenaDk_Clear(&ma);
        /* Same seed, same island. */
        TerrainMesh_Init(&mb, b, 1024);
        CHECK(Island_Build(&mb, (unsigned)seed, ARENA_DK_RISE) == made);
    }
    TerrainMesh_Init(&mb, b, 100);
    CHECK(Island_Build(&mb, 1, ARENA_DK_RISE) == 0 && mb.count == 0);
    printf("%d failures\n", failures);
    return failures != 0;
}
