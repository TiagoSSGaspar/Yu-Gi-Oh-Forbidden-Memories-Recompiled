/* Host test of terrain_mesh.c:
 * cc -std=c99 -Wall -Wextra -Werror -I mods/3d-fields mods/3d-fields/terrain_mesh.c \
 *    mods/3d-fields/tests/test_terrain_mesh.c -lm -o tmp/fields3d/test_terrain_mesh && tmp/fields3d/test_terrain_mesh */
#include "terrain_mesh.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

/* The face's outward normal: against cross(p1 - p0, p2 - p0), or from p3 when
 * p0 and p1 meet (a cone's side). */
static void normal(const TerrainQuad *q, double n[3])
{
    const TerrainPoint *a = &q->p[0], *b = &q->p[1], *c = &q->p[2];
    double ux, uy, uz, vx, vy, vz;
    if (a->x == b->x && a->y == b->y && a->z == b->z) {
        a = &q->p[1];
        b = &q->p[3];
        c = &q->p[2];
        ux = b->x - a->x, uy = b->y - a->y, uz = b->z - a->z;
        vx = c->x - a->x, vy = c->y - a->y, vz = c->z - a->z;
        /* p1 p3 p2 turns the same way as p0 p1 p2 (the PS1's second triangle) */
        n[0] = -(uy * vz - uz * vy);
        n[1] = -(uz * vx - ux * vz);
        n[2] = -(ux * vy - uy * vx);
        return;
    }
    ux = b->x - a->x, uy = b->y - a->y, uz = b->z - a->z;
    vx = c->x - a->x, vy = c->y - a->y, vz = c->z - a->z;
    n[0] = -(uy * vz - uz * vy);
    n[1] = -(uz * vx - ux * vz);
    n[2] = -(ux * vy - uy * vx);
}

static void centre(const TerrainQuad *q, double c[3])
{
    int i;
    c[0] = c[1] = c[2] = 0;
    for (i = 0; i < 4; i++) {
        c[0] += q->p[i].x / 4.0;
        c[1] += q->p[i].y / 4.0;
        c[2] += q->p[i].z / 4.0;
    }
}

static int uv_inside(const TerrainQuad *q, TerrainTexture t)
{
    int i;
    for (i = 0; i < 4; i++) {
        if (q->uv[i][0] < t.u || q->uv[i][0] > t.u + t.w - 1 || q->uv[i][1] < t.v || q->uv[i][1] > t.v + t.h - 1) {
            return 0;
        }
    }
    return 1;
}

static int keep_left_of_500(const TerrainBox *box, void *context)
{
    (void)context;
    return box->x1 < 500;
}

int main(void)
{
    static TerrainQuad storage[1024];
    TerrainMesh mesh;
    TerrainTexture grass = {0, 0, 128, 128}, bark = {0, 128, 64, 128};
    int made, i, before;
    unsigned state = 1, first;

    /* Ground: 8 x 8 tiles of 100 over -400..400, the middle 2 x 2 left out. */
    TerrainMesh_Init(&mesh, storage, 1024);
    made = TerrainMesh_Ground(&mesh, -400, -400, 400, 400, 0, 100, grass, 100, 100);
    CHECK(made == 60);
    CHECK(mesh.count == 60);
    for (i = 0; i < mesh.count; i++) {
        double n[3], c[3];
        const TerrainQuad *q = &mesh.quads[i];
        normal(q, n);
        centre(q, c);
        CHECK(n[1] < 0 && fabs(n[0]) < 1e-9 && fabs(n[2]) < 1e-9);  /* faces up: y grows down */
        CHECK(!(fabs(c[0]) < 100 && fabs(c[2]) < 100));             /* none in the hole */
        CHECK(q->layer == TERRAIN_GROUND && q->object == 0 && q->cull == 0);
        CHECK(uv_inside(q, grass));
    }

    /* A trunk: 5 sides and a cap of 5 fan pieces, all facing out. */
    TerrainMesh_Init(&mesh, storage, 1024);
    CHECK(TerrainMesh_BeginObject(&mesh, 300, -50) == 1);
    made = TerrainMesh_Prism(&mesh, 300, -50, 5, 20, 15, 0, -60, 0, bark, 1);
    CHECK(made == 10);
    for (i = 0; i < mesh.count; i++) {
        double n[3], c[3];
        const TerrainQuad *q = &mesh.quads[i];
        normal(q, n);
        centre(q, c);
        CHECK(q->object == 1 && q->layer == TERRAIN_OBJECT && q->cull == 1);
        CHECK(uv_inside(q, bark));
        if (i < 5) {
            CHECK(n[0] * (c[0] - 300) + n[2] * (c[2] + 50) > 0);  /* sides face away from the axis */
        } else {
            CHECK(n[1] < 0);                                       /* the cap faces up */
        }
        CHECK(q->shade[0] > 0 && q->shade[0] <= 160);
    }
    CHECK(mesh.ox[1] == 300 && mesh.oz[1] == -50);

    /* A cone: no cap even when asked, sides still facing out. */
    TerrainMesh_Init(&mesh, storage, 1024);
    TerrainMesh_BeginObject(&mesh, 0, 0);
    made = TerrainMesh_Prism(&mesh, 0, 0, 6, 40, 0, -20, -120, 300, bark, 1);
    CHECK(made == 6);
    for (i = 0; i < mesh.count; i++) {
        double n[3], c[3];
        normal(&mesh.quads[i], n);
        centre(&mesh.quads[i], c);
        CHECK(n[0] * c[0] + n[2] * c[2] > 0);
        CHECK(n[1] < 0);  /* a cone's side leans up */
    }

    /* No room: nothing kept. */
    TerrainMesh_Init(&mesh, storage, 7);
    before = mesh.count;
    CHECK(TerrainMesh_Prism(&mesh, 0, 0, 5, 20, 15, 0, -60, 0, bark, 1) == 0);
    CHECK(mesh.count == before);
    CHECK(TerrainMesh_Ground(&mesh, -400, -400, 400, 400, 0, 100, grass, 0, 0) == 0);
    CHECK(mesh.count == before);

    /* The quads a later EndObject makes are ground again. */
    TerrainMesh_Init(&mesh, storage, 1024);
    TerrainMesh_BeginObject(&mesh, 0, 0);
    TerrainMesh_EndObject(&mesh);
    TerrainMesh_Ground(&mesh, 0, 0, 100, 100, 0, 100, grass, 0, 0);
    CHECK(mesh.count == 1 && mesh.quads[0].object == 0);

    /* Object ids run out. */
    TerrainMesh_Init(&mesh, storage, 1024);
    for (i = 0; i < TERRAIN_MAX_OBJECTS; i++) {
        TerrainMesh_BeginObject(&mesh, i, i);
    }
    CHECK(TerrainMesh_BeginObject(&mesh, 0, 0) == 0);

    /* Turned round: a copy of each object wholly beyond from_z, at -x, -z,
     * nearest the middle line first while the room lasts. */
    TerrainMesh_Init(&mesh, storage, 1024);
    TerrainMesh_Ground(&mesh, -2000, -2000, 2000, 2000, 64, 1000, grass, 0, 0);   /* ground: never copied */
    TerrainMesh_BeginObject(&mesh, 300, 900);                                      /* 1: beyond, 10 quads */
    TerrainMesh_Prism(&mesh, 300, 900, 5, 40, 30, 64, -100, 0, bark, 1);
    TerrainMesh_BeginObject(&mesh, 0, 300);                                        /* 2: not beyond */
    TerrainMesh_Prism(&mesh, 0, 300, 5, 40, 30, 64, -100, 0, bark, 1);
    TerrainMesh_BeginObject(&mesh, -100, 720);                                     /* 3: straddles 700 */
    TerrainMesh_Prism(&mesh, -100, 720, 5, 40, 30, 64, -100, 0, bark, 1);
    TerrainMesh_BeginObject(&mesh, -50, 1200);                                     /* 4: beyond, nearer the line */
    TerrainMesh_Prism(&mesh, -50, 1200, 4, 40, 0, 64, -300, 0, bark, 0);
    TerrainMesh_EndObject(&mesh);
    before = mesh.count;
    CHECK(TerrainMesh_TurnAround(&mesh, 700, 0, 1000) == 10 + 4);
    CHECK(mesh.count == before + 14 && mesh.objects == 6);
    CHECK(mesh.ox[5] == 50 && mesh.oz[5] == -1200 && mesh.ox[6] == -300 && mesh.oz[6] == -900);
    for (i = 0; i < 14; i++) {
        const TerrainQuad *copy = &mesh.quads[before + i];
        const TerrainQuad *from = &mesh.quads[i < 4 ? before - 4 + i : before - 34 + i - 4]; /* the cone, then object 1 */
        int j;
        CHECK(copy->object == (i < 4 ? 5 : 6));
        CHECK(copy->layer == from->layer && copy->cull == from->cull);
        CHECK(memcmp(copy->shade, from->shade, sizeof copy->shade) == 0);
        CHECK(memcmp(copy->uv, from->uv, sizeof copy->uv) == 0);
        for (j = 0; j < 4; j++) {
            CHECK(copy->p[j].x == -from->p[j].x && copy->p[j].y == from->p[j].y && copy->p[j].z == -from->p[j].z);
        }
        {   /* still turned outward, the copy of a quad facing away from the middle faces away from it */
            double n[3], c[3];
            normal(copy, n);
            centre(copy, c);
            CHECK(n[0] * (c[0] - mesh.ox[copy->object]) + n[2] * (c[2] - mesh.oz[copy->object]) >= 0);
        }
    }
    /* No room for the bigger one: only the cone. */
    mesh.count = before;
    mesh.objects = 4;
    CHECK(TerrainMesh_TurnAround(&mesh, 700, 0, 5) == 4);
    CHECK(mesh.count == before + 4 && mesh.objects == 5);
    /* Moved farther: the cone's copy at -x, -z - shift. */
    mesh.count = before;
    mesh.objects = 4;
    CHECK(TerrainMesh_TurnAround(&mesh, 1100, 250, 1000) == 4);
    CHECK(mesh.objects == 5 && mesh.ox[5] == 50 && mesh.oz[5] == -1450);
    for (i = 0; i < 4; i++) {
        int j;
        for (j = 0; j < 4; j++) {
            CHECK(mesh.quads[before + i].p[j].z == -mesh.quads[before - 4 + i].p[j].z - 250);
        }
    }
    /* The mesh full: nothing. */
    mesh.count = before;
    mesh.objects = 4;
    mesh.capacity = before + 3;
    CHECK(TerrainMesh_TurnAround(&mesh, 700, 0, 1000) == 0);
    CHECK(mesh.count == before && mesh.objects == 4);

    /* The random sequence: repeatable, never 0. */
    first = TerrainMesh_Random(&state);
    state = 1;
    CHECK(TerrainMesh_Random(&state) == first);
    for (i = 0; i < 1000; i++) {
        CHECK(TerrainMesh_Random(&state) != 0);
    }

    {
        /* Add: a quad joins the current object. Drop: whole objects the
         * test refuses go, the ground and the rest stay, in order. */
        static TerrainQuad store[64];
        TerrainMesh m;
        TerrainQuad q;
        int dropped, k;
        TerrainMesh_Init(&m, store, 64);
        CHECK(TerrainMesh_Ground(&m, -100, -100, 100, 100, 64, 100, (TerrainTexture){0, 0, 8, 8}, 0, 0) == 4);
        CHECK(TerrainMesh_BeginObject(&m, 0, 300) == 1);
        CHECK(TerrainMesh_Prism(&m, 0, 300, 3, 10, 0, 64, 0, 0, (TerrainTexture){0, 0, 8, 8}, 0) == 3);
        CHECK(TerrainMesh_BeginObject(&m, 600, 0) == 2);
        q = m.quads[4];
        CHECK(TerrainMesh_Add(&m, &q) == 1);
        CHECK(m.quads[m.count - 1].object == 2);
        for (k = 0; k < 4; k++) m.quads[m.count - 1].p[k].x = (short)(m.quads[m.count - 1].p[k].x + 600);
        TerrainMesh_EndObject(&m);
        dropped = TerrainMesh_Drop(&m, keep_left_of_500, NULL);
        CHECK(dropped == 1);
        CHECK(m.count == 7);
        for (k = 0; k < m.count; k++) CHECK(m.quads[k].object != 2);
        CHECK(m.quads[4].object == 1);
        m.capacity = m.count;
        CHECK(TerrainMesh_Add(&m, &q) == 0);
    }

    {   /* A fixed object is never turned round; another beside it is. */
        static TerrainQuad q[256];
        static TerrainMesh m;
        int before;
        TerrainMesh_Init(&m, q, 256);
        CHECK(TerrainMesh_BeginObject(&m, 0, 1500) == 1);
        TerrainMesh_Fix(&m);
        CHECK(TerrainMesh_Prism(&m, 0, 1500, 4, 40, 40, 0, -100, 0, (TerrainTexture){2, 2, 60, 60}, 0) > 0);
        CHECK(TerrainMesh_BeginObject(&m, 300, 900) == 2);
        CHECK(TerrainMesh_Prism(&m, 300, 900, 4, 40, 40, 0, -100, 0, (TerrainTexture){2, 2, 60, 60}, 0) > 0);
        TerrainMesh_EndObject(&m);
        CHECK(m.fixed[1] == 1 && m.fixed[2] == 0);
        before = m.count;
        CHECK(TerrainMesh_TurnAround(&m, 400, 300, 250) == 4);   /* only object 2's four sides */
        CHECK(m.count == before + 4 && m.objects == 3 && m.fixed[3] == 0);
    }
    {   /* The helpers the island uses: the sine, and a quad shaded like the rest. */
        static TerrainQuad q[2];
        static TerrainMesh m;
        TerrainPoint p[4] = {{-100, 0, 100}, {100, 0, 100}, {-100, 0, -100}, {100, 0, -100}};   /* facing up */
        CHECK(TerrainMesh_Sin(0) == 0 && TerrainMesh_Sin(1024) == 4096 && TerrainMesh_Cos(0) == 4096);
        CHECK(TerrainMesh_Sin(3072) == -4096);
        TerrainMesh_Init(&m, q, 1);
        CHECK(TerrainMesh_Quad(&m, p, (TerrainTexture){2, 2, 60, 60}, TERRAIN_GROUND, 1) == 1);
        CHECK(m.count == 1 && q[0].uv[3][0] == 61 && q[0].uv[3][1] == 61 && q[0].shade[0] > 0);
        CHECK(TerrainMesh_Quad(&m, p, (TerrainTexture){2, 2, 60, 60}, TERRAIN_GROUND, 1) == 0 && m.count == 1);
    }

    printf("%d failures\n", failures);
    return failures != 0;
}
