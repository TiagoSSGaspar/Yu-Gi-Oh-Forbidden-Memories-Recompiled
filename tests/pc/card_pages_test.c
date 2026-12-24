/* Card text a page at a time (src/pc/cards/card_pages.h). */
#include "../../src/pc/cards/card_pages.h"
#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(cond, ...) do { if (!(cond)) { failures++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* `lines` lines "A1", "A2"... (glyph 'A' = 0x41 and the digits' ASCII, all
 * below 0xF0), 0xFE between them, 0xFF at the end. */
static size_t lines_text(unsigned char *out, int lines)
{
    char line[16];
    size_t n = 0;
    size_t length;
    int i;
    for (i = 1; i <= lines; i++) {
        if (i > 1) out[n++] = 0xFE;
        length = (size_t)snprintf(line, sizeof(line), "A%d", i);
        memcpy(out + n, line, length);
        n += length;
    }
    out[n++] = 0xFF;
    return n;
}

static const unsigned char footer[] = {'L', '1', 0, '1', '/', '5', 0, 'R', '1', 0xFF};   /* "L1 1/5 R1" */

/* Line `line` (0-based) of a window, without its 0xFE, into `out`. */
static void line_of(const unsigned char *window, int line, unsigned char *out, size_t *length)
{
    const unsigned char *at = window;
    size_t n = 0;
    while (line > 0 && *at != 0xFF) { if (*at++ == 0xFE) line--; }
    while (*at != 0xFE && *at != 0xFF) out[n++] = *at++;
    *length = n;
}

int main(void)
{
    unsigned char text[512], out[CARD_PAGES_BUFFER], got[64];
    size_t length, n;
    int i;

    /* Up to eight lines: one page, nothing written. */
    lines_text(text, 8);
    CHECK(CardPages_Lines(text) == 8, "8 lines read as %d", CardPages_Lines(text));
    CHECK(CardPages_Count(text) == 1, "8 lines paged");
    CHECK(CardPages_Window(text, 0, footer, out, sizeof(out)) == 0, "a window of a text that fits");

    /* Nine: two pages. 29: five. */
    lines_text(text, 9);
    CHECK(CardPages_Count(text) == 2, "9 lines: %d pages", CardPages_Count(text));
    lines_text(text, 29);
    CHECK(CardPages_Count(text) == 5, "29 lines: %d pages", CardPages_Count(text));

    /* Page 1 of 29 lines: A1..A7, then the footer on the eighth line,
     * flush right in twenty letters. */
    n = CardPages_Window(text, 0, footer, out, sizeof(out));
    CHECK(n > 0 && out[n - 1] == 0xFF, "page 1 not written or not ended");
    line_of(out, 0, got, &length);
    CHECK(length == 2 && !memcmp(got, "A1", 2), "page 1 starts with A1");
    line_of(out, 6, got, &length);
    CHECK(length == 2 && !memcmp(got, "A7", 2), "page 1's seventh line is A7");
    line_of(out, 7, got, &length);
    CHECK(length == 20, "footer line is %d letters, not 20", (int)length);
    for (i = 0; i < 11; i++) CHECK(got[i] == 0, "footer pad %d is not a space", i);
    CHECK(!memcmp(got + 11, footer, 9), "footer text");

    /* Page 5 of 29: A29 alone, six empty lines, the footer still eighth. */
    n = CardPages_Window(text, 4, footer, out, sizeof(out));
    line_of(out, 0, got, &length);
    CHECK(length == 3 && !memcmp(got, "A29", 3), "page 5 starts with A29");
    for (i = 1; i < 7; i++) {
        line_of(out, i, got, &length);
        CHECK(length == 0, "page 5 line %d not empty", i + 1);
    }
    line_of(out, 7, got, &length);
    CHECK(length == 20 && !memcmp(got + 11, footer, 9), "page 5 footer");
    CHECK(CardPages_Window(text, 5, footer, out, sizeof(out)) == 0, "a sixth page of five");
    CHECK(CardPages_Window(text, -1, footer, out, sizeof(out)) == 0, "page -1");

    /* The German nine-line texts the game draws closer stay one page. */
    {
        static const unsigned char close[] = {0xF8, 0x01, 0xFD, 0xF8, 0x05, 0x08, 0x0B};
        memcpy(text, close, sizeof(close));
        lines_text(text + sizeof(close), 9);
        CHECK(CardPages_Count(text) == 1, "a CARD_VIEW_CLOSE text paged");
    }

    /* The colour in force at a page's start comes first on it; a two-byte
     * glyph whose low byte is 0xFE is no line break; an icon is copied whole. */
    {
        size_t at = 0;
        for (i = 1; i <= 10; i++) {
            if (i > 1) text[at++] = 0xFE;
            if (i == 3) { text[at++] = 0xF8; text[at++] = 0x0A; text[at++] = 0x05; }
            if (i == 4) { text[at++] = 0xF1; text[at++] = 0xFE; }
            if (i == 9) { text[at++] = 0xF8; text[at++] = 0x0B; text[at++] = 0x02; }
            text[at++] = 'B';
        }
        text[at] = 0xFF;
        CHECK(CardPages_Lines(text) == 10, "two-byte glyph read as a line break: %d lines", CardPages_Lines(text));
        n = CardPages_Window(text, 1, footer, out, sizeof(out));
        CHECK(n > 3 && out[0] == 0xF8 && out[1] == 0x0A && out[2] == 0x05, "page 2 does not start with the colour");
        line_of(out, 1, got, &length);
        CHECK(length == 4 && got[0] == 0xF8 && got[1] == 0x0B && got[2] == 0x02 && got[3] == 'B', "the icon line");
    }

    /* A code this does not step over: shown as it is (one page). */
    lines_text(text, 12);
    text[1] = 0xF9;
    CHECK(CardPages_Lines(text) == 0 && CardPages_Count(text) == 1, "an unknown code paged");

    /* Too small an output: nothing. */
    lines_text(text, 12);
    CHECK(CardPages_Window(text, 0, footer, out, 16) == 0, "a window past its capacity");

    if (failures) { printf("%d failure(s)\n", failures); return 1; }
    printf("card pages: ok\n");
    return 0;
}
