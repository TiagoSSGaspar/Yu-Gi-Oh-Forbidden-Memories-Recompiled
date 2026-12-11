"""The Yami's atlas page (mods/3d-fields/yami.h): near-black purple ground
veined with violet, crystals of black and purple with bright edges and
paler points, small violet shards, gnarled dead bark and black stone. All
procedural (fields_3d_paint.py). Every square is opaque: the scenery is
drawn without blending, so the crystals' light is painted, not glowing."""
import numpy as np
from PIL import Image, ImageDraw

from fields_3d_paint import fbm, mix

NAME = "yami"
PAGE = 5
HEADER = "yami.h"
PREFIX = "YAMI_TEX_"
SEED = 20261214
LAYOUT = {
    "gloom": (0, 0, 128, 128),
    "crystal": (128, 0, 128, 128),
    "bark": (0, 128, 64, 128),
    "stone": (64, 128, 64, 64),
    "shard": (64, 192, 64, 64),
    "point": (128, 128, 64, 64),
}


def veins(rng, w, h, count, width):
    """A mask in 0..1 of thin wandering lines, tiling: random walks that
    wrap at the edges."""
    image = Image.new("L", (w, h), 0)
    draw = ImageDraw.Draw(image)
    unit = max(1, w // 128)
    for _ in range(count):
        x, y = rng.uniform(0, w), rng.uniform(0, h)
        heading = rng.uniform(0, 2 * np.pi)
        level = int(rng.uniform(120, 255))
        for _ in range(int(rng.integers(12, 30))):
            heading += rng.uniform(-0.7, 0.7)
            step = rng.uniform(3, 7) * unit
            nx, ny = x + np.cos(heading) * step, y + np.sin(heading) * step
            for ox in (-w, 0, w):
                for oy in (-h, 0, h):
                    draw.line((x + ox, y + oy, nx + ox, ny + oy), fill=level, width=max(1, int(width * unit)))
            x, y = nx % w, ny % h
            if rng.uniform() < 0.08:   # a fork
                heading += rng.choice((-1.0, 1.0)) * rng.uniform(0.6, 1.2)
    return np.asarray(image).astype(np.float32) / 255.0


def gloom(rng, w, h):
    """The ground: black-violet, mottled like smoke, threaded with faint
    violet veins."""
    base = fbm(rng, w, h, 3, 3)
    image = mix((16, 10, 24), (48, 30, 64), base)
    image *= (0.8 + 0.35 * fbm(rng, w, h, 10, 10, 3))[..., None]
    lines = veins(rng, w, h, 11, 1.0)
    soft = np.asarray(Image.fromarray((lines * 255).astype(np.uint8)).resize((w // 4, h // 4), Image.BILINEAR)
                      .resize((w, h), Image.BILINEAR)).astype(np.float32) / 255.0
    image += soft[..., None] * np.array([36, 14, 64], np.float32)
    image += lines[..., None] * np.array([54, 22, 88], np.float32)
    return image


def crystal(rng, w, h):
    """A face of a dark crystal: black-purple at its heart, bright violet
    along both edges, cloudy streaks running up it, lighter toward its top."""
    u = np.abs(np.linspace(-1.0, 1.0, w, dtype=np.float32))[None, :]
    v = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    image = mix((22, 10, 36), (70, 34, 104), fbm(rng, w, h, 3, 6, 3))
    image *= (0.75 + 0.45 * fbm(rng, w, h, 10, 2, 3))[..., None]
    edge = np.clip((u - 0.72) / 0.28, 0.0, 1.0) ** 1.5
    image = image * (1.0 - edge[..., None]) + np.array((176, 120, 230), np.float32) * edge[..., None]
    image *= (1.18 - 0.4 * v)[..., None]
    picture = Image.fromarray(np.clip(image, 0, 255).astype(np.uint8))
    draw = ImageDraw.Draw(picture)
    unit = max(1, w // 128)
    for _ in range(9):   # growth lines, running up the face
        x = rng.uniform(0.15, 0.85) * w
        lean = rng.uniform(-0.08, 0.08) * w
        y0, y1 = rng.uniform(0.0, 0.5) * h, rng.uniform(0.5, 1.0) * h
        level = rng.uniform(0.25, 0.6)
        colour = tuple(int(c * level) for c in (190, 140, 240))
        draw.line((x + lean, y0, x, y1), fill=colour, width=unit)
    return np.asarray(picture).astype(np.float32)


def point(rng, w, h):
    """A crystal's point: paler violet, brightest at the tip, edges lit."""
    u = np.abs(np.linspace(-1.0, 1.0, w, dtype=np.float32))[None, :]
    v = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    image = mix((60, 28, 96), (150, 96, 210), fbm(rng, w, h, 3, 4, 3))
    image *= (1.3 - 0.6 * v)[..., None]
    edge = np.clip((u - 0.7) / 0.3, 0.0, 1.0) ** 1.5
    return image * (1.0 - edge[..., None]) + np.array((210, 170, 250), np.float32) * edge[..., None]


def shard(rng, w, h):
    """The small shards on the mat: a brighter violet, so they read against
    it."""
    u = np.abs(np.linspace(-1.0, 1.0, w, dtype=np.float32))[None, :]
    image = mix((90, 40, 140), (170, 110, 230), fbm(rng, w, h, 3, 3, 3))
    edge = np.clip((u - 0.7) / 0.3, 0.0, 1.0)
    return image * (1.0 - edge[..., None]) + np.array((220, 190, 255), np.float32) * edge[..., None]


def bark(rng, w, h):
    """Dead bark, ash grey with a cold violet cast, its grain twisting round
    the trunk, deep dark splits along it."""
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    twist = (xx / w + 0.6 * yy / h) % 1.0
    grain = fbm(rng, w, h, 4, 8, 3)
    ridges = 0.5 + 0.5 * np.sin(2 * np.pi * (twist * 5 + 0.6 * grain))
    image = mix((44, 36, 54), (126, 112, 138), 0.55 * ridges + 0.45 * fbm(rng, w, h, 6, 6, 2))
    splits = np.abs(np.sin(2 * np.pi * (twist * 3 + 0.3 * grain))) < 0.08
    return image * np.where(splits, 0.45, 1.0)[..., None]


def stone(rng, w, h):
    """Black stone with a purple sheen and pale flecks."""
    base = fbm(rng, w, h, 4, 4)
    image = mix((20, 16, 26), (70, 56, 84), base)
    fleck = rng.uniform(0.0, 1.0, (h, w)) < 0.01
    image += np.where(fleck, 1.0, 0.0)[..., None] * np.array([70, 50, 90], np.float32)
    v = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    return image * (1.12 - 0.3 * v)[..., None]


MAKERS = {"gloom": gloom, "crystal": crystal, "bark": bark, "stone": stone, "shard": shard, "point": point}
