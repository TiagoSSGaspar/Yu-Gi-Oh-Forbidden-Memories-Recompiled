"""The Umi's atlas page (umi.h, umi.c): deep sea water with rows of wave
crests for the ground, a smaller-scale copy for the far tiles, and the
pictures of the sea stacks, the rocks, the foam round them and the islands'
sand, turf and pines. All procedural."""
import numpy as np
from PIL import Image, ImageDraw

from fields_3d_paint import HD, fbm, mix

NAME = "umi"
PAGE = 4
HEADER = "umi.h"
PREFIX = "UMI_TEX_"
SEED = 50512
LAYOUT = {
    "water": (0, 0, 128, 128),
    "far": (128, 0, 64, 64),
    "foam": (192, 0, 64, 64),
    "wet": (128, 64, 64, 64),
    "crag": (192, 64, 64, 64),
    "rock": (0, 128, 128, 128),
    "turf": (128, 128, 64, 64),
    "sand": (192, 128, 64, 64),
    "cliff": (128, 192, 64, 64),
    "pine": (192, 192, 64, 64),
}
WATER_SEED = 8203   # the water's own sequence, so the far tiles match the near ones
ROWS = 8            # wave crests down a near tile
INSET = 2 * HD      # the 2 texels the header's rectangles keep inside their squares, in pixels


def _wrap(tile, w, h):
    """A w x h square of `tile` (a picture that repeats) starting INSET
    pixels in: the part its rectangle shows is then one whole repeat, and the
    water's tiles meet without a seam."""
    ys = (np.arange(h) - INSET) % tile.shape[0]
    xs = (np.arange(w) - INSET) % tile.shape[1]
    return tile[ys][:, xs]


def _water(w, h):
    """Deep blue, tileable: rows of wave crests, wobbling and broken into
    lengths, each with a darker trough before it, and a few glints."""
    rng = np.random.default_rng(WATER_SEED)
    base = fbm(rng, w, h, 3, 3)
    image = mix((10, 38, 92), (26, 76, 140), base)
    y = np.arange(h, dtype=np.float32)[:, None] / h
    x = np.arange(w, dtype=np.float32)[None, :] / w
    warp = fbm(rng, w, h, 3, 3, 3)
    bend = fbm(rng, w, h, 2, 2, 2)
    phase = y * ROWS + 0.2 * np.sin(2 * np.pi * (x * 3 + bend)) + 0.9 * (warp - 0.5)
    f = phase - np.floor(phase)
    lengths = fbm(rng, w, h, 6, 6, 2)
    strong = np.clip((lengths - 0.42) * 3.5, 0.0, 1.0)
    crest = np.exp(-((f - 0.5) / 0.05) ** 2) * strong
    trough = np.exp(-((f - 0.62) / 0.08) ** 2) * strong
    image *= (1.0 - 0.32 * trough)[..., None]
    image = image * (1.0 - crest[..., None]) + crest[..., None] * np.array([96, 158, 214], np.float32)
    lap = np.exp(-((f - 0.44) / 0.03) ** 2) * strong * (lengths > 0.62)
    image = image * (1.0 - 0.8 * lap[..., None]) + 0.8 * lap[..., None] * np.array([190, 226, 246], np.float32)
    glints = (rng.uniform(0.0, 1.0, (h, w)) < 0.0015) & (base > 0.5)
    image[glints] = np.array([210, 236, 250], np.float32)
    return image


def water(rng, w, h):
    return _wrap(_water(w - 2 * INSET, h - 2 * INSET), w, h)


def far(rng, w, h):
    """The water at a third of its size, three by three: the far tiles are
    three times as wide as the near ones, and their waves the same."""
    near = (w - 2 * INSET) * 31 // 15   # a near tile's repeat, as the far square's 60 texels are to its 124
    big = np.tile(_water(near, near), (3, 3, 1))
    picture = Image.fromarray(np.clip(big + 0.5, 0, 255).astype(np.uint8)).resize((w - 2 * INSET, h - 2 * INSET),
                                                                                    Image.BOX)
    return _wrap(np.asarray(picture).astype(np.float32), w, h)


def foam(rng, w, h):
    """The surf round a rock: white froth at the top, against the rock,
    thinning into sea blue at the foot, where the ring meets the water."""
    v = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None] * np.ones((1, w), np.float32)
    froth = fbm(rng, w, h, 8, 3, 3)
    level = np.clip(1.15 - v * 1.25 + (froth - 0.5) * 0.9, 0.0, 1.0)
    image = mix((26, 76, 138), (232, 244, 250), level)
    bubbles = fbm(rng, w, h, 16, 8, 2)
    return image * np.where((np.abs(bubbles - 0.5) < 0.03) & (level > 0.4), 0.82, 1.0)[..., None]


def wet(rng, w, h):
    """A rock's foot in the surf: dark and wet, weed toward the water."""
    v = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    base = fbm(rng, w, h, 4, 4)
    image = mix((50, 52, 50), (98, 96, 86), base)
    weed = np.clip((v - 0.35) * 2.0 + (fbm(rng, w, h, 8, 3, 2) - 0.5), 0.0, 1.0)
    image = image * (1.0 - 0.7 * weed[..., None]) + 0.7 * weed[..., None] * np.array([36, 70, 46], np.float32)
    specks = rng.uniform(0.0, 1.0, (h, w)) < 0.01
    image[specks & (v < 0.6).repeat(w, axis=1)] = np.array([150, 150, 136], np.float32)
    return image * (0.72 + 0.28 * (1.0 - v))[..., None]


def crag(rng, w, h):
    """Dark basalt for the rocks breaking the surface."""
    base = fbm(rng, w, h, 4, 4)
    image = mix((54, 58, 66), (108, 108, 114), base)
    cracks = fbm(rng, w, h, 6, 6, 2)
    image *= np.where(np.abs(cracks - 0.5) < 0.02, 0.55, 1.0)[..., None]
    v = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    return image * (1.08 - 0.3 * v)[..., None]


def _strata(rng, w, h, low, high, bands, fissures):
    """Layered rock: bands of tone across, wavering, split by fissures
    running down."""
    y = np.arange(h, dtype=np.float32)[:, None] / h
    wobble = fbm(rng, w, h, 4, 2, 2)
    layer = np.sin(2 * np.pi * (y * bands + 0.6 * (wobble - 0.5))) * 0.5 + 0.5
    grain = fbm(rng, w, h, 6, 6)
    image = mix(low, high, np.clip(0.55 * layer + 0.6 * grain - 0.1, 0.0, 1.0))
    ledges = np.exp(-((((y * bands + 0.6 * (wobble - 0.5)) % 1.0) - 0.1) / 0.03) ** 2)
    image *= (1.0 - 0.35 * ledges)[..., None]
    picture = Image.fromarray(np.clip(image, 0, 255).astype(np.uint8))
    draw = ImageDraw.Draw(picture)
    unit = max(1, w // 64)
    for _ in range(fissures):
        x, top = rng.uniform(0, w), rng.uniform(-h * 0.2, h * 0.7)
        length = rng.uniform(0.25, 0.7) * h
        points = [(x, top)]
        for _ in range(6):
            x += rng.uniform(-2.5, 2.5) * unit
            top += length / 6
            points.append((x, top))
        for dx in (-w, 0, w):
            draw.line([(px + dx, py) for px, py in points], fill=(62, 54, 46), width=max(1, unit // 2))
    return np.asarray(picture).astype(np.float32)


def rock(rng, w, h):
    """A sea stack's face: pale layered sandstone, darker toward its foot."""
    image = _strata(rng, w, h, (96, 84, 70), (178, 162, 136), 5, 5)
    v = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    return image * (1.06 - 0.22 * v)[..., None]


def cliff(rng, w, h):
    """The far cliffs: the same stone in the haze, greyer."""
    image = _strata(rng, w, h, (84, 84, 84), (150, 146, 136), 4, 4)
    return image * 0.95


def turf(rng, w, h):
    """Wind-flattened grass on the tops of the stacks and the islands."""
    base = fbm(rng, w, h, 5, 5)
    image = mix((56, 92, 40), (112, 148, 62), base)
    grain = fbm(rng, w, h, 14, 14, 2)
    return image * (0.85 + 0.25 * grain)[..., None]


def sand(rng, w, h):
    """An island's beach: pale sand, ripples, darker and wet toward the
    water."""
    v = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    base = fbm(rng, w, h, 4, 4)
    image = mix((176, 156, 112), (226, 208, 160), base)
    ripples = np.sin(2 * np.pi * (v * 9 + 0.5 * fbm(rng, w, h, 3, 3, 2))) * 0.5 + 0.5
    image *= (0.92 + 0.1 * ripples)[..., None]
    return image * (1.0 - 0.3 * np.clip(v - 0.6, 0.0, 1.0) / 0.4)[..., None]


def pine(rng, w, h):
    """A windswept pine's needles: dark sprays, lighter at their tips."""
    base = fbm(rng, w, h, 5, 3)
    image = Image.fromarray(np.clip(mix((14, 40, 30), (28, 66, 44), base), 0, 255).astype(np.uint8))
    draw = ImageDraw.Draw(image)
    unit = max(1, w // 64)
    for _ in range(w * h // (30 * unit * unit)):
        x, y = rng.uniform(0, w), rng.uniform(0, h)
        light = rng.uniform(0.0, 1.0) * (1.0 - 0.5 * y / h)
        colour = tuple(int(c) for c in np.array((26, 66, 44)) + light * np.array((36, 66, 36)))
        length = rng.uniform(3, 6) * unit
        for k in range(5):
            angle = np.pi / 2 + (k - 2) * 0.35 + rng.uniform(-0.1, 0.1)
            for dx in (-w, 0, w):
                draw.line((x + dx, y, x + dx + np.cos(angle) * length, y + np.sin(angle) * length * 0.7),
                          fill=colour, width=unit)
    out = np.asarray(image).astype(np.float32)
    v = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    return out * (1.1 - 0.4 * v)[..., None]


MAKERS = {"water": water, "far": far, "foam": foam, "wet": wet, "crag": crag, "rock": rock, "turf": turf,
          "sand": sand, "cliff": cliff, "pine": pine}
