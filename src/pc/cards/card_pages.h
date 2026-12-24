/* Card text past the card view's eight lines, a page at a time.
 *
 * The card view (the viewer of the duel, Build Deck, the chest and Trade,
 * and the Library's card page) has eight lines of twenty letters for a
 * card's text. A longer text is shown seven lines at a time, with
 * "L1 n/m R1" flush right on the eighth (card_pages_view.h turns the pages).
 * These functions only read and write the game's glyph strings: a glyph is
 * a byte below 0xF0 (0 the space), F0-F5 and a byte one of the port's
 * (glyphs.h), F8 and its operands a code, FE a line break, FF the end. */
#ifndef MEMORIES_PC_CARDS_CARD_PAGES_H
#define MEMORIES_PC_CARDS_CARD_PAGES_H
#include <stddef.h>

#define CARD_PAGES_VIEW_LINES 8     /* the lines the card view shows */
#define CARD_PAGES_TEXT_LINES 7     /* a page's lines of text; the eighth is the footer */
#define CARD_PAGES_LINE_LETTERS 20  /* a line's letters, as the card texts are wrapped */
#define CARD_PAGES_BUFFER 1024      /* room for a page and its footer */

/* The lines of `text`; 0 when it holds a code these do not step over. */
int CardPages_Lines(const unsigned char *text);
/* The pages `text` is shown in: 1 when it fits the view's eight lines, when
 * the game already draws it closer (CARD_VIEW_CLOSE, pal_text.c), or when it
 * cannot be paged; else its lines in sevens. */
int CardPages_Count(const unsigned char *text);
/* Page `page` (from 0) of `text` into `out`: the colour in force where the
 * page starts, its seven lines (fewer on the last, then empty ones), and on
 * the eighth `footer` (glyphs, FF-ended) flush right in twenty letters, then
 * FF. Returns the bytes written, FF included; 0 when the text has no such
 * page or one page only, or `capacity` is too small. */
size_t CardPages_Window(const unsigned char *text, int page, const unsigned char *footer, unsigned char *out,
                        size_t capacity);

#endif
