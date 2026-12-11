"""The Wasteland's atlas page (mods/3d-fields/wasteland.h): cracked clay for
the ground near the board and dusty flats beyond, banded sandstone for the
spires and mesas, a harder dark caprock, rough boulders, bleached dead wood
and dry straw. All procedural (fields_3d_paint.py)."""
import numpy as np

from fields_3d_paint import fbm, mix, streaks

NAME = "wasteland"
PAGE = 1
HEADER = "wasteland.h"
PREFIX = "WASTELAND_TEX_"
SEED = 20261212
LAYOUT = {
    "earth": (0, 0, 128, 128),
    "strata": (128, 0, 128, 128),
    "flats": (0, 128, 128, 128),
    "rock": (128, 128, 64, 64),
    "caprock": (192, 128, 64, 64),
    "wood": (128, 192, 64, 64),
    "straw": (192, 192, 64, 64),
}


def cells(rng, w, h, count):
    """Tileable Voronoi: for every pixel the distance to the nearest of
    `count` random points and to the second nearest (the plane wrapped at
    the picture's edges), in pixels. No two points nearer than about half
    their average spacing, so no cell is a sliver."""
    spacing = 0.55 * np.sqrt(w * h / count)
    points = []
    while len(points) < count:
        p = rng.uniform(0.0, 1.0, 2) * np.array([w, h], np.float32)
        near = False
        for q in points:
            dx = abs(p[0] - q[0]); dy = abs(p[1] - q[1])
            if np.hypot(min(dx, w - dx), min(dy, h - dy)) < spacing:
                near = True
                break
        if not near:
            points.append(p)
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    first = np.full((h, w), 1e9, np.float32)
    second = np.full((h, w), 1e9, np.float32)
    for px, py in points:
        for ox in (-w, 0, w):
            for oy in (-h, 0, h):
                d = np.hypot(xx - (px + ox), yy - (py + oy))
                second = np.where(d < first, first, np.minimum(second, d))
                first = np.minimum(first, d)
    return first, second


def cracked(rng, w, h, count, low, high, crack, width):
    """Dried mud: plates of clay, each its own tone and lighter at its
    curled rim, between dark cracks `width` pixels wide."""
    first, second = cells(rng, w, h, count)
    gap = second - first
    tone = fbm(rng, w, h, 3, 3, 3)
    image = mix(low, high, tone)
    image *= (0.86 + 0.22 * fbm(rng, w, h, 16, 16, 2))[..., None]
    rim = np.clip(1.0 - (gap - width) / (width * 3.0), 0.0, 1.0)
    image *= (1.0 + 0.16 * rim)[..., None]
    edge = np.clip((gap - width * 0.5) / (width * 0.6), 0.0, 1.0)
    image = image * edge[..., None] + np.array(crack, np.float32) * (1.0 - edge)[..., None]
    return image


def earth(rng, w, h):
    return cracked(rng, w, h, 26, (140, 90, 52), (202, 146, 90), (54, 34, 22), max(2.0, w / 180))


def flats(rng, w, h):
    """The dusty flats out to the horizon: paler, the plates bigger and the
    cracks fainter, wind-blown dust across them."""
    image = cracked(rng, w, h, 12, (150, 112, 74), (196, 158, 112), (92, 64, 44), max(1.5, w / 260))
    dust = fbm(rng, w, h, 2, 6, 3)
    return image * (0.88 + 0.2 * dust)[..., None]


def strata(rng, w, h):
    """Banded sandstone: horizontal layers of rust, ochre and buff, each its
    own thickness, gently wavy, stained downward by the rain in soft
    streaks, each layer's foot a little shadowed under the one above."""
    palette = np.array([(150, 74, 44), (190, 112, 64), (206, 150, 96), (168, 92, 54), (122, 60, 40),
                        (196, 132, 84), (222, 176, 122), (142, 80, 50)], np.float32)
    thick = rng.uniform(0.4, 1.6, 17)
    edges = np.concatenate(([0.0], np.cumsum(thick) / thick.sum()))
    wobble = fbm(rng, w, h, 4, 2, 3) - 0.5
    v = (np.arange(h, dtype=np.float32)[:, None] / h + 0.025 * wobble) % 1.0
    index = np.clip(np.searchsorted(edges, v, side="right") - 1, 0, len(thick) - 1)
    order = rng.integers(0, len(palette), len(thick))
    for i in range(1, len(order)):   # no two layers alike side by side
        while order[i] == order[i - 1]:
            order[i] = rng.integers(0, len(palette))
    colours = palette[order]
    image = colours[index]
    within = (v - edges[index]) / (edges[index + 1] - edges[index])
    image *= (1.04 - 0.16 * within ** 3)[..., None]
    image *= (0.86 + 0.22 * fbm(rng, w, h, 8, 16, 3))[..., None]
    rain = fbm(rng, w, h, 24, 2, 3)
    image *= (0.78 + 0.3 * rain)[..., None]
    return image


def rock(rng, w, h):
    """Weathered sandstone boulders: mottled rust and grey-brown, pitted."""
    base = fbm(rng, w, h, 4, 4)
    image = mix((110, 76, 56), (176, 132, 98), base)
    image *= (0.8 + 0.3 * fbm(rng, w, h, 12, 12, 2))[..., None]
    pits = rng.uniform(0.0, 1.0, (h, w)) < 0.012
    image *= np.where(pits, 0.65, 1.0)[..., None]
    v = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    return image * (1.08 - 0.22 * v)[..., None]


def caprock(rng, w, h):
    """The hard dark layer a hoodoo wears as a hat: brown-black, pitted."""
    base = fbm(rng, w, h, 5, 3)
    image = mix((58, 42, 34), (104, 78, 60), base)
    pits = rng.uniform(0.0, 1.0, (h, w)) < 0.01
    image *= np.where(pits, 0.6, 1.0)[..., None]
    layer = np.abs(np.sin(np.arange(h, dtype=np.float32)[:, None] / h * np.pi * 3)) * np.ones((1, w), np.float32)
    return image * (0.9 + 0.12 * layer)[..., None]


def wood(rng, w, h):
    """Dead wood, sun-bleached: grey along the grain, dark splits."""
    grain = fbm(rng, w, h, 16, 2, 3)
    image = mix((96, 86, 78), (176, 166, 150), grain)
    splits = streaks(rng, w, h, w // 3, h, max(1, w // 64))
    return image * (1.0 - 0.4 * splits)[..., None]


def straw(rng, w, h):
    """Dry straw: pale blades over a dusty brown, lighter at the tips."""
    base = fbm(rng, w, h, 4, 2)
    image = mix((112, 84, 50), (168, 132, 78), base)
    blades = streaks(rng, w, h, w * 2, h // 2, max(1, w // 64))
    image += blades[..., None] * np.array([70, 58, 30], np.float32)
    v = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    return image * (1.12 - 0.4 * v)[..., None]


MAKERS = {"earth": earth, "strata": strata, "flats": flats, "rock": rock, "caprock": caprock, "wood": wood,
          "straw": straw}
