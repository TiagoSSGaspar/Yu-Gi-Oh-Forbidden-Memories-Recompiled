#define _POSIX_C_SOURCE 200809L
/* GameFiles_OtherRegion names the disc a player picked when it is another
 * region's, and says nothing for the USA disc or for anything that is not
 * one of the game's discs. Tiny synthetic raw images, no game data. */
#include "pc/compat/posix.h"
#include "pc/platform/game_files.h"
#include "scratch.h"
#include <assert.h>
#include <string.h>

/* game_files.c's other entry points, not called here, need these. */
const char *Paths_ProgramDir(void) { return "."; }
const char *Paths_UserDir(void) { return "."; }
int Paths_User(char *out, size_t size, const char *leaf) { return snprintf(out, size, "%s", leaf) >= (int)size ? -1 : 0; }
int Paths_Program(char *out, size_t size, const char *leaf) { return Paths_User(out, size, leaf); }
void Paths_WriteBegin(void) {}
const char *Paths_WriteError(char *out, size_t size, const char *path)
{
    snprintf(out, size, "%s: failed.", path);
    return out;
}
int Platform_SelectDisc(char *path, size_t size, char *why, size_t why_size)
{
    (void)path; (void)size; (void)why; (void)why_size;
    return 0;
}
void Platform_ShowError(const char *title, const char *message) { (void)title; (void)message; }

static char root[SCRATCH_MAX], path[SCRATCH_MAX + 32];

static void little(unsigned char *p, unsigned value)
{
    p[0] = value; p[1] = value >> 8; p[2] = value >> 16; p[3] = value >> 24;
}

/* A raw MODE2/2352 image: the PVD at sector 16, a root directory at sector 20
 * with one file name (when `name` is given), and `sectors` sectors in all. */
static void make_image(const char *name, int sectors)
{
    unsigned char raw[2352] = {0};
    FILE *file = fopen(path, "wb");
    int sector;
    assert(file);
    for (sector = 0; sector < sectors; sector++) {
        unsigned char *data = raw + 24;
        memset(raw, 0, sizeof(raw));
        if (sector == 16) {
            data[0] = 1; memcpy(data + 1, "CD001", 5);
            little(data + 158, 20); little(data + 166, 2048);
        } else if (sector == 20 && name) {
            size_t length = strlen(name);
            data[0] = (unsigned char)(33 + length + 1);
            little(data + 2, 21); little(data + 10, 4096);
            data[25] = 0; /* a file */
            data[32] = (unsigned char)length;
            memcpy(data + 33, name, length);
            data[33 + length] = ';';
        } else if (sector == 21) memcpy(data, "PS-X EXE", 8);
        assert(fwrite(raw, 1, sizeof(raw), file) == sizeof(raw));
    }
    assert(!fclose(file));
}

static const char *region_of(void)
{
    FILE *file = fopen(path, "rb");
    const char *region;
    assert(file);
    region = GameFiles_OtherRegion(file);
    fclose(file);
    return region;
}

static void check(const char *name, int sectors, const char *expected)
{
    make_image(name, sectors);
    {
        const char *region = region_of();
        if (!expected) assert(!region);
        else assert(region && !strcmp(region, expected));
    }
    assert(!remove(path));
}

int main(void)
{
    assert(scratch_dir(root, sizeof(root), "memories-region"));
    assert(snprintf(path, sizeof(path), "%s/disc.bin", root) < (int)sizeof(path));
    check("SLUS_014.11", 23, NULL);
    check("SLES_039.47", 23, "the European disc (English, SLES-03947)");
    check("SLES_039.48", 23, "the European disc (French, SLES-03948)");
    check("SLES_039.49", 23, "the European disc (German, SLES-03949)");
    check("SLES_039.50", 23, "the European disc (Italian, SLES-03950)");
    check("SLES_039.51", 23, "the European disc (Spanish, SLES-03951)");
    check("SLPM_863.98", 23, "the Japanese disc (SLPM-86398)");
    check("SLES_039.52", 23, NULL);  /* not one of the five PAL discs */
    check("README.TXT", 23, NULL);   /* an ISO, not the game */
    check(NULL, 23, NULL);           /* no files at all */
    check("SLES_039.47", 17, NULL);  /* cut short after the PVD */
    check("SLES_039.47", 20, NULL);  /* cut short before the root directory */
    check("SLES_039.47", 21, NULL);  /* cut short before its executable's sector */
    {
        FILE *file = fopen(path, "wb"); /* empty */
        assert(file && !fclose(file));
        assert(!region_of());
        assert(!remove(path));
    }
    /* scratch_dir removes the folder when the test exits */
    return 0;
}
