/* Life point digits on a visor (arena_dk_lp.h). */
#include "arena_dk_lp.h"

/* The digits' band on the visor, in thousandths of its width and height:
 * inside its frame. */
#define LEFT 120
#define RIGHT 880
#define TOP 110
#define BOTTOM 890

static TerrainPoint at(const ArenaDkPanel *panel, int across, int down, int ground_y)
{
    const TerrainPoint *p = panel->p;
    TerrainPoint out;
    out.x = (short)(p[0].x + (p[1].x - p[0].x) * across / 1000 + (p[2].x - p[0].x) * down / 1000);
    out.y = (short)(p[0].y + (p[1].y - p[0].y) * across / 1000 + (p[2].y - p[0].y) * down / 1000 + ground_y);
    out.z = (short)(p[0].z + (p[1].z - p[0].z) * across / 1000 + (p[2].z - p[0].z) * down / 1000);
    return out;
}

int ArenaDkLp_Quads(unsigned value, const ArenaDkPanel *panel, int ground_y, int object, TerrainQuad out[ARENA_DK_LP_MAX_DIGITS])
{
    int digits[ARENA_DK_LP_MAX_DIGITS], count = 0, cells, i, j;
    if (value > 99999u) value = 99999u;
    do {
        digits[count++] = (int)(value % 10u);
        value /= 10u;
    } while (value);
    cells = count > 4 ? count : 4;
    for (i = 0; i < count; i++) {
        int cell = cells - 1 - i;   /* digits[0], the ones, in the last cell */
        int left = LEFT + (RIGHT - LEFT) * cell / cells, right = LEFT + (RIGHT - LEFT) * (cell + 1) / cells;
        int u = ARENA_DK_DIGIT_U + digits[i] * ARENA_DK_DIGIT_W;
        TerrainQuad *q = &out[count - 1 - i];
        q->p[0] = at(panel, left, TOP, ground_y);
        q->p[1] = at(panel, right, TOP, ground_y);
        q->p[2] = at(panel, left, BOTTOM, ground_y);
        q->p[3] = at(panel, right, BOTTOM, ground_y);
        q->uv[0][0] = q->uv[2][0] = (unsigned char)(u + 2);
        q->uv[1][0] = q->uv[3][0] = (unsigned char)(u + ARENA_DK_DIGIT_W - 3);
        q->uv[0][1] = q->uv[1][1] = (unsigned char)(ARENA_DK_DIGIT_V + 2);
        q->uv[2][1] = q->uv[3][1] = (unsigned char)(ARENA_DK_DIGIT_V + ARENA_DK_DIGIT_H - 3);
        for (j = 0; j < 4; j++) q->shade[j] = 128;   /* an LED lights itself */
        q->layer = TERRAIN_OBJECT;
        q->cull = 1;
        q->object = (unsigned short)object;
    }
    return count;
}
