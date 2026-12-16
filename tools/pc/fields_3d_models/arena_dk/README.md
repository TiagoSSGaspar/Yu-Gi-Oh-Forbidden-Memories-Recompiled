# Duelist Kingdom arena (source of the 3D Fields arena)

A low-poly duel arena made by the fork's maintainer and given to the project
for the 3D Fields mod: the platform with its zone grid, the blue and the red
pod with their life point visors, the two duelists, four hologram projectors
and the red stairs. One metre a unit, y up, the blue end at -z; vertices
snapped to 1/64 m, 128 px textures.

`tools/pc/fields_3d_arena_model.py` turns it into
`mods/3d-fields/arena_dk_mesh.c` and `mods/3d-fields/textures/arena_dk.*`.
Nothing here is shipped with the mod itself.
