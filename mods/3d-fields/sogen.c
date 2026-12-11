/* The Sogen (sogen.h): the arena for now. */
#include "sogen.h"
#include "arena.h"

int Sogen_Build(TerrainMesh *mesh, unsigned seed, int ground_y)
{
    return Arena_Build(mesh, seed, ground_y);
}
