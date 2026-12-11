/* The Wasteland (wasteland.h): the arena for now. */
#include "wasteland.h"
#include "arena.h"

int Wasteland_Build(TerrainMesh *mesh, unsigned seed, int ground_y)
{
    return Arena_Build(mesh, seed, ground_y);
}
