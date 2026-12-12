#ifndef MODERN_RULES_POSITION_H
#define MODERN_RULES_POSITION_H
#include "pc/mods/modapi.h"

/* The position chosen when placing (position.c): 1 while the mod is applied
 * and its setting "choose_position" is on. */
int Position_On(void);
/* The landing's hook and the line over the card; 1 when the host took them. */
int Position_Install(const MemoriesModHost *host, MemoriesMod *mod);
#endif
