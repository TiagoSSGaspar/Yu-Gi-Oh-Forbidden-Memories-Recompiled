/* The Yami (yami.h): the arena for now. */
#include "yami.h"
#include "arena.h"

int Yami_Build(TerrainMesh *mesh, unsigned seed, int ground_y)
{
    return Arena_Build(mesh, seed, ground_y);
}
