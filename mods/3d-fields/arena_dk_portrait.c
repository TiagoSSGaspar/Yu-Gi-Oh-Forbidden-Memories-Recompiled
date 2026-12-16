/* Both pods' portraits from the disc: the player's and the opponent's (arena_dk_portrait.h). */
#include "arena_dk_portrait.h"

int ArenaDkPortrait_LocateAt(long at, int *sector, int *offset)
{
    *sector = (int)(at / 2048);
    *offset = (int)(at % 2048);
    return (*offset + ARENA_DK_PORTRAIT_BYTES + 2047) / 2048;
}

int ArenaDkPortrait_Locate(int duelist, int *sector, int *offset)
{
    return ArenaDkPortrait_LocateAt(ARENA_DK_PORTRAIT_BANK + (long)duelist * ARENA_DK_PORTRAIT_BYTES, sector, offset);
}

void ArenaDkPortrait_Convert(const unsigned char *record, unsigned short *texels)
{
    const unsigned char *palette = record + ARENA_DK_PORTRAIT_SIDE * ARENA_DK_PORTRAIT_SIDE;
    int i;
    for (i = 0; i < ARENA_DK_PORTRAIT_SIDE * ARENA_DK_PORTRAIT_SIDE; i++) {
        int index = record[i] & 63;
        texels[i] = (unsigned short)(palette[2 * index] | palette[2 * index + 1] << 8);
    }
}
