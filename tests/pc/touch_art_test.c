/* The touch buttons' pictures (src/pc/platform/touch_pad_art.c) on a made-up
 * disc, and the drawn ones (touch_pad_large_art.c): the disc's own pixels at
 * the console's resolution, the drawn buttons at Internal 2x and up, and
 * back. */
#include "pc/platform/settings.h"
#include "pc/platform/touch_pad.h"
#include "pc/platform/touch_pad_art.h"
#include "pc/platform/touch_pad_large_art.h"
#include "pc/sdk/disc.h"
#include "pc/text/overlay_text.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BOOT = 0x1690, SIDE = 64, GROUND = 0x204060 };

static int internal_scale = 1, held = -1, only = TOUCH_CROSS, side = SIDE, shown = 1, opacity = 100, unreadable;
static unsigned disc_reads;
static uint32_t pixels[SIDE * SIDE];

/* The disc: every texel of the button page is a texel of a 16 x 16 ring
 * (color 2) with a clear outside, or an arrow's half for the arrows' cells. */
static int texel(int u, int v)
{
    int x = u & 15, y = v & 15, dx = 2 * x - 15, dy = 2 * y - 15, d = dx * dx + dy * dy;
    if (u >= 96 && u < 112 && v >= 160 && v < 176) return x >= 4 && x - 4 >= (y < 8 ? 7 - y : y - 8) ? 3 : 0;
    return d > 225 ? 0 : d > 81 ? 2 : 1;
}

int Memories_DiscFileInfo(const char *path, int *lba, unsigned *size)
{
    (void)path;
    *lba = 0;
    *size = 0x10000000u;
    return unreadable ? -1 : 0;
}

int Memories_DiscReadSectors(int lba, int sectors, void *out)
{
    unsigned char *bytes = out;
    int s, i;
    disc_reads++;
    memset(out, 0, (size_t)sectors * 2048);
    for (s = 0; s < sectors; s++) {
        int sector = lba + s - BOOT;
        for (i = 0; i < 2048; i++) {
            if (sector >= 0 && sector < 48) { /* a block 128 bytes wide, 16 rows */
                int u = i % 128 * 2, v = sector % 16 * 16 + i / 128;
                bytes[s * 2048 + i] = (unsigned char)(texel(u, v) | texel(u + 1, v) << 4);
            }
        }
    }
    if (lba == BOOT + 48 || lba == BOOT + 50) { /* every palette: clear, red, blue, green */
        for (i = 0; i + 8 <= sectors * 2048; i += 32) memcpy(bytes + i, "\0\0\x1f\0\0\x7c\xe0\x03", 8);
    }
    return sectors;
}

int Settings_Get(SettingId id) { return id == SET_INTERNAL_SCALE ? internal_scale : id == SET_TOUCH_OPACITY ? opacity : 0; }
int TouchPad_Style(void) { return TOUCH_STYLE_GAME; }
int TouchPad_Shown(void) { return shown; }
int TouchPad_Held(TouchButton button) { return (int)button == held; }
int TouchPad_Rect(TouchButton button, int *x, int *y, int *w, int *h)
{
    if ((int)button != only) return 0;
    *x = *y = 0;
    *w = *h = side;
    return 1;
}
int TouchPad_Editing(void) { return 0; }
int TouchPad_EditSelected(TouchButton button) { (void)button; return 0; }
int TouchPad_EditControlRect(TouchEditControl control, int *x, int *y, int *w, int *h)
{
    (void)control;
    *x = *y = *w = *h = 0;
    return 0;
}
const char *TouchPad_EditControlName(TouchEditControl control) { (void)control; return ""; }
int TouchPad_EditHint(const char **text) { *text = ""; return 0; }
void TouchPadArt_DrawSimple(MenuCanvas *canvas, int *x, int *y, int *w, int *h)
{
    (void)canvas;
    *x = *y = *w = *h = 0;
}
int OverlayText_Width(const char *text, int size) { (void)text; return size; }
void OverlayText_Draw(MenuCanvas *canvas, int x, int middle, int right, const char *text, int size, uint32_t color)
{
    (void)canvas; (void)x; (void)middle; (void)right; (void)text; (void)size; (void)color;
}

void OverlayText_Blend(const MenuCanvas *canvas, int x, int y, uint32_t color, unsigned alpha)
{
    uint32_t *at = canvas->pixels + (size_t)y * (size_t)canvas->stride + (size_t)x, under = *at;
    assert(x >= 0 && y >= 0 && x < canvas->width && y < canvas->height && alpha <= 255);
#define MIX(shift) ((((color >> shift) & 255) * alpha + ((under >> shift) & 255) * (255 - alpha)) / 255)
    *at = MIX(16) << 16 | MIX(8) << 8 | MIX(0);
#undef MIX
}

static void draw(int button)
{
    MenuCanvas canvas;
    int x, y, w, h, i;
    memset(&canvas, 0, sizeof(canvas));
    canvas.pixels = pixels;
    canvas.width = canvas.height = canvas.stride = SIDE;
    for (i = 0; i < SIDE * SIDE; i++) pixels[i] = GROUND;
    only = button;
    TouchPadArt_Draw(&canvas, &x, &y, &w, &h);
    assert(x == 0 && y == 0 && w == side && h == side);
}

static uint32_t disc_color(int u, int v)
{
    static const uint32_t palette[4] = {GROUND, 0xFF0000, 0x0000FF, 0x00FF00};
    return palette[texel(u, v)];
}

static void test_pictures(void)
{
    static uint32_t plain[SIDE * SIDE], small[SIDE * SIDE];
    int x, y;
    unsigned reads;
    /* The console's resolution: each texel a square of the disc's color. */
    draw(TOUCH_CROSS);
    for (y = 0; y < SIDE; y++)
        for (x = 0; x < SIDE; x++) assert(pixels[y * SIDE + x] == disc_color(16 + x / 4, 128 + y / 4));
    memcpy(plain, pixels, sizeof(plain));
    reads = disc_reads;
    draw(TOUCH_CROSS);
    assert(disc_reads == reads); /* read once */
    /* Smaller than the picture: the share of solid texels, as ever. */
    side = 8;
    draw(TOUCH_CROSS);
    memcpy(small, pixels, sizeof(small));
    for (y = 0; y < 8; y++) {
        for (x = 0; x < 8; x++) {
            unsigned r = 0, g = 0, b = 0, n = 0;
            int k;
            for (k = 0; k < 4; k++) {
                int t = texel(16 + 2 * x + (k & 1), 128 + 2 * y + (k >> 1));
                uint32_t c = disc_color(16 + 2 * x + (k & 1), 128 + 2 * y + (k >> 1));
                if (!t) continue;
                n++;
                r += c >> 16;
                g += c >> 8 & 255;
                b += c & 255;
            }
            if (n) {
                unsigned a = n * 255 / 4;
                r = (r / n * a + (GROUND >> 16 & 255) * (255 - a)) / 255;
                g = (g / n * a + (GROUND >> 8 & 255) * (255 - a)) / 255;
                b = (b / n * a + (GROUND & 255) * (255 - a)) / 255;
                assert(small[y * SIDE + x] == (r << 16 | g << 8 | b));
            } else {
                assert(small[y * SIDE + x] == GROUND);
            }
        }
    }
    side = SIDE;
    /* Above it: the drawn one. */
    internal_scale = 4;
    draw(TOUCH_CROSS);
    assert(memcmp(pixels, plain, sizeof(plain)) && pixels[0] == GROUND);
    assert(pixels[SIDE / 2 * SIDE + SIDE / 2] == 0x3942A5 && pixels[2 * SIDE + SIDE / 2] == 0x080808);
    { /* Its soft edges by their weight: each pixel the 2 x 2 of the drawn one's. */
        DiscArt art;
        int soft = 0;
        assert(TouchPadArt_LargeButton(&art, TOUCH_CROSS, 8));
        for (y = 0; y < SIDE; y++) {
            for (x = 0; x < SIDE; x++) {
                unsigned a = 0, sum[3] = {0, 0, 0}, k, c;
                uint32_t wanted = GROUND;
                for (k = 0; k < 4; k++) {
                    uint32_t at = art.pixels[(2 * y + (int)(k >> 1)) * 128 + 2 * x + (int)(k & 1)];
                    a += at >> 24;
                    for (c = 0; c < 3; c++) sum[c] += (at >> 8 * c & 255) * (at >> 24);
                }
                if (a) {
                    unsigned over = a / 4;
                    soft += over != 255;
                    for (c = 0, wanted = 0; c < 3; c++)
                        wanted |= (sum[c] / a * over + (GROUND >> 8 * c & 255) * (255 - over)) / 255 << 8 * c;
                }
                assert(pixels[y * SIDE + x] == wanted);
            }
        }
        assert(soft > 50);
        DiscArt_Free(&art);
    }
    /* Left is Right turned round, drawn too. */
    draw(TOUCH_RIGHT);
    memcpy(small, pixels, sizeof(small));
    draw(TOUCH_LEFT);
    for (y = 0; y < SIDE; y++)
        for (x = 0; x < SIDE; x++) assert(pixels[y * SIDE + x] == small[y * SIDE + SIDE - 1 - x]);
    /* Held it is drawn smaller, inside the same place. */
    draw(TOUCH_CROSS);
    assert(pixels[2 * SIDE + SIDE / 2] != GROUND);
    held = TOUCH_CROSS;
    draw(TOUCH_CROSS);
    assert(pixels[0] == GROUND && pixels[2 * SIDE + SIDE / 2] == GROUND);
    held = -1;
    /* Half see-through, half of the difference. */
    {
        uint32_t full, half;
        draw(TOUCH_CROSS);
        full = pixels[SIDE / 2 * SIDE + SIDE / 2] & 255;
        opacity = 50;
        draw(TOUCH_CROSS);
        half = pixels[SIDE / 2 * SIDE + SIDE / 2] & 255;
        opacity = 100;
        assert(full == 0xA5 && half > 0x80 && half < 0x86);
    }
    /* And back, changed while the pad was hidden. */
    shown = 0;
    internal_scale = 1;
    {
        MenuCanvas canvas;
        int w, h;
        memset(&canvas, 0, sizeof(canvas));
        TouchPadArt_Draw(&canvas, &x, &y, &w, &h);
        assert(!w && !h);
    }
    shown = 1;
    draw(TOUCH_CROSS);
    assert(!memcmp(pixels, plain, sizeof(plain)));
    TouchPadArt_Reset();
    /* A disc without them: nothing drawn, asked once, then a good one. */
    unreadable = 1;
    for (x = 0; x < 2; x++) {
        MenuCanvas canvas;
        int w, h;
        memset(&canvas, 0, sizeof(canvas));
        internal_scale = 1 + x;
        TouchPadArt_Draw(&canvas, &y, &y, &w, &h);
        assert(!w && !h);
    }
    unreadable = 0;
    internal_scale = 1;
    TouchPadArt_Reset();
    draw(TOUCH_CROSS);
    assert(!memcmp(pixels, plain, sizeof(plain)));
    TouchPadArt_Reset();
}

static uint32_t large_at(const DiscArt *art, float x, float y) /* in the disc picture's pixels */
{
    return art->pixels[(int)(y * 8) * art->width + (int)(x * 8)];
}

static void test_large(void)
{
    static const struct { int button; float x, y; uint32_t color; } spots[] = {
        {TOUCH_UP, 8, 5, 0xFF840000}, {TOUCH_UP, 8, 2.3f, 0xFF316B31}, {TOUCH_UP, 3, 3, 0xFF005A29},
        {TOUCH_UP, 1.5f, 8, 0xFF633910}, {TOUCH_UP, 0.5f, 0.5f, 0}, {TOUCH_DOWN, 8, 13.6f, 0xFF316B31},
        {TOUCH_RIGHT, 13.6f, 8, 0xFF316B31}, {TOUCH_CROSS, 8, 8, 0xFF3942A5}, {TOUCH_CROSS, 8, 0.5f, 0xFF080808},
        {TOUCH_CROSS, 0.5f, 0.5f, 0}, {TOUCH_CIRCLE, 8, 3.5f, 0xFF840000}, {TOUCH_TRIANGLE, 8, 11.5f, 0xFF005A29},
        {TOUCH_SQUARE, 4.6f, 8, 0xFF84184A}, {TOUCH_L1, 7.5f, 2, 0xFFBDBDBD}, {TOUCH_L1, 7.5f, 7.5f, 0xFF181818},
        {TOUCH_L2, 1, 0.5f, 0xFF633910}, {TOUCH_L2, 7.5f, 7.5f, 0xFF316B31}, {TOUCH_L2, 2.5f, 12, 0xFF840000},
        {TOUCH_R1, 7.5f, 8.5f, 0xFFBDBDBD}, {TOUCH_R1, 1, 15.5f, 0}, {TOUCH_R2, 7.5f, 8.5f, 0xFF080808},
        {TOUCH_R2, 1, 15.5f, 0xFF633910}, {TOUCH_START, 13, 4, 0xFF4A4A4A}, {TOUCH_START, 28, 12, 0xFFBDBDBD},
        {TOUCH_START, 31, 1, 0}};
    DiscArt art, up, down;
    const char *letter;
    size_t i;
    int x, y;
    for (i = 0; i < sizeof(spots) / sizeof(spots[0]); i++) {
        assert(TouchPadArt_LargeButton(&art, (TouchButton)spots[i].button, 8));
        assert(art.height == 128 && art.width == (spots[i].button == TOUCH_START ? 256 : 128));
        if (large_at(&art, spots[i].x, spots[i].y) != spots[i].color) {
            printf("button %d at %.1f, %.1f: %08x, not %08x\n", spots[i].button, spots[i].x, spots[i].y,
                   large_at(&art, spots[i].x, spots[i].y), spots[i].color);
            assert(0);
        }
        DiscArt_Free(&art);
    }
    /* Down is Up upside down, to the pixel but for a rounding of the edges. */
    assert(TouchPadArt_LargeButton(&up, TOUCH_UP, 8) && TouchPadArt_LargeButton(&down, TOUCH_DOWN, 8));
    for (y = 0; y < 128; y++) {
        for (x = 0; x < 128; x++) {
            int one = up.pixels[y * 128 + x] >> 16 & 255, other = down.pixels[(127 - y) * 128 + x] >> 16 & 255;
            assert(abs(one - other) < 24);
        }
    }
    DiscArt_Free(&up);
    DiscArt_Free(&down);
    for (letter = "SELECTMENU"; *letter; letter++) {
        int ink = 0, clear = 0;
        assert(TouchPadArt_LargeLetter(&art, *letter, 8) && art.width == 64 && art.height == 96);
        for (x = 0; x < 64 * 96; x++) {
            ink += art.pixels[x] == 0xFFEFEFEF;
            clear += !art.pixels[x];
        }
        assert(ink > 500 && ink < 2500 && clear > 400); /* a letter, not a block */
        DiscArt_Free(&art);
    }
    assert(!TouchPadArt_LargeLetter(&art, 'X', 8) && !art.pixels);
    assert(!TouchPadArt_LargeButton(&art, TOUCH_SELECT, 8) && !art.pixels);
    assert(!TouchPadArt_LargeButton(&art, TOUCH_UP, 0) && !art.pixels);
    assert(!TouchPadArt_LargeButton(&art, TOUCH_UP, 65) && !art.pixels);
}

int main(void)
{
    test_large();
    test_pictures();
    puts("touch art: ok");
    return 0;
}
