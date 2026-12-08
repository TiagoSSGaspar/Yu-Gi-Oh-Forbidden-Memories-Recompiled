#ifdef NDEBUG
#undef NDEBUG
#endif
#include "pc/mods/art_convert.h"
#include <assert.h>
#include <png.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char *slurp(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    unsigned char *data;
    long n;
    assert(f);
    fseek(f, 0, SEEK_END); n = ftell(f); rewind(f);
    data = malloc((size_t)n);
    assert(data && fread(data, 1, (size_t)n, f) == (size_t)n);
    fclose(f);
    *size = (size_t)n;
    return data;
}

int main(int argc, char **argv)
{
    char why[200], out[1024];
    size_t size;
    unsigned char *jpeg;
    png_image image;
    unsigned char *rgb;
    assert(argc == 3); /* the fixture, a scratch folder */
    jpeg = slurp(argv[1], &size);
    snprintf(out, sizeof(out), "%s/art.png", argv[2]);
    assert(ArtConvert_JpegToPng(jpeg, size, out, 16, 12, why, sizeof(why)));
    memset(&image, 0, sizeof(image));
    image.version = PNG_IMAGE_VERSION;
    assert(png_image_begin_read_from_file(&image, out));
    assert(image.width == 16 && image.height == 12);
    image.format = PNG_FORMAT_RGB;
    rgb = malloc(PNG_IMAGE_SIZE(image));
    assert(png_image_finish_read(&image, NULL, rgb, 0, NULL));
    assert(rgb[0] > 200 && rgb[2] < 60);                       /* left: red */
    assert(rgb[(15) * 3 + 2] > 200 && rgb[(15) * 3] < 60);     /* right: blue */
    /* Not a JPEG, cut short, empty: refused with a reason, nothing written. */
    remove(out);
    assert(!ArtConvert_JpegToPng((const unsigned char *)"not a jpeg", 10, out, 16, 12, why, sizeof(why)) && why[0]);
    assert(!ArtConvert_JpegToPng(jpeg, size / 3, out, 16, 12, why, sizeof(why)));
    assert(!ArtConvert_JpegToPng(jpeg, 0, out, 16, 12, why, sizeof(why)));
    assert(!fopen(out, "rb"));
    free(rgb); free(jpeg);
    puts("art convert: passed");
    return 0;
}
