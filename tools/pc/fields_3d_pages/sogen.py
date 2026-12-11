"""The Sogen's atlas page (sogen.h, sogen.c): sunny meadow grass for the
ground, the same grass strewn with wild flowers for some of its tiles, a
smaller-scale copy for the far tiles, and the pictures of the hills, the tall
grass, the flower clumps and the lone trees. All procedural."""
import numpy as np
from PIL import Image, ImageDraw

from fields_3d_paint import HD, fbm, mix, streaks

NAME = "sogen"
PAGE = 3
HEADER = "sogen.h"
PREFIX = "SOGEN_TEX_"
SEED = 40411
LAYOUT = {
    "meadow": (0, 0, 128, 128),
    "flowers": (128, 0, 128, 128),
    "far": (0, 128, 64, 64),
    "hill": (64, 128, 64, 64),
    "tall": (128, 128, 64, 64),
    "bloom": (192, 128, 64, 64),
    "crown": (0, 192, 64, 64),
    "bark": (64, 192, 64, 64),
    "far_hill": (128, 192, 64, 64),
    "stone": (192, 192, 64, 64),
}

# Wild flowers: white daisies, buttercups, cornflowers, poppies, clover.
PETALS = [(236, 236, 226), (250, 214, 64), (112, 122, 228), (226, 62, 48), (204, 120, 200)]
GRASS_SEED = 7101   # the meadow's own sequence, so the flowered tiles match the plain ones
INSET = 2 * HD      # the 2 texels the header's rectangles keep inside their squares, in pixels


def _wrap(tile, w, h):
    """A w x h square of `tile` (a picture that repeats) starting INSET
    pixels in: the part its rectangle shows is then one whole repeat, and the
    ground tiles meet without a seam."""
    ys = (np.arange(h) - INSET) % tile.shape[0]
    xs = (np.arange(w) - INSET) % tile.shape[1]
    return tile[ys][:, xs]


def _meadow(w, h):
    """Green-gold grass, tileable: drier golden patches, short light blades
    and a few dark ones between them."""
    rng = np.random.default_rng(GRASS_SEED)
    base = fbm(rng, w, h, 4, 4)
    image = mix((88, 128, 42), (150, 176, 70), base)
    dry = np.clip((fbm(rng, w, h, 2, 2, 3) - 0.45) * 3.0, 0.0, 1.0)
    image = image * (1.0 - 0.45 * dry[..., None]) + mix((150, 150, 60), (196, 180, 92), base) * (0.45 * dry[..., None])
    unit = HD
    dark = streaks(rng, w, h, w * 3 // 2, h // 14, unit)
    image *= (1.0 - 0.28 * dark)[..., None]
    light = streaks(rng, w, h, w * 2, h // 12, unit)
    image += light[..., None] * np.array([46, 48, 16], np.float32)
    return image


def _scatter(image, rng, count, size, unit):
    """Small flowers drawn into `image` (float, h x w x 3): a disc of petals
    with a lighter heart, in clumps of the same colour."""
    h, w = image.shape[:2]
    picture = Image.fromarray(np.clip(image, 0, 255).astype(np.uint8))
    draw = ImageDraw.Draw(picture)
    for _ in range(count):
        colour = np.array(PETALS[rng.integers(0, len(PETALS))], np.float32)
        cx, cy = rng.uniform(0, w), rng.uniform(0, h)
        for _ in range(rng.integers(3, 8)):
            x, y = cx + rng.normal(0, size * 2.2), cy + rng.normal(0, size * 1.6)
            r = rng.uniform(0.7, 1.15) * size
            tone = tuple(int(c) for c in np.clip(colour * rng.uniform(0.85, 1.05), 0, 255))
            for dx in (-w, 0, w):     # wrapped, so the picture still tiles
                for dy in (-h, 0, h):
                    draw.ellipse((x + dx - r, y + dy - r * 0.8, x + dx + r, y + dy + r * 0.8), fill=tone)
                    if r > 1.5 * unit:
                        heart = tuple(int(c) for c in np.clip(colour * 0.4 + np.array([150, 130, 20]), 0, 255))
                        draw.ellipse((x + dx - r * 0.35, y + dy - r * 0.3, x + dx + r * 0.35, y + dy + r * 0.3),
                                     fill=heart)
    return np.asarray(picture).astype(np.float32)


def meadow(rng, w, h):
    return _wrap(_meadow(w - 2 * INSET, h - 2 * INSET), w, h)


def flowers(rng, w, h):
    return _wrap(_scatter(_meadow(w - 2 * INSET, h - 2 * INSET), rng, 66, 1.3 * HD, HD), w, h)


def far(rng, w, h):
    """The meadow at a third of its size, three by three: the far tiles are
    three times as wide as the near ones, and their grass the same."""
    near = (w - 2 * INSET) * 31 // 15   # a near tile's repeat, as the far square's 60 texels are to its 124
    big = np.tile(_meadow(near, near), (3, 3, 1))
    picture = Image.fromarray(np.clip(big + 0.5, 0, 255).astype(np.uint8)).resize((w - 2 * INSET, h - 2 * INSET),
                                                                                    Image.BOX)
    return _wrap(np.asarray(picture).astype(np.float32), w, h)


def hill(rng, w, h):
    """A hill's slope: mottled grass, no long blades (a hill's face is wide
    and low, and stretches them), with a few flowers."""
    base = fbm(rng, w, h, 3, 3)
    image = mix((92, 132, 44), (156, 178, 72), base)
    grain = fbm(rng, w, h, 12, 12, 3)
    image *= (0.86 + 0.24 * grain)[..., None]
    unit = max(1, w // 64)
    return _scatter(image, rng, 10, 0.9 * unit, unit)


def far_hill(rng, w, h):
    """The distant hills: the same grass, flatter and a little bluer with
    the haze."""
    base = fbm(rng, w, h, 3, 2)
    image = mix((70, 112, 52), (126, 158, 78), base)
    grain = fbm(rng, w, h, 10, 10, 2)
    return image * (0.9 + 0.16 * grain)[..., None]


def tall(rng, w, h):
    """Tall grass for the clumps: long blades from a dark foot, their tops
    gold and straw where the seed heads are (a cone's top is its point)."""
    v = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None] * np.ones((1, w), np.float32)
    base = fbm(rng, w, h, 6, 2)
    image = mix((100, 124, 40), (156, 166, 66), base)
    image *= (0.8 + 0.32 * (1.0 - v))[..., None]
    unit = max(1, w // 64)
    blades = streaks(rng, w, h, w * 3, h * 2 // 3, unit)
    image += blades[..., None] * np.array([52, 52, 18], np.float32)
    gold = np.clip(1.0 - v * 1.8, 0.0, 1.0) * fbm(rng, w, h, 8, 2, 2)
    return image * (1.0 - 0.6 * gold[..., None]) + gold[..., None] * 0.6 * np.array([232, 206, 116], np.float32)


def bloom(rng, w, h):
    """A clump of wild flowers: leaves, and blossoms thick toward the top."""
    v = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    base = fbm(rng, w, h, 5, 3)
    image = mix((54, 96, 34), (104, 150, 58), base) * (0.7 + 0.4 * (1.0 - v))[..., None]
    unit = max(1, w // 64)
    image += streaks(rng, w, h, w * 2, h // 2, unit)[..., None] * np.array([30, 40, 14], np.float32)
    picture = Image.fromarray(np.clip(image, 0, 255).astype(np.uint8))
    draw = ImageDraw.Draw(picture)
    colour = PETALS
    for _ in range(26):
        tint = np.array(colour[rng.integers(0, len(colour))], np.float32)
        x, y = rng.uniform(0, w), h * rng.uniform(0.0, 1.0) ** 1.8
        r = rng.uniform(1.6, 2.6) * unit
        for dx in (-w, 0, w):
            fill = tuple(int(c) for c in tint * rng.uniform(0.85, 1.05))
            draw.ellipse((x + dx - r, y - r, x + dx + r, y + r), fill=fill)
            draw.ellipse((x + dx - r * 0.35, y - r * 0.35, x + dx + r * 0.35, y + r * 0.35), fill=(240, 210, 70))
    return np.asarray(picture).astype(np.float32)


def crown(rng, w, h):
    """A lone tree's crown in full sun: round leaves, bright toward the top,
    a warmer, lighter green than the Forest's."""
    base = fbm(rng, w, h, 4, 4)
    image = Image.fromarray(np.clip(mix((36, 70, 22), (60, 100, 30), base), 0, 255).astype(np.uint8))
    draw = ImageDraw.Draw(image)
    unit = max(1, w // 64)
    for _ in range(w * h // (14 * unit * unit)):
        x, y = rng.uniform(-4, w + 4), rng.uniform(-4, h + 4)
        r = rng.uniform(2.2, 3.8) * unit
        light = rng.uniform(0.1, 1.0) * (1.0 - 0.5 * y / h)
        colour = tuple(int(c) for c in np.array((62, 108, 30)) + light * np.array((92, 96, 30)))
        draw.ellipse((x - r, y - r * 0.8, x + r, y + r * 0.8), fill=colour)
    return np.asarray(image).astype(np.float32)


def bark(rng, w, h):
    """Grey-brown bark in long ridges."""
    base = fbm(rng, w, h, 6, 2)
    image = mix((70, 56, 42), (124, 106, 84), base)
    ridges = fbm(rng, w, h, 14, 1, 2)
    return image * (0.7 + 0.42 * ridges)[..., None]


def stone(rng, w, h):
    """A weathered boulder in the grass: pale grey with lichen."""
    base = fbm(rng, w, h, 4, 4)
    image = mix((112, 110, 100), (178, 174, 160), base)
    lichen = np.clip((fbm(rng, w, h, 6, 6, 3) - 0.55) * 4.0, 0.0, 1.0)
    image = image * (1.0 - 0.5 * lichen[..., None]) + lichen[..., None] * 0.5 * np.array([170, 168, 92], np.float32)
    cracks = fbm(rng, w, h, 5, 5, 2)
    return image * np.where(np.abs(cracks - 0.5) < 0.02, 0.6, 1.0)[..., None]


MAKERS = {"meadow": meadow, "flowers": flowers, "far": far, "hill": hill, "tall": tall, "bloom": bloom,
          "crown": crown, "bark": bark, "far_hill": far_hill, "stone": stone}
