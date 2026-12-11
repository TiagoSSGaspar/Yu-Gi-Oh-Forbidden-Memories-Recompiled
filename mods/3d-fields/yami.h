#ifndef FIELDS_3D_YAMI_H
#define FIELDS_3D_YAMI_H

#include "atlas.h"
#include "board.h"
#include "terrain_mesh.h"

/* The Yami's scenery (yami.c): darkness. Black-violet ground veined with
 * violet, twisted dead trees and clusters of black and purple crystal round
 * the board, black stones between them. On the mat only small violet
 * shards, between the card zones. Everything is opaque: the crystals' light
 * is painted on them. Its pictures are on its own atlas page,
 * textures/yami.texels (tools/pc/fields_3d_pages/yami.py, whose LAYOUT must
 * match the rectangles here, 2 texels inside each square). */

#define YAMI_PAGE 5               /* its atlas page's place in the bank (terrain.c) */
#define YAMI_ATLAS "yami"         /* textures/<this>.texels, and .png above 1x */
#define YAMI_MAX_QUADS 800
#define YAMI_SHARD_MAX_HEIGHT 14  /* nothing on the mat is taller */
/* Nothing stands nearer the player's end than this (z), where the duel's own
 * camera sits. */
#define YAMI_OPEN_Z (-250)

#define YAMI_TEX_GLOOM ((TerrainTexture){2, 2, 124, 124})
#define YAMI_TEX_CRYSTAL ((TerrainTexture){130, 2, 124, 124})
#define YAMI_TEX_BARK ((TerrainTexture){2, 130, 60, 124})
#define YAMI_TEX_STONE ((TerrainTexture){66, 130, 60, 60})
#define YAMI_TEX_SHARD ((TerrainTexture){66, 194, 60, 60})
#define YAMI_TEX_POINT ((TerrainTexture){130, 130, 60, 60})

/* Builds the Yami's scenery into `mesh`, the ground at height ground_y (0
 * the mat's own plane); the same seed gives the same scenery. Returns the
 * number of quads, 0 when they do not fit (none are then kept). */
int Yami_Build(TerrainMesh *mesh, unsigned seed, int ground_y);

#endif
