#ifndef FIELDS_3D_UMI_H
#define FIELDS_3D_UMI_H

#include "atlas.h"
#include "board.h"
#include "terrain_mesh.h"

/* The Umi's scenery (umi.c): the board as a platform in the open sea, deep
 * water all round with rows of waves, sea stacks with pines on their tops
 * standing out of it, rocks breaking the surface in rings of foam, islands
 * and a line of cliffs on the horizon; nothing on the mat. */

#define UMI_PAGE 4          /* its atlas page's place in the bank (terrain.c) */
#define UMI_ATLAS "umi"     /* textures/<this>.texels, and .png above 1x */
#define UMI_MAX_QUADS 800
/* Nothing stands nearer the player's end than this (z), where the duel's own
 * camera sits. */
#define UMI_OPEN_Z (-250)
/* What stands off the mat keeps this far from its edge: nearer, the board
 * would hide its foot from a low camera across it, and it would be drawn
 * over the board all the same. */
#define UMI_CLEAR 200

/* Its page, textures/umi.texels (tools/pc/fields_3d_pages/umi.py, whose
 * LAYOUT must match): each picture fills a 128 or 64 texel square, these
 * rectangles 2 texels inside it, as atlas.h's are. */
#define UMI_TEX_WATER ((TerrainTexture){2, 2, 124, 124})
#define UMI_TEX_FAR ((TerrainTexture){130, 2, 60, 60})
#define UMI_TEX_FOAM ((TerrainTexture){194, 2, 60, 60})
#define UMI_TEX_WET ((TerrainTexture){130, 66, 60, 60})
#define UMI_TEX_CRAG ((TerrainTexture){194, 66, 60, 60})
#define UMI_TEX_ROCK ((TerrainTexture){2, 130, 124, 124})
#define UMI_TEX_TURF ((TerrainTexture){130, 130, 60, 60})
#define UMI_TEX_SAND ((TerrainTexture){194, 130, 60, 60})
#define UMI_TEX_CLIFF ((TerrainTexture){130, 194, 60, 60})
#define UMI_TEX_PINE ((TerrainTexture){194, 194, 60, 60})

/* Builds the Umi's scenery into `mesh`, the water at height ground_y (0 the
 * mat's own plane); the same seed gives the same sea. Returns the number of
 * quads, 0 when they do not fit (none are then kept). */
int Umi_Build(TerrainMesh *mesh, unsigned seed, int ground_y);

#endif
