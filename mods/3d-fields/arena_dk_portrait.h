#ifndef FIELDS_3D_ARENA_DK_PORTRAIT_H
#define FIELDS_3D_ARENA_DK_PORTRAIT_H

/* The opponent's portrait for the red pod (arena_dk_portrait.c): Free Duel's
 * portrait bank in WA_MRG.MRG, at 0xF55000, one 0x980-byte record a duelist
 * id (notes/mrg-files.md): a 48 x 48 8-bit picture and its 64 colours. */
#define ARENA_DK_PORTRAIT_SIDE 48
#define ARENA_DK_PORTRAIT_BYTES 0x980
#define ARENA_DK_PORTRAIT_BANK 0xF55000

/* Where duelist `duelist`'s record starts: its sector within WA_MRG.MRG and
 * its offset in it. Two sectors from there hold the whole record. */
void ArenaDkPortrait_Locate(int duelist, int *sector, int *offset);
/* The record's picture as 48 x 48 16-bit texels, rows top to bottom, each its
 * palette colour as the game's own CLUT gives it (0 stays transparent). */
void ArenaDkPortrait_Convert(const unsigned char *record, unsigned short *texels);

#endif
