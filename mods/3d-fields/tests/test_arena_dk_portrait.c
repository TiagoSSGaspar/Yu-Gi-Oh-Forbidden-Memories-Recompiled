/* Host test of arena_dk_portrait.c. */
#include "arena_dk_portrait.h"
#include <stdio.h>

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

int main(void)
{
    static unsigned char record[ARENA_DK_PORTRAIT_BYTES];
    static unsigned short texels[ARENA_DK_PORTRAIT_SIDE * ARENA_DK_PORTRAIT_SIDE];
    int sector, offset, sectors, id, i;

    /* Free Duel's bank at WA_MRG.MRG 0xF55000, 0x980 bytes a duelist id. */
    sectors = ArenaDkPortrait_Locate(0, &sector, &offset);
    CHECK(sector == 0x1EAA && offset == 0);
    CHECK(sectors == 2);
    sectors = ArenaDkPortrait_Locate(1, &sector, &offset);
    CHECK(sector == 0x1EAB && offset == 0x180);
    CHECK(sectors == 2);
    sectors = ArenaDkPortrait_Locate(5, &sector, &offset);
    CHECK(offset == 0x780);
    CHECK(sectors == 3);
    sectors = ArenaDkPortrait_Locate(39, &sector, &offset);
    CHECK(sector == 0x1ED8 && offset == 0x280);
    CHECK(sectors == 2);
    for (id = 0; id <= 39; id++) {
        sectors = ArenaDkPortrait_Locate(id, &sector, &offset);
        CHECK(offset >= 0 && offset < 2048);
        CHECK(sectors == (offset + ARENA_DK_PORTRAIT_BYTES + 2047) / 2048);
        CHECK(sectors <= ARENA_DK_PORTRAIT_MAX_SECTORS);
        CHECK(offset + ARENA_DK_PORTRAIT_BYTES <= sectors * 2048);
    }

    {
        int at_sector, at_offset, at_sectors;
        /* The Pharaoh: the campaign's dialogue record 9, 0xF35000 + 9 * 0x980 = 0xF3A580. */
        at_sectors = ArenaDkPortrait_LocateAt(ARENA_DK_PLAYER_BANK + (long)ARENA_DK_PLAYER_RECORD * ARENA_DK_PORTRAIT_BYTES,
                                              &at_sector, &at_offset);
        CHECK(at_sector == 0x1E74 && at_offset == 0x580 && at_sectors == 2);
        /* Locate is LocateAt on Free Duel's bank. */
        at_sectors = ArenaDkPortrait_Locate(5, &at_sector, &at_offset);
        CHECK(at_sectors == 3 && at_offset == 0x780);
    }

    for (i = 0; i < 48 * 48; i++) record[i] = (unsigned char)(i % 64);
    for (i = 0; i < 64; i++) {
        unsigned c = 0x0400u + (unsigned)i * 3u;
        record[0x900 + 2 * i] = (unsigned char)(c & 0xFF);
        record[0x900 + 2 * i + 1] = (unsigned char)(c >> 8);
    }
    ArenaDkPortrait_Convert(record, texels);
    for (i = 0; i < 48 * 48; i++) CHECK(texels[i] == 0x0400u + (unsigned)(i % 64) * 3u);
    record[5] = 200;   /* past the 64 colours: its low six bits */
    ArenaDkPortrait_Convert(record, texels);
    CHECK(texels[5] == 0x0400u + (200u & 63u) * 3u);

    printf("%d failures\n", failures);
    return failures != 0;
}
