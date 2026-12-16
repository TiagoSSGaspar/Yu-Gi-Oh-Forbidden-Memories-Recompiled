#ifndef FIELDS_3D_ARENA_DK_MESH_H
#define FIELDS_3D_ARENA_DK_MESH_H

#include "terrain_mesh.h"

/* The Duelist Kingdom arena as tools/pc/fields_3d_arena_model.py makes it
 * (arena_dk_mesh.c, from tools/pc/fields_3d_models/arena_dk/), with the table
 * the cards stand on and both pods: world units
 * (26.5 to the model's metre), y down with the platform's top at y 0
 * (ArenaDk_Build adds the ground's height), the player's end at -z. Its
 * pictures are on its own atlas page (arena_dk.h); every rectangle keeps 2
 * texels inside its square there, as the other pages' do. The converter's test checks these numbers
 * against what it measures. */

#define ARENA_DK_HALF_X 221      /* the platform's half width */
#define ARENA_DK_HALF_Z 410      /* ...and half length */
#define ARENA_DK_RISE 46         /* its height: its top over the ground round it */
#define ARENA_DK_FLAME_COUNT 4
#define ARENA_DK_POD 1           /* the red pod: ARENA_DK_GROUPS[1], and the object the portrait and the visors fade with */
#define ARENA_DK_POD_BLUE 11     /* the player's blue pod: ARENA_DK_GROUPS[11], with its portrait and visors */
/* The table the cards stand on (the model's zone pictures on the game's own zones), lying just over the
 * platform's top: each zone at y -2, and its grid's colour at y -1 in strips between the zones and round them,
 * out to +-ARENA_DK_TABLE_HALF_X x +-ARENA_DK_TABLE_HALF_Z. The trim's lid lies at the platform's top, y 0, under
 * the table, and is cut away beneath it: a frame round the table, reaching 2 units under the grid's border.
 * terrain.c draws the ground pieces of one rank highest last, so the lid, the grid, the zones and the decks
 * (y -5) are drawn in that order whatever the camera. */
#define ARENA_DK_TABLE_HALF_X 200
#define ARENA_DK_TABLE_HALF_Z 276
#define ARENA_DK_TABLE_Y (-2)
/* The table's zones, as the converter lays them (TABLE_X, TABLE_Z): the bounds of its five columns, -x to +x,
 * and of its eight rows, the player's end to the opponent's. Each zone keeps 2 units inside its cell, the
 * grid's lines between. */
#define ARENA_DK_ZONE_X_BOUNDS {-175, -105, -35, 35, 105, 175}
#define ARENA_DK_ZONE_Z_BOUNDS {-276, -196, -127, -63, 0, 63, 127, 196, 276}
/* The visors' ten digits: digit d's square at u ARENA_DK_DIGIT_U + d * ARENA_DK_DIGIT_W. */
#define ARENA_DK_DIGIT_U 64
#define ARENA_DK_DIGIT_V 224
#define ARENA_DK_DIGIT_W 16
#define ARENA_DK_DIGIT_H 16

/* A rectangle the sceneries keep out of, inclusive. */
typedef struct {
    short x0, z0, x1, z1;
} ArenaDkBox;

/* A face of the arena drawn on: p0 p1 its top edge, left to right as seen
 * from in front of it, p2 p3 its bottom edge; and that face's shade. */
typedef struct {
    TerrainPoint p[4];
    unsigned char shade;
} ArenaDkPanel;

/* A projector's flame: a cone round x, z from y_bottom up to y_top. */
typedef struct {
    short x, z, radius, y_bottom, y_top;
    TerrainTexture texture;
} ArenaDkFlame;

/* ARENA_DK_FACES[first .. first + count) are one object, standing at ox, oz.
 * Group 0 is the ground: the platform's body and its decks, no object. */
typedef struct {
    unsigned short first, count;
    short ox, oz;
} ArenaDkGroup;

extern const TerrainQuad ARENA_DK_FACES[];
extern const int ARENA_DK_FACE_COUNT;
extern const ArenaDkGroup ARENA_DK_GROUPS[];
extern const int ARENA_DK_GROUP_COUNT;
extern const ArenaDkBox ARENA_DK_KEEP_OUT[];
extern const int ARENA_DK_KEEP_OUT_COUNT;
extern const ArenaDkFlame ARENA_DK_FLAMES[ARENA_DK_FLAME_COUNT];
/* The red pod's two life point visors, on its sides: x > 0 first. */
extern const ArenaDkPanel ARENA_DK_VISORS[2];
/* Where the opponent's portrait stands in the red pod, facing the player. */
extern const ArenaDkPanel ARENA_DK_PORTRAIT;
/* The blue pod's two life point visors, on its sides: x > 0 first. */
extern const ArenaDkPanel ARENA_DK_VISORS_BLUE[2];
/* Where the player's portrait stands in the blue pod, facing the opponent's end. */
extern const ArenaDkPanel ARENA_DK_PORTRAIT_BLUE;

#endif
