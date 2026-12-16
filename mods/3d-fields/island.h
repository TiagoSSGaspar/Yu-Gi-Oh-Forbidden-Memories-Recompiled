#ifndef FIELDS_3D_ISLAND_H
#define FIELDS_3D_ISLAND_H

#include "atlas.h"
#include "board.h"
#include "terrain_mesh.h"

/* The Duelist Kingdom's island (island.c), round the Duelist Kingdom arena on the plain board: grass and a
 * beach round the platform, the sea out to the horizon, rocks along the shore, trees, Pegasus's castle on
 * its crag far off beyond the opponent's end, and a day sky. No fog: the far sea pales into the sky's haze. */

#define ISLAND_PAGE 8          /* its atlas page's place (terrain.c: the second bank) */
#define ISLAND_ATLAS "island"
#define ISLAND_MAX_QUADS 800
#define ISLAND_OPEN_Z (-250)   /* nothing tall nearer the player's end than this: the camera sits there */
#define ISLAND_SKY_RADIUS 2600
#define ISLAND_SKY_SEGMENTS 32
/* The duel's camera over the player's end (terrain.c: the hand view's), which must see the castle whole. */
#define ISLAND_EYE_Z (-554)
/* The castle stands left of the red pod, in the gap between it and the left projector as the duel's camera
 * sees them, at 1/ISLAND_CASTLE_SCALE of its model's size (island_castle_mesh.h): about 140 high over the
 * sea, so it shows whole under the top of the picture, which is a few degrees below the horizon. */
#define ISLAND_CASTLE_X (-420)
#define ISLAND_CASTLE_Z 1750
#define ISLAND_CASTLE_SCALE 6

/* Its page, textures/island.texels (tools/pc/fields_3d_pages/island.py, whose LAYOUT must match): each
 * picture fills a 128 or 64 texel square, these rectangles 2 texels inside it, as atlas.h's are. The
 * castle's faces (island_castle_mesh.c) use the wall, roof, rock and dark squares where these put them. */
#define ISLAND_TEX_SKY ((TerrainTexture){2, 2, 124, 124})
#define ISLAND_TEX_WALL ((TerrainTexture){130, 2, 60, 60})
#define ISLAND_TEX_ROOF ((TerrainTexture){194, 2, 60, 60})
#define ISLAND_TEX_FAR ((TerrainTexture){130, 66, 60, 60})
#define ISLAND_TEX_GRASS ((TerrainTexture){194, 66, 60, 60})
#define ISLAND_TEX_SEA ((TerrainTexture){2, 130, 124, 124})
#define ISLAND_TEX_SAND ((TerrainTexture){130, 130, 60, 60})
#define ISLAND_TEX_ROCK ((TerrainTexture){194, 130, 60, 60})
#define ISLAND_TEX_DARK ((TerrainTexture){130, 194, 60, 60})
#define ISLAND_TEX_LEAVES ((TerrainTexture){194, 194, 60, 60})

/* Builds the island into `mesh`, its ground at height ground_y; the same seed, the same island. Returns the
 * number of quads, 0 when they do not fit (none are then kept). */
int Island_Build(TerrainMesh *mesh, unsigned seed, int ground_y);

#endif
