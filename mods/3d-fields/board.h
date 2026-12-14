#ifndef FIELDS_3D_BOARD_H
#define FIELDS_3D_BOARD_H

/* The duel board, in world units, as every scenery stands round it: the mat's
 * half size, and the card zones (gDuel_aCardSlotGroundPositions): columns at x = -140, -70, 0,
 * 70, 140, rows at z = -161, -95 (the player's) and 95, 161 (the
 * opponent's). y points down, the mat's top at 0. */
#define BOARD_MAT_HALF_X 200
#define BOARD_MAT_HALF_Z 215
#define BOARD_ZONE_HALF_X 30
#define BOARD_ZONE_HALF_Z 32
/* The mat is flat only out to its outer columns' edge: beyond, its rail
 * slopes down, and nothing can stand there. */
#define BOARD_FLAT_HALF_X (140 + BOARD_ZONE_HALF_X)

/* 1 when x, z is within `margin` of a card zone. */
int Board_InZone(int x, int z, int margin);

#endif
