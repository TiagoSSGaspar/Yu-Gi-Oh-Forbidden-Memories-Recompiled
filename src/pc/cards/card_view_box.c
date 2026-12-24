/* The card view's description box made again in place (card_view_box.h). */
#include "card_view_box.h"
#include "pc/debug/log.h"
#include "game/duel_effect_text.h"
#include "game/duel_effect_states.h"
#include "game/duel_card.h"

extern unsigned Memories_PresentedFrames(void);

int CardViewBox_Remake(DuelEffectChannel *box, int id, int card)
{
    s16 x = box->rect_x, y = box->rect_y, w = box->rect_width, h = box->rect_height, selected = gDuel_wSelectedCardID;
    u8 delay = box->glyph_delay, step = box->color_index, depth = box->depth_offset, index = box->channel_index;
    DuelEffectChannel *made;
    int used;
    TextBox_Destroy(box);
    gDuel_wSelectedCardID = (s16)card;
    made = TextBox_Create(index, id, x, y, w, h);
    made->glyph_delay = delay;
    made->color_index = step;
    made->depth_offset = depth;
    TextBox_BuildBlocking(made);
    gDuel_wSelectedCardID = selected;
    used = (int)(made->entry_write_cursor - &gDuelEffect_aEntries[made->entry_range_start]);
    LOG(LOG_DUEL_EFFECTS, "card view: card %d's box made from string %04x on channel %d (%d of %d entries) at frame %u",
        card, id, index, used, made->entry_range_count, Memories_PresentedFrames());
    return used < made->entry_range_count - 1;
}
