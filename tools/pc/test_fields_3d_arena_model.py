#!/usr/bin/env python3
"""Checks of tools/pc/fields_3d_arena_model.py: the committed arena is what
the converter makes, nothing the camera never sees is in it, and its numbers
match arena_dk_mesh.h. Run from the repository root:

    python3 tools/pc/test_fields_3d_arena_model.py
"""
import os
import re
import sys
import tempfile
import unittest
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
MOD = ROOT / "mods/3d-fields"
sys.path.insert(0, str(ROOT / "tools/pc"))
import fields_3d_arena_model as model  # noqa: E402
import fields_3d_atlas  # noqa: E402


def macros(*names):
    found = {}
    for name in names:
        found.update((k, int(v)) for k, v in re.findall(r"#define (ARENA_DK_\w+) \(?(-?\d+)\)?(?!\w)", (MOD / name).read_text()))
    return found


class ArenaModelTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.result = model.convert(model.MODEL)
        cls.header = macros("arena_dk_mesh.h", "arena_dk.h") if (MOD / "arena_dk.h").exists() else macros("arena_dk_mesh.h")

    def test_committed_files_are_the_converters(self):
        with tempfile.TemporaryDirectory() as folder:
            folder = Path(folder)
            model.write(self.result, folder / "arena_dk_mesh.c", folder)
            self.assertEqual((folder / "arena_dk_mesh.c").read_text(), (MOD / "arena_dk_mesh.c").read_text(),
                             "run python3 tools/pc/fields_3d_arena_model.py")
            self.assertEqual((folder / "arena_dk.texels").read_bytes(), (MOD / "textures/arena_dk.texels").read_bytes(),
                             "run python3 tools/pc/fields_3d_arena_model.py")
        self.assertTrue((MOD / "textures/arena_dk.png").exists())

    def test_what_the_camera_never_sees_is_left_out(self):
        names = {q["name"] for q in self.result["quads"]}
        self.assertFalse(names & model.DROPPED)
        for q in self.result["quads"]:
            if q["name"] in model.BOTH_PODS:   # each pod's own: z says which
                blue = self.result["groups"][-1]
                inside = blue["first"] <= self.result["quads"].index(q) < blue["first"] + blue["count"]
                self.assertEqual(inside, all(p[2] < 0 for p in q["points"]), q["name"])
            # nothing turned straight down (y grows downward)
            a, b, c = q["points"][:3]
            n = model.cross(model.sub(b, a), model.sub(c, a))   # inward, as terrain_mesh.h orders corners
            self.assertFalse(n[1] < 0 and n[1] * n[1] * 100 > model.dot(n, n) * 98, q["name"])

    def test_decks_lie_over_the_lid(self):
        lids = [q for q in self.result["quads"] if q["name"] == "trim" and q["layer"] == model.ON_GROUND]
        decks = [q for q in self.result["quads"] if q["name"] in model.DECKS]
        self.assertTrue(lids and decks)
        for q in lids:
            self.assertEqual(q["group"], 0)
        for q in decks:
            self.assertEqual(q["layer"], model.ON_GROUND)
        lid_y = {p[1] for q in lids for p in q["points"]}
        self.assertEqual(len(lid_y), 1)
        tops = [q for q in decks if len({p[1] for p in q["points"]}) == 1]
        self.assertTrue(tops)
        for q in tops:   # y is down: smaller is higher
            self.assertLess(q["points"][0][1], next(iter(lid_y)))
            self.assertGreater(min(p[1] for q2 in decks for p in q2["points"]), -10)

    def tiles(self):
        return [q for q in self.result["quads"] if q["name"].startswith("table:") and q["name"] != "table:grid"]

    def test_lid_lies_under_the_table(self):
        """The trim's lid lies at the platform's top, lower than the table's grid and its zones (y is down), so
        terrain.c, which draws the ground pieces of one rank highest last, draws it first whatever the camera;
        and it is cut away under the zones, where it would only be drawn over."""
        lids = [q for q in self.result["quads"] if q["name"] == "trim" and q["layer"] == model.ON_GROUND]
        self.assertTrue(lids)
        self.assertGreater(model.TABLE_GRID_Y, model.TABLE_Y)
        reach_x = max(p[0] for q in self.tiles() for p in q["points"])
        reach_z = max(p[2] for q in self.tiles() for p in q["points"])
        self.assertEqual((reach_x, reach_z), (173, 274))
        for q in lids:
            xs, ys, zs = zip(*q["points"])
            for y in ys:
                self.assertGreater(y, model.TABLE_GRID_Y, q)
            self.assertFalse(min(xs) < reach_x and max(xs) > -reach_x and min(zs) < reach_z and max(zs) > -reach_z, q)

    def test_platform_top_is_covered_once(self):
        """Every point of the lid's rectangle is covered by a piece lying on the platform (the lid's frame, the
        table's grid, a zone or a deck), with nothing drawn under them for nothing: inside the body's walls no
        flat ground of the lower rank (the body's top, its base's) lies under them, and a zone's own area, two
        units in from its edges, is the only flat piece there. Unit squares are sampled by their middles, so
        a crack a unit wide would show."""
        quads = self.result["quads"]
        lids = [q for q in quads if q["name"] == "trim" and q["layer"] == model.ON_GROUND]
        x0 = min(p[0] for q in lids for p in q["points"])
        x1 = max(p[0] for q in lids for p in q["points"])
        z0 = min(p[2] for q in lids for p in q["points"])
        z1 = max(p[2] for q in lids for p in q["points"])
        self.assertEqual((x0, x1, z0, z1), (-219, 219, -407, 407))

        def faces_up(q):
            a, b, c = q["points"][:3]
            return len({p[1] for p in q["points"]}) == 1 and model.cross(model.sub(b, a), model.sub(c, a))[1] > 0

        def extent(q):
            xs, zs = [p[0] for p in q["points"]], [p[2] for p in q["points"]]
            return min(xs), max(xs), min(zs), max(zs)

        flat = [q for q in quads if q["group"] == 0 and faces_up(q)]
        depth = np.zeros((z1 - z0, x1 - x0), np.int32)
        covered = np.zeros((z1 - z0, x1 - x0), bool)
        for q in flat:
            a, b, c, d = extent(q)
            a, b, c, d = max(a, x0) - x0, min(b, x1) - x0, max(c, z0) - z0, min(d, z1) - z0
            if a < b and c < d:
                depth[c:d, a:b] += 1
                if q["layer"] == model.ON_GROUND:
                    covered[c:d, a:b] = True
        holes = np.argwhere(~covered)
        self.assertEqual(len(holes), 0, [(int(j) + x0, int(i) + z0) for i, j in holes[:8]])
        for q in self.tiles():
            a, b, c, d = extent(q)
            inner = depth[c + 2 - z0:d - 2 - z0, a + 2 - x0:b - 2 - x0]
            self.assertTrue(inner.size and (inner == 1).all(), (q["name"], extent(q), int(inner.max())))
        walls = [p for q in quads if q["name"] == "side" for p in q["points"]]
        wall_x, wall_z = max(abs(p[0]) for p in walls), max(abs(p[2]) for p in walls)
        for q in flat:
            if q["layer"] != model.GROUND:
                continue
            a, b, c, d = extent(q)
            self.assertFalse(a < wall_x and b > -wall_x and c < wall_z and d > -wall_z, (q["name"], extent(q)))

    def test_numbers_match_the_header(self):
        h = self.header
        self.assertEqual(h["ARENA_DK_HALF_X"], self.result["half_x"])
        self.assertEqual(h["ARENA_DK_HALF_Z"], self.result["half_z"])
        self.assertEqual(h["ARENA_DK_RISE"], self.result["rise"])
        self.assertEqual(h["ARENA_DK_FLAME_COUNT"], len(self.result["flames"]))
        self.assertEqual(h["ARENA_DK_POD"], model.GROUPS.index("pod"))
        self.assertEqual(h["ARENA_DK_POD_BLUE"], model.GROUPS.index("pod_blue"))
        self.assertEqual((h["ARENA_DK_TABLE_HALF_X"], h["ARENA_DK_TABLE_HALF_Z"], h["ARENA_DK_TABLE_Y"]),
                         (model.TABLE_HALF_X, model.TABLE_HALF_Z, model.TABLE_Y))
        self.assertEqual((h["ARENA_DK_DIGIT_U"], h["ARENA_DK_DIGIT_V"], h["ARENA_DK_DIGIT_W"], h["ARENA_DK_DIGIT_H"]),
                         model.LAYOUT["digit0"])
        for d in range(10):
            self.assertEqual(model.LAYOUT[f"digit{d}"][0], h["ARENA_DK_DIGIT_U"] + d * h["ARENA_DK_DIGIT_W"])
        if "ARENA_DK_MAX_QUADS" in h:
            self.assertLessEqual(len(self.result["quads"]) + len(self.result["flames"]) * h["ARENA_DK_FLAME_SIDES"],
                                 h["ARENA_DK_MAX_QUADS"])
            used = {module.PAGE for module in fields_3d_atlas.pages()}
            self.assertNotIn(h["ARENA_DK_PAGE"], used)
            self.assertNotIn(h["ARENA_DK_PORTRAIT_PAGE"], used)

    def test_header_zone_bounds(self):
        text = (MOD / "arena_dk_mesh.h").read_text()
        def bounds(name):
            body = re.search(r"#define " + name + r" \{([^}]*)\}", text).group(1)
            return [int(n) for n in body.split(",")]
        self.assertEqual(bounds("ARENA_DK_ZONE_X_BOUNDS"), list(model.TABLE_X))
        self.assertEqual(bounds("ARENA_DK_ZONE_Z_BOUNDS"),
                         [z0 for z0, _, _ in model.TABLE_Z] + [model.TABLE_Z[-1][1]])

    def test_platform_top_faces_up(self):
        tops = [q for q in self.result["quads"] if q["group"] == 0 and all(p[1] == 0 for p in q["points"])]
        self.assertTrue(tops)
        for q in tops:
            a, b, c = q["points"][:3]
            self.assertGreater(model.cross(model.sub(b, a), model.sub(c, a))[1], 0)   # inward: down, into it

    def test_digits_are_distinct_and_lit(self):
        words = self.result["words"]
        lit = model.word(model.LIT)
        counts = []
        for d in range(10):
            u, v, w, h = model.LAYOUT[f"digit{d}"]
            cell = words[v:v + h, u:u + w]
            counts.append(int((cell == lit).sum()))
            for e in range(d):
                eu = model.LAYOUT[f"digit{e}"][0]
                self.assertFalse((cell == words[v:v + h, eu:eu + w]).all(), (d, e))
        self.assertEqual(max(counts), counts[8])
        self.assertEqual(min(counts), counts[1])
        self.assertGreater(counts[1], 0)

    def test_portrait_and_visors_stand_in_the_pod(self):
        x0, z0, x1, z1 = self.result["groups"][model.GROUPS.index("pod")]["box"]
        for panel in [self.result["portrait"], *self.result["visors"]]:
            for x, _, z in panel["points"]:
                self.assertTrue(x0 <= x <= x1 and z0 <= z <= z1, panel)

    def test_blue_portrait_and_visors_stand_in_the_blue_pod(self):
        x0, z0, x1, z1 = self.result["groups"][-1]["box"]
        for panel in [self.result["portrait_blue"], *self.result["visors_blue"]]:
            for x, _, z in panel["points"]:
                self.assertTrue(x0 <= x <= x1 and z0 <= z <= z1, panel)

    def test_visors_and_portraits_face_their_viewer(self):
        """A panel's p0 to p1 is left to right and p0 to p2 top to bottom as its viewer sees it,
        so right crossed with down (y is down) is the way that viewer looks. A visor must be
        looked at from outside its pod's side, or its digits are mirrored and culled; a
        portrait from the board, looking out to its pod."""
        def looks(panel):
            p0, p1, p2 = panel["points"][:3]
            r = [p1[i] - p0[i] for i in range(3)]
            d = [p2[i] - p0[i] for i in range(3)]
            return (r[1] * d[2] - r[2] * d[1], r[2] * d[0] - r[0] * d[2], r[0] * d[1] - r[1] * d[0])

        def middle(panel):
            return [sum(p[i] for p in panel["points"]) / 4 for i in (0, 2)]

        for visors, portrait, pod in (("visors", "portrait", "pod"), ("visors_blue", "portrait_blue", "pod_blue")):
            group = self.result["groups"][model.GROUPS.index(pod)]
            for panel in self.result[visors]:
                x, z = middle(panel)
                lx, _, lz = looks(panel)
                self.assertLess(lx * (x - group["ox"]) + lz * (z - group["oz"]), 0, (visors, panel))
            lx, _, lz = looks(self.result[portrait])
            self.assertGreater(lx * group["ox"] + lz * group["oz"], 0, (portrait, self.result[portrait]))

    def test_table_sits_on_the_games_zones(self):
        table = [q for q in self.result["quads"] if q["name"].startswith("table:")]
        tiles = [q for q in table if q["name"] != "table:grid"]
        self.assertEqual(len(tiles), 5 * 8)
        for column in (-140, -70, 0, 70, 140):
            for row, picture in ((-161, "zone_spell"), (-95, "zone_monster_blue"), (95, "zone_monster_red"), (161, "zone_spell")):
                hits = [q for q in tiles if q["name"] == "table:" + picture and
                        min(p[0] for p in q["points"]) < column < max(p[0] for p in q["points"]) and
                        min(p[2] for p in q["points"]) < row < max(p[2] for p in q["points"])]
                self.assertEqual(len(hits), 1, (column, row, picture))
        for q in table:
            self.assertEqual(q["layer"], 2)          # TERRAIN_ON_GROUND
            self.assertEqual(q["group"], 0)          # ground
            ys = {p[1] for p in q["points"]}
            self.assertEqual(ys, {-1} if q["name"] == "table:grid" else {-2})

    def test_blue_pod_is_back(self):
        names = {g["name"] for g in self.result["groups"]}
        self.assertIn("pod_blue", names)
        self.assertEqual(self.result["groups"][-1]["name"], "pod_blue")
        self.assertEqual(self.result["groups"][1]["name"], "pod")       # ARENA_DK_POD stays 1
        blue = self.result["groups"][-1]["box"]
        self.assertLess(blue[3], -215)                                   # behind the player's end
        self.assertEqual(len(self.result["visors_blue"]), 2)
        self.assertLess(self.result["portrait_blue"]["points"][0][2], -215)

    def test_page_layout_has_the_tables_pictures(self):
        for name, rect in (("console", (0, 64, 128, 64)), ("zone_spell", (128, 64, 64, 64)),
                           ("zone_monster_blue", (192, 64, 64, 64)), ("zone_monster_red", (128, 128, 64, 64)),
                           ("plate", (192, 128, 64, 64))):
            self.assertEqual(self.result["rects"][name], rect)

    def test_budget(self):
        h = self.header
        self.assertLessEqual(len(self.result["quads"]) + len(self.result["flames"]) * h["ARENA_DK_FLAME_SIDES"],
                             h["ARENA_DK_MAX_QUADS"])
        storage = int(re.search(r"#define ARENA_QUADS (\d+)", (MOD / "terrain.c").read_text()).group(1))
        self.assertGreaterEqual(storage, h["ARENA_DK_MAX_QUADS"])


if __name__ == "__main__":
    os.chdir(ROOT)
    unittest.main()
