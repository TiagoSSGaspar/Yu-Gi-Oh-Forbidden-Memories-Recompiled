/* Host test of ArenaDk_Clear on every scenery: what is left either stands
 * wholly on the mat or touches no box the arena keeps clear. */
#include "arena_dk.h"
#include "forest.h"
#include "mountain.h"
#include "sogen.h"
#include "umi.h"
#include "wasteland.h"
#include "yami.h"
#include <stdio.h>

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

typedef int (*Build)(TerrainMesh *, unsigned, int);
static const Build BUILDS[] = {Forest_Build, Wasteland_Build, Mountain_Build, Sogen_Build, Umi_Build, Yami_Build};

static int overlaps(int x0, int z0, int x1, int z1)
{
    int k;
    for (k = 0; k < ARENA_DK_KEEP_OUT_COUNT; k++) {
        const ArenaDkBox *b = &ARENA_DK_KEEP_OUT[k];
        if (x0 <= b->x1 && x1 >= b->x0 && z0 <= b->z1 && z1 >= b->z0) return 1;
    }
    return 0;
}

int main(void)
{
    static TerrainQuad quads[1024];
    static TerrainMesh mesh;
    int s, seed, i, j, k;
    for (s = 0; s < (int)(sizeof(BUILDS) / sizeof(BUILDS[0])); s++) {
        for (seed = 1; seed <= 3; seed++) {
            int dropped, left = 0;
            TerrainMesh_Init(&mesh, quads, 1024);
            CHECK(BUILDS[s](&mesh, (unsigned)seed, 64 + ARENA_DK_RISE) > 0);
            TerrainMesh_TurnAround(&mesh, 400, 300, 250);   /* terrain.c's TURN_FROM_Z, TURN_SHIFT, TURN_ROOM */
            dropped = ArenaDk_Clear(&mesh);
            for (k = 1; k <= mesh.objects; k++) {
                int x0 = 32767, z0 = 32767, x1 = -32768, z1 = -32768, any = 0;
                for (i = 0; i < mesh.count; i++) {
                    if (mesh.quads[i].object != k) continue;
                    any = 1;
                    for (j = 0; j < 4; j++) {
                        if (mesh.quads[i].p[j].x < x0) x0 = mesh.quads[i].p[j].x;
                        if (mesh.quads[i].p[j].x > x1) x1 = mesh.quads[i].p[j].x;
                        if (mesh.quads[i].p[j].z < z0) z0 = mesh.quads[i].p[j].z;
                        if (mesh.quads[i].p[j].z > z1) z1 = mesh.quads[i].p[j].z;
                    }
                }
                if (!any) continue;
                left++;
                if (x0 >= -BOARD_MAT_HALF_X && x1 <= BOARD_MAT_HALF_X && z0 >= -BOARD_MAT_HALF_Z &&
                    z1 <= BOARD_MAT_HALF_Z) {
                    continue;
                }
                CHECK(!overlaps(x0, z0, x1, z1));
            }
            CHECK(left > 0);
            printf("scenery %d seed %d: %d objects taken out, %d left\n", s + 1, seed, dropped, left);
        }
    }
    printf("%d failures\n", failures);
    return failures != 0;
}
