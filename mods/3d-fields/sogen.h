#ifndef FIELDS_3D_SOGEN_H
#define FIELDS_3D_SOGEN_H

#include "atlas.h"
#include "board.h"
#include "terrain_mesh.h"

/* The Sogen's scenery (sogen.c): open meadow to the horizon, sunny grass
 * strewn with wild flowers, low grassy mounds, drifts of tall grass, a few
 * lone trees far apart and rolling hills along the horizon; on the mat, a few
 * small flowers between the two sides. */

#define SOGEN_PAGE 3          /* its atlas page's place in the bank (terrain.c) */
#define SOGEN_ATLAS "sogen"   /* textures/<this>.texels, and .png above 1x */
#define SOGEN_MAX_QUADS 800
/* Nothing stands nearer the player's end than this (z), where the duel's own
 * camera sits. */
#define SOGEN_OPEN_Z (-250)
/* What stands off the mat keeps this far from its edge: nearer, the board
 * would hide its foot from a low camera across it, and it would be drawn
 * over the board all the same. */
#define SOGEN_CLEAR 200
#define SOGEN_TUFT_MAX_HEIGHT 14  /* the flowers on the mat: lower than a card */

/* Its page, textures/sogen.texels (tools/pc/fields_3d_pages/sogen.py, whose
 * LAYOUT must match): each picture fills a 128 or 64 texel square, these
 * rectangles 2 texels inside it, as atlas.h's are. */
#define SOGEN_TEX_MEADOW ((TerrainTexture){2, 2, 124, 124})
#define SOGEN_TEX_FLOWERS ((TerrainTexture){130, 2, 124, 124})
#define SOGEN_TEX_FAR ((TerrainTexture){2, 130, 60, 60})
#define SOGEN_TEX_HILL ((TerrainTexture){66, 130, 60, 60})
#define SOGEN_TEX_TALL ((TerrainTexture){130, 130, 60, 60})
#define SOGEN_TEX_BLOOM ((TerrainTexture){194, 130, 60, 60})
#define SOGEN_TEX_CROWN ((TerrainTexture){2, 194, 60, 60})
#define SOGEN_TEX_BARK ((TerrainTexture){66, 194, 60, 60})
#define SOGEN_TEX_FAR_HILL ((TerrainTexture){130, 194, 60, 60})
#define SOGEN_TEX_STONE ((TerrainTexture){194, 194, 60, 60})

/* Builds the Sogen's scenery into `mesh`, the ground at height ground_y (0
 * the mat's own plane); the same seed gives the same scenery. Returns the
 * number of quads, 0 when they do not fit (none are then kept). */
int Sogen_Build(TerrainMesh *mesh, unsigned seed, int ground_y);

#endif
