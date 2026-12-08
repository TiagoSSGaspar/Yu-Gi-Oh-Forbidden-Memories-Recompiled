#ifndef MEMORIES_PC_MODS_ART_CONVERT_H
#define MEMORIES_PC_MODS_ART_CONVERT_H
#include <stddef.h>

#define ART_CONVERT_WIDTH 408
#define ART_CONVERT_HEIGHT 384

/* `size` bytes of a JPEG (baseline or progressive) into a PNG at `png_path`:
 * the middle of the picture at width:height's shape, scaled to width x
 * height (area average when shrinking, bilinear when growing), RGB.
 * Written to png_path as is (the caller writes to a .part and renames).
 * 1, else 0 with a short English reason in `why`; a picture over 4096
 * pixels a side is refused. Thread-safe. */
int ArtConvert_JpegToPng(const unsigned char *data, size_t size, const char *png_path, int width, int height,
                         char *why, size_t why_size);

#endif
