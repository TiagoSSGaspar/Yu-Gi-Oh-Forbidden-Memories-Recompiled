/* The terrain's quads (terrain_mesh.h). Whole-number arithmetic only: the
 * 32-bit games do floating point on the x87 and the macOS one does not, and
 * a mesh built from doubles could land a vertex one unit apart between them
 * (the 3D Monsters mod's notes on isqrt), which would change the picture. */
#include "terrain_mesh.h"
#include <stdlib.h>

/* Light from above, over the player's left shoulder: the direction toward
 * it, y down, about a thousand long. */
#define LIGHT_X (-350)
#define LIGHT_Y (-850)
#define LIGHT_Z (-400)
#define LIGHT_LENGTH 1002
#define SHADE_FLOOR 550  /* thousandths of 128 for a face turned from the light */

void TerrainMesh_Init(TerrainMesh *mesh, TerrainQuad *storage, int capacity)
{
    mesh->quads = storage;
    mesh->count = 0;
    mesh->capacity = capacity;
    mesh->objects = 0;
    mesh->current = 0;
    mesh->ox[0] = 0;
    mesh->oz[0] = 0;
    mesh->fixed[0] = 0;
}

int TerrainMesh_BeginObject(TerrainMesh *mesh, int x, int z)
{
    if (mesh->objects >= TERRAIN_MAX_OBJECTS) {
        return 0;
    }
    mesh->objects++;
    mesh->ox[mesh->objects] = (short)x;
    mesh->oz[mesh->objects] = (short)z;
    mesh->fixed[mesh->objects] = 0;
    mesh->current = mesh->objects;
    return mesh->current;
}

void TerrainMesh_EndObject(TerrainMesh *mesh)
{
    mesh->current = 0;
}

void TerrainMesh_Fix(TerrainMesh *mesh)
{
    if (mesh->current > 0) {
        mesh->fixed[mesh->current] = 1;
    }
}

int TerrainMesh_Add(TerrainMesh *mesh, const TerrainQuad *quad)
{
    if (mesh->count >= mesh->capacity) {
        return 0;
    }
    mesh->quads[mesh->count] = *quad;
    mesh->quads[mesh->count].object = (unsigned short)mesh->current;
    mesh->count++;
    return 1;
}

int TerrainMesh_Drop(TerrainMesh *mesh, int (*keep)(const TerrainBox *box, void *context), void *context)
{
    TerrainBox box[TERRAIN_MAX_OBJECTS + 1];
    unsigned char gone[TERRAIN_MAX_OBJECTS + 1];
    int i, j, k, kept = 0, dropped = 0;
    for (k = 0; k <= mesh->objects; k++) {
        box[k].x0 = box[k].z0 = 32767;
        box[k].x1 = box[k].z1 = -32768;
        gone[k] = 0;
    }
    for (i = 0; i < mesh->count; i++) {
        const TerrainQuad *q = &mesh->quads[i];
        TerrainBox *b = &box[q->object];
        for (j = 0; j < 4; j++) {
            if (q->p[j].x < b->x0) b->x0 = q->p[j].x;
            if (q->p[j].x > b->x1) b->x1 = q->p[j].x;
            if (q->p[j].z < b->z0) b->z0 = q->p[j].z;
            if (q->p[j].z > b->z1) b->z1 = q->p[j].z;
        }
    }
    for (k = 1; k <= mesh->objects; k++) {
        if (box[k].x0 <= box[k].x1 && !keep(&box[k], context)) {
            gone[k] = 1;
            dropped++;
        }
    }
    for (i = 0; i < mesh->count; i++) {
        if (!gone[mesh->quads[i].object]) {
            mesh->quads[kept++] = mesh->quads[i];
        }
    }
    mesh->count = kept;
    return dropped;
}

int TerrainMesh_TurnAround(TerrainMesh *mesh, int from_z, int shift, int room)
{
    int quads[TERRAIN_MAX_OBJECTS + 1];
    unsigned char beyond[TERRAIN_MAX_OBJECTS + 1];
    int objects = mesh->objects, count = mesh->count, added = 0, i, j, k;

    for (k = 0; k <= objects; k++) {
        quads[k] = 0;
        beyond[k] = k > 0 && !mesh->fixed[k];
    }
    for (i = 0; i < count; i++) {
        const TerrainQuad *q = &mesh->quads[i];
        quads[q->object]++;
        for (j = 0; j < 4; j++) {
            if (q->p[j].z < from_z) beyond[q->object] = 0;
        }
    }
    for (;;) {
        int best = 0, id;
        for (k = 1; k <= objects; k++) {
            if (beyond[k] && quads[k] > 0 &&
                (best == 0 || abs(mesh->ox[k]) < abs(mesh->ox[best]))) {
                best = k;
            }
        }
        if (best == 0) break;
        beyond[best] = 0;
        if (added + quads[best] > room || mesh->count + quads[best] > mesh->capacity) continue;
        id = TerrainMesh_BeginObject(mesh, -mesh->ox[best], -mesh->oz[best] - shift);
        if (id == 0) break;
        for (i = 0; i < count; i++) {
            TerrainQuad copy = mesh->quads[i];
            if (copy.object != best) continue;
            for (j = 0; j < 4; j++) {
                copy.p[j].x = (short)-copy.p[j].x;
                copy.p[j].z = (short)(-copy.p[j].z - shift);
            }
            copy.object = (unsigned short)id;
            mesh->quads[mesh->count++] = copy;
        }
        added += quads[best];
    }
    TerrainMesh_EndObject(mesh);
    return added;
}

unsigned TerrainMesh_Random(unsigned *state)
{
    unsigned x = *state ? *state : 0x9E3779B9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

/* sin of `angle` (4096 a turn), times 4096: Bhaskara I's rational
 * approximation over each half turn, within 0.2%. */
int TerrainMesh_Sin(int angle)
{
    long long t, num, den;
    int sign = 1;
    angle &= 4095;
    if (angle >= 2048) {
        angle -= 2048;
        sign = -1;
    }
    t = angle;
    num = 16 * t * (2048 - t);
    den = 5LL * 2048 * 2048 - 4 * t * (2048 - t);
    return sign * (int)(num * 4096 / den);
}

int TerrainMesh_Cos(int angle)
{
    return TerrainMesh_Sin(angle + 1024);
}

static long long isqrt64(long long v)
{
    long long r = 0, bit = 1LL << 62;
    if (v <= 0) {
        return 0;
    }
    while (bit > v) {
        bit >>= 2;
    }
    while (bit) {
        if (v >= r + bit) {
            v -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return r;
}

/* The shade of a face from its outward normal n (any length). */
static unsigned char shade_of(long long nx, long long ny, long long nz)
{
    long long length = isqrt64(nx * nx + ny * ny + nz * nz), facing;
    if (length == 0) {
        return 128;
    }
    facing = (nx * LIGHT_X + ny * LIGHT_Y + nz * LIGHT_Z) * 1000 / (length * LIGHT_LENGTH);
    if (facing < 0) {
        facing = 0;
    }
    return (unsigned char)(128 * (SHADE_FLOOR + (1000 - SHADE_FLOOR) * facing / 1000) / 1000);
}

/* A quad from its four corners (convention in terrain_mesh.h), shaded by its
 * outward normal: from p0 p1 p2, or p1 p3 p2 where p0 and p1 meet. */
static void put(TerrainMesh *mesh, const TerrainPoint p[4], TerrainTexture t, int layer, int cull)
{
    TerrainQuad *q = &mesh->quads[mesh->count++];
    const TerrainPoint *a = &p[0], *b = &p[1], *c = &p[2];
    long long ux, uy, uz, vx, vy, vz;
    unsigned char s;
    int i;
    if (a->x == b->x && a->y == b->y && a->z == b->z) {
        a = &p[1];
        b = &p[3];
        c = &p[2];
    }
    ux = b->x - a->x, uy = b->y - a->y, uz = b->z - a->z;
    vx = c->x - a->x, vy = c->y - a->y, vz = c->z - a->z;
    s = shade_of(-(uy * vz - uz * vy), -(uz * vx - ux * vz), -(ux * vy - uy * vx));
    for (i = 0; i < 4; i++) {
        q->p[i] = p[i];
        q->shade[i] = s;
    }
    q->uv[0][0] = t.u;
    q->uv[0][1] = t.v;
    q->uv[1][0] = (unsigned char)(t.u + t.w - 1);
    q->uv[1][1] = t.v;
    q->uv[2][0] = t.u;
    q->uv[2][1] = (unsigned char)(t.v + t.h - 1);
    q->uv[3][0] = (unsigned char)(t.u + t.w - 1);
    q->uv[3][1] = (unsigned char)(t.v + t.h - 1);
    q->layer = (unsigned char)layer;
    q->cull = (unsigned char)cull;
    q->object = (unsigned short)mesh->current;
}

int TerrainMesh_Quad(TerrainMesh *mesh, const TerrainPoint p[4], TerrainTexture texture, int layer, int cull)
{
    if (mesh->count >= mesh->capacity) {
        return 0;
    }
    put(mesh, p, texture, layer, cull);
    return 1;
}

static TerrainPoint point(int x, int y, int z)
{
    TerrainPoint p;
    p.x = (short)x;
    p.y = (short)y;
    p.z = (short)z;
    return p;
}

int TerrainMesh_Ground(TerrainMesh *mesh, int x0, int z0, int x1, int z1, int y, int tile, TerrainTexture texture,
                       int hole_x, int hole_z)
{
    int x, z, need = 0, made = 0;
    if (tile <= 0) {
        return 0;
    }
    for (z = z0; z < z1; z += tile) {
        for (x = x0; x < x1; x += tile) {
            int in_hole = hole_x > 0 && hole_z > 0 && x >= -hole_x && x + tile <= hole_x && z >= -hole_z &&
                          z + tile <= hole_z;
            need += !in_hole;
        }
    }
    if (mesh->count + need > mesh->capacity) {
        return 0;
    }
    for (z = z0; z < z1; z += tile) {
        for (x = x0; x < x1; x += tile) {
            TerrainPoint p[4];
            int in_hole = hole_x > 0 && hole_z > 0 && x >= -hole_x && x + tile <= hole_x && z >= -hole_z &&
                          z + tile <= hole_z;
            if (in_hole) {
                continue;
            }
            /* p0 p1 the far edge, p2 p3 the near one: cross points down,
             * into the ground. */
            p[0] = point(x, y, z + tile);
            p[1] = point(x + tile, y, z + tile);
            p[2] = point(x, y, z);
            p[3] = point(x + tile, y, z);
            put(mesh, p, texture, TERRAIN_GROUND, 0);
            made++;
        }
    }
    return made;
}

int TerrainMesh_Prism(TerrainMesh *mesh, int x, int z, int sides, int r_bottom, int r_top, int y_bottom, int y_top,
                      int yaw, TerrainTexture texture, int cap)
{
    int i, need, with_cap = cap && r_top > 0;
    if (sides < 3) {
        return 0;
    }
    need = sides + (with_cap ? sides : 0);
    if (mesh->count + need > mesh->capacity) {
        return 0;
    }
    for (i = 0; i < sides; i++) {
        int a = yaw + i * 4096 / sides, b = yaw + (i + 1) * 4096 / sides;
        TerrainPoint p[4];
        /* angle grows from +x toward +z; p0 p1 along the top, p2 p3 along
         * the bottom: cross points in, toward the axis. */
        p[0] = point(x + r_top * TerrainMesh_Cos(a) / 4096, y_top, z + r_top * TerrainMesh_Sin(a) / 4096);
        p[1] = point(x + r_top * TerrainMesh_Cos(b) / 4096, y_top, z + r_top * TerrainMesh_Sin(b) / 4096);
        p[2] = point(x + r_bottom * TerrainMesh_Cos(a) / 4096, y_bottom, z + r_bottom * TerrainMesh_Sin(a) / 4096);
        p[3] = point(x + r_bottom * TerrainMesh_Cos(b) / 4096, y_bottom, z + r_bottom * TerrainMesh_Sin(b) / 4096);
        put(mesh, p, texture, TERRAIN_OBJECT, 1);
    }
    if (with_cap) {
        for (i = 0; i < sides; i++) {
            int a = yaw + i * 4096 / sides, b = yaw + (i + 1) * 4096 / sides;
            TerrainPoint p[4];
            /* the centre, then the next corner before this one: cross
             * points down, into the prism. */
            p[0] = point(x, y_top, z);
            p[1] = point(x + r_top * TerrainMesh_Cos(b) / 4096, y_top, z + r_top * TerrainMesh_Sin(b) / 4096);
            p[2] = point(x + r_top * TerrainMesh_Cos(a) / 4096, y_top, z + r_top * TerrainMesh_Sin(a) / 4096);
            p[3] = p[2];
            put(mesh, p, texture, TERRAIN_OBJECT, 1);
        }
    }
    return need;
}
