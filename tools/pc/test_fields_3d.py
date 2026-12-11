#!/usr/bin/env python3
"""The 3D Fields mod's own checks, on any host with a C compiler, numpy and
Pillow: the terrain and forest host tests (mods/3d-fields/tests), and the
texture atlas tool (fields_3d_atlas.py) against the mod's forest.h and the
committed atlas. Run from the repository root:

    python3 tools/pc/test_fields_3d.py
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
MOD = ROOT / "mods/3d-fields"
sys.path.insert(0, str(ROOT / "tools/pc"))
import fields_3d_atlas  # noqa: E402


def compiler():
    for name in (os.environ.get("CC"), "cc", "gcc", "clang"):
        if name and shutil.which(name):
            return name
    return None


class HostTests(unittest.TestCase):
    def run_c(self, name, sources):
        cc = compiler()
        if not cc:
            self.skipTest("no C compiler")
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / name
            subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-I", str(MOD),
                            *[str(MOD / s) for s in sources], "-lm", "-o", str(exe)], check=True)
            run = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(run.returncode, 0, run.stdout + run.stderr)

    def test_terrain_mesh(self):
        self.run_c("test_terrain_mesh", ["terrain_mesh.c", "tests/test_terrain_mesh.c"])

    def test_forest(self):
        self.run_c("test_forest", ["terrain_mesh.c", "forest.c", "tests/test_forest.c"])


class AtlasTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.folder = tempfile.TemporaryDirectory()
        cls.out = Path(cls.folder.name)
        fields_3d_atlas.main(["--out", str(cls.out)])
        cls.words = (cls.out / "atlas.texels").read_bytes()

    @classmethod
    def tearDownClass(cls):
        cls.folder.cleanup()

    def texel(self, u, v):
        return int.from_bytes(self.words[(v * 256 + u) * 2:(v * 256 + u) * 2 + 2], "little")

    def test_sizes(self):
        from PIL import Image
        self.assertEqual(len(self.words), 256 * 256 * 2)
        with Image.open(self.out / "atlas.png") as image:
            self.assertEqual(image.size, (1024, 1024))

    def test_texel_bits(self):
        gu, gv, gw, gh = fields_3d_atlas.LAYOUT["glow"]
        for v in range(256):
            for u in range(256):
                word = self.texel(u, v)
                if gu <= u < gu + gw and gv <= v < gv + gh:
                    self.assertTrue(word & 0x8000)
                else:
                    self.assertNotEqual(word, 0)
                    self.assertFalse(word & 0x8000)

    def test_repeatable_and_committed(self):
        with tempfile.TemporaryDirectory() as again:
            fields_3d_atlas.main(["--out", again])
            self.assertEqual((Path(again) / "atlas.texels").read_bytes(), self.words)
        committed = MOD / "forest/atlas.texels"
        if committed.exists():
            self.assertEqual(committed.read_bytes(), self.words, "run tools/pc/fields_3d_atlas.py again")

    def test_layout_matches_forest_h(self):
        header = (MOD / "forest.h").read_text()
        found = dict(re.findall(r"#define FOREST_TEX_(\w+) \(\(TerrainTexture\)\{([\d, ]+)\}\)", header))
        self.assertEqual({k.lower() for k in found}, set(fields_3d_atlas.LAYOUT))
        for name, numbers in found.items():
            u, v, w, h = (int(n) for n in numbers.split(","))
            su, sv, sw, sh = fields_3d_atlas.LAYOUT[name.lower()]
            self.assertEqual((u, v, w, h), (su + 2, sv + 2, sw - 4, sh - 4), name)


if __name__ == "__main__":
    os.chdir(ROOT)
    unittest.main()
