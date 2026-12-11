#ifndef FIELDS_3D_MOUNTAIN_H
#define FIELDS_3D_MOUNTAIN_H

#include "atlas.h"
#include "board.h"
#include "terrain_mesh.h"

/* The Mountain's scenery (mountain.c): scree out to the horizon, a ring of
 * jagged rock peaks round the board, the tall ones snow-capped, a range of
 * great peaks beyond them, granite boulders and a few small pines at their
 * feet. On the mat only pebbles and rock shards, between the card zones.
 * Its pictures are on its own atlas page, textures/mountain.texels
 * (tools/pc/fields_3d_pages/mountain.py, whose LAYOUT must match the
 * rectangles here, 2 texels inside each square). */

#define MOUNTAIN_PAGE 2              /* its atlas page's place in the bank (terrain.c) */
#define MOUNTAIN_ATLAS "mountain"    /* textures/<this>.texels, and .png above 1x */
#define MOUNTAIN_MAX_QUADS 800
#define MOUNTAIN_SHARD_MAX_HEIGHT 14 /* nothing on the mat is taller */
/* Nothing stands nearer the player's end than this (z), where the duel's own
 * camera sits. */
#define MOUNTAIN_OPEN_Z (-250)

#define MOUNTAIN_TEX_SCREE ((TerrainTexture){2, 2, 124, 124})
#define MOUNTAIN_TEX_CLIFF ((TerrainTexture){130, 2, 124, 124})
#define MOUNTAIN_TEX_SNOWROCK ((TerrainTexture){2, 130, 124, 124})
#define MOUNTAIN_TEX_SNOW ((TerrainTexture){130, 130, 60, 60})
#define MOUNTAIN_TEX_GRANITE ((TerrainTexture){194, 130, 60, 60})
#define MOUNTAIN_TEX_PINE ((TerrainTexture){130, 194, 60, 60})
#define MOUNTAIN_TEX_BARK ((TerrainTexture){194, 194, 60, 60})

/* Builds the Mountain's scenery into `mesh`, the ground at height ground_y (0
 * the mat's own plane); the same seed gives the same scenery. Returns the
 * number of quads, 0 when they do not fit (none are then kept). */
int Mountain_Build(TerrainMesh *mesh, unsigned seed, int ground_y);

#endif
