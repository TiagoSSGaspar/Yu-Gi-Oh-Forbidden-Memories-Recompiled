/* Host test of island.c (tools/pc/test_fields_3d.py builds it with the mod's other host sources). */
#include "island.h"
#include "island_castle_mesh.h"
#include "arena_dk.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* terrain.c's: TerrainMesh_TurnAround copies what stands at z >= TURN_FROM_Z to -z - TURN_SHIFT. */
#define TURN_FROM_Z 400
#define TURN_SHIFT 300
#define TURN_ROOM 250

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

/* The quads of the fixed objects: the sky's, out at its radius, and the castle's, the rest. */
static void count_fixed(const TerrainMesh *m, int *sky, int *castle)
{
    int i;
    *sky = *castle = 0;
    for (i = 0; i < m->count; i++) {
        const TerrainQuad *q = &m->quads[i];
        int r = q->p[0].x * q->p[0].x + q->p[0].z * q->p[0].z;
        if (!q->object || !m->fixed[q->object]) continue;
        if (r >= (ISLAND_SKY_RADIUS - 10) * (ISLAND_SKY_RADIUS - 10)) (*sky)++;
        else (*castle)++;
    }
}

int main(void)
{
    static TerrainQuad a[1024], b[1024];
    static TerrainMesh ma, mb;
    int seed, made, i, j, k, castle = 0, sky = 0, objects, sky_quads, castle_quads, after_sky, after_castle;
    for (seed = 1; seed <= 3; seed++) {
        int castle_lo_z = 32767, castle_top = 32767, castle_bottom = -32768, castle_half = 0;
        double cx = ISLAND_CASTLE_X, cz = ISLAND_CASTLE_Z - ISLAND_EYE_Z, length = sqrt(cx * cx + cz * cz);
        TerrainMesh_Init(&ma, a, 1024);
        made = Island_Build(&ma, (unsigned)seed, ARENA_DK_RISE);
        CHECK(made > 0 && made <= ISLAND_MAX_QUADS);
        /* Same seed, same island: quad for quad, and the same objects, before anything below changes the first. */
        memset(b, 0xA5, sizeof(b));
        TerrainMesh_Init(&mb, b, 1024);
        CHECK(Island_Build(&mb, (unsigned)seed, ARENA_DK_RISE) == made);
        CHECK(memcmp(a, b, sizeof(TerrainQuad) * (size_t)made) == 0);
        CHECK(mb.objects == ma.objects);
        for (k = 1; k <= ma.objects; k++) CHECK(ma.ox[k] == mb.ox[k] && ma.oz[k] == mb.oz[k] && ma.fixed[k] == mb.fixed[k]);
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
            if (ma.fixed[k] && hi_r >= (ISLAND_SKY_RADIUS - 10) * (ISLAND_SKY_RADIUS - 10)) {
                sky++;
            } else if (ma.fixed[k] && lo_z > 1000) {
                castle++;
                for (i = 0; i < ma.count; i++) {
                    const TerrainQuad *q = &ma.quads[i];
                    if (q->object != k) continue;
                    for (j = 0; j < 4; j++) {
                        if (q->p[j].z < castle_lo_z) castle_lo_z = q->p[j].z;
                        if (q->p[j].y < castle_top) castle_top = q->p[j].y;
                        if (q->p[j].y > castle_bottom) castle_bottom = q->p[j].y;
                        if (abs(q->p[j].x - ISLAND_CASTLE_X) > castle_half) castle_half = abs(q->p[j].x - ISLAND_CASTLE_X);
                        if (abs(q->p[j].z - ISLAND_CASTLE_Z) > castle_half) castle_half = abs(q->p[j].z - ISLAND_CASTLE_Z);
                    }
                }
            }
        }
        CHECK(castle == 1);
        CHECK(sky >= ISLAND_SKY_SEGMENTS / 2);
        /* The castle stands at ISLAND_CASTLE_Z, small enough to show whole, and nothing of it under the sea. */
        CHECK(castle_lo_z > ISLAND_CASTLE_Z - 100);
        CHECK(castle_top >= ARENA_DK_RISE - 200);
        CHECK(castle_bottom <= ARENA_DK_RISE);
        for (i = 0; i < ma.count; i++) {
            const TerrainQuad *q = &ma.quads[i];
            for (j = 0; j < 4; j++) {
                /* Nothing over the platform; nothing tall at the player's end. */
                if (q->object && !ma.fixed[q->object]) CHECK(!ArenaDk_OnPlatform(q->p[j].x, q->p[j].z));
                if (q->object && q->p[j].y < ARENA_DK_RISE - 40 && !ma.fixed[q->object]) CHECK(q->p[j].z >= ISLAND_OPEN_Z);
                /* Nothing between the duel's camera and the castle, within the castle's own width as seen from the
                 * camera: at a distance along the line of sight, no nearer it than the castle's half width shrunk in
                 * proportion. */
                if (q->object && !ma.fixed[q->object]) {
                    double px = q->p[j].x, pz = q->p[j].z - ISLAND_EYE_Z;
                    double along = (px * cx + pz * cz) / length, across = fabs(px * cz - pz * cx) / length;
                    if (along > 0 && along < length) CHECK(across >= castle_half * along / length);
                }
            }
        }
        count_fixed(&ma, &sky_quads, &castle_quads);
        CHECK(castle_quads == ISLAND_CASTLE_FACE_COUNT);
        CHECK(sky_quads == 2 * ISLAND_SKY_SEGMENTS);
        /* The castle and the sky are never turned round: no copy reaches where a turned castle would stand (its
         * nearest edge, z -> -z - TURN_SHIFT), nor out to the sky. */
        objects = ma.objects;
        TerrainMesh_TurnAround(&ma, TURN_FROM_Z, TURN_SHIFT, TURN_ROOM);
        for (i = made; i < ma.count; i++) {
            const TerrainQuad *q = &ma.quads[i];
            CHECK(q->object > objects);
            for (j = 0; j < 4; j++) {
                CHECK(q->p[j].z > -castle_lo_z - TURN_SHIFT);
                CHECK((int)(q->p[j].x * q->p[j].x) + (int)(q->p[j].z * q->p[j].z) <
                      (ISLAND_SKY_RADIUS - 10) * (ISLAND_SKY_RADIUS - 10));
            }
        }
        /* The arena's clear takes out neither the castle nor any of the sky. */
        ArenaDk_Clear(&ma);
        count_fixed(&ma, &after_sky, &after_castle);
        CHECK(after_castle == castle_quads);
        CHECK(after_sky == sky_quads);
    }
    TerrainMesh_Init(&mb, b, 100);
    CHECK(Island_Build(&mb, 1, ARENA_DK_RISE) == 0 && mb.count == 0);
    printf("%d failures\n", failures);
    return failures != 0;
}
