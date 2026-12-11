/* The Mountain (mountain.h): the arena for now. */
#include "mountain.h"
#include "arena.h"

int Mountain_Build(TerrainMesh *mesh, unsigned seed, int ground_y)
{
    return Arena_Build(mesh, seed, ground_y);
}
