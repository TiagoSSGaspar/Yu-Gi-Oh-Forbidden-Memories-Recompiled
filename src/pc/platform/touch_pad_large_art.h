#ifndef MEMORIES_PC_TOUCH_PAD_LARGE_ART_H
#define MEMORIES_PC_TOUCH_PAD_LARGE_ART_H
/* The Game style's buttons as shapes (touch_pad_large_art.c), at `scale`
 * pixels to a pixel of the disc's picture, with straight alpha: a button
 * (Left as Right, as the disc has it), and a letter of SELECT or MENU,
 * 8 x 12. 0, with `out` empty, for any other, a scale outside 1 to 64 or
 * with no memory. Free with DiscArt_Free. */
#include "pc/cards/disc_art.h"
#include "touch_pad.h"

int TouchPadArt_LargeButton(DiscArt *out, TouchButton button, int scale);
int TouchPadArt_LargeLetter(DiscArt *out, char letter, int scale);
#endif
