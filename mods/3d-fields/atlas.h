#ifndef FIELDS_3D_ATLAS_H
#define FIELDS_3D_ATLAS_H

#include "terrain_mesh.h"

/* The texture atlas: a page of 256 x 256 texels a scenery, or several
 * sceneries'. This is the base page, textures/base.texels and
 * textures/base.png, made by tools/pc/fields_3d_atlas.py, whose LAYOUT must
 * match: the Forest's, the arena's and the scan ring's pictures. A
 * scenery's own page (tools/pc/fields_3d_pages/) has its rectangles in its
 * own header, the same way. Each picture fills a 128 or 64 texel square; the
 * rectangles keep 2 texels off its edges, so a picture drawn above 1x does
 * not take in its neighbour's. */
#define ATLAS_SIDE 256
#define ATLAS_BASE "base"
#define ATLAS_GRASS ((TerrainTexture){2, 2, 124, 124})
#define ATLAS_PINE ((TerrainTexture){130, 2, 124, 124})
#define ATLAS_BARK ((TerrainTexture){2, 130, 60, 124})
#define ATLAS_LEAVES ((TerrainTexture){66, 130, 60, 60})
#define ATLAS_TUFT ((TerrainTexture){66, 194, 60, 60})
#define ATLAS_ROCK ((TerrainTexture){130, 130, 60, 60})
#define ATLAS_GLOW ((TerrainTexture){194, 130, 60, 60})
#define ATLAS_PAVING ((TerrainTexture){130, 194, 60, 60})
#define ATLAS_PILLAR ((TerrainTexture){194, 194, 60, 60})

#endif
