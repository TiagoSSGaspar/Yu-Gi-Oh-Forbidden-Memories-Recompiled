#ifndef FIELDS_3D_ARENA_DK_LP_H
#define FIELDS_3D_ARENA_DK_LP_H

#include "arena_dk_mesh.h"

/* A duelist's life points on a visor of a pod (arena_dk_lp.c), as
 * the game's panel draws them: four places, five past 9999, right-aligned
 * with no leading zero. */
#define ARENA_DK_LP_MAX_DIGITS 5

/* The quads of `value`'s digits on `panel` (ground_y added to its heights),
 * out[0] the leftmost as the visor reads; each is part of the pod and shaded
 * as the visor is. `object` is the pod's group (ARENA_DK_POD red, ARENA_DK_POD_BLUE blue). Returns how many. */
int ArenaDkLp_Quads(unsigned value, const ArenaDkPanel *panel, int ground_y, int object, TerrainQuad out[ARENA_DK_LP_MAX_DIGITS]);

#endif
