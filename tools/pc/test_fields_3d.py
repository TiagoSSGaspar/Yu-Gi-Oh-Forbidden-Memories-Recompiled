#!/usr/bin/env python3
"""The 3D Fields mod's own checks, on any host with a C compiler, numpy and
Pillow: every host test in mods/3d-fields/tests (each test_NAME.c built with
all of the mod's sceneries, nothing of the game), and every texture atlas
page (fields_3d_atlas.py and fields_3d_pages/) against its C header and its
committed files. Run from the repository root:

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

# The mod's C that needs the game (the rest builds on any host).
GAME_ONLY = {"terrain.c", "fields_3d.c"}


def compiler():
    for name in (os.environ.get("CC"), "cc", "gcc", "clang"):
        if name and shutil.which(name):
            return name
    return None


class HostTests(unittest.TestCase):
    def test_every_host_test(self):
        cc = compiler()
        if not cc:
            self.skipTest("no C compiler")
        sources = [str(path) for path in sorted(MOD.glob("*.c")) if path.name not in GAME_ONLY]
        tests = sorted((MOD / "tests").glob("test_*.c"))
        self.assertTrue(tests)
        for test in tests:
            with self.subTest(test.name), tempfile.TemporaryDirectory() as folder:
                exe = Path(folder) / test.stem
                subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-I", str(MOD), *sources, str(test),
                                "-lm", "-o", str(exe)], check=True)
                run = subprocess.run([str(exe)], capture_output=True, text=True)
                self.assertEqual(run.returncode, 0, run.stdout + run.stderr)


class AtlasTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.pages = fields_3d_atlas.pages()
        cls.made = {module.NAME: fields_3d_atlas.make(module) for module in cls.pages}

    def test_pages_are_distinct(self):
        names = [module.NAME for module in self.pages]
        places = [module.PAGE for module in self.pages]
        self.assertEqual(len(names), len(set(names)))
        self.assertEqual(len(places), len(set(places)))
        for place in places:
            self.assertTrue(0 <= place <= 15)   # terrain.c: places 0-7 in bank 20, 8-15 in bank 21

    def test_sizes_and_bits(self):
        for module in self.pages:
            with self.subTest(module.NAME):
                picture, words = self.made[module.NAME]
                self.assertEqual(picture.shape, (1024, 1024, 3))
                self.assertEqual(words.shape, (256, 256))
                glow = words < 0   # all False
                for name in module.GLOWS:
                    u, v, w, h = module.LAYOUT[name]
                    glow[v:v + h, u:u + w] = True
                self.assertTrue(((words & 0x8000) != 0)[glow].all())
                self.assertFalse(((words & 0x8000) != 0)[~glow].any())
                self.assertTrue((words[~glow] != 0).all())

    def test_layout_in_whole_squares(self):
        for module in self.pages:
            for name, (u, v, w, h) in module.LAYOUT.items():
                with self.subTest(f"{module.NAME}.{name}"):
                    self.assertIn(w, (64, 128))
                    self.assertIn(h, (64, 128))
                    self.assertEqual((u % 64, v % 64), (0, 0))
                    self.assertTrue(u + w <= 256 and v + h <= 256)
                    self.assertIn(name, module.MAKERS)

    def test_repeatable_and_committed(self):
        for module in self.pages:
            with self.subTest(module.NAME):
                _, words = fields_3d_atlas.make(module)
                self.assertEqual(words.tobytes(), self.made[module.NAME][1].tobytes())
                committed = MOD / "textures" / f"{module.NAME}.texels"
                self.assertTrue(committed.exists(), f"run tools/pc/fields_3d_atlas.py --page {module.NAME}")
                self.assertEqual(committed.read_bytes(), words.tobytes(),
                                 f"run tools/pc/fields_3d_atlas.py --page {module.NAME}")
                self.assertTrue((MOD / "textures" / f"{module.NAME}.png").exists())

    def test_layout_matches_header(self):
        for module in self.pages:
            with self.subTest(module.NAME):
                header = (MOD / module.HEADER).read_text()
                found = dict(re.findall(rf"#define {module.PREFIX}(\w+) \(\(TerrainTexture\)\{{([\d, ]+)\}}\)", header))
                self.assertEqual({k.lower() for k in found}, set(module.LAYOUT))
                for name, numbers in found.items():
                    u, v, w, h = (int(n) for n in numbers.split(","))
                    su, sv, sw, sh = module.LAYOUT[name.lower()]
                    self.assertEqual((u, v, w, h), (su + 2, sv + 2, sw - 4, sh - 4), name)


if __name__ == "__main__":
    os.chdir(ROOT)
    unittest.main()
