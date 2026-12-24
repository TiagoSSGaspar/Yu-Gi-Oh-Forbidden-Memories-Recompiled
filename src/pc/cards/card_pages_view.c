/* The card view's text a page at a time (card_pages_view.h). */
#include "card_pages_view.h"
#include "card_pages.h"
#include "card_view_box.h"
#include "pc/text/glyphs.h"
#include "game/input.h"
#include "game/sound.h"
#include <stdint.h>
#include <stdio.h>

extern s16 gCardPages_nCard;
extern u8 gCardPages_nPage, gCardPages_nCount;
extern u8 gCardPages_abText[CARD_PAGES_BUFFER];

#define SOUND_TURN 6     /* the Free Duel grid's page turn (screen_runtime.c) */
#define SOUND_CANNOT 9   /* and its "no page there" */

/* "L1 n/m R1" in the game's glyphs, FF-ended; 0 if a letter is missing. */
static int footer(int page, int count, unsigned char *out, size_t size)
{
    char words[24];
    const char *c;
    size_t n = 0;
    snprintf(words, sizeof(words), "L1 %d/%d R1", page + 1, count);
    for (c = words; *c; c++) {
        int code = *c == ' ' ? 0 : Glyphs_Code((uint32_t)(unsigned char)*c);   /* glyph 0 is the space */
        if (code < 0 || n + 3 > size) return 0;
        if (code >= 0xF0) {
            out[n++] = (unsigned char)(0xF0 + (code >> 8));
            out[n++] = (unsigned char)code;
        } else {
            out[n++] = (unsigned char)code;
        }
    }
    out[n] = 0xFF;
    return 1;
}

const unsigned char *CardPages_Current(const unsigned char *text, int card)
{
    unsigned char foot[24];
    int count = CardPages_Count(text);
    if (card != gCardPages_nCard) {
        gCardPages_nCard = (s16)card;
        gCardPages_nPage = 0;
    }
    gCardPages_nCount = (u8)(count > 255 ? 255 : count);
    if (count <= 1) return text;
    if (gCardPages_nPage >= count) gCardPages_nPage = (u8)(count - 1);
    if (!footer(gCardPages_nPage, count, foot, sizeof(foot)) ||
        !CardPages_Window(text, gCardPages_nPage, foot, gCardPages_abText, sizeof(gCardPages_abText))) {
        return text;
    }
    return gCardPages_abText;
}

int CardPages_Poll(DuelEffectChannel *box, unsigned pressed)
{
    int want;
    if (!box || !(pressed & PAD_BUTTON_L1_R1_MASK) || gCardPages_nCount <= 1 || gCardPages_nCard < 0) return 0;
    want = gCardPages_nPage + ((pressed & PAD_BUTTON_R1) ? 1 : -1);
    if (want < 0 || want >= gCardPages_nCount) {
        SD_SEPlayFull(SOUND_CANNOT);
        return 1;
    }
    gCardPages_nPage = (u8)want;
    CardViewBox_Remake(box, box->status.f.initial_string_id, gCardPages_nCard);
    SD_SEPlayFull(SOUND_TURN);
    return 1;
}

void CardPages_Reset(void)
{
    gCardPages_nCard = -1;
    gCardPages_nPage = 0;
    gCardPages_nCount = 0;
}
