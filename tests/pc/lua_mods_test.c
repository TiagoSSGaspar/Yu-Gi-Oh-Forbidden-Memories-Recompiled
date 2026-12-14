/* A script mod in the mod system (src/pc/mods/mods.c): the "script" key, its
 * callbacks where a C mod's run, an error that ends the script alone, and its
 * bytes in what identifies the mod, with nothing changed for the others. The
 * mods test's own fixtures and stubs are the base (mods_test.c). */
#define main original_mods_test
#include "mods_test.c"
#undef main
#include "pc/platform/menu.h"

static char drawn_text[64];
static void text_drawn(MenuCanvas *canvas, int x, int middle, const char *text, uint32_t rgb, int scale)
{
    (void)x; (void)middle; (void)rgb; (void)scale;
    if (canvas->width > 0 && canvas->height > 0) snprintf(drawn_text, sizeof(drawn_text), "%s", text);
}
static int text_measured(const char *text, int scale) { return (int)strlen(text) * 6 * scale; }

int main(void)
{
    char settings[1024], line[1024];
    static uint32_t pixels[320 * 240];
    MenuCanvas canvas = {pixels, 320, 320, 240, 1};
    int box[4] = {0};
    int index, other, late;
    unsigned hash;
    assert(scratch_dir(root, sizeof(root), "memories-mods"));
    make_dir("mods");
    snprintf(settings, sizeof(settings), "%s/settings.txt", root);
    assert(!setenv("MEMORIES_SETTINGS", settings, 1));
    assert(!setenv("MEMORIES_USER_DIR", root, 1));
    Settings_Load();
    Mods_SetTexturePack(NULL, NULL);
    Mods_SetAssets(NULL, NULL);
    /* A script mod: no library at all. It counts its frames, draws in the
     * overlay and logs; its reset is a call too. */
    make_dir("mods/scripted");
    write_text("mods/scripted/mod.json",
               "{ \"id\": \"scripted\", \"name\": \"Scripted\", \"enabled\": true, \"script\": \"main.lua\" }");
    write_text("mods/scripted/main.lua",
               "frames = 0\n"
               "function init() started = 'ok' end\n"
               "function frame() frames = frames + 1 end\n"
               "function overlay() yfm.draw.text(10, 10, started .. ' ' .. frames, 0xFFFFFF, 1) end\n"
               "function reset() frames = 0 end\n");
    /* A script with an error: it ends, and the reason is the mod's status. */
    make_dir("mods/script-broken");
    write_text("mods/script-broken/mod.json",
               "{ \"id\": \"script-broken\", \"name\": \"Broken\", \"enabled\": true, \"script\": \"main.lua\" }");
    write_text("mods/script-broken/main.lua", "error('boom')\n");
    /* One whose error comes later, in a frame. */
    make_dir("mods/script-late");
    write_text("mods/script-late/mod.json", "{ \"id\": \"script-late\", \"enabled\": true, \"script\": \"main.lua\" }");
    write_text("mods/script-late/main.lua", "function frame() local t = nil; return t.x end\n");
    /* And a mod without one. */
    make_dir("mods/plain");
    write_text("mods/plain/mod.json", "{ \"id\": \"plain\", \"enabled\": true }");
    /* A script that leaves its mod: refused like a library that does. */
    make_dir("mods/script-outside");
    write_text("mods/script-outside/mod.json",
               "{ \"id\": \"script-outside\", \"script\": \"../main.lua\" }");
    Mods_Load();
    index = find("scripted");
    other = find("script-broken");
    assert(index >= 0 && Mods_Active(index));
    /* Code, with no object of a target's: its text is in its hash. */
    assert(Mods_HasCode(index) && !Mods_CodeHash(index) && Mods_ScriptHash(index) && !Mods_ScriptHash(find("plain")));
    Mods_ReplaySetLine(line, sizeof(line));
    assert(strstr(line, "/code/") && !strstr(line, Mods_CodeTarget()));
    hash = Mods_ReplayHash(index);
    /* Its overlay is drawn with no C mod's beside it; the others add nothing. */
    assert(Mods_OverlaySignature(1) && Mods_OverlaySignature(1) != Mods_OverlaySignature(2));
    /* The callbacks run where a C mod's do: frame once a frame, overlay in
     * the overlay pass, reset after a load. */
    Mods_DrawFrame();
    Mods_DrawFrame();
    Mods_DrawOverlay(&canvas, 1, text_drawn, text_measured, &box[0], &box[1], &box[2], &box[3]);
    assert(!strcmp(drawn_text, "ok 2") && box[2] > 0); /* the window is its to draw on */
    Mods_Reset();
    Mods_DrawOverlay(&canvas, 1, text_drawn, text_measured, &box[0], &box[1], &box[2], &box[3]);
    assert(!strcmp(drawn_text, "ok 0"));
    /* An error, as it starts or in a frame: said beside the mod, which stays
     * applied (its data would), and the script runs no more. */
    late = find("script-late");
    assert(Mods_Active(other) && Mods_Failed(other) && strstr(Mods_Status(other), "boom"));
    assert(Mods_Active(late) && Mods_Failed(late) && strstr(Mods_Status(late), "frame: "));
    assert(!Mods_Failed(index) && !Mods_Failed(find("plain")));
    /* A script outside the mod is a broken mod. */
    assert(find("script-outside") >= 0 && Mods_Failed(find("script-outside")));
    /* Off, its state is gone; on again, it starts anew, from the text it has now. */
    Mods_SetEnabled(index, 0);
    assert(!Mods_Active(index) && !Mods_OverlaySignature(1));
    write_text("mods/scripted/main.lua", "function overlay() yfm.draw.text(10, 10, 'anew', 0xFFFFFF, 1) end\n");
    Mods_SetEnabled(index, 1);
    assert(Mods_Active(index) && !Mods_Failed(index) && Mods_ReplayHash(index) != hash);
    Mods_DrawOverlay(&canvas, 1, text_drawn, text_measured, &box[0], &box[1], &box[2], &box[3]);
    assert(!strcmp(drawn_text, "anew"));
    Mods_Shutdown();
    printf("lua mods: ok\n");
    return 0;
}
