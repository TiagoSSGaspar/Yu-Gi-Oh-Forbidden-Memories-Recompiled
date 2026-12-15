"""Pegasus's castle for the 3D Fields mod's Duelist Kingdom island, made in Blender from nothing but this
script (original low-poly shapes, no outside asset):

    /opt/homebrew/bin/blender -b --factory-startup --python tools/pc/fields_3d_models/island/castle_blender.py -- OUT_DIR

writes OUT_DIR/castle.obj and castle.mtl (Y up, -Z forward: the castle's gate faces -Z, toward the duel),
one Blender unit ten world units. tools/pc/fields_3d_island_model.py turns them into
mods/3d-fields/island_castle_mesh.c. The same run makes the same file."""
import math
import sys
from pathlib import Path

import bpy

OUT = Path(sys.argv[sys.argv.index("--") + 1]) if "--" in sys.argv else Path(".")
COLOURS = {"castle_wall": (0.80, 0.78, 0.72), "castle_roof": (0.16, 0.30, 0.46),
           "castle_rock": (0.42, 0.38, 0.33), "castle_dark": (0.05, 0.05, 0.07)}


def material(name):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.diffuse_color = (*COLOURS[name], 1.0)
    return m


def add(obj, name):
    obj.data.materials.clear()
    obj.data.materials.append(material(name))
    return obj


def cylinder(x, y, radius, z0, z1, sides, name):
    bpy.ops.mesh.primitive_cylinder_add(vertices=sides, radius=radius, depth=z1 - z0, location=(x, y, (z0 + z1) / 2),
                                        end_fill_type="NGON")
    return add(bpy.context.object, name)


def cone(x, y, radius, z0, z1, sides, name):
    bpy.ops.mesh.primitive_cone_add(vertices=sides, radius1=radius, radius2=0, depth=z1 - z0,
                                    location=(x, y, (z0 + z1) / 2), end_fill_type="NOTHING")
    return add(bpy.context.object, name)


def box(x, y, sx, sy, z0, z1, name):
    bpy.ops.mesh.primitive_cube_add(size=1, location=(x, y, (z0 + z1) / 2))
    o = bpy.context.object
    o.scale = (sx, sy, z1 - z0)
    return add(o, name)


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    # Blender: Z up; the gate faces -Y here, which the export (forward axis Z, a half turn about
    # the vertical, not a mirror) turns to -Z.
    rock = cylinder(0, 0, 34, -14, 6, 9, "castle_rock")            # the crag it stands on
    rock.scale = (1.0, 0.8, 1.0)
    box(0, 0, 44, 30, 6, 16, "castle_wall")                          # the curtain wall
    for sx in (-1, 1):
        for sy in (-1, 1):
            cylinder(22 * sx, 15 * sy, 5, 6, 30, 6, "castle_wall")   # corner towers
            cone(22 * sx, 15 * sy, 6.5, 30, 44, 6, "castle_roof")
    box(0, 3, 22, 16, 16, 40, "castle_wall")                         # the keep
    cylinder(0, 4, 7, 40, 62, 8, "castle_wall")                      # the great tower
    cone(0, 4, 9, 62, 84, 8, "castle_roof")
    for sx in (-1, 1):
        cylinder(9 * sx, -9, 3, 16, 48, 6, "castle_wall")            # the thin towers either side of the gate
        cone(9 * sx, -9, 4, 48, 60, 6, "castle_roof")
    box(0, -15.2, 6, 0.6, 6, 14, "castle_dark")                      # the gate
    for x in (-6, 6):
        box(x, -5.2, 2, 0.6, 28, 33, "castle_dark")                  # windows on the keep
    box(0, -3.2, 2.4, 0.6, 50, 56, "castle_dark")                    # the great tower's window
    for o in bpy.data.objects:
        o.select_set(True)
    bpy.context.view_layer.objects.active = bpy.data.objects[0]
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    OUT.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.obj_export(filepath=str(OUT / "castle.obj"), export_selected_objects=False, export_uv=False,
                          export_normals=False, export_materials=True, export_triangulated_mesh=False,
                          forward_axis="Z", up_axis="Y", apply_modifiers=True)


main()
