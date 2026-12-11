/* The duel board's card zones (board.h). */
#include "board.h"
#include <stdlib.h>

static const short ZONE_X[5] = {-140, -70, 0, 70, 140};
static const short ZONE_Z[4] = {-161, -95, 95, 161};

int Board_InZone(int x, int z, int margin)
{
    int c, r;
    for (r = 0; r < 4; r++) {
        for (c = 0; c < 5; c++) {
            if (abs(x - ZONE_X[c]) < BOARD_ZONE_HALF_X + margin && abs(z - ZONE_Z[r]) < BOARD_ZONE_HALF_Z + margin) {
                return 1;
            }
        }
    }
    return 0;
}
