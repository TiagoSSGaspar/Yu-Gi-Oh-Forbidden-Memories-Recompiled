#ifndef FIELDS_3D_ISLAND_CASTLE_MESH_H
#define FIELDS_3D_ISLAND_CASTLE_MESH_H

#include "terrain_mesh.h"

/* Pegasus's castle as tools/pc/fields_3d_island_model.py makes it (island_castle_mesh.c, from
 * tools/pc/fields_3d_models/island/castle.obj): world units, its foot at y 0 (y down), its middle at x 0,
 * z 0 and its gate toward -z; every face is part of one object (Island_Build sets which and moves it). */
#define ISLAND_CASTLE_MAX_QUADS 260

extern const TerrainQuad ISLAND_CASTLE_FACES[];
extern const int ISLAND_CASTLE_FACE_COUNT;

#endif
