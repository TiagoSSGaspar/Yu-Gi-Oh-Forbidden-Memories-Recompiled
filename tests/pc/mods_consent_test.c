/* Code the release did not ship (mods.h, Mods_SetCodeConsent): off until the player allows the object it has now,
 * whatever its manifest and the settings say; the release's own mods and data-only ones are not asked about; and no
 * yes is taken while a file works the game's controls. The objects are not real ones: nothing here loads code. */
#define main original_mods_test
#include "pc/compat/fs.h"
#include "mods_test.c"
#undef main
#include "pc/guest/sha256.h"
#include "pc/mods/object_loader.h"

static int mod_named(const char *id)
{
    for (int i = 0; i < Mods_Count(); i++)
        if (!strcmp(Mods_Id(i), id)) return i;
    assert(!"no such mod");
    return -1;
}

/* The object under every name a game may look for it by (mods.c, the manifest's "library"). */
static void write_object(const char *directory, const char *bytes)
{
    static const char *const ends[] = {".o", "." OBJECT_LOADER_TARGET ".o", ".dylib"};
    char path[256];
    for (int i = 0; i < 3; i++) {
        snprintf(path, sizeof(path), "%s/code%s", directory, ends[i]);
        write_text(path, bytes);
    }
}

static int stored(const char *store)
{
    char line[256];
    int lines = 0;
    FILE *file = fopen(store, "r");
    if (!file) return 0;
    while (fgets(line, sizeof(line), file)) lines++;
    fclose(file);
    return lines;
}

int main(void)
{
    char path[1024], store[1024];
    int theirs, ours, data;
    assert(scratch_dir(root, sizeof(root), "memories-consent"));
    make_dir("program");
    make_dir("program/mods");
    make_dir("program/mods/ours");
    write_text("program/mods/ours/mod.json", "{\"id\":\"ours\",\"library\":\"code\",\"enabled\":true}");
    write_object("program/mods/ours", "the release's");
    make_dir("user");
    make_dir("user/mods");
    make_dir("user/mods/theirs");
    write_text("user/mods/theirs/mod.json", "{\"id\":\"theirs\",\"library\":\"code\",\"enabled\":true}");
    write_object("user/mods/theirs", "a pack's");
    make_dir("user/mods/data");
    write_text("user/mods/data/mod.json", "{\"id\":\"data\",\"enabled\":true}");
    write_text("user/settings.txt", "mod.theirs=1\n");
    assert(!unsetenv("MEMORIES_MODS_DIR"));
    snprintf(path, sizeof(path), "%s/program", root);
    assert(!setenv("MEMORIES_PROGRAM_DIR", path, 1));
    snprintf(path, sizeof(path), "%s/user", root);
    assert(!setenv("MEMORIES_USER_DIR", path, 1));
    snprintf(path, sizeof(path), "%s/user/settings.txt", root);
    assert(!setenv("MEMORIES_SETTINGS", path, 1));
    snprintf(store, sizeof(store), "%s/allowed-code-mods.txt", root);
    Mods_SetCodeConsent(store, Sha256);
    Settings_Load();
    Mods_Load();
    theirs = mod_named("theirs");
    ours = mod_named("ours");
    data = mod_named("data");

    /* Only the pack's code waits: off, with the reason, and not as a broken mod. */
    assert(!strcmp(Mods_Origin(ours), "shipped") && !Mods_CodeNeedsConsent(ours));
    assert(!strstr(Mods_Status(ours), "until you allow it"));
    assert(Mods_Active(data) && !Mods_CodeNeedsConsent(data));
    assert(Mods_CodeNeedsConsent(theirs) && !Mods_Active(theirs) && !Mods_Enabled(theirs) && !Mods_Failed(theirs));
    assert(strstr(Mods_Status(theirs), "until you allow it"));

    /* A yes while a file works the controls is not the player's: nothing is written. */
    Mods_HoldCodeConsent(1);
    assert(Mods_CodeConsentHeld() && !Mods_AllowCode(theirs));
    assert(Mods_CodeNeedsConsent(theirs) && stored(store) == 0);
    Mods_HoldCodeConsent(0);

    /* The player's yes is one line, for this object, and is read back. */
    assert(!Mods_CodeConsentHeld() && Mods_AllowCode(theirs) && !Mods_CodeNeedsConsent(theirs));
    assert(stored(store) == 1 && Mods_AllowCode(theirs) && stored(store) == 1);
    Mods_SetCodeConsent(store, Sha256);
    assert(!Mods_CodeNeedsConsent(theirs));
    Mods_HoldCodeConsent(1);   /* what was allowed before still is */
    assert(!Mods_CodeNeedsConsent(theirs));
    Mods_HoldCodeConsent(0);

    /* Another object in its place is asked about again. */
    write_object("user/mods/theirs", "a pack's, replaced");
    assert(Mods_CodeNeedsConsent(theirs));

    /* With no store (the desktop games) nothing is asked. */
    Mods_SetCodeConsent(NULL, NULL);
    assert(!Mods_CodeNeedsConsent(theirs));
    puts("mods consent: passed");
    return 0;
}
