#ifndef FIELDS_3D_ARENA_DK_PORTRAIT_H
#define FIELDS_3D_ARENA_DK_PORTRAIT_H

/* The pods' portraits, read from the disc (arena_dk_portrait.c). The
 * opponent's, for the red pod: Free Duel's portrait bank in WA_MRG.MRG, at
 * 0xF55000, one 0x980-byte record a duelist id (notes/mrg-files.md): a 48 x 48
 * 8-bit picture and its 64 colours. */
#define ARENA_DK_PORTRAIT_SIDE 48
#define ARENA_DK_PORTRAIT_BYTES 0x980
#define ARENA_DK_PORTRAIT_BANK 0xF55000
#define ARENA_DK_PORTRAIT_MAX_SECTORS 3  /* the most sectors a record spans */

/* The player's portrait for the blue pod: the campaign's dialogue portraits (WA_MRG.MRG 0xF35000, 25 records
 * of the same layout, notes/dialog-portrait-bank.md); record 9 is the prince as the Pharaoh, as the story
 * shows him. */
#define ARENA_DK_PLAYER_BANK 0xF35000
#define ARENA_DK_PLAYER_RECORD 9

/* Where the record at byte `at` of WA_MRG.MRG starts: its sector and its offset in that sector. Returns how
 * many sectors from there hold the whole record. */
int ArenaDkPortrait_LocateAt(long at, int *sector, int *offset);
/* Where duelist `duelist`'s record starts: its sector within WA_MRG.MRG and
 * its offset in that sector. Returns how many sectors from there hold the
 * whole record: 2, or 3 when it starts late in a sector (duelist 5 at 0x780). */
int ArenaDkPortrait_Locate(int duelist, int *sector, int *offset);
/* The record's picture as 48 x 48 16-bit texels, rows top to bottom, each its
 * palette colour as the game's CLUT gives it (a colour the CLUT holds as 0 is
 * transparent to the GPU). */
void ArenaDkPortrait_Convert(const unsigned char *record, unsigned short *texels);

#endif
