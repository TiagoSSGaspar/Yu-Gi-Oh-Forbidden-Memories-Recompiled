/* The position chosen when placing, in place of the Guardian Star (the
 * setting "choose_position"). On the disc a monster from the hand lands in
 * attack, and the player goes to the field to put it in defense. Here the
 * player's monster rises to the middle, as it did for the star's box
 * (DuelScene_UpdateCardMove, the duel's state 8), and the player turns it: Left, Right,
 * Up or Down turn it between attack (upright) and defense (lying, as on the
 * field), with the cursor's sound, a quarter turn in 8 frames; a line under
 * it names the position; Cross (or Square) puts it down, as the box's
 * answer did. Face down it starts in defense, face up in attack. The record's
 * defense bit is the choice: the landing's step 4 copies it to the zone.
 *
 * Two steps of gDuel_bSceneSubStep are this file's, which the game's switch does not
 * know: STEP_RISE and STEP_TURN; while either runs the game's landing is not
 * called. They follow the game's own entry: its star box, when the stars are
 * on and the card has two, is answered first, and the turn comes after; with
 * no stars (nostars.c) the box is left out, the card keeping its first star.
 *
 * Not asked, as the disc asks no star of them: the CPU's monster (its script
 * chose), a magic card, a monster that only took equips (0x4000); and what
 * a rule of the mod puts down in defense itself: the cocoon (moth.c) and the
 * Kuriboh played with its Multiply (multiply.c). */
#include "types.h"
#include "game/display_object.h"
#include "game/display_object_system.h"
#include "game/display_object_layout.h"
#include "game/display_object_work_slots.h"
#include "game/duel_card.h"
#include "game/duel_card_layout.h"
#include "game/duel_scene.h"
#define D_8009B360_AS_SIDE_ARRAY
#include "game/ai_script.h"
#include "game/duel_session_controls.h"
#include "game/input.h"
#include "game/sound.h"
#include "game/ai.h"
#include "game/main.h"
#include "game/file_transfer.h"
#include "game/duel_effect_object_pool.h"
#include "game/main_mode_state.h"
#include "game/build_deck.h"
#include "game/duel_effect_text.h"
#include "game/text_stream_commands.h"
#include "game/game_over.h"
#include "game/mem_card.h"
#include "game/model.h"
#include "game/movie_pipeline.h"
#include "game/display_asset_banks.h"
#include "game/paired_player_name_glyphs.h"
#include "game/direct_polygon_renderers.h"
#include "game/shared_primitive_renderers.h"
#include "equips.h"
#include "moth.h"
#include "nostars.h"
#include "position.h"

#define SCENE_MASK 0xF
#define SCENE_LANDING 8
#define SCENE_EQUIPPED 0x4000   /* the placement's monster that only took equips */
#define STEP_BOX_RISE 1         /* DuelScene_UpdateCardMove's steps: rising to the star's box, */
#define STEP_BOX 2              /* at the box, */
#define STEP_DOWN 4             /* down to the zone */
#define STEP_RISE 0xA           /* this file's: rising to the middle, */
#define STEP_TURN 0xB           /* the player turning it */
/* 0xA and 0xB are also 3D Monsters' BATTLE_STEP_DESTROY and BATTLE_STEP_END
 * (gDuel_bSceneSubStep in the battle scene), which its draw_battle() reads with no
 * scene check; harmless while these two run only in the landing (state 8), a
 * scene that mod does not draw as a battle. Keep them there. */
#define MIDDLE_X 0x86
#define MIDDLE_Y 0x2A
#define RISE_SPEED 0x80         /* field_60 a frame, to 0x800: 16 frames, as the game's rise */
#define RISE_END 0x800
#define TURN_DEFENSE 0xC0       /* a card in defense lies a quarter turn round */
#define TURN_SPEED 8            /* 0x40 in 8 frames */
#define KIND_MAGIC 0x14         /* object->field_68 from here on: not a monster */
#define CURSOR_SOUND 6
#define CONFIRM_SOUND 7
#define LINE_Y 124              /* the line's middle, in the picture: under the card */
#define TURN(o) ((o)->field_20.b.rotation_z)   /* the turn in the picture's plane (Task 3 checks) */

static const MemoriesModHost *host;
static void *original_landing;
static void (*next_overlay)(void);
static unsigned (*next_signature)(void);
static int after_box;   /* the star's box is up: the turn comes when it is answered */

int Position_On(void)
{
    return host && host->applied(host) && host->setting(host, "choose_position", 1);
}

static DisplayObject *staged(void) { return gDisplayObject_apWorkSlots.slots[0]; }
static DuelCardRecord *staged_record(void) { return &gDuel_aCardRecords[staged()->kind_index.card_record_index]; }

/* The player's monster from the hand, as the game would ask its star. */
static int players_monster(void)
{
    return gDuel_bSide0ControllerSelector[gDuel_bActiveSide] < 0 && staged()->resource_branch_index < KIND_MAGIC &&
        !(gDuel_wSceneStateFlags & SCENE_EQUIPPED);
}
static int turns(void)
{
    return Position_On() && !Moth_Defends(staged_record()->card_id) && !Equips_MultiplyPending();
}

/* Drawn turned only while it is (the card's drawing projects a turned
 * object, Duel_DrawCardFrame, as DisplayObject_UpdatePositionRotationTransition sets it). */
static void clip(DisplayObject *o)
{
    if (o->field_20.word & 0xFFFFFF) o->flags |= DISPLAY_OBJECT_FLAG_CLIP_TEST;
    else o->flags &= ~DISPLAY_OBJECT_FLAG_CLIP_TEST;
}

static void begin_turn(void)
{
    DuelCardRecord *card = staged_record();
    card->status.f.flags &= ~DUEL_CARD_FLAG_DEFENSE_POSITION;
    if (card->status.f.flags & DUEL_CARD_FLAG_FACE_DOWN) card->status.f.flags |= DUEL_CARD_FLAG_DEFENSE_POSITION;
    gDuel_bSceneSubStep = STEP_TURN;
}

static void rise(void)
{
    DisplayObject *o = staged();
    DisplayObject_InterpolatePositionCosine(o, MIDDLE_X, MIDDLE_Y, o->field_60.phase);
    o->field_60.phase += RISE_SPEED;
    if (o->field_60.phase < RISE_END) return;
    o->xy.h.x = MIDDLE_X;
    o->xy.h.y = MIDDLE_Y;
    begin_turn();
}

static void turn(void)
{
    DisplayObject *o = staged();
    DuelCardRecord *card = staged_record();
    u16 pressed = gInput_awPadPressed[0];
    u8 target;
    if (pressed & PAD_BUTTON_CONFIRM_MASK) {
        SD_SEPlayFull(CONFIRM_SOUND);
        TURN(o) = (card->status.f.flags & DUEL_CARD_FLAG_DEFENSE_POSITION) ? TURN_DEFENSE : 0;
        clip(o);
        gDuel_bSceneSubStep = STEP_DOWN;
        return;
    }
    if (pressed & PAD_DIRECTION_MASK) {
        card->status.f.flags ^= DUEL_CARD_FLAG_DEFENSE_POSITION;
        SD_SEPlayFull(CURSOR_SOUND);
    }
    target = (card->status.f.flags & DUEL_CARD_FLAG_DEFENSE_POSITION) ? TURN_DEFENSE : 0;
    if (TURN(o) != target) TURN(o) = (u8)(TURN(o) + (target ? -TURN_SPEED : TURN_SPEED));
    clip(o);
}

/* After the game's entry: its way decides ours. */
static void entered(void)
{
    int step = gDuel_bSceneSubStep & 0xF, box = step == STEP_BOX_RISE || step == STEP_BOX;
    DisplayObject *o = staged();
    after_box = 0;
    if (!players_monster()) return;
    if (box && NoStars_On()) {
        staged_record()->status.f.flags &= ~DUEL_CARD_FLAG_USE_GUARDIAN_STAR_2;
        if (!turns()) gDuel_bSceneSubStep = STEP_DOWN;
        else if (step == STEP_BOX) begin_turn();
        else gDuel_bSceneSubStep = STEP_RISE;   /* the game saved the position; one frame of its case 1
                                        * has run, so field_60 = 0x80 and the rise is 15 frames */
        return;
    }
    if (!turns()) return;
    if (box) {
        after_box = 1;
        return;
    }
    if (gDuel_bSceneSubStep == STEP_DOWN) {
        if (o->xy.h.x == MIDDLE_X && o->xy.h.y == MIDDLE_Y) {
            begin_turn();   /* already in the middle (one star): nothing to rise */
            return;
        }
        DisplayObject_SavePosition(o);
        o->field_60.phase = 0;
        gDuel_bSceneSubStep = STEP_RISE;
    }
}

static void landing(void)
{
    int entering = !(gDuel_wSceneStateFlags & DUEL_SCENE_FLAG_INITIALIZED);
    if (!entering && (gDuel_bSceneSubStep & 0xF) == STEP_RISE) {
        rise();
        return;
    }
    if (!entering && (gDuel_bSceneSubStep & 0xF) == STEP_TURN) {
        turn();
        return;
    }
    ((void (*)(void))original_landing)();
    if ((gDuel_wSceneStateFlags & SCENE_MASK) != SCENE_LANDING) return;
    if (entering) {
        entered();
        return;
    }
    if (after_box && gDuel_bSceneSubStep == STEP_DOWN) {
        after_box = 0;
        begin_turn();
    }
}

static int shown(void)
{
    return host && host->applied(host) && (gDuel_wSceneStateFlags & SCENE_MASK) == SCENE_LANDING &&
        (gDuel_bSceneSubStep & 0xF) == STEP_TURN && gDisplayObject_apWorkSlots.slots[0];
}
static const char *T(const char *english) { return host->api >= 36 ? host->text(host, english) : english; }
static const char *line(void)
{
    return T((staged_record()->status.f.flags & DUEL_CARD_FLAG_DEFENSE_POSITION) ? "< DEFENSE >" : "< ATTACK >");
}
static void overlay(void)
{
    int width, height, scale, w, cx, cy;
    const char *text;
    if (next_overlay) next_overlay();
    if (!shown()) return;
    text = line();
    host->overlay_size(host, &width, &height, &scale);
    if (scale < 1) scale = 1;
    if (host->api >= 36) host->picture_point(host, 160, LINE_Y, &cx, &cy);
    else {
        cx = width / 2;
        cy = LINE_Y * height / 240;
    }
    w = host->text_width(host, text, scale);
    host->fill(host, cx - w / 2 - 8 * scale, cy - 10 * scale, w + 16 * scale, 20 * scale, 0x000000, 160);
    host->draw_text(host, cx - w / 2, cy, text, 0xFFFFFF, scale);
}
static unsigned overlay_signature(void)
{
    unsigned s = next_signature ? next_signature() : 0;
    const char *c;
    if (shown())
        for (s = s * 31u + 2u, c = line(); *c; c++) s = s * 31u + (unsigned char)*c;
    return s;
}

int Position_Install(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    after_box = 0;
    next_overlay = mod->overlay;
    next_signature = mod->overlay_signature;
    mod->overlay = overlay;
    mod->overlay_signature = overlay_signature;
    return host->hook(host, (void *)DuelScene_UpdateCardMove, (void *)landing, &original_landing);
}
