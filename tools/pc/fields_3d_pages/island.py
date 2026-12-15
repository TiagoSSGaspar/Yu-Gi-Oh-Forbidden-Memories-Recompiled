"""The Duelist Kingdom island's atlas page (island.h, island.c): a day sky
that goes round the view, the sea by day for the near tiles and a paler,
smaller copy for the far ones, the beach, the grass, the rocks and the trees'
leaves, and the stone, the roofs and the dark openings of Pegasus's castle
(island_castle_mesh.c draws with those last four where this LAYOUT puts
them). All procedural."""
import numpy as np
from PIL import Image, ImageDraw

from fields_3d_paint import HD, fbm, mix, stones

NAME = "island"
PAGE = 8
HEADER = "island.h"
PREFIX = "ISLAND_TEX_"
SEED = 61215
LAYOUT = {
    "sky": (0, 0, 128, 128),
    "wall": (128, 0, 64, 64),
    "roof": (192, 0, 64, 64),
    "sea": (0, 128, 128, 128),
    "far": (128, 64, 64, 64),
    "grass": (192, 64, 64, 64),
    "sand": (128, 128, 64, 64),
    "rock": (192, 128, 64, 64),
    "dark": (128, 192, 64, 64),
    "leaves": (192, 192, 64, 64),
}
WATER_SEED = 61216   # the water's own sequence, so the far tiles match the near ones
CLOUD_SEED = 61217   # the clouds' own sequence, so changing them leaves the page's other squares as they are
ROWS = 8             # wave crests down a near tile
INSET = 2 * HD       # the 2 texels the header's rectangles keep inside their squares, in pixels
SKY_REPEAT = 120     # texels across before the sky repeats: island.c gives each segment a quarter of
                     # its rectangle's 124 texels, 30, so four segments go once across
HAZE = (196, 222, 240)   # the sky's lowest band, the haze over the far sea


def _wrap(tile, w, h):
    """A w x h square of `tile` (a picture that repeats) starting INSET
    pixels in: the part its rectangle shows is then whole repeats, and
    neighbouring tiles meet without a seam."""
    ys = (np.arange(h) - INSET) % tile.shape[0]
    xs = (np.arange(w) - INSET) % tile.shape[1]
    return tile[ys][:, xs]


def sky(rng, w, h):
    """Day sky: deep blue at the top to a pale haze at the bottom, where it
    meets the far sea; small clouds in the lower part, which is all a duel's
    camera sees (island.c's SKY_LOW_ROW down), the ring stretching them flat.
    It repeats across every SKY_REPEAT texels, so the segments of the sky's
    ring meet without a seam."""
    across = SKY_REPEAT * HD
    y = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    image = mix((52, 112, 196), HAZE, np.broadcast_to(y ** 1.6, (h, across)))
    clouds = fbm(np.random.default_rng(CLOUD_SEED), across, h, 8, 6, 4)
    band = np.exp(-((y - 0.7) / 0.18) ** 2)
    amount = np.clip((clouds - 0.42) * 2.4, 0.0, 1.0) * band
    image = image * (1.0 - amount[..., None]) + amount[..., None] * np.array([248, 250, 255], np.float32)
    return image[:, (np.arange(w) - INSET) % across]   # repeating across only: the sky's top is not its bottom


def wall(rng, w, h):
    """The castle's walls: pale dressed stone in courses, the joints
    staggered."""
    return stones(rng, w, h, 6, [3, 2], (196, 190, 178), (236, 232, 222), (148, 142, 132), max(1, w // 64))


def roof(rng, w, h):
    """The castle's roofs: rows of rounded teal tiles, each row's lower edge
    in shadow, the joints staggered."""
    base = fbm(rng, w, h, 4, 4)
    image = mix((28, 92, 108), (58, 140, 156), base)
    y = np.arange(h, dtype=np.float32)[:, None] / h
    x = np.arange(w, dtype=np.float32)[None, :] / w
    rows, per_row = 6, 5
    row = np.floor(y * rows)
    within = y * rows - row
    tile = (x * per_row + 0.5 * (row % 2)) % 1.0
    rounded = within - 0.35 * (1.0 - (2.0 * tile - 1.0) ** 2)   # the tile's lower edge curves down in its middle
    shadow = np.clip((rounded - 0.55) / 0.4, 0.0, 1.0)
    image *= (1.0 - 0.45 * shadow)[..., None]
    joints = np.minimum(tile, 1.0 - tile) < 0.03
    return image * np.where(joints, 0.7, 1.0)[..., None]


def _water(w, h):
    """The sea by day, tileable: turquoise with rows of wave crests,
    wobbling and broken into lengths, each with a darker trough before it,
    and a few glints."""
    rng = np.random.default_rng(WATER_SEED)
    base = fbm(rng, w, h, 3, 3)
    image = mix((22, 102, 150), (38, 146, 180), base)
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
    image *= (1.0 - 0.22 * trough)[..., None]
    image = image * (1.0 - crest[..., None]) + crest[..., None] * np.array([120, 200, 222], np.float32)
    lap = np.exp(-((f - 0.44) / 0.03) ** 2) * strong * (lengths > 0.62)
    image = image * (1.0 - 0.8 * lap[..., None]) + 0.8 * lap[..., None] * np.array([214, 242, 248], np.float32)
    glints = (rng.uniform(0.0, 1.0, (h, w)) < 0.0015) & (base > 0.5)
    image[glints] = np.array([236, 250, 255], np.float32)
    return image


def sea(rng, w, h):
    return _wrap(_water(w - 2 * INSET, h - 2 * INSET), w, h)


def far(rng, w, h):
    """The sea at a third of its size, three by three (the far tiles are
    three times as wide as the near ones, and their waves the same), a
    little paler: the haze island.c adds toward the sky starts from it."""
    near = (w - 2 * INSET) * 31 // 15   # a near tile's repeat, as the far square's 60 texels are to its 124
    big = np.tile(_water(near, near), (3, 3, 1))
    picture = Image.fromarray(np.clip(big + 0.5, 0, 255).astype(np.uint8)).resize((w - 2 * INSET, h - 2 * INSET),
                                                                                    Image.BOX)
    small = np.asarray(picture).astype(np.float32)
    return _wrap(small * 0.8 + 0.2 * np.array(HAZE, np.float32), w, h)


def grass(rng, w, h):
    """Sunny grass: patches of lighter and darker green, blades."""
    base = fbm(rng, w, h, 4, 4)
    image = mix((58, 118, 42), (104, 166, 64), base)
    patches = fbm(rng, w, h, 3, 3, 3)
    image *= (0.84 + 0.26 * patches)[..., None]
    grain = fbm(rng, w, h, 16, 16, 2)
    return image * (0.9 + 0.18 * grain)[..., None]


def sand(rng, w, h):
    """The beach: pale sand with ripples, darker and wet at the top, the
    water's edge (island.c lays the beach's outer edge along the picture's
    top)."""
    v = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    base = fbm(rng, w, h, 4, 4)
    image = mix((206, 186, 140), (240, 226, 184), base)
    ripples = np.sin(2 * np.pi * (v * 7 + 0.5 * fbm(rng, w, h, 3, 3, 2))) * 0.5 + 0.5
    image *= (0.93 + 0.08 * ripples)[..., None]
    return image * (1.0 - 0.28 * np.clip(0.3 - v, 0.0, 0.3) / 0.3)[..., None]


def rock(rng, w, h):
    """Grey-brown rock for the shore's rocks and the castle's crag (and, in
    shadow, the trees' trunks): weathered, cracked."""
    base = fbm(rng, w, h, 4, 4)
    image = mix((104, 96, 86), (164, 154, 138), base)
    cracks = fbm(rng, w, h, 6, 6, 2)
    image *= np.where(np.abs(cracks - 0.5) < 0.018, 0.74, 1.0)[..., None]
    grain = fbm(rng, w, h, 14, 14, 2)
    return image * (0.9 + 0.16 * grain)[..., None]


def dark(rng, w, h):
    """The castle's gate and windows: nearly black."""
    return mix((14, 14, 20), (30, 28, 36), fbm(rng, w, h, 4, 4, 2))


def leaves(rng, w, h):
    """A tree's crown: many small rotated leaves in sunny greens, lighter
    toward the top."""
    base = fbm(rng, w, h, 4, 4)
    image = Image.fromarray(np.clip(mix((24, 62, 22), (44, 94, 32), base), 0, 255).astype(np.uint8))
    draw = ImageDraw.Draw(image)
    unit = max(1, w // 64)
    for _ in range(w * h // (18 * unit * unit)):
        x, y = rng.uniform(-4, w + 4), rng.uniform(-4, h + 4)
        rx, ry, turn = rng.uniform(3.0, 5.5) * unit, rng.uniform(1.6, 2.8) * unit, rng.uniform(0, np.pi)
        light = rng.uniform(0.15, 1.0) * (1.0 - 0.5 * y / h)
        colour = tuple(int(c) for c in np.array((50, 108, 36)) + light * np.array((74, 90, 36)))
        points = [(x + np.cos(a) * rx * np.cos(turn) - np.sin(a) * ry * np.sin(turn),
                   y + np.cos(a) * rx * np.sin(turn) + np.sin(a) * ry * np.cos(turn))
                  for a in np.linspace(0, 2 * np.pi, 10, endpoint=False)]
        draw.polygon(points, fill=colour)
    return np.asarray(image).astype(np.float32)


MAKERS = {"sky": sky, "wall": wall, "roof": roof, "sea": sea, "far": far, "grass": grass, "sand": sand,
          "rock": rock, "dark": dark, "leaves": leaves}
