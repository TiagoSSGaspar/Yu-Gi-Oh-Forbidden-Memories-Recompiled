#ifndef FIELDS_3D_ARENA_H
#define FIELDS_3D_ARENA_H

#include "atlas.h"
#include "board.h"
#include "terrain_mesh.h"

/* The default scenery (arena.c): the board on a paved stone plaza with a ring
 * of stone pillars round it, as the Duelist Kingdom's arenas stand; nothing
 * on the mat. It stands for the plain field, and for every field that has no
 * scenery of its own yet. */

#define ARENA_PAGE 0          /* its atlas page's place in the bank (terrain.c) */
#define ARENA_ATLAS "base"    /* textures/<this>.texels, and .png above 1x */
#define ARENA_MAX_QUADS 600
/* Nothing stands nearer the player's end than this (z), where the duel's own
 * camera sits. */
#define ARENA_OPEN_Z (-250)

/* Builds the arena into `mesh`, the ground at height ground_y (0 the mat's
 * own plane); the same seed gives the same arena. Returns the number of
 * quads, 0 when they do not fit. */
int Arena_Build(TerrainMesh *mesh, unsigned seed, int ground_y);

#endif
