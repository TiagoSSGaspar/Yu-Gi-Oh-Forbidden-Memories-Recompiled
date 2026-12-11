#!/usr/bin/env python3
"""Make the 3D Fields mod's Forest texture atlas from procedural noise (all
original pictures, nothing from the disc).

Writes, beside each other in --out (default mods/3d-fields/forest):

  atlas.texels  256x256 16-bit PS1 texels, little-endian, what the mod puts
                in its soft-GPU bank and the game draws at 1x;
  atlas.png     the same atlas at 1024x1024, what the renderers sample above
                1x (TexturePack_AddBankSprite).

LAYOUT must match the FOREST_TEX_* rectangles in mods/3d-fields/forest.h,
which keep 2 texels inside each square here (test_fields_3d.py checks).
The same run makes the same bytes.
"""
import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

SIDE = 256
HD = 4
LAYOUT = {
    "grass": (0, 0, 128, 128),
    "pine": (128, 0, 128, 128),
    "bark": (0, 128, 64, 128),
    "leaves": (64, 128, 64, 64),
    "tuft": (64, 192, 64, 64),
    "rock": (128, 128, 64, 64),
    "glow": (192, 128, 64, 64),
}
SEED = 20261211


def noise(rng, w, h, cells_x, cells_y):
    """Smooth value noise in 0..1, w x h, wrapping at its edges (a tile)."""
    grid = rng.random((cells_y, cells_x)).astype(np.float32)
    tiled = np.tile(grid, (3, 3))
    image = Image.fromarray(tiled).resize((3 * w, 3 * h), Image.BICUBIC)
    out = np.asarray(image)[h:2 * h, w:2 * w]
    return np.clip(out, 0.0, 1.0)


def fbm(rng, w, h, base_x, base_y, octaves=4):
    total = np.zeros((h, w), np.float32)
    weight, amount = 1.0, 0.0
    for octave in range(octaves):
        total += weight * noise(rng, w, h, base_x << octave, base_y << octave)
        amount += weight
        weight *= 0.5
    return total / amount


def mix(low, high, t):
    low, high = np.array(low, np.float32), np.array(high, np.float32)
    return low + (high - low) * t[..., None]


def streaks(rng, w, h, count, length, width, vertical=True):
    """Short light strokes: a mask in 0..1."""
    mask = np.zeros((h, w), np.float32)
    for _ in range(count):
        x, y = rng.integers(0, w), rng.integers(0, h)
        n = rng.integers(length // 2, length + 1)
        lean = rng.uniform(-0.35, 0.35)
        for i in range(n):
            px = int(x + (lean * i if vertical else i)) % w
            py = int(y + (i if vertical else lean * i)) % h
            for d in range(width):
                mask[py, (px + d) % w] = max(mask[py, (px + d) % w], 1.0 - i / n * 0.6)
    return mask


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


MAKERS = {"grass": grass, "pine": pine, "bark": bark, "leaves": leaves, "tuft": tuft, "rock": rock, "glow": glow}


def make_atlas():
    """The atlas at HD x SIDE, RGB uint8."""
    rng = np.random.default_rng(SEED)
    big = np.full((SIDE * HD, SIDE * HD, 3), 12, np.float32)
    for name, (u, v, w, h) in LAYOUT.items():
        big[v * HD:(v + h) * HD, u * HD:(u + w) * HD] = MAKERS[name](rng, w * HD, h * HD)
    return np.clip(big + 0.5, 0, 255).astype(np.uint8)


def texels(atlas):
    """Box-filtered to SIDE x SIDE and packed as PS1 texels: opaque ones are
    never 0 (transparent); the glow's have bit 15 set, so a semi-transparent
    polygon blends them (its black, 0x8000, adds nothing)."""
    small = atlas.reshape(SIDE, HD, SIDE, HD, 3).astype(np.float32).mean(axis=(1, 3))
    rgb = np.clip(small + 0.5, 0, 255).astype(np.uint16) >> 3
    words = rgb[..., 0] | (rgb[..., 1] << 5) | (rgb[..., 2] << 10)
    words[words == 0] = 0x0421
    u, v, w, h = LAYOUT["glow"]
    region = rgb[v:v + h, u:u + w]
    words[v:v + h, u:u + w] = 0x8000 | region[..., 0] | (region[..., 1] << 5) | (region[..., 2] << 10)
    return words.astype("<u2")


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--out", type=Path, default=Path("mods/3d-fields/forest"))
    options = parser.parse_args(argv)
    options.out.mkdir(parents=True, exist_ok=True)
    atlas = make_atlas()
    (options.out / "atlas.texels").write_bytes(texels(atlas).tobytes())
    Image.fromarray(atlas, "RGB").save(options.out / "atlas.png", optimize=True)
    print(f"fields_3d_atlas: {options.out}/atlas.texels and atlas.png")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
