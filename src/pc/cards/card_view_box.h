/* The card view's description box made again in place (card_view_box.c). */
#ifndef MEMORIES_PC_CARDS_CARD_VIEW_BOX_H
#define MEMORIES_PC_CARDS_CARD_VIEW_BOX_H
#include "types.h"
#include "ygo_types.h"

/* `box` made again on its channel, where it is and as it was set up, from
 * string `id`, built at once as the viewer builds it; its fields read
 * `card` (gDuel_wSelectedCardID for the build). Returns 0 if the text
 * filled the channel's slice of the entries (DuelEffect_AppendEntry leaves
 * the rest out), which would cut the end of the card's text. */
int CardViewBox_Remake(DuelEffectChannel *box, int id, int card);

#endif
