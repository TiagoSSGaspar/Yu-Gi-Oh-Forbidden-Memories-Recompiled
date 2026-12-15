#!/usr/bin/env python3
"""tools/pc/fields_3d_island_model.py: the castle converts the same every time, within its budget, every
material on its rectangle, standing on y 0 with its gate toward -z."""
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/pc"))
import fields_3d_island_model as model  # noqa: E402
from fields_3d_arena_model import cross, sub  # noqa: E402


class CastleTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.result = model.convert()

    def test_same_as_committed(self):
        self.assertEqual(model.c_source(self.result), model.OUT_C.read_text())

    def test_budget_and_rectangles(self):
        quads = self.result["quads"]
        self.assertTrue(0 < len(quads) <= model.MAX_QUADS)
        for q in quads:
            u, v, w, h = model.RECTS[q["material"]]
            for tu, tv in q["uv"]:
                self.assertTrue(u <= tu <= u + w - 1 and v <= tv <= v + h - 1)

    def test_stands_on_its_base(self):
        ys = [p[1] for q in self.result["quads"] for p in q["points"]]
        self.assertLessEqual(max(ys), 140)          # the crag goes a little into the ground
        self.assertLess(min(ys), -700)              # the great tower's roof, about 840 up
        gate = [q for q in self.result["quads"] if q["material"] == "castle_dark"]
        self.assertTrue(gate and min(p[2] for q in gate for p in q["points"]) < 0)

    def test_faces_turn_inward(self):
        """terrain_mesh.h: cross(p1 - p0, p2 - p0) points into the face, against its outward normal."""
        def inward(q):
            p = q["points"]
            return cross(sub(p[1], p[0]), sub(p[2], p[0]))

        quads = self.result["quads"]
        # The gate: its quad lies lowest in z on the dark ones, looking toward -z, so the inward normal has z > 0.
        gate = min((q for q in quads if q["material"] == "castle_dark"), key=lambda q: sum(p[2] for p in q["points"]))
        self.assertGreater(inward(gate)[2], 0)
        # The crag's lowest ground quad is a piece of its side: its inward normal points toward the castle's middle.
        rock = [q for q in quads if q["material"] == "castle_rock"]
        lowest = max(rock, key=lambda q: sum(p[1] for p in q["points"]))
        n = inward(lowest)
        x, z = (sum(p[i] for p in lowest["points"]) / 4 for i in (0, 2))
        self.assertGreater(n[0] * -x + n[2] * -z, 0)


if __name__ == "__main__":
    unittest.main()
