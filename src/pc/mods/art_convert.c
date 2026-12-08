/* A downloaded JPEG into the PNG a card's art is (art_convert.h). The decoder
 * is Sean Barrett's stb_image, JPEG only, vendored unchanged in
 * src/pc/third_party/stb_image.h (see src/pc/third_party/README.md). Its
 * warnings are the upstream file's and are not ours to fix. */
#include "pc/compat/fs.h"
#include "art_convert.h"
#include <png.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STBI_FAILURE_USERMSG
/* The decoder refuses a bigger picture before it allocates anything for it: a
 * downloaded file could otherwise declare 16000 pixels a side and take a
 * gigabyte. A card's cropped picture is 624x624. */
#define STBI_MAX_DIMENSIONS 4096
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wsign-compare"
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wimplicit-fallthrough"
#pragma clang diagnostic ignored "-Wmissing-field-initializers"
#pragma clang diagnostic ignored "-Wunused-parameter"
#pragma clang diagnostic ignored "-Wcast-qual"
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wimplicit-fallthrough"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#pragma GCC diagnostic ignored "-Wpedantic"
#endif
#include "pc/third_party/stb_image.h"

static void fail(char *why, size_t why_size, const char *text)
{
    if (why && why_size) snprintf(why, why_size, "%s", text);
}

/* The source box [cx, cx+cw) x [cy, cy+ch) of `rgb` (row width `stride` pixels) to width x height. */
static void scale(const unsigned char *rgb, int stride, int cx, int cy, int cw, int ch, unsigned char *out,
                  int width, int height)
{
    int x, y, c;
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            if (cw >= width && ch >= height) { /* shrinking: the average of the box */
                int x0 = cx + (int)((long long)x * cw / width), x1 = cx + (int)((long long)(x + 1) * cw / width);
                int y0 = cy + (int)((long long)y * ch / height), y1 = cy + (int)((long long)(y + 1) * ch / height);
                long sum[3] = {0, 0, 0};
                long n;
                int sx, sy;
                if (x1 <= x0) x1 = x0 + 1;
                if (y1 <= y0) y1 = y0 + 1;
                for (sy = y0; sy < y1; sy++)
                    for (sx = x0; sx < x1; sx++)
                        for (c = 0; c < 3; c++) sum[c] += rgb[((size_t)sy * stride + sx) * 3 + c];
                n = (long)(x1 - x0) * (y1 - y0);
                for (c = 0; c < 3; c++) out[((size_t)y * width + x) * 3 + c] = (unsigned char)((sum[c] + n / 2) / n);
            } else { /* growing: bilinear at the pixel's centre */
                double fx = ((x + 0.5) * cw / width) - 0.5, fy = ((y + 0.5) * ch / height) - 0.5;
                int ix, iy, jx, jy;
                double tx, ty;
                if (fx < 0) fx = 0;
                if (fy < 0) fy = 0;
                ix = (int)fx; iy = (int)fy;
                tx = fx - ix; ty = fy - iy;
                jx = ix + 1 < cw ? ix + 1 : cw - 1;
                jy = iy + 1 < ch ? iy + 1 : ch - 1;
                for (c = 0; c < 3; c++) {
                    double a = rgb[((size_t)(cy + iy) * stride + cx + ix) * 3 + c];
                    double b = rgb[((size_t)(cy + iy) * stride + cx + jx) * 3 + c];
                    double d = rgb[((size_t)(cy + jy) * stride + cx + ix) * 3 + c];
                    double e = rgb[((size_t)(cy + jy) * stride + cx + jx) * 3 + c];
                    double v = (a * (1 - tx) + b * tx) * (1 - ty) + (d * (1 - tx) + e * tx) * ty;
                    out[((size_t)y * width + x) * 3 + c] = (unsigned char)(v + 0.5);
                }
            }
        }
    }
}

int ArtConvert_JpegToPng(const unsigned char *data, size_t size, const char *png_path, int width, int height,
                         char *why, size_t why_size)
{
    int w = 0, h = 0, n = 0, cx, cy, cw, ch;
    unsigned char *rgb, *out;
    png_image image;
    int ok;
    FILE *file;
    if (!data || size == 0) { fail(why, why_size, "the picture is empty"); return 0; }
    if (size > 0x7fffffffu || width < 1 || height < 1) { fail(why, why_size, "the picture is too big"); return 0; }
    rgb = stbi_load_from_memory(data, (int)size, &w, &h, &n, 3);
    if (!rgb) { fail(why, why_size, "the picture is not a readable JPEG"); return 0; }
    if (w < 1 || h < 1 || w > STBI_MAX_DIMENSIONS || h > STBI_MAX_DIMENSIONS) {
        stbi_image_free(rgb);
        fail(why, why_size, "the picture's size is not supported");
        return 0;
    }
    cx = cy = 0; cw = w; ch = h;
    if ((long long)w * height > (long long)h * width) { /* too wide: cut the sides */
        cw = (int)((long long)h * width / height);
        if (cw < 1) cw = 1;
        cx = (w - cw) / 2;
    } else { /* too tall: cut top and bottom */
        ch = (int)((long long)w * height / width);
        if (ch < 1) ch = 1;
        cy = (h - ch) / 2;
    }
    out = malloc((size_t)width * height * 3);
    if (!out) { stbi_image_free(rgb); fail(why, why_size, "out of memory"); return 0; }
    scale(rgb, w, cx, cy, cw, ch, out, width, height);
    stbi_image_free(rgb);
    memset(&image, 0, sizeof(image));
    image.version = PNG_IMAGE_VERSION;
    image.width = (png_uint_32)width;
    image.height = (png_uint_32)height;
    image.format = PNG_FORMAT_RGB;
    file = fopen(png_path, "wb");
    ok = file && png_image_write_to_stdio(&image, file, 0, out, 0, NULL);
    if (file && fclose(file) != 0) ok = 0;
    png_image_free(&image);
    free(out);
    if (!ok) {
        remove(png_path);
        fail(why, why_size, "the PNG could not be written");
        return 0;
    }
    return 1;
}
