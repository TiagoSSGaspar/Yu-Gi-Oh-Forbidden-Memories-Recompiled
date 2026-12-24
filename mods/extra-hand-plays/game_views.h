/* Views of the game's display objects that the fork's mods read and that
 * upstream's decomp no longer declares: it folded them into DisplayObject
 * (game/display_object.h) when it named that record's members. The offsets
 * are the disc's, so they read the same memory as before; new code uses
 * DisplayObject's own names. */
#ifndef EHP_GAME_VIEWS_H
#define EHP_GAME_VIEWS_H

#include "types.h"

/* A duel card's display object as the card code reads it (once
 * game/duel_card_display_state.h): out_x/out_y are DisplayObject's xy.s,
 * card_index its kind_index.card_record_index. */
typedef struct {
    u8 pad_00[0x04];
    u32 attribute;
    u16 flags;
    u8 pad_0A[0x02];
    u32 color;
    void *G32 field_10;
    u8 pad_14[0x0D];
    u8 field_21;
    u8 field_22;
    u8 pad_23[0x0D];
    s16 out_x;
    s16 out_y;
    s16 field_34;
    u8 pad_36[0x0C];
    u16 icon_variant;
    u8 pad_44[0x08];
    void *G32 field_4C;
    u8 pad_50[0x0C];
    u8 icon_state;
    u8 field_5D;
    u8 pad_5E[0x09];
    u8 field_67;
    u8 field_68;
    u8 field_69;
    u8 card_index;
    u8 field_6B;
} DuelCardDisplayObject;

/* The hand card's display object as DuelScene_UpdateHandActions reads it
 * (once game/duel_scene_hand_actions.h). The position pairs are unions
 * because retail copies them as words. */
typedef struct {
    u8 pad_00[8];
    u16 flags;                  /* 0x08 */
    u8 pad_0A[2];
    u32 color;                  /* 0x0C */
    u8 pad_10[6];
    u8 depth;                   /* 0x16 */
    u8 pad_17[0xA];
    u8 face;                    /* 0x21 */
    u8 pad_22[2];
    void (*G32 update)();       /* 0x24 */
    union { struct { s16 x, y; } xy; s32 word; } target;  /* 0x28 */
    union { struct { u16 x, y; } xy; s32 word; } saved;   /* 0x2C */
    union { struct { u16 x, y; } xy; s32 word; } pos;     /* 0x30 */
    u8 pad_34[2];
    u16 home_x;                 /* 0x36 */
    u16 home_y;                 /* 0x38 */
    u8 pad_3A[0x22];
    u8 icon_state;              /* 0x5C */
    u8 pad_5D[3];
    s16 step;                   /* 0x60 */
    u8 pad_62[6];
    u8 kind;                    /* 0x68 */
    u8 pad_69;
    u8 card_index;              /* 0x6A */
    u8 pad_6B;
    u8 field_6C;                /* 0x6C */
} HandCardObject;

typedef char DuelCardDisplayObject_card_index_must_be_at_0x6A[
    __builtin_offsetof(DuelCardDisplayObject, card_index) == 0x6A ? 1 : -1
];
typedef char HandCardObject_card_index_must_be_at_0x6A[
    __builtin_offsetof(HandCardObject, card_index) == 0x6A ? 1 : -1
];

#endif
