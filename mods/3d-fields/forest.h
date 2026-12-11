#ifndef FIELDS_3D_FOREST_H
#define FIELDS_3D_FOREST_H

#include "terrain_mesh.h"

/* The Forest's terrain (forest.c): grass to the horizon, a ring of trees
 * round the board and low tufts and stones between the card zones, never in
 * one. */

/* The texture atlas: forest/atlas.texels and forest/atlas.png, made by
 * tools/pc/fields_3d_atlas.py, whose LAYOUT must match. Each picture fills a
 * 128 or 64 texel square; the rectangles here keep 2 texels off its edges,
 * so a picture drawn above 1x does not take in its neighbour's. */
#define FOREST_ATLAS_SIDE 256
#define FOREST_TEX_GRASS ((TerrainTexture){2, 2, 124, 124})
#define FOREST_TEX_PINE ((TerrainTexture){130, 2, 124, 124})
#define FOREST_TEX_BARK ((TerrainTexture){2, 130, 60, 124})
#define FOREST_TEX_LEAVES ((TerrainTexture){66, 130, 60, 60})
#define FOREST_TEX_ROCK ((TerrainTexture){130, 130, 60, 60})
#define FOREST_TEX_GLOW ((TerrainTexture){194, 130, 60, 60})
#define FOREST_TEX_TUFT ((TerrainTexture){66, 194, 60, 60})

/* The board, in world units: the mat's half size, and the card zones
 * (D_800908A0): columns at x = -140, -70, 0, 70, 140, rows at z = -161,
 * -95 (the player's) and 95, 161 (the opponent's). */
#define FOREST_MAT_HALF_X 200
#define FOREST_MAT_HALF_Z 215
#define FOREST_ZONE_HALF_X 30
#define FOREST_ZONE_HALF_Z 32
/* The mat is flat only out to its outer columns' edge: beyond, its rail
 * slopes down, and nothing can stand there. */
#define FOREST_FLAT_HALF_X (140 + FOREST_ZONE_HALF_X)
#define FOREST_TUFT_MAX_HEIGHT 14
#define FOREST_MAX_QUADS 800

/* 1 when x, z is within `margin` of a card zone. */
int Forest_InZone(int x, int z, int margin);
/* Builds the Forest into `mesh`, the ground at height ground_y (0 the mat's
 * own plane); the same seed gives the same forest. Returns the number of
 * quads, 0 when they do not fit. */
int Forest_Build(TerrainMesh *mesh, unsigned seed, int ground_y);

#endif
