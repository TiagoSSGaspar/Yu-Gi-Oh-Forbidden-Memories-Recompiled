/* Card text a page at a time (card_pages.h). */
#include "card_pages.h"
#include <string.h>

/* The operands of {f8 NN}, as own_letters (translation.c) reads them; -1
 * where they are not fixed. */
static const signed char operands[0x2B] = {
    1, 1, 1, 5, 1, 2, 2, 2, 0, 0, 1, 1, 1, 6, 2, -1,
    -1, 1, 0, 0, 1, 1, 0, -1, -1, 1, 0, 1, 1, 1, 1, 1,
    1, 2, 1, -1, -1, 0, -1, 2, 2, 0, 0};

/* CARD_VIEW_CLOSE (pal_text.c): a nine-line text drawn three pixels higher
 * with an eleven-pixel pitch, which the game fits on one page. */
static const unsigned char close_prefix[] = {0xF8, 0x01, 0xFD, 0xF8, 0x05, 0x08, 0x0B};

/* The bytes of the item at `at`: a glyph, a two-byte glyph or a code. 0 at
 * a line break or the end, -1 for what is not stepped over (a jump, a
 * choice, a code of no fixed length, one cut short). `letters`: its width. */
static int item(const unsigned char *at, int *letters)
{
    int i, n;
    *letters = 0;
    if (*at == 0xFF || *at == 0xFE) return 0;
    if (*at < 0xF0) {
        *letters = 1;
        return 1;
    }
    if (*at <= 0xF5) {
        if (at[1] == 0xFF) return -1;
        *letters = 1;
        return 2;
    }
    if (*at != 0xF8 || at[1] > 0x2A || operands[at[1]] < 0) return -1;
    n = 2 + operands[at[1]];
    for (i = 1; i < n; i++) {
        if (at[i] == 0xFF) return -1;
    }
    if (at[1] == 0x0B) *letters = 2;   /* an icon is drawn two letters wide */
    return n;
}

int CardPages_Lines(const unsigned char *text)
{
    int lines = 1, letters, n;
    if (!text) return 0;
    for (;;) {
        if (*text == 0xFF) return lines;
        if (*text == 0xFE) {
            lines++;
            text++;
            continue;
        }
        n = item(text, &letters);
        if (n <= 0) return 0;
        text += n;
    }
}

int CardPages_Count(const unsigned char *text)
{
    int lines = CardPages_Lines(text);
    if (lines <= CARD_PAGES_VIEW_LINES) return 1;
    if (!memcmp(text, close_prefix, sizeof(close_prefix))) return 1;
    return (lines + CARD_PAGES_TEXT_LINES - 1) / CARD_PAGES_TEXT_LINES;
}

size_t CardPages_Window(const unsigned char *text, int page, const unsigned char *footer, unsigned char *out,
                        size_t capacity)
{
    int count = CardPages_Count(text), line = 0, shown = 1, letters, width = 0, n, i;
    unsigned char colour[3] = {0, 0, 0};
    const unsigned char *at = text;
    size_t used = 0, foot = 0;
    if (count <= 1 || page < 0 || page >= count || !footer || !out || capacity < 2) return 0;
#define PUT(byte)                                    \
    do {                                             \
        if (used + 1 >= capacity) return 0;          \
        out[used++] = (unsigned char)(byte);         \
    } while (0)
    /* To the page's first line, keeping the colour in force. Every item
     * steps: CardPages_Count said the text pages. */
    while (line < page * CARD_PAGES_TEXT_LINES) {
        if (*at == 0xFE) {
            line++;
            at++;
            continue;
        }
        n = item(at, &letters);
        if (at[0] == 0xF8 && at[1] == 0x0A) memcpy(colour, at, 3);
        at += n;
    }
    if (colour[0]) {
        for (i = 0; i < 3; i++) PUT(colour[i]);
    }
    /* Its lines. */
    while (*at != 0xFF) {
        if (*at == 0xFE) {
            if (shown == CARD_PAGES_TEXT_LINES) break;   /* the page is full */
            PUT(0xFE);
            shown++;
            at++;
            continue;
        }
        n = item(at, &letters);
        for (i = 0; i < n; i++) PUT(at[i]);
        at += n;
    }
    /* The footer on the view's last line, flush right. */
    while (shown < CARD_PAGES_VIEW_LINES) {
        PUT(0xFE);
        shown++;
    }
    while (footer[foot] != 0xFF) {
        n = item(footer + foot, &letters);
        if (n <= 0) return 0;
        width += letters;
        foot += (size_t)n;
    }
    for (i = width; i < CARD_PAGES_LINE_LETTERS; i++) PUT(0x00);   /* glyph 0 is the space */
    for (i = 0; i < (int)foot; i++) PUT(footer[i]);
#undef PUT
    out[used++] = 0xFF;
    return used;
}
