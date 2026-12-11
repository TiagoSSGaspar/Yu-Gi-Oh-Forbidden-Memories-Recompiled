#ifndef FIELDS_3D_YAMI_H
#define FIELDS_3D_YAMI_H

#include "atlas.h"
#include "board.h"
#include "terrain_mesh.h"

/* The Yami's scenery (yami.c). Until it has one of its own, the arena
 * stands in for it, on the base page. */

#define YAMI_PAGE 0          /* its atlas page's place in the bank (terrain.c) */
#define YAMI_ATLAS "base"    /* textures/<this>.texels, and .png above 1x */
#define YAMI_MAX_QUADS 800

/* Builds the Yami's scenery into `mesh`, the ground at height ground_y (0
 * the mat's own plane); the same seed gives the same scenery. Returns the
 * number of quads, 0 when they do not fit (none are then kept). */
int Yami_Build(TerrainMesh *mesh, unsigned seed, int ground_y);

#endif
