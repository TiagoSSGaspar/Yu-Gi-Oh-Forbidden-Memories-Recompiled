/* The field's own floor on the Duelist Kingdom table (arena_dk_floor.h). */
#include "arena_dk_floor.h"
#include "arena_dk_mesh.h"

/* The palettes are the floor column's own rows 254 and 255, and the column lies in VRAM from y 256: they are at
 * VRAM rows 510 and 511, as the mat's polygons name them (board_model.py, clut_word). */
static const ArenaDkFloorPiece PIECES[ARENA_DK_ROWS] = {
    {208, 46, 640, 511, 1}, /* the player's end: the centre strip, turned round as on the near half */
    {156, 52, 688, 510, 0}, /* the player's magic and trap zones: their back row */
    {104, 52, 672, 510, 0}, /* the player's monster zones: their front row */
    {208, 46, 640, 511, 1}, /* the middle's near half: the centre strip turned round, as the game draws it */
    {208, 46, 640, 511, 0}, /* the middle's far half: the centre strip */
    {52, 52, 656, 510, 0},  /* the opponent's monster zones: their front row */
    {0, 52, 640, 510, 0},   /* the opponent's magic and trap zones: their back row */
    {208, 46, 640, 511, 0}, /* the opponent's end: the centre strip */
};
static const short ZONE_X[ARENA_DK_COLUMNS + 1] = ARENA_DK_ZONE_X_BOUNDS;
static const short ZONE_Z[ARENA_DK_ROWS + 1] = ARENA_DK_ZONE_Z_BOUNDS;

const ArenaDkFloorPiece *ArenaDkFloor_Piece(int row)
{
    return row >= 0 && row < ARENA_DK_ROWS ? &PIECES[row] : 0;
}

/* The piece's texel at a column's left edge (side 0) or right edge (side 1): five columns side by side over
 * its 256 texels, as the mat lays the zones across them (measured on the mat's own polygons: x -175..175 reads
 * u 0..255, u growing with x, the centre strip's ends a few texels short of that). */
static int column_u(int column, int side)
{
    return column * 51 + side * 51;
}

void ArenaDkFloor_Uv(int row, int column, int at_right, int at_far, unsigned char *u, unsigned char *v)
{
    const ArenaDkFloorPiece *p = ArenaDkFloor_Piece(row);
    int right = at_right, top = at_far;
    if (!p || column < 0 || column >= ARENA_DK_COLUMNS) {
        *u = 0;
        *v = 0;
        return;
    }
    if (p->turned) {
        right = !right;
        top = !top;
    }
    *u = (unsigned char)column_u(p->turned ? ARENA_DK_COLUMNS - 1 - column : column, right);
    *v = (unsigned char)(top ? p->v : p->v + p->h - 1);
}

int ArenaDkFloor_ZoneAt(int x, int z, int *row, int *column)
{
    int r, c;
    for (r = 0; r < ARENA_DK_ROWS; r++) {
        if (z < ZONE_Z[r] || z >= ZONE_Z[r + 1]) continue;
        for (c = 0; c < ARENA_DK_COLUMNS; c++) {
            if (x < ZONE_X[c] || x >= ZONE_X[c + 1]) continue;
            *row = r;
            *column = c;
            return 1;
        }
    }
    return 0;
}

int ArenaDkFloor_Shows(int terrain, int floor, int ring, int distance)
{
    if (terrain == 0 || terrain != floor) return 0;
    return ring < 0 || distance < ring;
}

void ArenaDkFloor_Start(ArenaDkFloorState *state, int terrain, int loading)
{
    state->floor = loading ? -1 : terrain;
    state->waiting = 0;
    state->seen_down = 0;
}

void ArenaDkFloor_Step(ArenaDkFloorState *state, int terrain, int loaded, int reading)
{
    if (terrain == state->floor) {
        state->waiting = 0;
        state->seen_down = 0;
        return;
    }
    if (state->waiting == 0) state->seen_down = 0;   /* a new change: what `loaded` said before is not about it */
    state->waiting++;
    if (!loaded) state->seen_down = 1;
    /* The new floor is being read over the old one, which the old scenery's zones still show while it sinks (with
     * a long "frames"): from now on VRAM holds neither whole, so no zone shows a floor until the read is done. */
    if (reading) state->floor = -1;
    if ((loaded && state->seen_down) || state->waiting >= ARENA_DK_FLOOR_WAIT) {
        state->floor = terrain;
        state->waiting = 0;
        state->seen_down = 0;
    }
}
