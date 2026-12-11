#ifndef FIELDS_3D_WASTELAND_H
#define FIELDS_3D_WASTELAND_H

#include "atlas.h"
#include "board.h"
#include "terrain_mesh.h"

/* The Wasteland's scenery (wasteland.c): cracked clay out to dusty flats,
 * spires of banded sandstone round the board, some of them hoodoos wearing a
 * slab of dark caprock, flat-topped mesas on the horizon, boulders and dead
 * shrubs; nothing green. On the mat only pebbles and dry tufts, between the
 * card zones. Its pictures are on its own atlas page,
 * textures/wasteland.texels (tools/pc/fields_3d_pages/wasteland.py, whose
 * LAYOUT must match the rectangles here, 2 texels inside each square). */

#define WASTELAND_PAGE 1               /* its atlas page's place in the bank (terrain.c) */
#define WASTELAND_ATLAS "wasteland"    /* textures/<this>.texels, and .png above 1x */
#define WASTELAND_MAX_QUADS 800
#define WASTELAND_TUFT_MAX_HEIGHT 14   /* nothing on the mat is taller */
/* Nothing stands nearer the player's end than this (z), where the duel's own
 * camera sits. */
#define WASTELAND_OPEN_Z (-250)

#define WASTELAND_TEX_EARTH ((TerrainTexture){2, 2, 124, 124})
#define WASTELAND_TEX_STRATA ((TerrainTexture){130, 2, 124, 124})
#define WASTELAND_TEX_FLATS ((TerrainTexture){2, 130, 124, 124})
#define WASTELAND_TEX_ROCK ((TerrainTexture){130, 130, 60, 60})
#define WASTELAND_TEX_CAPROCK ((TerrainTexture){194, 130, 60, 60})
#define WASTELAND_TEX_WOOD ((TerrainTexture){130, 194, 60, 60})
#define WASTELAND_TEX_STRAW ((TerrainTexture){194, 194, 60, 60})

/* Builds the Wasteland's scenery into `mesh`, the ground at height ground_y (0
 * the mat's own plane); the same seed gives the same scenery. Returns the
 * number of quads, 0 when they do not fit (none are then kept). */
int Wasteland_Build(TerrainMesh *mesh, unsigned seed, int ground_y);

#endif
