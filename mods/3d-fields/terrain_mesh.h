#ifndef FIELDS_3D_TERRAIN_MESH_H
#define FIELDS_3D_TERRAIN_MESH_H

/* A field's terrain as quads in world units, the duel board's own: x across
 * the board, z along it (the player's end negative), y growing downward, the
 * board plane at y = 0. Nothing here knows the game, so it is tested on the
 * host (tests/test_terrain_mesh.c). */

#define TERRAIN_GROUND 0  /* drawn behind everything: ordering table 3's last entry */
#define TERRAIN_OBJECT 1  /* sorted by distance with the cards: ordering table 2 */
#define TERRAIN_ON_GROUND 2  /* ground lying on other ground (the arena's decks): drawn after all of it */
#define TERRAIN_GLOW 3       /* an object added to what is under it (the projectors' flames) */

#define TERRAIN_MAX_OBJECTS 256

typedef struct {
    short x, y, z;
} TerrainPoint;

/* p0 p1 along one edge and p2 p3 along the opposite one, as the PS1 draws a
 * quad. For every quad made here cross(p1 - p0, p2 - p0) points into the
 * face, against its outward normal; seen from in front, every quad turns the
 * same way on screen, so one sign test culls the backs of all of them. */
typedef struct {
    TerrainPoint p[4];
    unsigned char shade[4];  /* 128 shows the texture as it is */
    unsigned char uv[4][2];
    unsigned char layer;     /* TERRAIN_GROUND, TERRAIN_OBJECT, TERRAIN_ON_GROUND or TERRAIN_GLOW */
    unsigned char cull;      /* 1: not drawn from behind */
    unsigned short object;   /* the object it belongs to, 0 for the ground */
} TerrainQuad;

/* A rectangle of the texture atlas, in texels. */
typedef struct {
    unsigned char u, v, w, h;
} TerrainTexture;

typedef struct {
    TerrainQuad *quads;
    int count, capacity;
    int objects;  /* object ids made so far; object n's base is at ox[n], oz[n] */
    short ox[TERRAIN_MAX_OBJECTS + 1], oz[TERRAIN_MAX_OBJECTS + 1];
    unsigned char fixed[TERRAIN_MAX_OBJECTS + 1];  /* 1: never turned round (TerrainMesh_TurnAround) */
    int current;  /* the object the quads made now belong to */
} TerrainMesh;

void TerrainMesh_Init(TerrainMesh *mesh, TerrainQuad *storage, int capacity);
/* Starts an object standing at x, z: the quads made from now on belong to
 * it. Returns its id (1 up), or 0 when there is no room for another. */
int TerrainMesh_BeginObject(TerrainMesh *mesh, int x, int z);
/* Back to the ground: the quads made from now on belong to no object. */
void TerrainMesh_EndObject(TerrainMesh *mesh);
/* The current object stands where it is for both ends: TerrainMesh_TurnAround
 * leaves it alone (a far landmark, the sky). */
void TerrainMesh_Fix(TerrainMesh *mesh);
/* Ground tiles facing up at height y, `tile` a side, over x0..x1 by z0..z1,
 * leaving out every tile wholly inside |x| <= hole_x, |z| <= hole_z (0 for
 * no hole). Each tile shows the whole of `texture`. Returns the number of
 * quads made, 0 when they do not all fit (none are then kept). */
int TerrainMesh_Ground(TerrainMesh *mesh, int x0, int z0, int x1, int z1, int y, int tile, TerrainTexture texture,
                       int hole_x, int hole_z);
/* A prism or frustum standing round x, z: `sides` faces from radius
 * r_bottom at y_bottom up to r_top at y_top (y_top < y_bottom; r_top 0 makes a
 * cone), turned by `yaw` (4096 a turn), each face showing the whole of
 * `texture`, and a cap on top when `cap` and r_top > 0. Returns the number of
 * quads made, 0 when they do not all fit (none are then kept). */
int TerrainMesh_Prism(TerrainMesh *mesh, int x, int z, int sides, int r_bottom, int r_top, int y_bottom, int y_top,
                      int yaw, TerrainTexture texture, int cap);
/* Turns a copy of every object standing wholly at z >= from_z half round
 * the board's middle and moves it `shift` farther (x, z to -x, -z - shift),
 * for the player's end to show what the far end shows: the objects nearest the
 * middle line (smallest |x|) first, each whole or not at all, while `room`
 * quads and the mesh's capacity last. Objects marked with TerrainMesh_Fix
 * are never copied. Returns the number of quads added. */
int TerrainMesh_TurnAround(TerrainMesh *mesh, int from_z, int shift, int room);
/* The sine of `angle` (4096 a turn), times 4096, within 0.2%. */
int TerrainMesh_Sin(int angle);
/* The cosine of `angle` (4096 a turn), times 4096, within 0.2%. */
int TerrainMesh_Cos(int angle);
/* An object's extent on the ground, inclusive. */
typedef struct {
    short x0, z0, x1, z1;
} TerrainBox;

/* A copy of `quad` joins the mesh, as part of the current object. Returns 1,
 * or 0 when the mesh is full. */
int TerrainMesh_Add(TerrainMesh *mesh, const TerrainQuad *quad);
/* One quad of corners p0 p1 along one edge and p2 p3 along the other, as
 * TerrainQuad's, showing the whole of `texture`, shaded by the light the
 * prisms are, joining the current object. Returns 1, or 0 with the mesh full
 * (nothing is written then). */
int TerrainMesh_Quad(TerrainMesh *mesh, const TerrainPoint p[4], TerrainTexture texture, int layer, int cull);
/* Takes out every object (never the ground) whose extent `keep` refuses,
 * keeping the other quads in their order. Returns the objects taken out. */
int TerrainMesh_Drop(TerrainMesh *mesh, int (*keep)(const TerrainBox *box, void *context), void *context);
/* A xorshift32 step: the next number of a sequence that starts at *state
 * (never 0). */
unsigned TerrainMesh_Random(unsigned *state);

#endif
