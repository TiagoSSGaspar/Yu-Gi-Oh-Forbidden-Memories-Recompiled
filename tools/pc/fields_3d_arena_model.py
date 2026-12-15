#!/usr/bin/env python3
"""Convert the Duelist Kingdom arena (tools/pc/fields_3d_models/arena_dk/:
an OBJ, its MTL and the PNGs it names) for the 3D Fields mod. Writes

  mods/3d-fields/arena_dk_mesh.c   its faces as TerrainQuads with their
                                   objects, the boxes the sceneries keep out
                                   of, the projectors' flames, both pods' life
                                   point visors and their portraits' places
                                   (arena_dk_mesh.h);
  mods/3d-fields/textures/arena_dk.texels and .png
                                   its atlas page, as fields_3d_atlas.py
                                   writes the others.

Left out: the model's own grid and zones (the table is built again on the
game's zones, board.h), both duelists (each pod shows its duelist's portrait
instead, terrain.c), the model's flames (cones stand in, arena_dk.c) and
every face turned straight down. Both pods go in, each with its rungs: the
red one at the opponent's end, the blue one at the player's, which the CPU's
turn looks back at. The trim's lid, flat across the whole platform, is laid
again at the platform's top, under the table, as a frame round it: it lies on
the ground, and is cut away beneath the table, whose grid and zones cover
that part. The body's own flat top, wholly under the lid, is left out, and
its base's top is cut down to the rim showing round the body. Model metres
become world units at 26.5 a metre,
turned half round z (world x = -x, y down from the platform's top, z kept), so
nothing is mirrored and the player's end stays at -z. Two triangles that share
an edge, lie in one plane and map their picture as one parallelogram become
one quad; a triangle left alone is a quad whose p2 and p3 are one point.

    python3 tools/pc/fields_3d_arena_model.py

The same run makes the same bytes.
"""
import argparse
import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

sys.path.insert(0, str(Path(__file__).resolve().parent))
from fields_3d_paint import HD, SIDE, texels  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
MODEL = ROOT / "tools/pc/fields_3d_models/arena_dk/arena-duelo-ps1.obj"
OUT_C = ROOT / "mods/3d-fields/arena_dk_mesh.c"
OUT_TEXTURES = ROOT / "mods/3d-fields/textures"
NAME = "arena_dk"

UNITS = 26.5                  # world units a model metre
TOP = 1.72                    # the platform's top, model metres
MARGIN = 16                   # how far the sceneries keep from the arena, world units
LIGHT = (-350, -850, -400)    # terrain_mesh.c's LIGHT_X, _Y, _Z: toward the light, y down
LIGHT_LENGTH = 1002
SHADE_FLOOR = 550
GROUND, OBJECT, ON_GROUND, GLOW = 0, 1, 2, 3   # terrain_mesh.h's layers

DROPPED = {"grid", "zone_spell", "zone_monster_blue", "zone_monster_red", "plate",   # the model's own table: rebuilt below
           "pants_blue", "coat_blue", "shirt_blue", "hair_blue", "pants_red", "coat_red", "shirt_red", "hair_red",
           "skin", "shoe", "gold", "flame_pink", "flame_orange", "flame_yellow", "flame_green"}
BOTH_PODS = {"cream", "pupil", "console", "window", "tail_light", "head_light"}   # each pod's own: z says which
POD = {"pod_red_dark", "pod_red", "pod_red_light", "eye_amber", "lp_red"}
POD_BLUE = {"pod_blue_dark", "pod_blue", "pod_blue_light", "eye_green", "lp_blue"}
PROJECTOR = {"proj_base", "proj_post", "proj_ring", "proj_dish", "housing_red", "housing_blue"}
STAIRS = {"stairs", "stairs_rail"}
BODY = {"side", "base_dark"}     # the platform: ground
DECKS = {"deck_blue", "deck_red"}  # lying on it: ground drawn after the body
TRIM = {"trim"}
LIP = -10                     # trim faces above this world y (smaller: y is down) are the pods' rungs
LID_SPAN = 300                # a flat trim face this wide each way is a lid across the platform
FLAMES = ("flame_yellow", "flame_green", "flame_pink", "flame_orange")
GROUPS = ("ground", "pod", "projector-x-z", "projector+x-z", "projector-x+z", "projector+x+z", "stairs",
          "trim-x-z", "trim+x-z", "trim-x+z", "trim+x+z", "pod_blue")
PICTURES = {"side": "side", "console": "console", "lp_red": "visor", "lp_blue": "visor"}   # model object: its atlas rectangle
TABLE_PICTURES = ("zone_spell", "zone_monster_blue", "zone_monster_red", "plate")
# Where the red duelist stood, chest to above the head, model metres: the portrait's place.
PORTRAIT = {"x": 0.0, "z": 12.9, "half_width": 0.9, "from": 5.3, "to": 7.1}
PORTRAIT_BLUE = {"x": 0.0, "z": -12.9, "half_width": 0.9, "from": 5.3, "to": 7.1}

BACKGROUND = (11, 14, 18)     # the visor's own dark (arena-ps1-lp_red.png)
LIT = (244, 248, 255)         # ...and its digits' white
FRAME = (255, 179, 160)       # ...and its frame
SEGMENTS = {0: "abcdef", 1: "bc", 2: "abged", 3: "abgcd", 4: "fgbc", 5: "afgcd", 6: "afgedc", 7: "abc",
            8: "abcdefg", 9: "abcdfg"}
LAYOUT = {"side": (0, 0, 256, 64), "console": (0, 64, 128, 64),
          "zone_spell": (128, 64, 64, 64), "zone_monster_blue": (192, 64, 64, 64),
          "zone_monster_red": (128, 128, 64, 64), "plate": (192, 128, 64, 64),
          "visor": (0, 224, 64, 32)}
LAYOUT.update({f"digit{d}": (64 + 16 * d, 224, 16, 16) for d in range(10)})
# Flat colours: 16 x 16 swatches, sixteen a row at v 192 and 208, then eight a row in the free block at u 0..127, v 128..191.
SWATCH = 16
SWATCH_SLOTS = ([(SWATCH * (i % 16), 192 + SWATCH * (i // 16)) for i in range(32)] +
                [(SWATCH * (i % 8), 128 + SWATCH * (i // 8)) for i in range(32)])
# The table, rebuilt on the game's own zones (board.h): the model's grid spaces its zones wider than the game's.
TABLE_X = (-175, -105, -35, 35, 105, 175)
TABLE_Z = ((-276, -196, "plate"), (-196, -127, "zone_spell"), (-127, -63, "zone_monster_blue"),
           (-63, 0, "plate"), (0, 63, "plate"), (63, 127, "zone_monster_red"),
           (127, 196, "zone_spell"), (196, 276, "plate"))
TABLE_HALF_X, TABLE_HALF_Z = 200, 276
TABLE_Y, TABLE_GRID_Y, TABLE_GAP = -2, -1, 2
TABLE_UNDER = 2               # how far each strip of the grid runs under the zones beside it, so no crack opens
LID_Y = TABLE_GRID_Y + 1      # the lid: the platform's top, lower than the table, so always drawn under it

def half_up(value):
    return int(math.floor(value + 0.5))


def sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def word(rgb):
    r, g, b = (c >> 3 for c in rgb)
    return r | g << 5 | b << 10


def world(point):
    x, y, z = point
    return (half_up(-x * UNITS), half_up((TOP - y) * UNITS), half_up(z * UNITS))


def inset(rect):
    u, v, w, h = rect
    return (u + 2, v + 2, w - 4, h - 4)


def side_of(value):
    return "+" if value > 0 else "-"


def shade_of(normal):
    """terrain_mesh.c's shade_of, on an outward normal."""
    length = math.isqrt(dot(normal, normal))
    if length == 0:
        return 128
    facing = max(dot(normal, LIGHT) * 1000 // (length * LIGHT_LENGTH), 0)
    return 128 * (SHADE_FLOOR + (1000 - SHADE_FLOOR) * facing // 1000) // 1000


def read_model(path):
    vertices, uvs, faces, current = [], [], [], None
    for line in path.read_text().splitlines():
        part = line.split()
        if not part:
            continue
        if part[0] == "v":
            vertices.append(tuple(float(n) for n in part[1:4]))
        elif part[0] == "vt":
            uvs.append(tuple(float(n) for n in part[1:3]))
        elif part[0] == "o":
            current = part[1]
        elif part[0] == "f":
            corners = []
            for token in part[1:]:
                index = token.split("/")
                corners.append((int(index[0]) - 1, int(index[1]) - 1 if len(index) > 1 and index[1] else None))
            if len(corners) != 3:
                raise SystemExit(f"fields_3d_arena_model: a face of {current} has {len(corners)} corners")
            faces.append((current, corners))
    return vertices, uvs, faces


def read_materials(path):
    materials, current = {}, None
    for line in path.read_text().splitlines():
        part = line.split()
        if not part:
            continue
        if part[0] == "newmtl":
            current = materials.setdefault(part[1], {"kd": (1.0, 1.0, 1.0), "map": None})
        elif part[0] == "Kd":
            current["kd"] = tuple(float(n) for n in part[1:4])
        elif part[0] == "map_Kd":
            current["map"] = part[1]
    return materials


def group_of(name, x, y, z):
    """The group a face of model object `name` centred at world x, y, z goes in, None to leave it out."""
    if name in DROPPED:
        return None
    if name in BODY or name in DECKS:
        return "ground"
    if name in POD_BLUE or (name in BOTH_PODS and z < 0):
        return "pod_blue"
    if name in POD or name in BOTH_PODS:
        return "pod"
    if name in PROJECTOR:
        return f"projector{side_of(x)}x{side_of(z)}z"
    if name in STAIRS:
        return "stairs"
    if name in TRIM:
        if y < LIP:   # a rung up a pod
            return "pod_blue" if z < 0 else "pod"
        return f"trim{side_of(x)}x{side_of(z)}z"
    raise SystemExit(f"fields_3d_arena_model: no rule for the model's {name}")


def is_lid(name, points):
    """Whether a face is one of the trim's lids: flat, and wide both ways across the platform."""
    xs, ys, zs = zip(*points)
    return (name in TRIM and len(set(ys)) == 1 and max(xs) - min(xs) >= LID_SPAN and
            max(zs) - min(zs) >= LID_SPAN)


def is_body_top(name, points, normal):
    """Whether a face is a flat top of the platform's body or of its base: level, its outward normal up (y is
    down)."""
    return name in BODY and len({p[1] for p in points}) == 1 and normal[1] < 0


def affine(a, b, c, d):
    """Whether one affine map takes the corners a b c d (point, uv) to their
    texture coordinates: then the quad, split along its other diagonal,
    shows what the two triangles did."""
    n = cross(sub(b[0], a[0]), sub(c[0], a[0]))
    drop = max(range(3), key=lambda k: abs(n[k]))
    i, j = [k for k in range(3) if k != drop]
    e1 = (b[0][i] - a[0][i], b[0][j] - a[0][j])
    e2 = (c[0][i] - a[0][i], c[0][j] - a[0][j])
    f = (d[0][i] - a[0][i], d[0][j] - a[0][j])
    det = e1[0] * e2[1] - e1[1] * e2[0]
    if det == 0:
        return False
    s = (f[0] * e2[1] - f[1] * e2[0]) / det
    t = (e1[0] * f[1] - e1[1] * f[0]) / det
    return all(abs(a[1][k] + s * (b[1][k] - a[1][k]) + t * (c[1][k] - a[1][k]) - d[1][k]) <= 1.0 for k in range(2))


def pair(t1, t2):
    """The quad (a b c d, turning as the triangles do) two triangles make, or None."""
    if (t1["group"], t1["name"], t1["shade"], t1["layer"]) != (t2["group"], t2["name"], t2["shade"], t2["layer"]):
        return None
    k1, k2 = list(zip(t1["points"], t1["uv"])), list(zip(t2["points"], t2["uv"]))
    shared = [k for k in k1 if k in k2]
    if len(shared) != 2:
        return None
    for turn in range(3):                 # t1 turned so its shared edge runs c -> a
        a, b, c = k1[turn:] + k1[:turn]
        if a in shared and c in shared:
            break
    d = next(k for k in k2 if k not in shared)
    if k2[(k2.index(a) + 1) % 3] != c:    # t2 runs it a -> c, the same way round
        return None
    n1, n2 = t1["normal"], t2["normal"]
    if dot(n1, n2) <= 0 or dot(cross(n1, n2), cross(n1, n2)) * 10000 > dot(n1, n1) * dot(n2, n2):
        return None
    quad = [a, b, c, d]
    for k in range(4):                    # convex: every corner turns with the normal
        p, q, r = quad[k][0], quad[(k + 1) % 4][0], quad[(k + 2) % 4][0]
        if dot(cross(sub(q, p), sub(r, q)), n1) <= 0:
            return None
    return quad if affine(a, b, c, d) else None


def panel(cx, cz, half, top, bottom, right, shade):
    """An ArenaDkPanel: centre cx, cz, `half` along `right` (x, z) each way, top to bottom."""
    rx, rz = right
    return {"points": [(cx - rx * half, top, cz - rz * half), (cx + rx * half, top, cz + rz * half),
                       (cx - rx * half, bottom, cz - rz * half), (cx + rx * half, bottom, cz + rz * half)],
            "shade": shade}


def visor_picture():
    image = Image.new("RGB", (64 * HD, 32 * HD), BACKGROUND)
    ImageDraw.Draw(image).rectangle((8, 8, 64 * HD - 9, 32 * HD - 9), outline=FRAME, width=4)
    return image


def digit_picture(d):
    """A seven segment digit for the visor's aspect: the cell is square, the quad it is
    shown on is about 0.65 as wide as it is tall, so the horizontal bars (th) are drawn
    0.65 as thick as the vertical ones (tv) to look as thick."""
    image = Image.new("RGB", (16 * HD, 16 * HD), BACKGROUND)
    draw = ImageDraw.Draw(image)
    left, right, top, bottom, tv, th = 9, 51, 9, 51, 12, 8   # inside the 2 texels the sampling keeps off the edge
    middle = (top + bottom) // 2
    bars = {"a": (left, top, right, top + th), "g": (left, middle - th // 2, right, middle - th // 2 + th),
            "d": (left, bottom - th, right, bottom), "f": (left, top, left + tv, middle),
            "b": (right - tv, top, right, middle), "e": (left, middle, left + tv, bottom),
            "c": (right - tv, middle, right, bottom)}
    for segment in SEGMENTS[d]:
        draw.rectangle(bars[segment], fill=LIT)
    return image


def flat_quad(name, x0, z0, x1, z1, y, rect, shade, layer=ON_GROUND):
    """A quad of the ground lying flat at height y over x0..x1, z0..z1 (x0 < x1, z0 < z1), facing up, showing
    `rect` whole."""
    u0, v0, w, h = inset(rect)
    return {"name": name, "group": 0, "layer": layer, "shade": shade,
            "points": [(x0, y, z1), (x1, y, z1), (x0, y, z0), (x1, y, z0)],
            "uv": [(u0, v0), (u0 + w - 1, v0), (u0, v0 + h - 1), (u0 + w - 1, v0 + h - 1)]}


def frame(name, outer, hole, y, rect, shade, layer):
    """Flat quads at height y covering the rectangle `outer` (x0, z0, x1, z1) but for the rectangle `hole` inside
    it: its two ends whole, then its two sides between them."""
    x0, z0, x1, z1 = outer
    hx0, hz0, hx1, hz1 = hole
    pieces = ((x0, z0, x1, hz0), (x0, hz1, x1, z1), (x0, hz0, hx0, hz1), (hx1, hz0, x1, hz1))
    return [flat_quad(name, a, b, c, d, y, rect, shade, layer) for a, b, c, d in pieces]


def table_quads(rects):
    """The table the cards stand on: each zone's picture, and the grid's colour in strips between the zones and
    round them out to the table's edge: its two long sides, its two ends, a strip between each two rows and one
    between each two columns. Each strip runs TABLE_UNDER under the zones beside it, so no crack opens between
    them; the zones, higher, are drawn over it. Under the zones themselves nothing of the grid is drawn."""
    up = shade_of((0, -1, 0))
    reach_x, reach_z = TABLE_X[-1] - TABLE_GAP, TABLE_Z[-1][1] - TABLE_GAP   # the zones' outer edges
    inner_x, inner_z, half_gap = reach_x - TABLE_UNDER, reach_z - TABLE_UNDER, TABLE_GAP + TABLE_UNDER
    strips = [(-TABLE_HALF_X, -TABLE_HALF_Z, -inner_x, TABLE_HALF_Z),   # the long sides
              (inner_x, -TABLE_HALF_Z, TABLE_HALF_X, TABLE_HALF_Z),
              (-inner_x, -TABLE_HALF_Z, inner_x, -inner_z),             # the ends
              (-inner_x, inner_z, inner_x, TABLE_HALF_Z)]
    strips += [(-inner_x, z1 - half_gap, inner_x, z1 + half_gap) for _, z1, _ in TABLE_Z[:-1]]
    strips += [(x - half_gap, -inner_z, x + half_gap, inner_z) for x in TABLE_X[1:-1]]
    quads = [flat_quad("table:grid", x0, z0, x1, z1, TABLE_GRID_Y, rects["grid"], up) for x0, z0, x1, z1 in strips]
    for z0, z1, picture in TABLE_Z:
        for x0, x1 in zip(TABLE_X, TABLE_X[1:]):
            quads.append(flat_quad("table:" + picture, x0 + TABLE_GAP, z0 + TABLE_GAP, x1 - TABLE_GAP,
                                   z1 - TABLE_GAP, TABLE_Y, rects[picture], up))
    return quads


def platform_quads(rects, tops):
    """The platform's flat tops, left out of the model's faces (`tops`: each one's corners and shade, by model
    object), laid again where they show: the trim's lid at LID_Y, under the table, as a frame round the table's
    zones and its grid's inner part, reaching TABLE_GAP under the grid's border; and the top of the body's base
    as the rim round the body. The body's own top lies wholly under the lid: left out."""
    def extent(name):
        xs, ys, zs = zip(*tops[name]["points"])
        if len(set(ys)) != 1:
            raise SystemExit(f"fields_3d_arena_model: the model's {name} has flat tops at more than one height")
        return (min(xs), min(zs), max(xs), max(zs)), ys[0]

    lid, _ = extent("trim")
    body, _ = extent("side")
    base, base_y = extent("base_dark")
    hole = (-TABLE_HALF_X + TABLE_GAP, -TABLE_HALF_Z + TABLE_GAP, TABLE_HALF_X - TABLE_GAP, TABLE_HALF_Z - TABLE_GAP)
    return (frame("trim", lid, hole, LID_Y, rects["trim"], tops["trim"]["shade"], ON_GROUND) +
            frame("base_dark", base, body, base_y, rects["base_dark"], tops["base_dark"]["shade"], GROUND))


def page_picture(folder, materials, rects):
    big = np.full((SIDE * HD, SIDE * HD, 3), 12, np.uint8)

    def put(name, picture):
        u, v, w, h = rects[name]
        big[v * HD:(v + h) * HD, u * HD:(u + w) * HD] = np.asarray(
            picture.convert("RGB").resize((w * HD, h * HD), Image.LANCZOS))

    for name in ("side", "console", *TABLE_PICTURES):
        with Image.open(folder / materials[name]["map"]) as picture:
            put(name, picture)
    put("visor", visor_picture())
    for d in range(10):
        put(f"digit{d}", digit_picture(d))
    for name in rects:
        if name not in LAYOUT:
            put(name, Image.new("RGB", (SWATCH, SWATCH), tuple(half_up(c * 255) for c in materials[name]["kd"])))
    return big


def convert(model=MODEL):
    vertices, uvs, faces = read_model(model)
    materials = read_materials(model.with_suffix(".mtl"))
    flat = sorted({name for name, _ in faces if name not in DROPPED and name not in PICTURES} | set(FLAMES) | {"grid"})
    if len(flat) > len(SWATCH_SLOTS):
        raise SystemExit(f"fields_3d_arena_model: {len(flat)} flat colours, room for {len(SWATCH_SLOTS)}")
    rects = dict(LAYOUT)
    for i, name in enumerate(flat):
        rects[name] = (*SWATCH_SLOTS[i], SWATCH, SWATCH)

    triangles, tops = [], {}
    for name, corners in faces:
        model_points = [vertices[v] for v, _ in corners]
        x = -sum(p[0] for p in model_points) / 3
        z = sum(p[2] for p in model_points) / 3
        points = [world(p) for p in model_points]
        group = group_of(name, x, sum(p[1] for p in points) / 3, z)
        if group is None:
            continue
        normal = cross(sub(points[1], points[0]), sub(points[2], points[0]))   # outward
        if normal == (0, 0, 0) or (normal[1] > 0 and normal[1] * normal[1] * 100 > dot(normal, normal) * 98):
            continue
        rect = inset(rects[PICTURES.get(name, name)])
        if name in PICTURES:
            uv = [(rect[0] + half_up(uvs[t][0] * (rect[2] - 1)), rect[1] + half_up((1 - uvs[t][1]) * (rect[3] - 1)))
                  for _, t in corners]
        else:
            uv = [(rect[0] + rect[2] // 2, rect[1] + rect[3] // 2)] * 3
        layer = GROUND if name in BODY else ON_GROUND if name in DECKS else OBJECT
        if is_lid(name, points) or is_body_top(name, points, normal):   # laid again by platform_quads
            top = tops.setdefault(name, {"points": [], "shade": shade_of(normal)})
            top["points"] += points
            continue
        triangles.append({"name": name, "group": group, "layer": layer, "points": points, "uv": uv,
                          "normal": normal, "shade": shade_of(normal)})

    quads, i = [], 0
    while i < len(triangles):
        t1 = triangles[i]
        merged = pair(t1, triangles[i + 1]) if i + 1 < len(triangles) else None
        if merged:
            a, b, c, d = merged
            corners, i = [a, d, b, c], i + 2   # p0 p1 one edge, p2 p3 the other: cross(p1 - p0, p2 - p0) inward
        else:
            a, b, c = zip(t1["points"], t1["uv"])
            corners, i = [a, c, b, b], i + 1   # a triangle: p2 = p3
        quads.append({"name": t1["name"], "group": GROUPS.index(t1["group"]), "layer": t1["layer"],
                      "shade": t1["shade"], "points": [p for p, _ in corners], "uv": [t for _, t in corners]})
    quads = table_quads(rects) + platform_quads(rects, tops) + quads
    quads.sort(key=lambda q: q["group"])   # stable: the model's order within an object

    groups, first = [], 0
    for g, name in enumerate(GROUPS):
        members = [q for q in quads if q["group"] == g]
        if not members:
            raise SystemExit(f"fields_3d_arena_model: nothing in {name}")
        xs = [p[0] for q in members for p in q["points"]]
        zs = [p[2] for q in members for p in q["points"]]
        box = (min(xs), min(zs), max(xs), max(zs))
        ox, oz = (0, 0) if g == 0 else ((box[0] + box[2]) // 2, (box[1] + box[3]) // 2)
        groups.append({"name": name, "first": first, "count": len(members), "ox": ox, "oz": oz, "box": box})
        first += len(members)

    ground = [p for q in quads if q["group"] == 0 and not q["name"].startswith("table:") for p in q["points"]]
    half_x, half_z = max(abs(p[0]) for p in ground), max(abs(p[2]) for p in ground)
    rise = max(p[1] for p in ground)

    flames = []
    for name in FLAMES:
        points = [world(vertices[v]) for face, corners in faces if face == name for v, _ in corners]
        xs, ys, zs = zip(*points)
        flames.append({"name": name, "x": (min(xs) + max(xs)) // 2, "z": (min(zs) + max(zs)) // 2,
                       "radius": (max(xs) - min(xs)) // 2, "y_bottom": max(ys), "y_top": min(ys),
                       "texture": inset(rects[name])})

    keep_out = [(-half_x - MARGIN, -half_z - MARGIN, half_x + MARGIN, half_z + MARGIN)]
    for group in groups[1:]:
        x0, z0, x1, z1 = group["box"]
        for flame in flames:
            if x0 <= flame["x"] <= x1 and z0 <= flame["z"] <= z1:
                x0, z0 = min(x0, flame["x"] - flame["radius"]), min(z0, flame["z"] - flame["radius"])
                x1, z1 = max(x1, flame["x"] + flame["radius"]), max(z1, flame["z"] + flame["radius"])
        if -half_x <= x0 and x1 <= half_x and -half_z <= z0 and z1 <= half_z:
            continue
        keep_out.append((x0 - MARGIN, z0 - MARGIN, x1 + MARGIN, z1 + MARGIN))

    def visors_of(name):
        """The two visors of the pod whose lights are `name`: outward +x, then -x. Each is read from outside
        its side of the pod, whichever way the pod faces: right is along +z on the +x side, -z on the -x side."""
        panels = []
        for sign in (1, -1):
            members = [q for q in quads if q["name"] == name and (q["points"][0][0] > 0) == (sign > 0)]
            xs, ys, zs = zip(*[p for q in members for p in q["points"]])
            outer = max(xs) if sign > 0 else min(xs)   # the visor's outside face, where the digits go
            panels.append(panel(outer, (min(zs) + max(zs)) // 2, (max(zs) - min(zs)) // 2, min(ys), max(ys),
                                (0, sign), shade_of((sign, 0, 0))))
        return panels

    visors = visors_of("lp_red")
    visors_blue = visors_of("lp_blue")
    portrait = panel(half_up(-PORTRAIT["x"] * UNITS), half_up(PORTRAIT["z"] * UNITS),
                     half_up(PORTRAIT["half_width"] * UNITS), half_up((TOP - PORTRAIT["to"]) * UNITS),
                     half_up((TOP - PORTRAIT["from"]) * UNITS), (1, 0), 128)
    portrait_blue = panel(half_up(-PORTRAIT_BLUE["x"] * UNITS), half_up(PORTRAIT_BLUE["z"] * UNITS),
                          half_up(PORTRAIT_BLUE["half_width"] * UNITS), half_up((TOP - PORTRAIT_BLUE["to"]) * UNITS),
                          half_up((TOP - PORTRAIT_BLUE["from"]) * UNITS), (-1, 0), 128)

    page = page_picture(model.parent, materials, rects)
    return {"quads": quads, "groups": groups, "keep_out": keep_out, "flames": flames, "visors": visors,
            "visors_blue": visors_blue, "portrait": portrait, "portrait_blue": portrait_blue, "half_x": half_x, "half_z": half_z, "rise": rise, "rects": rects,
            "page": page, "words": texels(page, rects, FLAMES)}


def panel_c(p):
    return "{{%s}, %d}" % (", ".join("{%d, %d, %d}" % q for q in p["points"]), p["shade"])


def c_source(result):
    out = ["/* Made by tools/pc/fields_3d_arena_model.py from tools/pc/fields_3d_models/arena_dk: do not edit. */",
           '#include "arena_dk_mesh.h"', "", "const TerrainQuad ARENA_DK_FACES[] = {"]
    for q in result["quads"]:
        points = ", ".join("{%d, %d, %d}" % p for p in q["points"])
        uv = ", ".join("{%d, %d}" % t for t in q["uv"])
        s = q["shade"]
        out.append("    {{%s}, {%d, %d, %d, %d}, {%s}, %d, 1, %d}," % (points, s, s, s, s, uv, q["layer"], q["group"]))
    out += ["};", "const int ARENA_DK_FACE_COUNT = %d;" % len(result["quads"]), "",
            "const ArenaDkGroup ARENA_DK_GROUPS[] = {"]
    out += ["    {%d, %d, %d, %d}, /* %s */" % (g["first"], g["count"], g["ox"], g["oz"], g["name"])
            for g in result["groups"]]
    out += ["};", "const int ARENA_DK_GROUP_COUNT = %d;" % len(result["groups"]), "",
            "const ArenaDkBox ARENA_DK_KEEP_OUT[] = {"]
    out += ["    {%d, %d, %d, %d}," % box for box in result["keep_out"]]
    out += ["};", "const int ARENA_DK_KEEP_OUT_COUNT = %d;" % len(result["keep_out"]), "",
            "const ArenaDkFlame ARENA_DK_FLAMES[ARENA_DK_FLAME_COUNT] = {"]
    out += ["    {%d, %d, %d, %d, %d, {%d, %d, %d, %d}}, /* %s */" % (f["x"], f["z"], f["radius"], f["y_bottom"],
                                                                     f["y_top"], *f["texture"], f["name"])
            for f in result["flames"]]
    out += ["};", "", "const ArenaDkPanel ARENA_DK_VISORS[2] = {"]
    out += ["    %s," % panel_c(p) for p in result["visors"]]
    out += ["};", "const ArenaDkPanel ARENA_DK_PORTRAIT = %s;" % panel_c(result["portrait"]), "",
            "const ArenaDkPanel ARENA_DK_VISORS_BLUE[2] = {"]
    out += ["    %s," % panel_c(p) for p in result["visors_blue"]]
    out += ["};", "const ArenaDkPanel ARENA_DK_PORTRAIT_BLUE = %s;" % panel_c(result["portrait_blue"]), ""]
    return "\n".join(out)


def write(result, c_path, textures):
    textures.mkdir(parents=True, exist_ok=True)
    c_path.write_text(c_source(result))
    (textures / f"{NAME}.texels").write_bytes(result["words"].tobytes())
    Image.fromarray(result["page"], "RGB").save(textures / f"{NAME}.png", optimize=True)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--model", type=Path, default=MODEL)
    parser.add_argument("--c", type=Path, default=OUT_C)
    parser.add_argument("--textures", type=Path, default=OUT_TEXTURES)
    options = parser.parse_args(argv)
    result = convert(options.model)
    write(result, options.c, options.textures)
    print(f"fields_3d_arena_model: {len(result['quads'])} faces, {len(result['groups'])} groups, "
          f"{len(result['keep_out'])} boxes kept clear; platform {result['half_x']} x {result['half_z']}, "
          f"rise {result['rise']}")


if __name__ == "__main__":
    main()
