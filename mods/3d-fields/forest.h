#ifndef FIELDS_3D_FOREST_H
#define FIELDS_3D_FOREST_H

#include "atlas.h"
#include "board.h"
#include "terrain_mesh.h"

/* The Forest's terrain (forest.c): grass to the horizon, a ring of trees
 * round the board and low tufts and stones between the card zones, never in
 * one. */

#define FOREST_TUFT_MAX_HEIGHT 14
#define FOREST_PAGE 0          /* its atlas page's place in the bank (terrain.c) */
#define FOREST_ATLAS "base"    /* textures/<this>.texels, and .png above 1x */
#define FOREST_MAX_QUADS 800

/* Builds the Forest into `mesh`, the ground at height ground_y (0 the mat's
 * own plane); the same seed gives the same forest. Returns the number of
 * quads, 0 when they do not fit. */
int Forest_Build(TerrainMesh *mesh, unsigned seed, int ground_y);

#endif
