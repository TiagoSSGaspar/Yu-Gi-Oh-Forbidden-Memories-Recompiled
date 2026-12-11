#ifndef FIELDS_3D_MOUNTAIN_H
#define FIELDS_3D_MOUNTAIN_H

#include "atlas.h"
#include "board.h"
#include "terrain_mesh.h"

/* The Mountain's scenery (mountain.c). Until it has one of its own, the arena
 * stands in for it, on the base page. */

#define MOUNTAIN_PAGE 0          /* its atlas page's place in the bank (terrain.c) */
#define MOUNTAIN_ATLAS "base"    /* textures/<this>.texels, and .png above 1x */
#define MOUNTAIN_MAX_QUADS 800

/* Builds the Mountain's scenery into `mesh`, the ground at height ground_y (0
 * the mat's own plane); the same seed gives the same scenery. Returns the
 * number of quads, 0 when they do not fit (none are then kept). */
int Mountain_Build(TerrainMesh *mesh, unsigned seed, int ground_y);

#endif
