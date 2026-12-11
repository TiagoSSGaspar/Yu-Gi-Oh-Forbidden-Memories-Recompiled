/* The Umi (umi.h): the arena for now. */
#include "umi.h"
#include "arena.h"

int Umi_Build(TerrainMesh *mesh, unsigned seed, int ground_y)
{
    return Arena_Build(mesh, seed, ground_y);
}
