#ifndef FIELDS_3D_ARENA_DK_FLOOR_H
#define FIELDS_3D_ARENA_DK_FLOOR_H

#include "terrain_mesh.h"

/* The field's own floor on the Duelist Kingdom table. On every field but the plain board, the table's zones
 * show the floor the game draws its gold mat with: the first column of the board's phase, which the game
 * keeps in VRAM at ARENA_DK_FLOOR_X, ARENA_DK_FLOOR_Y, four bits a texel, five pieces each read through its
 * own palette (tools/pc/fm_editor/board_art.py), and which a field card loads again. Nothing here knows the
 * game, so it is tested on the host (tests/test_arena_dk_floor.c). */

#define ARENA_DK_FLOOR_X 640
#define ARENA_DK_FLOOR_Y 256
#define ARENA_DK_ROWS 8       /* the table's rows, the player's end (0) to the opponent's (7) */
#define ARENA_DK_COLUMNS 5    /* its columns, -x to +x */
/* Frames a field's floor is waited for, after the field changes or from a state loaded in the middle of the field
 * effect (ArenaDkFloor_Start's `loading`), when the effect never says it has loaded it: then it is taken as
 * loaded. */
#define ARENA_DK_FLOOR_WAIT 600

/* The piece of the floor a row shows: its texel rows v .. v + h - 1, its palette's place in VRAM, and whether
 * it is turned round (the far side at the piece's bottom), as the game draws the centre strip's near half. */
typedef struct {
    unsigned char v, h;
    short clut_x, clut_y;
    unsigned char turned;
} ArenaDkFloorPiece;

/* Row `row`'s piece, or 0 for a row the table does not have. */
const ArenaDkFloorPiece *ArenaDkFloor_Piece(int row);
/* The texel a corner of the zone at `row`, `column` reads: at its +x edge when `at_right`, at its +z edge
 * when `at_far`. With `whole_centre` (a mod's field that sets "mirror": false), the rows that show the centre
 * strip read its one picture once across the middle, as the game's mat then does: the far half its top half,
 * the near half its bottom half, neither turned round. */
void ArenaDkFloor_Uv(int row, int column, int at_right, int at_far, int whole_centre, unsigned char *u,
                     unsigned char *v);
/* The zone x, z lies in: 1 with its row and column, 0 outside every zone. */
int ArenaDkFloor_ZoneAt(int x, int z, int *row, int *column);
/* The zone a quad of the built table is: a piece of the ground (object 0) whose four corners all lie at the
 * zones' height, ARENA_DK_TABLE_Y over the platform's top at `ground` (the grid lies at -1, the decks at -5),
 * placed by its middle. 1 with its row and column, 0 for any other quad. */
int ArenaDkFloor_ZoneOf(const TerrainQuad *q, int ground, int *row, int *column);
/* Whether a zone `distance` from the board's middle shows the floor: `terrain` the field whose scenery is
 * shown (0 the plain board), `floor` the field whose floor the game has loaded, `ring` the scan ring's radius
 * while a field switch runs, -1 otherwise. */
int ArenaDkFloor_Shows(int terrain, int floor, int ring, int distance);

/* Which field's floor the game has in VRAM. A duel loads its field's whole package; a field card sets the
 * terrain first and reads the new floor some frames later (`reading`), then says it is loaded (`loaded`). */
typedef struct {
    int floor;      /* the field whose floor is loaded, -1 none while a floor is being read */
    int waiting;    /* frames since the terrain changed away from `floor`, 0 when it has not */
    int seen_down;  /* `loaded` has been down since the change, so its next rise is this field's */
} ArenaDkFloorState;

/* A duel shown from scratch on `terrain`: its floor is loaded, unless `loading`: the field effect has set the
 * terrain but not yet read its floor into VRAM; the floor is then waited for as on a switch. */
void ArenaDkFloor_Start(ArenaDkFloorState *state, int terrain, int loading);
/* Each frame: `terrain` the duel's field now, `loaded` 1 while the field effect says its floor is loaded,
 * `reading` 1 while it reads a floor into VRAM and has not yet said so. */
void ArenaDkFloor_Step(ArenaDkFloorState *state, int terrain, int loaded, int reading);

#endif
