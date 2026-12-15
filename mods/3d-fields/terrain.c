/* The 3D Fields mod's drawing: the field's scenery (SCENERIES: arena.c,
 * forest.c, one file a field and island.c, on terrain_mesh.c) projected with the duel
 * board's own camera and sorted into the game's ordering tables, right after
 * Duel_DrawFieldCards has sorted the board, as the 3D Monsters mod's card-art
 * cutouts are (field_art.c).
 *
 * Layers. The ground goes in ordering table 3's last entry, which is drawn
 * before the mat that table also holds: the mat covers the ground under it.
 * Inserting at an entry's head draws first, so the ground is inserted near to
 * far and drawn far to near. Trees, tufts and stones go in table 2 by their
 * distance, with the cards, so a card in front of a tree covers it and a
 * tree in front of a card covers that. The GTE clips nothing: a quad with a
 * corner behind the camera is left out.
 *
 * The hologram. `level` runs 0 (nothing) to 4096 (all there) over the
 * "frames" setting. When the field changes, the scenery shown sinks away
 * and the new field's rises: each object rises out of the ground, tinted
 * cyan and fading in, later the farther it stands from the middle, and the
 * ground lights up behind a cyan scan ring sweeping out from the board. A
 * duel shows its field's scenery whole from its first frame.
 *
 * The table's floor. On every field but the plain board, the Duelist Kingdom
 * table's zones show the field's own floor, the one the game draws its mat
 * with, read straight from where the game keeps it in VRAM
 * (arena_dk_floor.h): once the game has loaded that field's floor, and, while
 * the field changes, behind the scan ring as it sweeps out.
 *
 * Textures: a scenery's atlas page, textures/<name>.texels
 * (tools/pc/fields_3d_atlas.py, original art), in soft-GPU banks 20 and 21, eight places each, as 16-bit
 * texels at the page's place, and textures/<name>.png over it above 1x; the
 * scan ring's glow is on the base page. Without its page a scenery is not
 * drawn. */
#include "types.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "psyq/libgs.h"
#include "game/view_state_orbit.h"
#include "game/ordering_tables.h"
#include "game/model.h"
#include "pc/mods/modapi.h"
#include "pc/render/soft_gpu.h"
#include "pc/render/texture_pack.h"
#include "terrain.h"
#include "terrain_mesh.h"
#include "arena.h"
#include "arena_dk.h"
#include "arena_dk_floor.h"
#include "arena_dk_lp.h"
#include "arena_dk_portrait.h"
#include "game/ai_script.h"
#include "game/duel_scene.h"
#include "game/duel_effect_tables.h"
#include "pc/free_duel/duelists.h"
#include "forest.h"
#include "island.h"
#include "mountain.h"
#include "sogen.h"
#include "umi.h"
#include "wasteland.h"
#include "yami.h"
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern MATRIX gGraphics_LightSourceMatrix; /* GsWSMATRIX: GsSetRefView2's world-screen matrix */
extern volatile s32 gMain_dwFrameCounter; /* main.h: the game's frame count, kept in save states */
extern u8 gDuel_bTerrain;  /* 0 the plain board, 1 the Forest, ... */
/* The card effect's flag word (duel_scene.h). A field card's effect (DuelEffect_ApplyTerrain) sets gDuel_bTerrain
 * on its first call, asks for the new floor's 16 sectors to be read into VRAM at x 640, y 256 (bit 0x40), and sets
 * bit 0x20 once that read has finished; the word is cleared when the effect ends, and a new effect writes it
 * whole when it starts. */
extern u16 gDuel_wCardEffectFlags;
#define FLOOR_READING 0x40
#define FLOOR_LOADED 0x20
/* A zone's shade while it shows the field's floor (128 the texture as it is): the light the game's own mat gets,
 * so the floor is as bright on the table as on the mat. The game lights its stage with an ambient of one half
 * and three flat lights (Model_InitLightTriplet, tools/pc/fm_editor/board_model.py), and a floor facing up
 * takes two of them, 128 of 255 each, from 5000 of 6164 straight above: 1/2 + 2 * 0.811 * 128/255, about
 * 1.31 times the texture, 168. The rest of the table keeps the arena's own shades. */
#define FLOOR_SHADE 168

typedef struct {
    const char *name;
    int (*build)(TerrainMesh *mesh, unsigned seed, int ground_y);
    int page;            /* its atlas page's place in the bank: x (page % 4) * 256, y (page / 4) * 256 */
    const char *atlas;   /* textures/<atlas>.texels, and .png above 1x */
    int fog;             /* 1: darker toward the horizon, into the black round the board; 0 a day sky, no fog */
    int reach;           /* how far the scan ring sweeps as it rises: its ground beyond shows only at the end */
} Scenery;

#define RING_REACH 1700         /* the scan ring's radius at the end of the run, with fog */

/* By gDuel_bTerrain, then the island. The arena stands for the plain board and
 * for a field a mod adds (Fields_Active), which has no scenery of its own; with
 * the Duelist Kingdom arena, the island does. With fog, the ground past the
 * scan ring's reach has faded far into the black; the island, without fog,
 * has its ring sweep out to the sky, so its far sea lights up with the rest
 * rather than all at once at the end of the run. */
static const Scenery SCENERIES[] = {
    {"arena", Arena_Build, ARENA_PAGE, ARENA_ATLAS, 1, RING_REACH},                 /* 0 Normal */
    {"forest", Forest_Build, FOREST_PAGE, FOREST_ATLAS, 1, RING_REACH},             /* 1 Forest */
    {"wasteland", Wasteland_Build, WASTELAND_PAGE, WASTELAND_ATLAS, 1, RING_REACH}, /* 2 Wasteland */
    {"mountain", Mountain_Build, MOUNTAIN_PAGE, MOUNTAIN_ATLAS, 1, RING_REACH},     /* 3 Mountain */
    {"sogen", Sogen_Build, SOGEN_PAGE, SOGEN_ATLAS, 1, RING_REACH},                 /* 4 Sogen */
    {"umi", Umi_Build, UMI_PAGE, UMI_ATLAS, 1, RING_REACH},                         /* 5 Umi */
    {"yami", Yami_Build, YAMI_PAGE, YAMI_ATLAS, 1, RING_REACH},                     /* 6 Yami */
    /* 7 the plain board's, under the Duelist Kingdom arena */
    {"island", Island_Build, ISLAND_PAGE, ISLAND_ATLAS, 0, ISLAND_SKY_RADIUS},
};
#define FIELD_SCENERIES 7   /* SCENERIES[0..6] by gDuel_bTerrain; a terrain past them is a mod's field */
#define ISLAND_SCENERY 7
#define PAGES 16                /* two banks of eight 256 x 256 pages of 16-bit texels */
#define BASE_PAGE 0             /* the base page: the scan ring's glow */

#define BANK 20                 /* places 0-7; places 8-15 are in the next bank */
#define BANK_OF(page) (BANK + (page) / 8)
#define ATLAS_OWNER 0x33444601u /* '3' 'D' 'F': none of texture_pack.h's owners */
#define FULL 4096
#define SPREAD 2458             /* how much later the farthest object starts: 0.6 of the run */
#define REACH 900               /* objects this far from the middle start last */
#define RING_WIDTH 60
#define RING_SEGMENTS 32
#define GAP_FRAMES 20           /* no board this long: a new duel or screen, so no animation */
#define FOG_NEAR 900
#define DK_TOP 0                /* the Duelist Kingdom platform's top: the cards' own plane, its table where the mat was */
#define GROUND_Y 64             /* the ground's height under the mat's top: the mat's own walls stand on it */
#define FOG_SPAN 1400
/* The far end's objects beyond TURN_FROM_Z stand again, turned half round,
 * behind the player's end (z -> -z - TURN_SHIFT, all of them behind the hand
 * view's camera at z -554), so the opponent's turn has a horizon too: up to
 * TURN_ROOM quads of them. */
#define TURN_FROM_Z 400
#define TURN_SHIFT 300
#define TURN_ROOM 250
/* What cannot be seen is left out before it is projected: an object, or a
 * ground tile, whose bounding sphere lies wholly behind the eye (nearer than
 * NEAR_Z) or wholly outside the picture, the picture's sides taken MARGIN_X
 * further out for widescreen and MARGIN_Y below and above; and a quad whose
 * four corners all land past one of those edges. */
#define NEAR_Z 8
#define MARGIN_X 128
#define MARGIN_Y 16
#define SCREEN_W 320
#define SCREEN_H 240
#define CENTRE_X 0xA0
#define CENTRE_Y 0x6C
#define TALL (-50)              /* an object reaching above this is a tree, which may stand in the way */
#define SIGHT_CLEAR 230         /* a tree this near the line from the eye to the board's middle fades */
#define SIGHT_SOLID 110         /* ...and this near, fades all the way to SIGHT_FADE */
#define SIGHT_FADE 235          /* how far it fades at most (255 gone); the arena's pods go all the way */
#define RING_MAX_PIXELS 480     /* a ring piece drawn bigger than this runs past the camera: left out */

static const MemoriesModHost *host;
#define SCENERY_QUADS 1024

/* A mesh drawn with the board, with what drawing it needs: the field's
 * scenery, and (arena_dk.c) the Duelist Kingdom arena. */
typedef struct {
    TerrainMesh mesh;
    /* Each quad's turn, the normal of the triangle the screen test reads (p0
     * p1 p2, or p1 p3 p2 for a cone's side), against which side it faces. */
    int (*facing)[3];
    unsigned char tall[TERRAIN_MAX_OBJECTS + 1];
    unsigned char in_sight[TERRAIN_MAX_OBJECTS + 1]; /* this frame's fade for standing in the way */
    unsigned char seen[TERRAIN_MAX_OBJECTS + 1];     /* this frame: the object may show */
    short bound_x[TERRAIN_MAX_OBJECTS + 1], bound_y[TERRAIN_MAX_OBJECTS + 1], bound_z[TERRAIN_MAX_OBJECTS + 1];
    int bound_r[TERRAIN_MAX_OBJECTS + 1];            /* each object's bounding sphere, rising from y 0 included */
    int page;    /* the atlas page its pictures are on */
    int whole;   /* 1: always standing and lit; 0: rises and sinks with `level` */
    int rank;    /* where its ground is drawn: a higher rank over a lower one */
    int fog;     /* 1: its shades darken toward the horizon (fog) */
} Layer;

static TerrainQuad scenery_quads[SCENERY_QUADS];
static int scenery_facing[SCENERY_QUADS][3];
static Layer scenery = {.facing = scenery_facing};

#define ARENA_QUADS 1800
static TerrainQuad arena_quads[ARENA_QUADS];
static int arena_facing[ARENA_QUADS][3];
/* Rank 2: its ground (2) and what lies on it (3) are drawn over all a scenery's ground (0, and 1 for what
 * lies on it, such as the island's rings), whatever their heights. */
static Layer arena = {.facing = arena_facing, .page = ARENA_DK_PAGE, .whole = 1, .rank = 2, .fog = 1};
static int arena_built = -9999;   /* the ground height the arena was built for */
/* The table's zones, found when the arena is built (find_zones): arena quad i is the zone at row zone_row[i] and
 * column zone_column[i] (arena_dk_floor.h), -1 for every other quad. The arena's quads stay where ArenaDk_Build
 * puts them (only a scenery's are ever dropped or turned round), so a quad's index in the mesh keys it until the
 * arena is built again, which finds the zones again. Only draw_layer looks a zone up, by the index it walks; the
 * pieces emit_ground splits a zone into are copies, and get its floor from there (floor_quad). */
static signed char zone_row[ARENA_QUADS], zone_column[ARENA_QUADS];

static int built = -1;           /* the scenery, seed and ground the mesh was built for, -1 none */
static int shown = -1;           /* the scenery drawn (SCENERIES), -1 none */
/* The field `shown` was chosen for (gDuel_bTerrain, or the "force" setting), -1 none: the island stands for the
 * plain board and for a mod's field alike, so `shown` cannot say which. With "force" set to another field than the
 * duel's, the zones stay grey: VRAM holds the duel's floor, not the forced one. */
static int shown_terrain = -1;
static ArenaDkFloorState floor_state;   /* which field's floor the game has in VRAM */
static unsigned clock_frames;    /* Terrain_Tick's count */
static unsigned last_drawn;      /* the count at the last Terrain_Draw */
static int drawn_before;
static int level;                /* 0..FULL */
static struct {
    const char *name;            /* the atlas read into it, NULL none yet */
    u16 *texels;
    int state;                   /* 1 read, -1 missing */
    int hd;                      /* -1 when the picture above 1x cannot be had */
} pages[PAGES];
static unsigned said;

static void say(const char *format, ...)
{
    char message[256];
    va_list arguments;
    if (!host->log_enabled(host)) return;
    va_start(arguments, format);
    vsnprintf(message, sizeof(message), format, arguments);
    va_end(arguments);
    host->log(host, "%s", message);
}

static int tunable(const char *key, int fallback)
{
    return host->setting(host, key, fallback);
}

void Terrain_Init(const MemoriesModHost *from)
{
    host = from;
}

void Terrain_Tick(void)
{
    clock_frames++;
}

/* A portrait read from the disc into its place of ARENA_DK_PORTRAIT_PAGE, put back whenever the bank lost it. */
typedef struct {
    u16 texels[ARENA_DK_PORTRAIT_SIDE * ARENA_DK_PORTRAIT_SIDE];
    long of;     /* the record (its byte in WA_MRG.MRG) read into it, -1 none */
    int state;   /* 1 read, -1 not to be had */
    int dirty;   /* 1: to be copied into its place */
    int u;       /* its place: u in the page, v 0 */
} Portrait;
static Portrait portraits[2] = {{.of = -1, .dirty = 1, .u = 64}, {.of = -1, .dirty = 1, .u = 0}};   /* the player's, the opponent's */
static int wa_start = -2;      /* WA_MRG.MRG's first sector, -2 not looked up */

void Terrain_Reset(void)
{
    int i;
    level = 0;
    shown = -1;
    shown_terrain = -1;
    drawn_before = 0;
    for (i = 0; i < 2; i++) {
        portraits[i].of = -1;
        portraits[i].dirty = 1;
    }
}

static int isqrt(int v)
{
    int r = 0, bit = 1 << 30;
    if (v <= 0) return 0;
    while (bit > v) bit >>= 2;
    while (bit) {
        if (v >= r + bit) {
            v -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return r;
}

/* Darker toward the horizon, into the black around the board. */
static int fog(int x, int z)
{
    int d = isqrt(x * x + z * z);
    if (d <= FOG_NEAR) return FULL;
    if (d >= FOG_NEAR + FOG_SPAN) return 0;
    return FULL - (d - FOG_NEAR) * FULL / FOG_SPAN;
}

/* What every mesh needs once built: its tall objects, its shades darkened
 * toward the horizon (with its `fog`), each quad's turn and each object's
 * bounding sphere. */
static void finish_layer(Layer *layer)
{
    TerrainMesh *mesh = &layer->mesh;
    int i, j;
    memset(layer->tall, 0, sizeof(layer->tall));
    for (i = 0; i < mesh->count; i++) {
        for (j = 0; j < 4; j++) {
            if (mesh->quads[i].p[j].y < TALL) layer->tall[mesh->quads[i].object] = 1;
            if (!layer->fog) continue;
            mesh->quads[i].shade[j] = (unsigned char)(mesh->quads[i].shade[j] * fog(mesh->quads[i].p[j].x,
                                                                                     mesh->quads[i].p[j].z) / FULL);
        }
    }
    for (i = 0; i < mesh->count; i++) {
        const TerrainPoint *a = &mesh->quads[i].p[0], *b = &mesh->quads[i].p[1], *c = &mesh->quads[i].p[2];
        int ux, uy, uz, wx, wy, wz;
        if (a->x == b->x && a->y == b->y && a->z == b->z) {
            a = &mesh->quads[i].p[1];
            b = &mesh->quads[i].p[3];
            c = &mesh->quads[i].p[2];
        }
        ux = b->x - a->x, uy = b->y - a->y, uz = b->z - a->z;
        wx = c->x - a->x, wy = c->y - a->y, wz = c->z - a->z;
        layer->facing[i][0] = (uy * wz - uz * wy) >> 4;
        layer->facing[i][1] = (uz * wx - ux * wz) >> 4;
        layer->facing[i][2] = (ux * wy - uy * wx) >> 4;
    }
    for (i = 1; i <= mesh->objects; i++) {
        int lo[3] = {32767, 0, 32767}, hi[3] = {-32768, 0, -32768}, k, found = 0;
        for (k = 0; k < mesh->count; k++) {
            const TerrainQuad *q = &mesh->quads[k];
            if (q->object != i) continue;
            found = 1;
            for (j = 0; j < 4; j++) {
                const short c[3] = {q->p[j].x, q->p[j].y, q->p[j].z};
                int a;
                for (a = 0; a < 3; a++) {
                    if (c[a] < lo[a]) lo[a] = c[a];
                    if (c[a] > hi[a]) hi[a] = c[a];
                }
            }
        }
        if (!found) lo[0] = hi[0] = lo[2] = hi[2] = 0;
        layer->bound_x[i] = (short)((lo[0] + hi[0]) / 2);
        layer->bound_y[i] = (short)((lo[1] + hi[1]) / 2);
        layer->bound_z[i] = (short)((lo[2] + hi[2]) / 2);
        layer->bound_r[i] = isqrt((hi[0] - lo[0]) * (hi[0] - lo[0]) / 4 + (hi[1] - lo[1]) * (hi[1] - lo[1]) / 4 +
                                  (hi[2] - lo[2]) * (hi[2] - lo[2]) / 4) + 2;
    }
}

/* 1 with the Duelist Kingdom arena ("arena_model" 0), 0 with the stone one. */
static int arena_dk(void)
{
    return tunable("arena_model", 0) == 0;
}

static int page_in_bank(int page, const char *name);

/* 1 when the Duelist Kingdom arena is chosen and its atlas is in the bank; without the atlas
 * everything is as the stone choice draws it. */
static int arena_dk_ready(void)
{
    return arena_dk() && page_in_bank(ARENA_DK_PAGE, ARENA_DK_ATLAS);
}

/* The table's zones among the arena's quads (zone_row, zone_column): the ground pieces whose four corners all lie
 * at the zones' height, ARENA_DK_TABLE_Y over the platform's top at `ground` (the grid lies at -1, the decks at -5),
 * each placed by its middle. */
static void find_zones(int ground)
{
    int i, j, found = 0;
    memset(zone_row, -1, sizeof(zone_row));
    memset(zone_column, -1, sizeof(zone_column));
    for (i = 0; i < arena.mesh.count; i++) {
        const TerrainQuad *q = &arena.mesh.quads[i];
        int flat = q->object == 0, x = 0, z = 0, row, column;
        for (j = 0; j < 4; j++) {
            flat = flat && q->p[j].y == ARENA_DK_TABLE_Y + ground;
            x += q->p[j].x;
            z += q->p[j].z;
        }
        if (!flat || !ArenaDkFloor_ZoneAt(x / 4, z / 4, &row, &column)) continue;
        zone_row[i] = (signed char)row;
        zone_column[i] = (signed char)column;
        found++;
    }
    say("the table's floor: %d zones\n", found);
    if (found != ARENA_DK_ROWS * ARENA_DK_COLUMNS) {
        /* A changed model whose zones no longer lie where ArenaDkFloor_ZoneAt looks: those it misses keep the
         * arena's grey on every field. */
        say("warning: the table's floor has %d zones, not %d: the model's zones have moved\n", found,
            ARENA_DK_ROWS * ARENA_DK_COLUMNS);
    }
}

/* The Duelist Kingdom arena, built once for the ground's height. */
static int build_arena(int ground)
{
    if (arena_built == ground) return arena.mesh.count > 0;
    TerrainMesh_Init(&arena.mesh, arena_quads, ARENA_QUADS);
    if (!ArenaDk_Build(&arena.mesh, ground)) say("the Duelist Kingdom arena does not fit\n");
    finish_layer(&arena);
    find_zones(ground);
    arena_built = ground;
    say("the Duelist Kingdom arena: %d quads, %d objects\n", arena.mesh.count, arena.mesh.objects);
    return arena.mesh.count > 0;
}

static int build(void)
{
    int seed = tunable("seed", 1), ground = tunable("ground_y", GROUND_Y), dk = arena_dk_ready();
    int key;
    int turned = 0;
    if (dk) ground = DK_TOP + ARENA_DK_RISE;   /* the scenery stands round the platform, at its foot */
    key = (dk << 28) ^ (shown & 0xF) << 24 ^ (seed & 0xFFF) << 12 ^ (ground & 0xFFF);
    if (built == key) return scenery.mesh.count > 0;
    TerrainMesh_Init(&scenery.mesh, scenery_quads, SCENERY_QUADS);
    scenery.page = SCENERIES[shown].page;
    if (!SCENERIES[shown].build(&scenery.mesh, (unsigned)seed, ground)) {
        say("the %s does not fit\n", SCENERIES[shown].name);
    } else {
        turned = TerrainMesh_TurnAround(&scenery.mesh, TURN_FROM_Z, TURN_SHIFT, TURN_ROOM);
        if (dk) say("%d objects cleared off the arena\n", ArenaDk_Clear(&scenery.mesh));
    }
    scenery.fog = SCENERIES[shown].fog;
    finish_layer(&scenery);
    built = key;
    say("%s of %d quads, %d objects (%d quads turned round)\n", SCENERIES[shown].name, scenery.mesh.count,
        scenery.mesh.objects, turned);
    return scenery.mesh.count > 0;
}

#define PAGE_X(page) ((page) % 4 * 256)
#define PAGE_Y(page) ((page) % 8 / 4 * 256)

/* Atlas page `page`, textures/<name>.texels, in its place in the bank: read
 * once and put back whenever the bank no longer holds it; 1 when it can be
 * drawn from. */
static int page_in_bank(int page, const char *name)
{
    u16 *bank;
    int row, x = PAGE_X(page), y = PAGE_Y(page);
    if (!pages[page].name || strcmp(pages[page].name, name) != 0) {
        char path[128];
        FILE *file;
        free(pages[page].texels);
        pages[page].texels = NULL;
        pages[page].name = name;
        pages[page].state = -1;
        pages[page].hd = 0;
        snprintf(path, sizeof(path), "textures/%s.texels", name);
        file = host->open_asset(host, path);
        if (file) {
            pages[page].texels = (u16 *)malloc(ATLAS_SIDE * ATLAS_SIDE * 2);
            if (pages[page].texels &&
                fread(pages[page].texels, 2, ATLAS_SIDE * ATLAS_SIDE, file) == ATLAS_SIDE * ATLAS_SIDE) {
                pages[page].state = 1;
            }
            fclose(file);
        }
        say(pages[page].state > 0 ? "%s read into page %d\n" : "%s missing\n", path, page);
    }
    if (pages[page].state < 0 || !(bank = SoftGpu_Bank(BANK_OF(page)))) {
        return 0;
    }
    bank += (size_t)y * SOFT_GPU_WIDTH + (size_t)x;
    if (bank[0] != pages[page].texels[0] ||
        bank[(ATLAS_SIDE - 1) * SOFT_GPU_WIDTH + ATLAS_SIDE - 1] != pages[page].texels[ATLAS_SIDE * ATLAS_SIDE - 1] ||
        bank[128 * SOFT_GPU_WIDTH + 128] != pages[page].texels[128 * ATLAS_SIDE + 128]) {
        for (row = 0; row < ATLAS_SIDE; row++) {
            memcpy(bank + (size_t)row * SOFT_GPU_WIDTH, pages[page].texels + (size_t)row * ATLAS_SIDE,
                   ATLAS_SIDE * 2);
        }
    }
    /* The picture above 1x, under an owner of its own, so no other user of
     * bank sprites clears it with theirs; added again if it has gone (or
     * the page now holds another atlas). */
    if (pages[page].hd >= 0 && (pages[page].hd == 0 || !TexturePack_BankEntryFor(BANK_OF(page), x, y, 2, 0, 0, 0, 0))) {
        char path[1024];
        snprintf(path, sizeof(path), "%s/textures/%s.png", host->directory, name);
        TexturePack_BankSpritesUseOwner(ATLAS_OWNER);
        if (!TexturePack_AddBankSprite(BANK_OF(page), x, y, 2, 0, 0, 0, 0, ATLAS_SIDE, ATLAS_SIDE, path)) {
            pages[page].hd = -1;
            say("textures/%s.png: no picture above 1x\n", name);
        } else if (pages[page].hd++ % 50 == 0) {
            say("textures/%s.png registered on page %d (%d)\n", name, page, pages[page].hd);
        }
    }
    return 1;
}

typedef struct {
    int sx, sy, depth, ok;
} Projected;

/* A world point to screen under the frame's own world-screen matrix (set up
 * once in Terrain_Draw): RotTransPers' own depth, a model's quarter scale. */
static Projected project(int x, int y, int z)
{
    SVECTOR v;
    PSXLONG sxy, p, flag, depth; /* the Psy-Q long: 32 bits on every target */
    Projected out;
    v.vx = (short)x;
    v.vy = (short)y;
    v.vz = (short)z;
    v.pad = 0;
    depth = RotTransPers(&v, &sxy, &p, &flag);
    out.sx = (short)((u32)sxy & 0xFFFF);
    out.sy = (short)(((u32)sxy >> 16) & 0xFFFF);
    out.depth = (int)depth;
    /* bit 18: z behind the screen or saturated; bit 17: too near (divide
     * overflow) */
    out.ok = !((u32)flag & 0x00060000u) && depth > 0;
    return out;
}

static int cross(const Projected *a, const Projected *b, const Projected *c)
{
    return (b->sx - a->sx) * (c->sy - a->sy) - (b->sy - a->sy) * (c->sx - a->sx);
}

/* The sign a quad facing the camera turns with on screen: that of the mat's
 * own middle, which faces up at a camera above it. */
static int front_sign(void)
{
    Projected a = project(-50, 0, 50), b = project(50, 0, 50), c = project(-50, 0, -50);
    int s = cross(&a, &b, &c);
    return s > 0 ? 1 : s < 0 ? -1 : 0;
}

static int clampi(int v, int lo, int hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

/* Object k's own share of the run, 0..FULL: later the farther it stands. */
static int grown(const Layer *layer, int k)
{
    int d, t;
    if (layer->whole || level >= FULL) return FULL;
    d = isqrt(layer->mesh.ox[k] * layer->mesh.ox[k] + layer->mesh.oz[k] * layer->mesh.oz[k]);
    t = level * (FULL + SPREAD) / FULL - SPREAD * (d < REACH ? d : REACH) / REACH;
    return clampi(t, 0, FULL);
}

/* The trees standing between the eye and the middle of the board, faded by
 * how near they stand to that line: the camera swings round the mat at the
 * turn switch and would otherwise look through a trunk. A scenery's fade
 * stops at SIGHT_FADE; the arena's goes all the way, since a pod faded but
 * still drawn leaves the ghost of its faces, one over another, on the near
 * zones. */
static void sight(Layer *layer)
{
    long long ex = gViewState_Current.view.vpx, ez = gViewState_Current.view.vpz, dx = gViewState_Current.view.vrx - ex,
              dz = gViewState_Current.view.vrz - ez, length2 = dx * dx + dz * dz;
    int k, most = layer == &arena ? 255 : SIGHT_FADE;
    for (k = 1; k <= layer->mesh.objects; k++) {
        long long ox = layer->mesh.ox[k] - ex, oz = layer->mesh.oz[k] - ez, t, px, pz, d;
        layer->in_sight[k] = 0;
        if (!layer->tall[k] || length2 == 0) continue;
        t = (ox * dx + oz * dz) * FULL / length2; /* along the line, 0 at the eye, FULL at the middle */
        if (t <= 0 || t >= FULL) continue;
        px = ox - dx * t / FULL;
        pz = oz - dz * t / FULL;
        d = isqrt((int)(px * px + pz * pz));
        if (d < SIGHT_SOLID) {
            layer->in_sight[k] = (unsigned char)most;
        } else if (d < SIGHT_CLEAR) {
            layer->in_sight[k] = (unsigned char)(most * (SIGHT_CLEAR - d) / (SIGHT_CLEAR - SIGHT_SOLID));
        }
    }
}

/* Whether object k of the layer has faded all the way out (an arena's pod right in the way): it is left out
 * as an object out of view is, with its portrait and its life points. */
static int faded_out(const Layer *layer, int k)
{
    return layer == &arena && k > 0 && layer->in_sight[k] >= 255;
}

static void set_tex(POLY_GT4 *prim, const TerrainQuad *q, int abr, int page)
{
    prim->tpage = (u16)(GetTPage(2, abr, PAGE_X(page), PAGE_Y(page)) | SOFT_GPU_BANK_TPAGE(BANK_OF(page)));
    prim->clut = 0;
    prim->u0 = q->uv[0][0];
    prim->v0 = q->uv[0][1];
    prim->u1 = q->uv[1][0];
    prim->v1 = q->uv[1][1];
    prim->u2 = q->uv[2][0];
    prim->v2 = q->uv[2][1];
    prim->u3 = q->uv[3][0];
    prim->v3 = q->uv[3][1];
}

/* A vertex's colour: its shade, dimmed and tinted cyan while the hologram
 * comes in (g below FULL). */
static void colour(u8 *r, u8 *g, u8 *b, int shade, int grown_by)
{
    int lit = shade * (FULL * 35 / 100 + grown_by * 65 / 100) / FULL, cold = FULL - grown_by;
    *r = (u8)clampi(lit * (FULL - cold * 60 / 100) / FULL, 0, 255);
    *g = (u8)clampi(lit + 40 * cold / FULL, 0, 255);
    *b = (u8)clampi(lit + 90 * cold / FULL, 0, 255);
}

typedef struct {
    POLY_GT4 prim;
    int depth;
    int rank;
    int top;   /* its highest corner: the smallest y */
} Sorted;

static Sorted ground_list[1024];
static int grounds;
static int ring;   /* the scan ring's radius this frame, -1 when there is none */

#define SPLITS 3   /* a ground tile across the camera is split this many times over, into 64 at most */

/* One unit further from the quad's middle on screen: where a split tile
 * meets a whole one, or a fine tile a coarse one, their shared edges round
 * apart by a pixel and would show the black under them. */
static void widen(POLY_GT4 *prim)
{
    int cx = (prim->x0 + prim->x1 + prim->x2 + prim->x3) / 4, cy = (prim->y0 + prim->y1 + prim->y2 + prim->y3) / 4;
    prim->x0 = (short)(prim->x0 + (prim->x0 < cx ? -1 : prim->x0 > cx));
    prim->x1 = (short)(prim->x1 + (prim->x1 < cx ? -1 : prim->x1 > cx));
    prim->x2 = (short)(prim->x2 + (prim->x2 < cx ? -1 : prim->x2 > cx));
    prim->x3 = (short)(prim->x3 + (prim->x3 < cx ? -1 : prim->x3 > cx));
    prim->y0 = (short)(prim->y0 + (prim->y0 < cy ? -1 : prim->y0 > cy));
    prim->y1 = (short)(prim->y1 + (prim->y1 < cy ? -1 : prim->y1 > cy));
    prim->y2 = (short)(prim->y2 + (prim->y2 < cy ? -1 : prim->y2 > cy));
    prim->y3 = (short)(prim->y3 + (prim->y3 < cy ? -1 : prim->y3 > cy));
}

/* Quad q as a primitive, projected and coloured: 1 made, 0 not to be drawn
 * (a back, an object not risen yet, ground the ring has not reached), -1 a
 * corner could not be projected (behind or too near the camera). */
/* This frame's view: the planes of the picture's edges, as in_view tests them. */
static long long view_h, edge_side, edge_top, edge_bottom, eye_x, eye_y, eye_z;

static void view_begin(void)
{
    const MATRIX *m = &gGraphics_LightSourceMatrix;   /* the eye the picture is projected from: -R^T t */
    eye_x = -((long long)m->m[0][0] * m->t[0] + (long long)m->m[1][0] * m->t[1] + (long long)m->m[2][0] * m->t[2]) / 4096;
    eye_y = -((long long)m->m[0][1] * m->t[0] + (long long)m->m[1][1] * m->t[1] + (long long)m->m[2][1] * m->t[2]) / 4096;
    eye_z = -((long long)m->m[0][2] * m->t[0] + (long long)m->m[1][2] * m->t[1] + (long long)m->m[2][2] * m->t[2]) / 4096;
    int h = gViewState_Current.projection, w = CENTRE_X + MARGIN_X, t = CENTRE_Y + MARGIN_Y, b = SCREEN_H - CENTRE_Y + MARGIN_Y;
    view_h = h;
    edge_side = isqrt(h * h + w * w);
    edge_top = isqrt(h * h + t * t);
    edge_bottom = isqrt(h * h + b * b);
}

/* Whether a sphere round x, y, z of radius r may show: not wholly behind the
 * eye nor wholly past one of the picture's edges (with their margins). */
static int in_view(int x, int y, int z, int r)
{
    const MATRIX *m = &gGraphics_LightSourceMatrix;
    long long vx = ((m->m[0][0] * (long long)x + m->m[0][1] * y + m->m[0][2] * z) >> 12) + m->t[0];
    long long vy = ((m->m[1][0] * (long long)x + m->m[1][1] * y + m->m[1][2] * z) >> 12) + m->t[1];
    long long vz = ((m->m[2][0] * (long long)x + m->m[2][1] * y + m->m[2][2] * z) >> 12) + m->t[2];
    long long w = CENTRE_X + MARGIN_X, t = CENTRE_Y + MARGIN_Y, b = SCREEN_H - CENTRE_Y + MARGIN_Y;
    if (vz + r < NEAR_Z) return 0;
    if (view_h * vx + w * vz < -r * edge_side) return 0;
    if (-view_h * vx + w * vz < -r * edge_side) return 0;
    if (view_h * vy + t * vz < -r * edge_top) return 0;
    if (-view_h * vy + b * vz < -r * edge_bottom) return 0;
    return 1;
}

static long long abs64(long long v)
{
    return v < 0 ? -v : v;
}

/* Whether mesh quad i, standing at its full height, turns its back on the eye
 * by more than about four degrees: the screen test would leave it out, so it is
 * left out unprojected. Nearer edge-on, the screen test decides. */
static int faces_away(const Layer *layer, int i)
{
    const TerrainQuad *q = &layer->mesh.quads[i];
    const TerrainPoint *a = q->p[0].x == q->p[1].x && q->p[0].y == q->p[1].y && q->p[0].z == q->p[1].z ? &q->p[1]
                                                                                                    : &q->p[0];
    long long dx = eye_x - a->x, dy = eye_y - a->y, dz = eye_z - a->z;
    long long dot = dx * layer->facing[i][0] + dy * layer->facing[i][1] + dz * layer->facing[i][2];
    long long size = (abs64(layer->facing[i][0]) + abs64(layer->facing[i][1]) + abs64(layer->facing[i][2])) * (abs64(dx) + abs64(dy) + abs64(dz));
    return dot * 16 > size;
}

/* This frame's counts, for the log: quads tried, left out unprojectable, from behind, off the screen; drawn. */
static int n_tried, n_unprojected, n_back, n_off, n_objects, n_ground, n_culled, n_lost;

/* A flame's light, breathing between two thirds and all of it, each flame on
 * a beat of its own; by the game's frame count, so a loaded state shows the
 * same light. */
static void breathe(POLY_GT4 *prim, int object)
{
    int beat = FULL * 83 / 100 +
               FULL * 17 / 100 * rsin((int)(((unsigned)gMain_dwFrameCounter * 40u + (unsigned)object * 1100u) & 4095u)) /
                   4096;
    prim->r0 = (u8)(prim->r0 * beat / FULL), prim->g0 = (u8)(prim->g0 * beat / FULL), prim->b0 = (u8)(prim->b0 * beat / FULL);
    prim->r1 = (u8)(prim->r1 * beat / FULL), prim->g1 = (u8)(prim->g1 * beat / FULL), prim->b1 = (u8)(prim->b1 * beat / FULL);
    prim->r2 = (u8)(prim->r2 * beat / FULL), prim->g2 = (u8)(prim->g2 * beat / FULL), prim->b2 = (u8)(prim->b2 * beat / FULL);
    prim->r3 = (u8)(prim->r3 * beat / FULL), prim->g3 = (u8)(prim->g3 * beat / FULL), prim->b3 = (u8)(prim->b3 * beat / FULL);
}

static int make_prim(const Layer *layer, const TerrainQuad *q, int sign, int page, POLY_GT4 *prim, int *depth)
{
    Projected s[4];
    int k = q->object, g = k ? grown(layer, k) : FULL, height = FULL - (FULL - g) * (FULL - g) / FULL;
    int fade = 0, j;

    if (k && g == 0) return 0;
    n_tried++;
    *depth = 0;
    for (j = 0; j < 4; j++) {
        s[j] = project(q->p[j].x, q->p[j].y * height / FULL, q->p[j].z);
        if (!s[j].ok) { n_unprojected++; return -1; }
        *depth += s[j].depth;
    }
    if ((s[0].sx < -MARGIN_X && s[1].sx < -MARGIN_X && s[2].sx < -MARGIN_X && s[3].sx < -MARGIN_X) ||
        (s[0].sx > SCREEN_W + MARGIN_X && s[1].sx > SCREEN_W + MARGIN_X && s[2].sx > SCREEN_W + MARGIN_X &&
         s[3].sx > SCREEN_W + MARGIN_X) ||
        (s[0].sy < -MARGIN_Y && s[1].sy < -MARGIN_Y && s[2].sy < -MARGIN_Y && s[3].sy < -MARGIN_Y) ||
        (s[0].sy > SCREEN_H + MARGIN_Y && s[1].sy > SCREEN_H + MARGIN_Y && s[2].sy > SCREEN_H + MARGIN_Y &&
         s[3].sy > SCREEN_H + MARGIN_Y)) {
        n_off++;
        return 0;
    }
    if (q->cull) {
        int c = (q->p[0].x == q->p[1].x && q->p[0].y == q->p[1].y && q->p[0].z == q->p[1].z)
                    ? cross(&s[1], &s[3], &s[2])
                    : cross(&s[0], &s[1], &s[2]);
        if (c == 0 || (c > 0 ? 1 : -1) != sign) { n_back++; return 0; }
    }

    /* Zeroed first: the port reads pad2 as the bank fade (SOFT_GPU_FADE). */
    memset(prim, 0, sizeof(*prim));
    setPolyGT4(prim);
    set_tex(prim, q, q->layer == TERRAIN_GLOW, page);   /* abr 1, added to what is under, for a flame */
    if (q->layer == TERRAIN_GLOW) setSemiTrans(prim, 1);
    if (k) {
        colour(&prim->r0, &prim->g0, &prim->b0, q->shade[0], g);
        colour(&prim->r1, &prim->g1, &prim->b1, q->shade[1], g);
        colour(&prim->r2, &prim->g2, &prim->b2, q->shade[2], g);
        colour(&prim->r3, &prim->g3, &prim->b3, q->shade[3], g);
        fade = (FULL - g) * 200 / FULL;
        if (layer->in_sight[k] > fade) fade = layer->in_sight[k];
    } else {
        /* the ground lights up behind the ring */
        int lit[4];
        int sweep = layer->whole ? -1 : ring;
        for (j = 0; j < 4; j++) {
            int d = isqrt(q->p[j].x * q->p[j].x + q->p[j].z * q->p[j].z);
            lit[j] = sweep < 0 ? FULL : clampi((sweep - d) * FULL / 250, 0, FULL);
        }
        if (sweep >= 0 && !lit[0] && !lit[1] && !lit[2] && !lit[3]) return 0;
        colour(&prim->r0, &prim->g0, &prim->b0, q->shade[0] * lit[0] / FULL, sweep < 0 ? FULL : lit[0]);
        colour(&prim->r1, &prim->g1, &prim->b1, q->shade[1] * lit[1] / FULL, sweep < 0 ? FULL : lit[1]);
        colour(&prim->r2, &prim->g2, &prim->b2, q->shade[2] * lit[2] / FULL, sweep < 0 ? FULL : lit[2]);
        colour(&prim->r3, &prim->g3, &prim->b3, q->shade[3] * lit[3] / FULL, sweep < 0 ? FULL : lit[3]);
    }
    if (q->layer == TERRAIN_GLOW) breathe(prim, k);
    if (fade > 0) prim->pad2 = (u16)(SOFT_GPU_FADE | (u32)fade);
    prim->x0 = (short)s[0].sx;
    prim->y0 = (short)s[0].sy;
    prim->x1 = (short)s[1].sx;
    prim->y1 = (short)s[1].sy;
    prim->x2 = (short)s[2].sx;
    prim->y2 = (short)s[2].sy;
    prim->x3 = (short)s[3].sx;
    prim->y3 = (short)s[3].sy;
    return 1;
}

/* Corner c of quad q's sub-quad (i, j) of n x n: positions, shades and
 * texture coordinates all bilinear (a ground tile is flat, so this is
 * exact). */
static void sub_corner(const TerrainQuad *q, TerrainQuad *out, int c, int fu, int fv, int n)
{
    /* fu along p0 -> p1 (and p2 -> p3), fv along p0 -> p2, out of n */
    int a = (n - fu) * (n - fv), b = fu * (n - fv), d = (n - fu) * fv, e = fu * fv, all = n * n;
    out->p[c].x = (short)((q->p[0].x * a + q->p[1].x * b + q->p[2].x * d + q->p[3].x * e) / all);
    out->p[c].y = (short)((q->p[0].y * a + q->p[1].y * b + q->p[2].y * d + q->p[3].y * e) / all);
    out->p[c].z = (short)((q->p[0].z * a + q->p[1].z * b + q->p[2].z * d + q->p[3].z * e) / all);
    out->shade[c] = (unsigned char)((q->shade[0] * a + q->shade[1] * b + q->shade[2] * d + q->shade[3] * e) / all);
    out->uv[c][0] = (unsigned char)((q->uv[0][0] * a + q->uv[1][0] * b + q->uv[2][0] * d + q->uv[3][0] * e) / all);
    out->uv[c][1] = (unsigned char)((q->uv[0][1] * a + q->uv[1][1] * b + q->uv[2][1] * d + q->uv[3][1] * e) / all);
}

/* 1 when the GPU would drop the polygon for its size (wider than 1023 or taller than 511 pixels), as a
 * platform-wide quad seen low and near is. */
static int too_wide(const POLY_GT4 *prim)
{
    int lo_x = prim->x0, hi_x = lo_x, lo_y = prim->y0, hi_y = lo_y, j;
    short xs[3] = {prim->x1, prim->x2, prim->x3}, ys[3] = {prim->y1, prim->y2, prim->y3};
    for (j = 0; j < 3; j++) {
        if (xs[j] < lo_x) lo_x = xs[j];
        if (xs[j] > hi_x) hi_x = xs[j];
        if (ys[j] < lo_y) lo_y = ys[j];
        if (ys[j] > hi_y) hi_y = ys[j];
    }
    return hi_x - lo_x > 1000 || hi_y - lo_y > 500;
}

/* A quad's smallest y: its highest corner. */
static int top_of(const TerrainQuad *q)
{
    int top = q->p[0].y, i;
    for (i = 1; i < 4; i++) {
        if (q->p[i].y < top) top = q->p[i].y;
    }
    return top;
}

/* Layer quad i as a zone of the table shows the field's own floor: `out` a copy of it whose corners read the
 * floor's piece for its row (ArenaDkFloor_Uv, each corner by the side of the zone it stands at), lit as the
 * game lights its mat (FLOOR_SHADE), and that piece returned; 0 for a quad that is not a zone, or a zone that
 * keeps its picture on the arena's page this frame (the plain board, a floor the game has not loaded yet, a zone
 * the scan ring has not reached). The ring is 0 at a field switch's turn, between the old scenery gone and the
 * new one rising, when begin_frame's ring is -1. */
static const ArenaDkFloorPiece *floor_quad(const Layer *layer, int i, TerrainQuad *out)
{
    const TerrainQuad *q = &layer->mesh.quads[i];
    int max_x, max_z, cx = 0, cz = 0, j;
    if (layer != &arena || zone_row[i] < 0) return 0;
    max_x = q->p[0].x;   /* the zone's +x and +z edges, from its own corners */
    max_z = q->p[0].z;
    for (j = 0; j < 4; j++) {
        if (q->p[j].x > max_x) max_x = q->p[j].x;
        if (q->p[j].z > max_z) max_z = q->p[j].z;
        cx += q->p[j].x;
        cz += q->p[j].z;
    }
    cx /= 4;
    cz /= 4;
    if (!ArenaDkFloor_Shows(shown_terrain, floor_state.floor, level < FULL ? (ring > 0 ? ring : 0) : -1,
                            isqrt(cx * cx + cz * cz))) {
        return 0;
    }
    *out = *q;
    for (j = 0; j < 4; j++) {
        ArenaDkFloor_Uv(zone_row[i], zone_column[i], q->p[j].x == max_x, q->p[j].z == max_z, &out->uv[j][0],
                        &out->uv[j][1]);
        out->shade[j] = FLOOR_SHADE;   /* the zones lie well inside the arena's fog, which leaves them whole */
    }
    return ArenaDkFloor_Piece(zone_row[i]);
}

/* A ground tile, split in four (and again) where a corner will not project,
 * so the ground under and beside the camera has no hole: only the pieces
 * really behind it are left out. With `piece` (floor_quad), the tile is a zone
 * showing the field's floor: its pieces are drawn from that piece of the game's
 * own VRAM, the texture coordinates split with the rest. */
static void emit_ground(const Layer *layer, const TerrainQuad *q, int sign, int splits, const ArenaDkFloorPiece *piece)
{
    POLY_GT4 prim;
    int depth, made, i, j, cx = 0, cz = 0, r = 0;
    for (i = 0; i < 4; i++) {
        cx += q->p[i].x;
        cz += q->p[i].z;
    }
    cx /= 4;
    cz /= 4;
    for (i = 0; i < 4; i++) {
        int d = isqrt((q->p[i].x - cx) * (q->p[i].x - cx) + (q->p[i].z - cz) * (q->p[i].z - cz)) + 2;
        if (d > r) r = d;
    }
    if (!in_view(cx, q->p[0].y, cz, r)) {
        n_culled++;
        return;
    }
    made = make_prim(layer, q, sign, layer->page, &prim, &depth);
    if (made > 0 && piece) {
        /* The floor where the game keeps it, four bits a texel through the piece's own palette: VRAM itself,
         * no bank. The shades are floor_quad's (FLOOR_SHADE); nothing fades. */
        prim.tpage = (u16)GetTPage(0, 0, ARENA_DK_FLOOR_X, ARENA_DK_FLOOR_Y);
        prim.clut = (u16)GetClut(piece->clut_x, piece->clut_y);
    }
    /* Split when too big to draw: the arena's ground, and the ground of a scenery without fog, where a piece
     * the GPU dropped would show as a hole rather than as the black the fog fades into. */
    if (made > 0 && splits > 0 && (layer == &arena || !layer->fog) && too_wide(&prim)) {
        made = -1;   /* in four, as when a corner does not project */
    }
    if (made > 0) {
        widen(&prim);
        if (grounds < (int)(sizeof(ground_list) / sizeof(ground_list[0]))) {
            ground_list[grounds].prim = prim;
            ground_list[grounds].depth = depth;
            ground_list[grounds].rank = layer->rank + (q->layer == TERRAIN_ON_GROUND);
            ground_list[grounds].top = top_of(q);
            grounds++;
        } else {
            n_lost++;
        }
        return;
    }
    if (made == 0 || splits == 0) return;
    for (j = 0; j < 2; j++) {
        for (i = 0; i < 2; i++) {
            TerrainQuad part = *q;
            sub_corner(q, &part, 0, i, j, 2);
            sub_corner(q, &part, 1, i + 1, j, 2);
            sub_corner(q, &part, 2, i, j + 1, 2);
            sub_corner(q, &part, 3, i + 1, j + 1, 2);
            emit_ground(layer, &part, sign, splits - 1, piece);
        }
    }
}

/* This frame's start: the ring's radius, no ground yet, the counts and the view. */
static void begin_frame(void)
{
    ring = shown >= 0 && level > 0 && level < FULL ? level * SCENERIES[shown].reach / FULL : -1;
    grounds = 0;
    n_tried = n_unprojected = n_back = n_off = n_objects = n_ground = n_culled = n_lost = 0;
    view_begin();
}

/* A layer's quads: its ground gathered for flush_ground, its objects sorted
 * into the cards' table by depth. */
static void draw_layer(Layer *layer, int sign)
{
    GsOT *middle = gGraphics_apOrderingTables[2];
    int middle_last = (1 << middle->length) - 1, i;
    for (i = 1; i <= layer->mesh.objects; i++) {
        layer->seen[i] = (unsigned char)in_view(layer->bound_x[i], layer->bound_y[i], layer->bound_z[i],
                                                layer->bound_r[i]);
    }
    for (i = 0; i < layer->mesh.count; i++) {
        const TerrainQuad *q = &layer->mesh.quads[i];
        POLY_GT4 prim;
        int depth;
        if (q->layer == TERRAIN_GROUND || q->layer == TERRAIN_ON_GROUND) {
            TerrainQuad zone;
            const ArenaDkFloorPiece *piece = floor_quad(layer, i, &zone);
            emit_ground(layer, piece ? &zone : q, sign, SPLITS, piece);
        } else if (!layer->seen[q->object] || faded_out(layer, q->object)) {
            n_culled++;
        } else if (q->cull && (layer->whole || level >= FULL) && faces_away(layer, i)) {
            n_back++;
        } else if (make_prim(layer, q, sign, layer->page, &prim, &depth) > 0) {
            GsSortPoly(&prim, middle, (u16)clampi(depth / 16, 0, middle_last));
            n_objects++;
        }
    }
}

/* Whether ground piece a goes in before b. Each piece goes in at the entry's
 * head, which is drawn first, so what goes in first is drawn last, over the
 * rest: a higher rank first; within a rank above 0 the higher piece (the
 * smaller top) first, so a deck is drawn over the lid and a zone over the
 * table's grid whatever their depths; then near before far. */
static int ground_before(const Sorted *a, const Sorted *b)
{
    if (a->rank != b->rank) return a->rank > b->rank;
    if (a->rank > 0 && a->top != b->top) return a->top < b->top;
    return a->depth < b->depth;
}

/* The ground gathered this frame, into the back table's last entry: drawn
 * rank by rank, the lowest first, each far to near. */
static void flush_ground(void)
{
    GsOT *back = gGraphics_apOrderingTables[3];
    int back_entry = (1 << back->length) - 1, i, j;
    for (i = 1; i < grounds; i++) {
        Sorted item = ground_list[i];
        for (j = i; j > 0 && ground_before(&item, &ground_list[j - 1]); j--) {
            ground_list[j] = ground_list[j - 1];
        }
        ground_list[j] = item;
    }
    for (i = 0; i < grounds; i++) {
        GsSortPoly(&ground_list[i].prim, back, (u16)back_entry);
        n_ground++;
    }
}

/* The scan ring's height at x, z of a ring of `radius`: before the Duelist
 * Kingdom arena, the mat's top while the ring is within it and the ground
 * beyond; with it, the mat's top over the mat, the platform's top over the
 * platform, and the ground at its foot round it. */
static int ring_y(int x, int z, int radius, int dk)
{
    int ground = tunable("ground_y", GROUND_Y);
    if (!dk) return radius < BOARD_MAT_HALF_Z ? 0 : ground;
    if (ArenaDk_OnPlatform(x, z)) return DK_TOP;
    return DK_TOP + ARENA_DK_RISE;
}

/* The scan ring: an additive cyan band on the ground at radius `ring`,
 * sorted with the cards, so it sweeps over the board too. */
static void draw_ring(int radius, int dk)
{
    GsOT *middle = gGraphics_apOrderingTables[2];
    int middle_last = (1 << middle->length) - 1, i, j;
    int strength = clampi(level < 400 ? level * FULL / 400 : (FULL - level) * FULL / 700, 0, FULL);
    TerrainQuad q;
    q.uv[0][0] = q.uv[2][0] = ATLAS_GLOW.u;
    q.uv[1][0] = q.uv[3][0] = (unsigned char)(ATLAS_GLOW.u + ATLAS_GLOW.w - 1);
    q.uv[0][1] = q.uv[1][1] = ATLAS_GLOW.v;
    q.uv[2][1] = q.uv[3][1] = (unsigned char)(ATLAS_GLOW.v + ATLAS_GLOW.h - 1);
    for (i = 0; i < RING_SEGMENTS; i++) {
        int a = i * 4096 / RING_SEGMENTS, b = (i + 1) * 4096 / RING_SEGMENTS, depth = 0, ok = 1, outer, inner, mid, y;
        Projected s[4];
        POLY_GT4 prim;
        mid = (a + b) / 2;
        y = ring_y(radius * rcos(mid) / 4096, radius * rsin(mid) / 4096, radius, dk) - 1;
        outer = radius + RING_WIDTH / 2;
        inner = radius > RING_WIDTH / 2 ? radius - RING_WIDTH / 2 : 0;
        s[0] = project(outer * rcos(a) / 4096, y, outer * rsin(a) / 4096);
        s[1] = project(outer * rcos(b) / 4096, y, outer * rsin(b) / 4096);
        s[2] = project(inner * rcos(a) / 4096, y, inner * rsin(a) / 4096);
        s[3] = project(inner * rcos(b) / 4096, y, inner * rsin(b) / 4096);
        for (j = 0; j < 4; j++) {
            ok = ok && s[j].ok && abs(s[j].sx - s[0].sx) < RING_MAX_PIXELS && abs(s[j].sy - s[0].sy) < RING_MAX_PIXELS;
            depth += s[j].depth;
        }
        if (!ok) continue;
        memset(&prim, 0, sizeof(prim));
        setPolyGT4(&prim);
        setSemiTrans(&prim, 1);
        set_tex(&prim, &q, 1, BASE_PAGE); /* abr 1: added to what is under */
        prim.r0 = prim.r1 = prim.r2 = prim.r3 = (u8)(128 * strength / FULL);
        prim.g0 = prim.g1 = prim.g2 = prim.g3 = (u8)(128 * strength / FULL);
        prim.b0 = prim.b1 = prim.b2 = prim.b3 = (u8)(128 * strength / FULL);
        prim.x0 = (short)s[0].sx;
        prim.y0 = (short)s[0].sy;
        prim.x1 = (short)s[1].sx;
        prim.y1 = (short)s[1].sy;
        prim.x2 = (short)s[2].sx;
        prim.y2 = (short)s[2].sy;
        prim.x3 = (short)s[3].sx;
        prim.y3 = (short)s[3].sy;
        GsSortPoly(&prim, middle, (u16)clampi(depth / 16 - 2, 0, middle_last));
    }
}

/* Calibration ("debug" setting): a post every 50 units over the board,
 * taller every 100, so a picture shows where the mat's edges and the zones
 * fall in world units. */
static void draw_posts(int sign)
{
    int x, z;
    (void)sign;
    for (z = -300; z <= 300; z += 50) {
        for (x = -300; x <= 300; x += 50) {
            int tall = (x % 100 == 0 && z % 100 == 0) ? 40 : 16;
            Projected a = project(x - 2, -tall, z), b = project(x + 2, -tall, z), c = project(x - 2, 0, z),
                      d = project(x + 2, 0, z);
            POLY_F4 prim;
            if (!a.ok || !b.ok || !c.ok || !d.ok) continue;
            memset(&prim, 0, sizeof(prim));
            setPolyF4(&prim);
            prim.r0 = (u8)(x == 0 ? 255 : x > 0 ? 255 : 40);
            prim.g0 = (u8)(z == 0 ? 255 : 40);
            prim.b0 = (u8)(z > 0 ? 255 : 40);
            setXY4(&prim, a.sx, a.sy, b.sx, b.sy, c.sx, c.sy, d.sx, d.sy);
            GsSortPoly(&prim, gGraphics_apOrderingTables[2], 1);
        }
    }
}

/* The scenery the field asks for (SCENERIES), -1 none: the "force" setting
 * stands in for the field (a scenery's look without its card). The plain
 * board has the stone arena for scenery, or, with the Duelist Kingdom arena,
 * the island round it; neither with the "arena" setting off. `field` gets
 * the field the choice was made for. */
static int wanted(int *field)
{
    int force = tunable("force", -1), terrain = force >= 0 ? force : gDuel_bTerrain;
    int which = terrain >= 0 && terrain < FIELD_SCENERIES ? terrain : 0;
    *field = terrain;
    if (which == 0 && arena_dk_ready()) return tunable("arena", 1) ? ISLAND_SCENERY : -1;
    if (which == 0 && !tunable("arena", 1)) return -1;
    return which;
}

/* Whether the Duelist Kingdom arena stands: under every field that has a
 * scenery, and under the plain board while the "arena" setting is on. */
static int arena_wanted(void)
{
    int force = tunable("force", -1), terrain = force >= 0 ? force : gDuel_bTerrain;
    int which = terrain >= 0 && terrain < FIELD_SCENERIES ? terrain : 0;
    return arena_dk_ready() && (which != 0 || tunable("arena", 1));
}

static int portrait_ready(int side)
{
    static u8 record[ARENA_DK_PORTRAIT_MAX_SECTORS * 2048];
    Portrait *p = &portraits[side];
    long at;
    int sector, offset, sectors, row;
    u16 *bank;
    if (side) {
        int duelist = Duelists_BaseId((u8)gDuel_bOpponentID);
        if (duelist <= 0) return 0;
        at = ARENA_DK_PORTRAIT_BANK + (long)duelist * ARENA_DK_PORTRAIT_BYTES;
    } else {
        at = ARENA_DK_PLAYER_BANK + (long)ARENA_DK_PLAYER_RECORD * ARENA_DK_PORTRAIT_BYTES;
    }
    if (at != p->of) {
        p->of = at;
        p->state = -1;
        if (wa_start == -2) wa_start = host->disc_file_start(host, "\\DATA\\WA_MRG.MRG;1");
        sectors = ArenaDkPortrait_LocateAt(at, &sector, &offset);
        if (wa_start >= 0 && host->disc_read(host, wa_start + sector, sectors, record) == sectors) {
            ArenaDkPortrait_Convert(record + offset, p->texels);
            p->state = 1;
            p->dirty = 1;
        }
        say(p->state > 0 ? "the %s portrait read (record at 0x%lx)\n" : "the %s portrait could not be read (record at 0x%lx)\n",
            side ? "opponent's" : "player's", at);
    }
    if (p->state < 0 || !(bank = SoftGpu_Bank(BANK_OF(ARENA_DK_PORTRAIT_PAGE)))) return 0;
    bank += (size_t)PAGE_Y(ARENA_DK_PORTRAIT_PAGE) * SOFT_GPU_WIDTH + (size_t)PAGE_X(ARENA_DK_PORTRAIT_PAGE) + (size_t)p->u;
    if (p->dirty || bank[0] != p->texels[0] ||
        bank[(ARENA_DK_PORTRAIT_SIDE / 2) * SOFT_GPU_WIDTH + ARENA_DK_PORTRAIT_SIDE / 2] !=
            p->texels[(ARENA_DK_PORTRAIT_SIDE / 2) * ARENA_DK_PORTRAIT_SIDE + ARENA_DK_PORTRAIT_SIDE / 2] ||
        bank[(ARENA_DK_PORTRAIT_SIDE - 1) * SOFT_GPU_WIDTH + ARENA_DK_PORTRAIT_SIDE - 1] !=
            p->texels[ARENA_DK_PORTRAIT_SIDE * ARENA_DK_PORTRAIT_SIDE - 1]) {
        p->dirty = 0;
        for (row = 0; row < ARENA_DK_PORTRAIT_SIDE; row++) {
            memcpy(bank + (size_t)row * SOFT_GPU_WIDTH, p->texels + row * ARENA_DK_PORTRAIT_SIDE, ARENA_DK_PORTRAIT_SIDE * 2);
        }
    }
    return 1;
}

/* Each pod's portrait, fading with its pod: the player's in the blue one, the opponent's in the red. */
static void draw_portrait(int sign)
{
    GsOT *middle = gGraphics_apOrderingTables[2];
    TerrainQuad q;
    POLY_GT4 prim;
    int depth, side;
    for (side = 0; side < 2; side++) {
        int pod = side ? ARENA_DK_POD : ARENA_DK_POD_BLUE;
        if (!arena.seen[pod] || faded_out(&arena, pod) || !portrait_ready(side)) continue;
        ArenaDk_PortraitQuad(&q, DK_TOP, side);
        if (make_prim(&arena, &q, sign, ARENA_DK_PORTRAIT_PAGE, &prim, &depth) > 0) {
            GsSortPoly(&prim, middle, (u16)clampi(depth / 16, 0, (1 << middle->length) - 1));
        }
    }
}

/* Each duelist's life points, as the panel shows them, on both visors of its pod: just over each, so the
 * digits are drawn after the visor's face. */
static void draw_life_points(int sign)
{
    GsOT *middle = gGraphics_apOrderingTables[2];
    TerrainQuad digits[ARENA_DK_LP_MAX_DIGITS];
    POLY_GT4 prim;
    int side, v, i, n, depth;
    for (side = 0; side < 2; side++) {
        int pod = side ? ARENA_DK_POD : ARENA_DK_POD_BLUE;
        const ArenaDkPanel *visors = side ? ARENA_DK_VISORS : ARENA_DK_VISORS_BLUE;
        if (!arena.seen[pod] || faded_out(&arena, pod)) continue;
        for (v = 0; v < 2; v++) {
            n = ArenaDkLp_Quads(gDuel_aSideStates[side].displayed_life_points, &visors[v], DK_TOP, pod, digits);
            for (i = 0; i < n; i++) {
                if (make_prim(&arena, &digits[i], sign, ARENA_DK_PAGE, &prim, &depth) > 0) {
                    GsSortPoly(&prim, middle, (u16)clampi(depth / 16 - 2, 0, (1 << middle->length) - 1));
                }
            }
        }
    }
}

/* 1 while a field card's effect has set the terrain but not yet read its floor into VRAM (DuelEffect_ApplyTerrain,
 * src/game/duel_scene.c): its first call sets gDuel_bTerrain and the effect's INITIALIZED bit, and it sets
 * FLOOR_LOADED only once the read has finished. The running effect is a field card's when its index's group is
 * TERRAIN, as the game's own dispatch (DuelEffect_UpdateCardEffect) reads it. A state loaded then must wait for
 * the floor as a switch does: VRAM still holds the board's floor from before. */
static int floor_loading(void)
{
    u16 f = gDuel_wCardEffectFlags;
    int i = gDuel_sCardEffectIndex;
    return (f & DUEL_CARD_EFFECT_FLAG_ACTIVE) && (f & DUEL_CARD_EFFECT_FLAG_INITIALIZED) && !(f & FLOOR_LOADED) &&
           i >= 0 && i < DUEL_EFFECT_ID_COUNT && gDuelEffect_abGroupByEffectId[i] == DUEL_EFFECT_GROUP_TERRAIN;
}

int Terrain_HidesMat(void)
{
    return gModel_aSlots[2].is_active && gViewState_Current.orbit_angle < tunable("pitch", 4096) && arena_wanted() &&
           build_arena(DK_TOP);
}

void Terrain_Draw(void)
{
    int field, want = wanted(&field), frames = tunable("frames", 50), step, sign, with_arena, with_scenery;
    unsigned gap = clock_frames - last_drawn;

    if (frames < 1) frames = 1;
    step = FULL / frames;
    if (!drawn_before || gap > GAP_FRAMES) {
        shown = want; /* a new duel or screen: no animation */
        level = want >= 0 ? FULL : 0;
        /* Its field's floor came with the duel, unless a field card's effect is still reading it (a state loaded
         * in the middle of the effect). */
        ArenaDkFloor_Start(&floor_state, gDuel_bTerrain, floor_loading());
    } else if (shown != want) {
        if (shown >= 0 && level > 0) {
            level = level - step < 0 ? 0 : level - step; /* the old one sinks away... */
        } else {
            shown = want; /* ...and the new one rises from the next frame */
            level = 0;
        }
    } else if (shown >= 0 && level < FULL) {
        level = level + step > FULL ? FULL : level + step;
    }
    /* The field shown, once its scenery is the one drawn: kept while the old one sinks away, and taken up when
     * the field changes under the same scenery (the island, from the plain board to a mod's field). */
    if (shown == want) shown_terrain = field;
    /* Every frame the board is drawn, whether or not the mod draws anything, so the moment the field effect
     * starts reading the new floor, or says it is in VRAM, is never missed. Every effect writes the flag word whole
     * when it starts, so FLOOR_READING while a floor is waited for is the field effect's. */
    {
        int was = floor_state.floor, waited = floor_state.waiting + 1;
        u16 flags = gDuel_wCardEffectFlags;
        ArenaDkFloor_Step(&floor_state, gDuel_bTerrain, (flags & FLOOR_LOADED) != 0,
                          (flags & (FLOOR_READING | FLOOR_LOADED)) == FLOOR_READING);
        if (floor_state.floor != was && floor_state.floor >= 0) {
            say("field %d's floor is in VRAM, %d frames after the field changed\n", floor_state.floor, waited);
        }
    }
    drawn_before = 1;
    last_drawn = clock_frames;

    if (gModel_aSlots[2].is_active == 0 || gViewState_Current.orbit_angle >= tunable("pitch", 4096)) {
        return;
    }
    with_arena = arena_wanted() && build_arena(DK_TOP);
    with_scenery = shown >= 0 && (level > 0 || tunable("debug", 0)) && page_in_bank(BASE_PAGE, ATLAS_BASE) &&
                   page_in_bank(SCENERIES[shown].page, SCENERIES[shown].atlas) && build();
    if (!with_arena && !with_scenery) {
        return;
    }

    GsSetRefView2(&gViewState_Current.view);
    SetGeomScreen(gViewState_Current.projection);
    SetGeomOffset(0xA0, 0x6C);
    GsSetLsMatrix(&gGraphics_LightSourceMatrix);
    sign = front_sign();
    if (sign) {
        begin_frame();
        if (with_arena) {
            sight(&arena);
            draw_layer(&arena, sign);
            draw_portrait(sign);
            draw_life_points(sign);
        }
        if (with_scenery && level > 0) {
            sight(&scenery);
            draw_layer(&scenery, sign);
        }
        flush_ground();
        if (with_scenery && level > 0 && level < FULL) {
            draw_ring(ring, arena_dk_ready());
        }
        if (tunable("debug", 0)) draw_posts(sign);
    }
    SetGeomOffset(0, 0);
    if (said++ % 600 == 0) {
        say("drawing the %s, level %d, pitch %d: %d quads tried, %d unprojected, %d from behind, %d off screen; "
            "%d objects and %d ground drawn, %d left out unseen, %d ground pieces lost\n", shown >= 0 ? SCENERIES[shown].name : "arena alone", level,
            gViewState_Current.orbit_angle, n_tried, n_unprojected, n_back, n_off, n_objects, n_ground, n_culled, n_lost);
    }
}
