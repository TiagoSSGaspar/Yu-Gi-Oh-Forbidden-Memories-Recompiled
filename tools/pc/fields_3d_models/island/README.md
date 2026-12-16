# Pegasus's castle (3D Fields island)

`castle_blender.py` builds the castle in Blender from primitives (cylinders, cones and boxes). It is an original low-poly design; no outside asset is used. It writes `castle.obj` and `castle.mtl`, which are committed.

Regenerate (Blender 5.3 or newer):

    /opt/homebrew/bin/blender -b --factory-startup --python tools/pc/fields_3d_models/island/castle_blender.py -- tools/pc/fields_3d_models/island

Then convert it for the mod:

    python3 tools/pc/fields_3d_island_model.py

One Blender unit is ten world units, and the whole castle is about 84 units (840 in the world) tall. The gate faces -Z in the OBJ, toward the duel. The export uses forward axis `Z` and up axis `Y`, a half turn about the vertical rather than a mirror; the converter then turns x and y as the arena converter does.

Materials, and the rectangle of the island's texture page each one shows (2 texels in from its 64 x 64 square):

| Material | Used for | Rectangle (u, v, w, h) |
|---|---|---|
| `castle_wall` | walls and towers | 130, 2, 60, 60 |
| `castle_roof` | conical roofs | 194, 2, 60, 60 |
| `castle_rock` | the crag | 194, 130, 60, 60 |
| `castle_dark` | gate and windows | 130, 194, 60, 60 |
