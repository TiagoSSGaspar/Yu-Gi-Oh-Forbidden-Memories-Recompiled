#ifndef FIELDS_3D_TERRAIN_H
#define FIELDS_3D_TERRAIN_H

#include "pc/mods/modapi.h"

void Terrain_Init(const MemoriesModHost *host);
/* Once a frame (the mod's frame callback): the clock the hologram runs by. */
void Terrain_Tick(void);
/* Right after the game's Duel_DrawFieldCards, inside its frame. */
void Terrain_Draw(void);
/* 1 when the board is to be drawn without the game's mat: the Duelist Kingdom arena stands this frame,
 * its table where the mat was. Asked by fields_3d.c while the game draws the board. */
int Terrain_HidesMat(void);
/* A save state was loaded or the mod was switched: start over. */
void Terrain_Reset(void);

#endif
