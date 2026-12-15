/* Host test of arena_dk_lp.c. */
#include "arena_dk_lp.h"
#include <stdio.h>

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static int digit_of(const TerrainQuad *q)
{
    return (q->uv[0][0] - 2 - ARENA_DK_DIGIT_U) / ARENA_DK_DIGIT_W;
}

/* How far along the visor's top edge, p0 toward p1, a quad's p0 stands. */
static long along(const ArenaDkPanel *panel, const TerrainQuad *q)
{
    return (long)(q->p[0].x - panel->p[0].x) * (panel->p[1].x - panel->p[0].x) +
           (long)(q->p[0].z - panel->p[0].z) * (panel->p[1].z - panel->p[0].z);
}

int main(void)
{
    TerrainQuad out[ARENA_DK_LP_MAX_DIGITS], first[ARENA_DK_LP_MAX_DIGITS];
    int v, n, i, j;
    for (v = 0; v < 2; v++) {
        const ArenaDkPanel *panel = &ARENA_DK_VISORS[v];
        n = ArenaDkLp_Quads(2000, panel, 64, ARENA_DK_POD, first);
        CHECK(n == 4);
        CHECK(digit_of(&first[0]) == 2 && digit_of(&first[1]) == 0 && digit_of(&first[2]) == 0 &&
              digit_of(&first[3]) == 0);
        for (i = 0; i < n; i++) {
            CHECK(first[i].object == ARENA_DK_POD && first[i].cull == 1 && first[i].layer == TERRAIN_OBJECT);
            CHECK(first[i].shade[0] == 128 && first[i].shade[3] == 128);   /* lit by itself */
            for (j = 0; j < 4; j++) {
                CHECK(first[i].p[j].x == panel->p[0].x);   /* on the visor's plane: the visors stand across x */
                CHECK(first[i].p[j].y > panel->p[0].y + 64 && first[i].p[j].y < panel->p[2].y + 64);
            }
            /* the picture is inset 2 texels from its square, whole */
            CHECK(first[i].uv[0][0] == ARENA_DK_DIGIT_U + digit_of(&first[i]) * ARENA_DK_DIGIT_W + 2);
            CHECK(first[i].uv[1][0] == first[i].uv[0][0] + ARENA_DK_DIGIT_W - 5);
            CHECK(first[i].uv[0][1] == ARENA_DK_DIGIT_V + 2 && first[i].uv[2][1] == ARENA_DK_DIGIT_V + ARENA_DK_DIGIT_H - 3);
            /* it turns as the visor does: cross(p1 - p0, p2 - p0) the same way (y and x/z components) */
            {
                const TerrainQuad *d = &first[i];
                long dc[3] = {(long)(d->p[1].y - d->p[0].y) * (d->p[2].z - d->p[0].z) - (long)(d->p[1].z - d->p[0].z) * (d->p[2].y - d->p[0].y),
                              (long)(d->p[1].z - d->p[0].z) * (d->p[2].x - d->p[0].x) - (long)(d->p[1].x - d->p[0].x) * (d->p[2].z - d->p[0].z),
                              (long)(d->p[1].x - d->p[0].x) * (d->p[2].y - d->p[0].y) - (long)(d->p[1].y - d->p[0].y) * (d->p[2].x - d->p[0].x)};
                const TerrainPoint *p = panel->p;
                long pc[3] = {(long)(p[1].y - p[0].y) * (p[2].z - p[0].z) - (long)(p[1].z - p[0].z) * (p[2].y - p[0].y),
                              (long)(p[1].z - p[0].z) * (p[2].x - p[0].x) - (long)(p[1].x - p[0].x) * (p[2].z - p[0].z),
                              (long)(p[1].x - p[0].x) * (p[2].y - p[0].y) - (long)(p[1].y - p[0].y) * (p[2].x - p[0].x)};
                CHECK(dc[0] * pc[0] + dc[1] * pc[1] + dc[2] * pc[2] > 0);
            }
            if (i) CHECK(along(panel, &first[i]) > along(panel, &first[i - 1]));
        }
        n = ArenaDkLp_Quads(500, panel, 64, ARENA_DK_POD, out);    /* right-aligned, no leading zero */
        CHECK(n == 3 && digit_of(&out[0]) == 5 && digit_of(&out[2]) == 0);
        CHECK(along(panel, &out[0]) == along(panel, &first[1]));
        n = ArenaDkLp_Quads(0, panel, 64, ARENA_DK_POD, out);
        CHECK(n == 1 && digit_of(&out[0]) == 0 && along(panel, &out[0]) == along(panel, &first[3]));
        n = ArenaDkLp_Quads(12345, panel, 64, ARENA_DK_POD, out);
        CHECK(n == 5 && digit_of(&out[0]) == 1 && digit_of(&out[4]) == 5);
        n = ArenaDkLp_Quads(150000, panel, 64, ARENA_DK_POD, out);
        CHECK(n == 5 && digit_of(&out[0]) == 9 && digit_of(&out[4]) == 9);
    }
    n = ArenaDkLp_Quads(1234, &ARENA_DK_VISORS_BLUE[0], 64, ARENA_DK_POD_BLUE, out);
    CHECK(n == 4);
    for (i = 0; i < n; i++) CHECK(out[i].object == ARENA_DK_POD_BLUE);
    printf("%d failures\n", failures);
    return failures != 0;
}
