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

ROOT = Path(__file__).resolve().parents[2]
MOD = ROOT / "mods/3d-fields"
sys.path.insert(0, str(ROOT / "tools/pc"))
import fields_3d_arena_model as model  # noqa: E402
import fields_3d_atlas  # noqa: E402


def macros(*names):
    found = {}
    for name in names:
        found.update((k, int(v)) for k, v in re.findall(r"#define (ARENA_DK_\w+) (-?\d+)\b", (MOD / name).read_text()))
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
            if q["name"] in model.BOTH_PODS:
                self.assertTrue(all(p[2] > 0 for p in q["points"]), q["name"])
            # nothing turned straight down (y grows downward)
            a, b, c = q["points"][:3]
            n = model.cross(model.sub(b, a), model.sub(c, a))   # inward, as terrain_mesh.h orders corners
            self.assertFalse(n[1] < 0 and n[1] * n[1] * 100 > model.dot(n, n) * 98, q["name"])

    def test_the_open_end_has_no_rungs(self):
        # the player's end is open: past the mat's end nothing rises above the decks' top (y -5)
        for q in self.result["quads"]:
            if q["name"] in model.PROJECTOR:
                continue
            for x, y, z in q["points"]:
                if z < -215 and abs(x) <= self.result["half_x"] + 20:
                    self.assertGreaterEqual(y, -5, q["name"])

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

    def test_numbers_match_the_header(self):
        h = self.header
        self.assertEqual(h["ARENA_DK_HALF_X"], self.result["half_x"])
        self.assertEqual(h["ARENA_DK_HALF_Z"], self.result["half_z"])
        self.assertEqual(h["ARENA_DK_RISE"], self.result["rise"])
        self.assertEqual(h["ARENA_DK_FLAME_COUNT"], len(self.result["flames"]))
        self.assertEqual(h["ARENA_DK_POD"], model.GROUPS.index("pod"))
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

    def test_budget(self):
        self.assertLessEqual(len(self.result["quads"]) + 4 * 6, 1500)


if __name__ == "__main__":
    os.chdir(ROOT)
    unittest.main()
