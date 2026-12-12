#ifndef MODERN_RULES_NOSTARS_H
#define MODERN_RULES_NOSTARS_H
#include "pc/mods/modapi.h"

/* No Guardian Stars, as in the anime (nostars.c): 1 while the mod is
 * applied and its setting "no_guardian_stars" is on. */
int NoStars_On(void);
/* The matchup's and the ritual's hooks; 1 when the host took both. */
int NoStars_Install(const MemoriesModHost *host);
#endif
