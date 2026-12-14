#define main original_mods_test
#include "pc/compat/fs.h"
#include "mods_test.c"
#undef main
#include "pc/mods/events.h"
#include "pc/mods/model_rows.h"
#include "pc/mods/object_loader.h"
static void unexpected_state(int owner, void *data, size_t size, unsigned version, void *context)
{
    (void)owner;
    (void)data;
    (void)size;
    (void)version;
    (void)context;
    assert(0);
}
/* A fixture object, copied into a mod directory. */
static void install(const char *from, const char *to)
{
    FILE *file;
    long length;
    void *object;
    file = fopen(from, "rb");
    assert(file);
    fseek(file, 0, SEEK_END);
    length = ftell(file);
    rewind(file);
    object = malloc((size_t)length);
    assert(object);
    assert(fread(object, 1, (size_t)length, file) == (size_t)length);
    fclose(file);
    write_file(to, object, (size_t)length);
    free(object);
}
/* The row tests/pc/mod_fixtures/model_rows.c registers: its module's 8 bytes. */
static const ModelGateRow *fixture_row(void)
{
    static const unsigned char module[8] = {0xEE, 0xFF, 0xC0, 0x00, 0x08, 0x00, 0xE0, 0x03};
    return ModelRows_Find(0, 0, 0x00C0FFEEu, module, 0, NULL);
}

/* A code mod's control-module rows (mod API 29) through the loader. */
static void model_rows(void)
{
    int ok = find("rows-ok"), refused = find("rows-refused"), bad = find("rows-bad");
    const ModelGateRow *row;
    assert(ok >= 0 && refused >= 0 && bad >= 0);
    /* Registered and applied: found, with its owner and token. */
    assert(Mods_Active(ok) && Settings_GetNamed("mod.rows-ok.token", 0) > 0);
    row = fixture_row();
    assert(row && row->owner == ok && row->token == Settings_GetNamed("mod.rows-ok.token", 0));
    assert(row->entry((void *)0, 7) == 7);
    /* model_module_base is 0 outside an entry; a module-range data name the
     * game does not export is bound to its address. */
    assert(Settings_GetNamed("mod.rows-ok.base_outside", 0) == 1);
    assert(Settings_GetNamed("mod.rows-ok.module_data", 0) == 1);
    /* Removed: still registered, never found; applied again: found. */
    Mods_SetEnabled(ok, 0);
    assert(!Mods_Active(ok) && !fixture_row() && ModelRows_Count() == 1);
    Mods_SetEnabled(ok, 1);
    assert(Mods_Active(ok) && fixture_row() && fixture_row()->owner == ok);
    /* A mod that refused to start leaves no row. */
    assert(Mods_Failed(refused) && !Mods_Active(refused) && Settings_GetNamed("mod.rows-refused.token", 0) > 0);
    /* A bad row: token 0 and the reason in the mod's status; the mod starts. */
    assert(Mods_Active(bad) && Settings_GetNamed("mod.rows-bad.token", -1) == 0);
    assert(strstr(Mods_Status(bad), "model_module: sha256 is not 64 hex digits"));
    assert(ModelRows_Count() == 1);
}

/* The mod object's width, from its ELF class (object_loader.c reads ELF32 for
 * the 32-bit game and ELF64 for the 64-bit one). */
static int wide_object(const char *path)
{
    FILE *file = fopen(path, "rb");
    unsigned char header[5];
    assert(file);
    assert(fread(header, 1, sizeof(header), file) == sizeof(header));
    fclose(file);
    assert(!memcmp(header, "\177ELF", 4));
    return header[4] == 2;
}

/* A data-only mod: a patch over a file's bytes, no code at all (no library).
 * It loads on every game, 32 or 64 bits: nothing of it is the width's. */
static void data_only_mod(void)
{
    int mod = find("data-only");
    assert(mod >= 0);
    assert(Mods_Active(mod) && !Mods_Failed(mod));
}

int main(int argc, char **argv)
{
    char path[1024];
    int no_api, old_copy, new_copy, wide;
    assert(argc >= 2);
    wide = wide_object(argv[1]);
    /* argv[3] always (the fork's own copy), argv[4] always (the model-row
     * mods), argv[5] (an i386 object) in the 64-bit run only. */
    assert(argc == (wide ? 6 : 5));
    assert(scratch_dir(root, sizeof(root), "memories-lifecycle"));
    make_dir("mods");
    /* The objects under the names this game loads: <library>.o for the 32-bit
     * games, <library>.<target>.o for the 64-bit ones (mods.c, the
     * manifest's "library"), so the mods are the same on both. */
    make_dir("mods/reject");
    install(argv[1], wide ? "mods/reject/reject." OBJECT_LOADER_TARGET ".o" : "mods/reject/reject.o");
    write_text("mods/reject/mod.json", "{\"id\":\"reject\",\"library\":\"reject\",\"enabled\":true}");
    make_dir("mods/zz-no-api");
    install(argv[2], wide ? "mods/zz-no-api/no-api." OBJECT_LOADER_TARGET ".o" : "mods/zz-no-api/no-api.o");
    write_text("mods/zz-no-api/mod.json", "{\"id\":\"no-api\",\"library\":\"no-api\",\"enabled\":true}");
    /* The same object twice, as two of the fork's own mods: a copy from
     * an older build (its entries at API 27), and one of this release. */
    make_dir("mods/zzy-old-copy");
    install(argv[3], wide ? "mods/zzy-old-copy/old." OBJECT_LOADER_TARGET ".o" : "mods/zzy-old-copy/old.o");
    write_text("mods/zzy-old-copy/mod.json",
               "{\"id\":\"modern-rules\",\"version\":\"0.11.0\",\"library\":\"old\",\"enabled\":true}");
    make_dir("mods/zzz-new-copy");
    install(argv[3], wide ? "mods/zzz-new-copy/new." OBJECT_LOADER_TARGET ".o" : "mods/zzz-new-copy/new.o");
    write_text("mods/zzz-new-copy/mod.json",
               "{\"id\":\"extra-hand-plays\",\"version\":\"0.12.0\",\"library\":\"new\",\"enabled\":true}");
    /* No library, only data: the same mod on both widths. */
    make_dir("mods/zzz-data-only");
    write_text("mods/zzz-data-only/mod.json",
               "{\"id\":\"data-only\",\"enabled\":true,\"restart\":false,"
               "\"data\":[{\"file\":\"\\\\DATA\\\\CARD.MRG;1\",\"patch\":[{\"at\":\"0x900\",\"bytes\":\"AABB\"}]}]}");
    /* A code mod with only a 32-bit object beside a 64-bit game: off, with
     * the reason that sends the player to the other game (mods.c), not a
     * broken mod. The 32-bit game has the object it wants: on. argv[5], the
     * i386 rejected.o, when the runner gives one. */
    if (wide) {
        make_dir("mods/zzz-i386-only");
        install(argv[5], "mods/zzz-i386-only/i386-only.o");
        write_text("mods/zzz-i386-only/mod.json", "{\"id\":\"i386-only\",\"library\":\"i386-only\",\"enabled\":true}");
    }
    /* The model-row mods, from argv[4]: a code mod's control-module rows
     * (mod API 29), under the names this game loads, as the others. */
    {
        static const char *const ids[3] = {"rows-ok", "rows-refused", "rows-bad"};
        for (int i = 0; i < 3; i++) {
            char directory[64], object[128], manifest[160];
            snprintf(directory, sizeof(directory), "mods/zz-%s", ids[i]);
            snprintf(object, sizeof(object), "%s/%s%s.o", directory, "rows",
                     wide ? "." OBJECT_LOADER_TARGET : "");
            snprintf(manifest, sizeof(manifest),
                     "{\"id\":\"%s\",\"library\":\"rows\",\"enabled\":true,\"restart\":false}", ids[i]);
            make_dir(directory);
            install(argv[4], object);
            snprintf(object, sizeof(object), "%s/mod.json", directory);
            write_text(object, manifest);
        }
    }
    snprintf(path, sizeof(path), "%s/mods", root);
    setenv("MEMORIES_MODS_DIR", path, 1);
    snprintf(path, sizeof(path), "%s/settings.txt", root);
    setenv("MEMORIES_SETTINGS", path, 1);
    Settings_Load();
    Mods_Load();
    assert(find("reject") == 0);
    /* rejected.c fails MemoriesModInit on purpose, after registering its
     * callbacks: the mod is refused, its callbacks dropped. */
    assert(Mods_Failed(0) && !Mods_Active(0));
    /* A mod that leaves mod->api at 0 is refused with that reason. */
    no_api = find("no-api");
    assert(no_api == 1 && Mods_Failed(no_api) && !Mods_Active(no_api));
    assert(strstr(Mods_Status(no_api), "did not set mod->api"));
    /* A copy of one of the fork's mods from an older release would call
     * the host's entries where they used to be: it is refused by its
     * version, says what to do, and none of its code runs. This release's
     * copy runs. */
    old_copy = find("modern-rules");
    assert(old_copy >= 0 && Mods_Failed(old_copy) && !Mods_Active(old_copy));
    assert(strstr(Mods_Status(old_copy), "older release"));
    assert(!Settings_GetNamed("mod.modern-rules.init_ran", 0));
    new_copy = find("extra-hand-plays");
    assert(new_copy >= 0 && !Mods_Failed(new_copy) && Mods_Active(new_copy));
    assert(Settings_GetNamed("mod.extra-hand-plays.init_ran", 0));
    /* A data-only mod has no object to be the wrong width: it works here too. */
    data_only_mod();
    /* The code mod that has only a 32-bit object: off, with the note that
     * names the object it needs (mods.c). */
    if (wide) {
        int only = find("i386-only");
        assert(only >= 0 && !Mods_Active(only) && !Mods_Failed(only));
        assert(strstr(Mods_Status(only), "needs a 64-bit build of this mod (i386-only." OBJECT_LOADER_TARGET ".o)"));
    }
    model_rows();
    Mods_DrawFrame();
    assert(!Settings_GetNamed("mod.modern-rules.frame_callback", 0));
    assert(Settings_GetNamed("mod.extra-hand-plays.frame_callback", 0));
    Mods_Reset();
    Mods_Notify(MEMORIES_EVENT_DAMAGE, 0, 100, 0);
    Mods_VisitState(unexpected_state, NULL);
    Mods_Shutdown();
    assert(!Settings_GetNamed("mod.reject.unexpected_callback", 0));
    Mods_SetEnabled(find("reject"), 0);
    Mods_SetEnabled(find("reject"), 1);
    Mods_DrawFrame();
    assert(!Settings_GetNamed("mod.reject.unexpected_callback", 0));
    return 0;
}
