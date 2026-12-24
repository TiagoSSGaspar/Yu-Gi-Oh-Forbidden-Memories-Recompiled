/* The card view's page (src/pc/cards/card_pages_view.h): whose text is paged,
 * the page on view and how many it has, and that page's glyphs, which the
 * description box reads.
 *
 * A game unit, like free_duel_storage.c, so these are in the game's data and
 * in every save state: a state saved on a card's second page comes back on
 * it, with the glyphs its box reads (the Library's box reads them as it types
 * them in). Game units link in name order, and "zzzz_" keeps this one after
 * zzz_model_stale_locals.c, so no existing variable moves. (The translated
 * build numbers its globals in link order, so there a state from an earlier
 * build is refused, as after any new game variable.) */
#include "types.h"
#include "pc/cards/card_pages.h"

s16 gCardPages_nCard = -1;
u8 gCardPages_nPage = 0;
u8 gCardPages_nCount = 0;
u8 gCardPages_abText[CARD_PAGES_BUFFER] = {0};
