/* The card view's text a page at a time (card_pages.h): the page the
 * description box is given, and L1/R1 turning it. Its state is a game unit's
 * (src/pc/game/zzzz_card_pages.c). */
#ifndef MEMORIES_PC_CARDS_CARD_PAGES_VIEW_H
#define MEMORIES_PC_CARDS_CARD_PAGES_VIEW_H
#include "types.h"
#include "ygo_types.h"

/* The description to give the box for `card` (Text_ExpandSelectedCardInfo,
 * op 0x40): `text` itself when it fits the view's eight lines, else the page
 * on view of it, with "L1 n/m R1" on its last line. Another card than last
 * time starts on the first page. */
const unsigned char *CardPages_Current(const unsigned char *text, int card);
/* L1 or R1 in `pressed` (R1 when both) turn the page of the text `box`
 * shows (the viewer's or the Library's description box): 1 when the press
 * was taken (the page turned, or the "cannot" sound at either end), 0 when
 * neither was pressed or the text has one page. */
int CardPages_Poll(DuelEffectChannel *box, unsigned pressed);
/* The view closed: the next text starts on its first page. */
void CardPages_Reset(void);

#endif
