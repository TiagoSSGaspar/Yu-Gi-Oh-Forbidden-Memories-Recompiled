"""The Mountain's atlas page (mods/3d-fields/mountain.h): grey-brown scree
for the ground, fractured rock for the peaks, rock under snow higher up and
snow on the summits, granite boulders, and snow-dusted pines with their
bark. All procedural (fields_3d_paint.py)."""
import numpy as np
from PIL import Image, ImageDraw

from fields_3d_paint import fbm, mix, streaks

NAME = "mountain"
PAGE = 2
HEADER = "mountain.h"
PREFIX = "MOUNTAIN_TEX_"
SEED = 20261213
LAYOUT = {
    "scree": (0, 0, 128, 128),
    "cliff": (128, 0, 128, 128),
    "snowrock": (0, 128, 128, 128),
    "snow": (128, 128, 64, 64),
    "granite": (192, 128, 64, 64),
    "pine": (128, 192, 64, 64),
    "bark": (192, 192, 64, 64),
}


def wrapped(draw, w, h, shape, box, **style):
    """Draws `shape` ("ellipse" or "polygon") at its place and again a
    picture's width or height over, so what runs off one edge comes back on
    the other: the picture tiles."""
    for ox in (-w, 0, w):
        for oy in (-h, 0, h):
            if shape == "ellipse":
                x0, y0, x1, y1 = box
                draw.ellipse((x0 + ox, y0 + oy, x1 + ox, y1 + oy), **style)
            else:
                draw.polygon([(x + ox, y + oy) for x, y in box], **style)


def facets(rng, w, h, count, stretch):
    """Tileable Voronoi cells, `stretch` times taller than wide: for every
    pixel its cell's number, the pixel's place within the cell (-1 at its
    top to 1 at its foot, about) and how near the cell's edge it is (0 on
    the edge)."""
    points = rng.uniform(0.0, 1.0, (count, 2)) * np.array([w, h], np.float32)
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    first = np.full((h, w), 1e9, np.float32)
    second = np.full((h, w), 1e9, np.float32)
    owner = np.zeros((h, w), int)
    rise = np.zeros((h, w), np.float32)
    for n, (px, py) in enumerate(points):
        for ox in (-w, 0, w):
            for oy in (-h, 0, h):
                dy = (yy - (py + oy)) / stretch
                d = np.hypot(xx - (px + ox), dy)
                nearer = d < first
                second = np.where(nearer, first, np.minimum(second, d))
                first = np.where(nearer, d, first)
                owner = np.where(nearer, n, owner)
                rise = np.where(nearer, dy, rise)
    size = np.sqrt(w * h / count) / 2
    return owner, np.clip(rise / size, -1.5, 1.5), second - first


def rocky(rng, w, h, low, high, count):
    """Fractured rock: flat facets, tall and narrow, each its own tone and
    lit from above, dark cracks between them."""
    owner, rise, edge = facets(rng, w, h, count, 2.4)
    tone = rng.uniform(0.0, 1.0, count)[owner]
    image = mix(low, high, tone)
    image *= (1.08 - 0.16 * (rise + 1.5) / 3.0)[..., None]
    image *= (0.78 + 0.34 * fbm(rng, w, h, 12, 12, 3))[..., None]
    image *= (0.86 + 0.2 * fbm(rng, w, h, 3, 3, 2))[..., None]
    crack = max(1.0, w / 200)
    image *= np.clip(0.45 + edge / (crack * 2.2), 0.45, 1.0)[..., None]
    return image, rise, edge


def scree(rng, w, h):
    """Gravel and broken stones, grey and brown, each with its shadow."""
    base = fbm(rng, w, h, 6, 6)
    grit = fbm(rng, w, h, 40, 40, 2)
    ground = mix((90, 80, 68), (136, 120, 100), base) * (0.84 + 0.24 * grit)[..., None]
    image = Image.fromarray(np.clip(ground, 0, 255).astype(np.uint8))
    draw = ImageDraw.Draw(image)
    unit = max(1, w // 128)
    for _ in range(w * h // (70 * unit * unit)):
        x, y = rng.uniform(0, w), rng.uniform(0, h)
        size = rng.uniform(1.0, 3.6) * unit
        corners = rng.integers(4, 7)
        turn = rng.uniform(0, 2 * np.pi)
        shape = [(x + np.cos(turn + 2 * np.pi * k / corners) * size * rng.uniform(0.6, 1.2),
                  y + np.sin(turn + 2 * np.pi * k / corners) * size * rng.uniform(0.5, 0.9)) for k in range(corners)]
        tone = rng.uniform(0.0, 1.0)
        grey = np.array((100, 96, 92)) + tone * np.array((80, 76, 70))
        if rng.uniform() < 0.25:
            grey = grey * np.array((1.06, 0.97, 0.88))
        shadow = [(px + unit * 0.7, py + unit * 0.7) for px, py in shape]
        wrapped(draw, w, h, "polygon", shadow, fill=(50, 46, 42))
        wrapped(draw, w, h, "polygon", shape, fill=tuple(int(c) for c in grey))
    return np.asarray(image).astype(np.float32)


def cliff(rng, w, h):
    image, _, _ = rocky(rng, w, h, (92, 80, 70), (164, 148, 128), 44)
    v = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    return image * (1.06 - 0.16 * v)[..., None]


def snowrock(rng, w, h):
    """Rock high up: snow lying on the top of each facet and in the cracks'
    shelter, more of it toward the top of the picture."""
    image, rise, edge = rocky(rng, w, h, (82, 82, 88), (148, 146, 148), 44)
    v = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    lying = fbm(rng, w, h, 6, 6, 3)
    cover = 0.5 * lying + 0.6 * (1.0 - v) + 0.25 * np.clip(-rise, 0.0, 1.0) - 0.62
    amount = np.clip(cover * 7.0, 0.0, 1.0)
    snow = mix((196, 206, 222), (240, 244, 250), fbm(rng, w, h, 4, 4, 2))
    return image * (1.0 - amount[..., None]) + snow * amount[..., None]


def snow(rng, w, h):
    """Wind-packed snow, blue in its hollows."""
    base = fbm(rng, w, h, 4, 4)
    image = mix((194, 204, 222), (246, 248, 252), base)
    drift = fbm(rng, w, h, 2, 8, 3)
    return image * (0.94 + 0.08 * drift)[..., None]


def granite(rng, w, h):
    base = fbm(rng, w, h, 4, 4)
    image = mix((104, 102, 102), (164, 160, 156), base)
    speck = rng.uniform(0.0, 1.0, (h, w))
    image *= np.where(speck < 0.06, 0.62, np.where(speck > 0.95, 1.22, 1.0))[..., None]
    v = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    return image * (1.08 - 0.2 * v)[..., None]


def pine(rng, w, h):
    """Mountain pine: drooping fans of dark blue-green needles, a few frosted
    near the top."""
    base = fbm(rng, w, h, 5, 3)
    image = Image.fromarray(np.clip(mix((10, 30, 26), (22, 52, 42), base), 0, 255).astype(np.uint8))
    draw = ImageDraw.Draw(image)
    unit = max(1, w // 64)
    for _ in range(w * h // (30 * unit * unit)):
        x, y = rng.uniform(0, w), rng.uniform(0, h)
        light = rng.uniform(0.0, 1.0)
        colour = tuple(int(c) for c in np.array((18, 48, 40)) + light * np.array((26, 50, 36)))
        if rng.uniform() < 0.12 * (1.0 - y / h):   # frost on the upper sprays
            colour = tuple(int(c) for c in np.array((150, 170, 170)) + light * np.array((50, 46, 44)))
        spread, length = rng.uniform(0.5, 1.0), rng.uniform(3, 6) * unit
        for k in range(5):
            angle = np.pi / 2 + (k - 2) / 2 * spread
            draw.line((x, y, x + np.cos(angle) * length, y + np.sin(angle) * length * 0.8), fill=colour, width=unit)
    out = np.asarray(image).astype(np.float32)
    v = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    return out * (1.1 - 0.4 * v ** 1.5)[..., None]


def bark(rng, w, h):
    grain = fbm(rng, w, h, 12, 2, 3)
    image = mix((44, 30, 22), (96, 70, 50), grain)
    splits = streaks(rng, w, h, w // 3, h, max(1, w // 64))
    return image * (1.0 - 0.35 * splits)[..., None]


MAKERS = {"scree": scree, "cliff": cliff, "snowrock": snowrock, "snow": snow, "granite": granite, "pine": pine,
          "bark": bark}
