#!/usr/bin/env python3
"""Make the 3D Fields mod's texture atlas pages from procedural noise (all
original pictures, nothing from the disc): the base page here (the Forest's,
the arena's and the scan ring's pictures), and one page for each module in
tools/pc/fields_3d_pages/, a scenery's own.

Writes, for each page NAME, in --out (default mods/3d-fields/textures):

  NAME.texels  256x256 16-bit PS1 texels, little-endian, what the mod puts
               in its soft-GPU bank and the game draws at 1x;
  NAME.png     the same page at 1024x1024, what the renderers sample above
               1x (TexturePack_AddBankSprite).

A page's LAYOUT must match the rectangles its C header defines (PREFIX
names), which keep 2 texels inside each square here; test_fields_3d.py
checks. The same run makes the same bytes.

A page module (fields_3d_pages/NAME.py) defines NAME, PAGE (its place in the
bank, 1-15 (8-15 in the second bank); terrain.c's scenery table gives the same), HEADER and PREFIX (the
C header and its rectangles' prefix), SEED, LAYOUT (name: u, v, w, h, in
64 or 128 texel squares), MAKERS (name: function(rng, w, h) -> h x w x 3
floats) and optionally GLOWS (squares drawn semi-transparent). The painting
helpers are in fields_3d_paint.py.
"""
import argparse
import importlib
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

sys.path.insert(0, str(Path(__file__).resolve().parent))
from fields_3d_paint import SIDE, HD, fbm, make_page, mix, stones, streaks, texels  # noqa: E402,F401

NAME = "base"
PAGE = 0
HEADER = "atlas.h"
PREFIX = "ATLAS_"
GLOWS = ("glow",)
LAYOUT = {
    "grass": (0, 0, 128, 128),
    "pine": (128, 0, 128, 128),
    "bark": (0, 128, 64, 128),
    "leaves": (64, 128, 64, 64),
    "tuft": (64, 192, 64, 64),
    "rock": (128, 128, 64, 64),
    "glow": (192, 128, 64, 64),
    "paving": (128, 192, 64, 64),
    "pillar": (192, 192, 64, 64),
}
SEED = 20261211


def grass(rng, w, h):
    base = fbm(rng, w, h, 4, 4)
    image = mix((34, 78, 30), (78, 140, 52), base)
    patches = fbm(rng, w, h, 3, 3, 3)
    image *= (0.8 + 0.3 * patches)[..., None]
    blades = streaks(rng, w, h, w * 2, h // 12, max(1, w // 128))
    image += blades[..., None] * np.array([28, 40, 14], np.float32)
    return image


def pine(rng, w, h):
    """Needle sprays: drooping fans of short strokes over a dark body, each
    tier darker toward its lower edge, where the next tier shades it."""
    base = fbm(rng, w, h, 6, 3)
    image = Image.fromarray(np.clip(mix((12, 40, 30), (26, 70, 46), base), 0, 255).astype(np.uint8))
    draw = ImageDraw.Draw(image)
    unit = max(1, w // 128)
    for _ in range(w * h // (40 * unit * unit)):
        x, y = rng.uniform(0, w), rng.uniform(0, h)
        light = rng.uniform(0.0, 1.0) * (1.0 - 0.5 * y / h)
        colour = tuple(int(c) for c in np.array((24, 70, 44)) + light * np.array((34, 78, 40)))
        spread, length = rng.uniform(0.5, 1.1), rng.uniform(5, 11) * unit
        for k in range(7):
            angle = np.pi / 2 + (k - 3) / 3 * spread + rng.uniform(-0.1, 0.1)
            draw.line((x, y, x + np.cos(angle) * length, y + np.sin(angle) * length * 0.8), fill=colour, width=unit)
    out = np.asarray(image).astype(np.float32)
    v = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    return out * (1.12 - 0.45 * v ** 1.5)[..., None]


def bark(rng, w, h):
    base = fbm(rng, w, h, 8, 2)
    image = mix((58, 36, 22), (112, 76, 46), base)
    grooves = fbm(rng, w, h, 16, 1, 2)
    image *= (0.72 + 0.4 * grooves)[..., None]
    return image


def leaves(rng, w, h):
    """Broad leaves: many small rotated ovals, lighter toward the top."""
    base = fbm(rng, w, h, 4, 4)
    image = Image.fromarray(np.clip(mix((18, 46, 16), (34, 74, 26), base), 0, 255).astype(np.uint8))
    draw = ImageDraw.Draw(image)
    unit = max(1, w // 64)
    for _ in range(w * h // (18 * unit * unit)):
        x, y = rng.uniform(-4, w + 4), rng.uniform(-4, h + 4)
        rx, ry, turn = rng.uniform(3.0, 5.5) * unit, rng.uniform(1.6, 2.8) * unit, rng.uniform(0, np.pi)
        light = rng.uniform(0.15, 1.0) * (1.0 - 0.55 * y / h)
        colour = tuple(int(c) for c in np.array((40, 92, 30)) + light * np.array((70, 86, 34)))
        points = [(x + np.cos(a) * rx * np.cos(turn) - np.sin(a) * ry * np.sin(turn),
                   y + np.cos(a) * rx * np.sin(turn) + np.sin(a) * ry * np.cos(turn))
                  for a in np.linspace(0, 2 * np.pi, 10, endpoint=False)]
        draw.polygon(points, fill=colour)
    return np.asarray(image).astype(np.float32)


def tuft(rng, w, h):
    base = fbm(rng, w, h, 4, 2)
    image = mix((48, 108, 34), (110, 176, 66), base)
    blades = streaks(rng, w, h, w * 2, h // 3, max(1, w // 64))
    image += blades[..., None] * np.array([30, 40, 16], np.float32)
    v = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    image *= (1.15 - 0.55 * v)[..., None]
    return image


def rock(rng, w, h):
    base = fbm(rng, w, h, 4, 4)
    image = mix((86, 86, 92), (150, 148, 150), base)
    cracks = fbm(rng, w, h, 6, 6, 2)
    image *= np.where(np.abs(cracks - 0.5) < 0.025, 0.55, 1.0)[..., None]
    return image


def glow(rng, w, h):
    """The scan band: bright cyan along the middle row, black at the edges."""
    v = np.linspace(-1.0, 1.0, h, dtype=np.float32)[:, None]
    level = np.clip(1.0 - np.abs(v), 0.0, 1.0) ** 2 * np.ones((1, w), np.float32)
    return level[..., None] * np.array([150, 255, 255], np.float32)


def paving(rng, w, h):
    """Flagstones, three courses of two or three slabs, worn, a shade darker
    than the pillars so the board stands out on them."""
    return stones(rng, w, h, 3, [3, 2, 3], (92, 88, 82), (130, 124, 114), (40, 38, 36), max(1, w // 64))


def pillar(rng, w, h):
    """Ashlar for the pillars: four courses of two blocks, the joints
    staggered, a little darker toward the foot."""
    image = stones(rng, w, h, 4, [2], (150, 144, 132), (196, 188, 170), (70, 66, 60), max(1, w // 64))
    v = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    return image * (1.05 - 0.2 * v)[..., None]


MAKERS = {"grass": grass, "pine": pine, "bark": bark, "leaves": leaves, "tuft": tuft, "rock": rock, "glow": glow,
          "paving": paving, "pillar": pillar}


def pages():
    """Every page: this module's base page, then fields_3d_pages/*.py by
    name. Each is a module with NAME, PAGE, HEADER, PREFIX, SEED, LAYOUT,
    MAKERS and GLOWS."""
    found = [sys.modules[__name__]]
    folder = Path(__file__).resolve().parent / "fields_3d_pages"
    for path in sorted(folder.glob("*.py")):
        if path.name.startswith("_"):
            continue
        module = importlib.import_module(f"fields_3d_pages.{path.stem}")
        if not hasattr(module, "GLOWS"):
            module.GLOWS = ()
        found.append(module)
    return found


def make(module):
    """A page's PNG pixels (RGB uint8) and texels."""
    picture = make_page(module.LAYOUT, module.MAKERS, module.SEED)
    return picture, texels(picture, module.LAYOUT, module.GLOWS)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--out", type=Path, default=Path("mods/3d-fields/textures"))
    parser.add_argument("--page", action="append", help="only this page (by NAME); again for more")
    options = parser.parse_args(argv)
    options.out.mkdir(parents=True, exist_ok=True)
    for module in pages():
        if options.page and module.NAME not in options.page:
            continue
        picture, words = make(module)
        (options.out / f"{module.NAME}.texels").write_bytes(words.tobytes())
        Image.fromarray(picture, "RGB").save(options.out / f"{module.NAME}.png", optimize=True)
        print(f"fields_3d_atlas: {options.out}/{module.NAME}.texels and {module.NAME}.png")


if __name__ == "__main__":
    main()
