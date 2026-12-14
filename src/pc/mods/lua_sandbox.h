#ifndef MEMORIES_PC_MODS_LUA_SANDBOX_H
#define MEMORIES_PC_MODS_LUA_SANDBOX_H
/* The libraries a script mod gets, and nothing else (lua_runtime.c).
 *
 * What is left out, and why: io, os and package (files, processes, the
 * clock, C modules), debug (upvalues, hooks of its own), require and the
 * loaders of files (a script reads its own files through yfm.save and what
 * the host lends it), load of bytecode (unportable between builds and able
 * to crash the VM; text only), string.dump (it makes bytecode), and
 * math.random (the game must play the same with a script: yfm.random is the
 * mods' own sequence, which a replay and a save state carry).
 *
 * lua_yfm.c installs the host functions (`yfm`) on top; lua_runtime_test.c
 * holds this list against a state. */
#include "pc/third_party/lua/lua.h"

/* Open the safe libraries on L: the base functions listed in lua_runtime.c,
 * string (minus dump), table, math (minus random and randomseed), utf8 and
 * coroutine. */
void MemoriesLuaSandbox_Open(lua_State *L);

#endif
