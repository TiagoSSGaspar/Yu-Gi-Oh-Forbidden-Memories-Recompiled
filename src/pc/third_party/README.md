# Third-party sources

Code the port vendors unchanged from elsewhere, with its license.

| File | What | From | License |
|---|---|---|---|
| `stb_vorbis.c` | Ogg Vorbis decoder, v1.22 (audio replacement, `src/pc/audio/vorbis.c`) | <https://github.com/nothings/stb> | public domain, or MIT (the choice is in the file's last lines) |
| `stb_image.h` | JPEG decoder (JPEG only), v2.34 (mod card art downloads, `src/pc/mods/art_convert.c`) | <https://github.com/nothings/stb> | public domain, or MIT (the choice is in the file's last lines) |
| `lua/` | Lua 5.4.8 (script mods, `src/pc/mods/lua_runtime.c`), without what no script is given: `lua.c`, `luac.c`, `linit.c`, `liolib.c`, `loslib.c`, `loadlib.c`, `ldblib.c` | <https://www.lua.org> | MIT (the copyright notice is at the end of `lua/lua.h`) |

Update a file by fetching the upstream version over it; do not edit it in
place. Warnings it raises are silenced in the unit that includes it.
