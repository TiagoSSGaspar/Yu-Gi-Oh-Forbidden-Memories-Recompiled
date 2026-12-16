#ifndef FIELDS_3D_ARENA_DK_H
#define FIELDS_3D_ARENA_DK_H

#include "arena_dk_mesh.h"
#include "board.h"
#include "terrain_mesh.h"

/* The Duelist Kingdom arena (arena_dk.c): the anime's duel platform, its
 * table where the mat was, the opponent's red pod behind the far end and the
 * player's blue one behind the near end, four hologram projectors with their
 * flames and the stairs, in every field; the field's scenery stands round
 * it. The "arena_model" setting picks it or the stone arena (arena.c). */

#define ARENA_DK_PAGE 6           /* its atlas page's place in the bank (terrain.c) */
#define ARENA_DK_ATLAS "arena_dk" /* textures/<this>.texels, and .png above 1x */
#define ARENA_DK_PORTRAIT_PAGE 7  /* both duelists' portraits, written while playing: no picture above 1x */
#define ARENA_DK_MAX_QUADS 1800
#define ARENA_DK_FLAME_SIDES 6

/* Builds the arena into `mesh`, the platform's top at height ground_y (the
 * ground the stone arena stood on): its objects in ARENA_DK_GROUPS' order,
 * so the pod is object ARENA_DK_POD, then the four flames. Returns the number
 * of quads, 0 (and nothing added) when they do not fit. */
int ArenaDk_Build(TerrainMesh *mesh, int ground_y);
/* Takes out of a scenery's mesh every object that would stand on the arena:
 * one touching a box of ARENA_DK_KEEP_OUT (the platform's included: its table
 * is where the mat was). Returns how many were taken out. */
int ArenaDk_Clear(TerrainMesh *scenery);
/* 1 when x, z is over the platform. */
int ArenaDk_OnPlatform(int x, int z);
/* The quad a portrait is drawn on: the whole 48 x 48 picture, at full light, part of its pod. `side` 0 is the
 * player's, in the blue pod, its picture at u 64 of ARENA_DK_PORTRAIT_PAGE; 1 the opponent's, in the red pod, at u 0. */
void ArenaDk_PortraitQuad(TerrainQuad *out, int ground_y, int side);

#endif
