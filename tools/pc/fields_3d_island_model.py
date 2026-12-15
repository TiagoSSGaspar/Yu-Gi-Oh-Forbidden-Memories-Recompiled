#!/usr/bin/env python3
"""Convert Pegasus's castle (tools/pc/fields_3d_models/island/castle.obj, made by castle_blender.py) for the
3D Fields mod's island: writes mods/3d-fields/island_castle_mesh.c, its faces as TerrainQuads in world
units (ten to a Blender unit), y down with the castle's foot at y 0, its gate toward -z, each face showing
its material's square of the island's page whole, lit by terrain_mesh.c's light. Polygons are cut into
quads and triangles (a triangle is a quad with p2 = p3), faces turned straight down are left out.

    python3 tools/pc/fields_3d_island_model.py

The same run makes the same bytes."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from fields_3d_arena_model import cross, dot, half_up, shade_of, sub  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
MODEL = ROOT / "tools/pc/fields_3d_models/island/castle.obj"
OUT_C = ROOT / "mods/3d-fields/island_castle_mesh.c"
SCALE = 10                  # world units a Blender unit
MAX_QUADS = 260
OBJECT = 1                  # terrain_mesh.h's TERRAIN_OBJECT
# island.h's rectangles (fields_3d_pages/island.py's squares, 2 texels in).
RECTS = {"castle_wall": (130, 2, 60, 60), "castle_roof": (194, 2, 60, 60),
         "castle_rock": (194, 130, 60, 60), "castle_dark": (130, 194, 60, 60)}


def read(path):
    vertices, faces, material = [], [], None
    for line in path.read_text().splitlines():
        part = line.split()
        if not part or part[0].startswith("#"):
            continue
        if part[0] == "v":
            x, y, z = (float(n) for n in part[1:4])
            vertices.append((half_up(-x * SCALE), half_up(-y * SCALE), half_up(z * SCALE)))  # y down; x turned with it
        elif part[0] == "usemtl":
            material = part[1]
        elif part[0] == "f":
            faces.append((material, [vertices[int(t.split("/")[0]) - 1] for t in part[1:]]))
    return faces


def pieces(points):
    """A polygon as quads and triangles, a fan from its first corner, each piece's corners in the polygon's turn."""
    out, i = [], 1
    while i + 1 < len(points):
        if i + 2 < len(points):
            out.append([points[0], points[i], points[i + 1], points[i + 2]])
            i += 2
        else:
            out.append([points[0], points[i], points[i + 1]])
            i += 1
    return out


def convert(model=MODEL):
    quads = []
    for material, points in read(model):
        if material not in RECTS:
            raise SystemExit(f"fields_3d_island_model: no rectangle for material {material}")
        for piece in pieces(points):
            normal = cross(sub(piece[1], piece[0]), sub(piece[2], piece[0]))
            if normal == (0, 0, 0) or (normal[1] > 0 and normal[1] * normal[1] * 100 > dot(normal, normal) * 98):
                continue   # degenerate, or facing straight down: never seen
            u, v, w, h = RECTS[material]
            # As fields_3d_arena_model.py turns its pieces: the polygon's own turn a b c d has its normal
            # outward; p0 p1 p2 p3 = a d b c (a c b b for a triangle) has cross(p1 - p0, p2 - p0) inward.
            if len(piece) == 4:
                a, b, c, d = piece
                corners = [a, d, b, c]
                uv = [(u, v), (u + w - 1, v), (u, v + h - 1), (u + w - 1, v + h - 1)]
            else:
                a, b, c = piece
                corners = [a, c, b, b]
                uv = [(u, v), (u + w - 1, v), (u + w // 2, v + h - 1), (u + w // 2, v + h - 1)]
            quads.append({"material": material, "points": corners, "uv": uv, "shade": shade_of(normal)})
    if len(quads) > MAX_QUADS:
        raise SystemExit(f"fields_3d_island_model: {len(quads)} quads, room for {MAX_QUADS}")
    return {"quads": quads}


def c_source(result):
    out = ["/* Made by tools/pc/fields_3d_island_model.py from tools/pc/fields_3d_models/island/castle.obj: do not edit. */",
           '#include "island_castle_mesh.h"', "", "const TerrainQuad ISLAND_CASTLE_FACES[] = {"]
    for q in result["quads"]:
        points = ", ".join("{%d, %d, %d}" % p for p in q["points"])
        uv = ", ".join("{%d, %d}" % t for t in q["uv"])
        s = q["shade"]
        out.append("    {{%s}, {%d, %d, %d, %d}, {%s}, %d, 1, 0}, /* %s */" % (points, s, s, s, s, uv, OBJECT, q["material"]))
    out += ["};", "const int ISLAND_CASTLE_FACE_COUNT = %d;" % len(result["quads"]), ""]
    return "\n".join(out)


def main():
    result = convert()
    OUT_C.write_text(c_source(result))
    print(f"fields_3d_island_model: {len(result['quads'])} quads")


if __name__ == "__main__":
    main()
