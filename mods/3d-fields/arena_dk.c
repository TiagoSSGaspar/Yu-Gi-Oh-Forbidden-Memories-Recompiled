/* The Duelist Kingdom arena (arena_dk.h), from the converted model
 * (arena_dk_mesh.c). */
#include "arena_dk.h"
#include <stdlib.h>

int ArenaDk_Build(TerrainMesh *mesh, int ground_y)
{
    int g, i, j, f, first = mesh->count;
    if (mesh->count + ARENA_DK_FACE_COUNT + ARENA_DK_FLAME_COUNT * ARENA_DK_FLAME_SIDES > mesh->capacity ||
        mesh->objects + ARENA_DK_GROUP_COUNT - 1 + ARENA_DK_FLAME_COUNT > TERRAIN_MAX_OBJECTS) {
        return 0;
    }
    for (g = 0; g < ARENA_DK_GROUP_COUNT; g++) {
        const ArenaDkGroup *group = &ARENA_DK_GROUPS[g];
        if (g == 0) {
            TerrainMesh_EndObject(mesh);
        } else {
            TerrainMesh_BeginObject(mesh, group->ox, group->oz);
        }
        for (i = group->first; i < group->first + group->count; i++) {
            TerrainQuad q = ARENA_DK_FACES[i];
            for (j = 0; j < 4; j++) q.p[j].y = (short)(q.p[j].y + ground_y);
            TerrainMesh_Add(mesh, &q);
        }
    }
    /* The flames: cones, seen from inside too, their light added. */
    for (f = 0; f < ARENA_DK_FLAME_COUNT; f++) {
        const ArenaDkFlame *flame = &ARENA_DK_FLAMES[f];
        int from = mesh->count;
        TerrainMesh_BeginObject(mesh, flame->x, flame->z);
        TerrainMesh_Prism(mesh, flame->x, flame->z, ARENA_DK_FLAME_SIDES, flame->radius, 0,
                          flame->y_bottom + ground_y, flame->y_top + ground_y, f * 512, flame->texture, 0);
        for (i = from; i < mesh->count; i++) {
            mesh->quads[i].layer = TERRAIN_GLOW;
            mesh->quads[i].cull = 0;
            for (j = 0; j < 4; j++) mesh->quads[i].shade[j] = 128;
        }
    }
    TerrainMesh_EndObject(mesh);
    return mesh->count - first;
}

int ArenaDk_OnPlatform(int x, int z)
{
    return abs(x) <= ARENA_DK_HALF_X && abs(z) <= ARENA_DK_HALF_Z;
}

static int clear_of_arena(const TerrainBox *box, void *context)
{
    int k;
    (void)context;
    for (k = 0; k < ARENA_DK_KEEP_OUT_COUNT; k++) {
        const ArenaDkBox *b = &ARENA_DK_KEEP_OUT[k];
        if (box->x0 <= b->x1 && box->x1 >= b->x0 && box->z0 <= b->z1 && box->z1 >= b->z0) return 0;
    }
    return 1;
}

int ArenaDk_Clear(TerrainMesh *scenery)
{
    return TerrainMesh_Drop(scenery, clear_of_arena, NULL);
}

void ArenaDk_PortraitQuad(TerrainQuad *out, int ground_y, int side)
{
    const ArenaDkPanel *panel = side ? &ARENA_DK_PORTRAIT : &ARENA_DK_PORTRAIT_BLUE;
    int u = side ? 0 : 64, j;
    for (j = 0; j < 4; j++) {
        out->p[j] = panel->p[j];
        out->p[j].y = (short)(out->p[j].y + ground_y);
        out->shade[j] = 128;
        out->uv[j][0] = (unsigned char)(u + (j & 1) * 47);
        out->uv[j][1] = (unsigned char)((j >> 1) * 47);
    }
    out->layer = TERRAIN_OBJECT;
    out->cull = 1;
    out->object = side ? ARENA_DK_POD : ARENA_DK_POD_BLUE;
}
