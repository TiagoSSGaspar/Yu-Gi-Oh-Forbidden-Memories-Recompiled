#!/usr/bin/env python3
"""Painting helpers for the 3D Fields mod's texture atlas pages
(fields_3d_atlas.py, fields_3d_pages/): tileable noise and the pieces every
page draws with, and the packing of a page into PS1 texels. Every function
takes the page's own numpy Generator, so a page is the same bytes each run.
"""
import numpy as np
from PIL import Image

SIDE = 256   # a page's side in texels
HD = 4       # its PNG's pixels to a texel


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


def stones(rng, w, h, rows, per_row, low, high, mortar, joint):
    """Dressed stones in courses: `rows` of them, each of `per_row` stones
    (a list, one count a row), a mortar line along the top and left edges
    only, so the picture tiles into whole joints. Each stone is worn darker
    toward its edges and has a crack or two."""
    base = fbm(rng, w, h, 5, 5)
    grain = fbm(rng, w, h, 14, 14, 3)
    cracks = fbm(rng, w, h, 7, 7, 2)
    image = np.zeros((h, w, 3), np.float32)
    lines = np.zeros((h, w), bool)
    edge = np.ones((h, w), np.float32)
    edges = [round(r * h / rows) for r in range(rows + 1)]
    for r in range(rows):
        y0, y1 = edges[r], edges[r + 1]
        count = per_row[r % len(per_row)]
        # cuts spread evenly with a little play, never nearer than a fifth of a stone
        step = w / count
        cuts = [round(step * (c + 1) + rng.uniform(-0.25, 0.25) * step) for c in range(count - 1)]
        shift = 0 if r % 2 == 0 else round(step / 2)
        bounds = sorted({0, w, *((c + shift) % w for c in cuts)})
        merged = [bounds[0]]
        for b in bounds[1:]:
            if b - merged[-1] < step / 5 and b != w:
                continue
            merged.append(b)
        if merged[-1] != w:
            merged[-1] = w
        for x0, x1 in zip(merged, merged[1:]):
            tone = rng.uniform(0.0, 1.0)
            colour = np.array(low, np.float32) + tone * (np.array(high, np.float32) - np.array(low, np.float32))
            image[y0:y1, x0:x1] = colour
            lines[y0:y1, x0:min(x0 + joint, x1)] = True
            yy = np.arange(y0, y1, dtype=np.float32)[:, None]
            xx = np.arange(x0, x1, dtype=np.float32)[None, :]
            near = np.minimum(np.minimum(yy - y0, y1 - 1 - yy), np.minimum(xx - x0, x1 - 1 - xx))
            edge[y0:y1, x0:x1] = np.clip(0.78 + near / (3.0 * joint + 1.0) * 0.22, 0.78, 1.0)
        lines[y0:min(y0 + joint, y1), :] = True
    image *= (0.82 + 0.3 * base)[..., None] * (0.92 + 0.12 * grain)[..., None] * edge[..., None]
    where = fbm(rng, w, h, 3, 3, 2) > 0.62   # cracks only here and there
    image *= np.where((np.abs(cracks - 0.5) < 0.008) & where, 0.62, 1.0)[..., None]
    pits = rng.uniform(0.0, 1.0, (h, w)) < 0.004
    image *= np.where(pits, 0.7, 1.0)[..., None]
    image[lines] = np.array(mortar, np.float32)
    return image


def make_page(layout, makers, seed):
    """A page at HD x SIDE, RGB uint8: each of `layout`'s squares painted by
    the maker of the same name, in the layout's order, from one Generator."""
    rng = np.random.default_rng(seed)
    big = np.full((SIDE * HD, SIDE * HD, 3), 12, np.float32)
    for name, (u, v, w, h) in layout.items():
        big[v * HD:(v + h) * HD, u * HD:(u + w) * HD] = makers[name](rng, w * HD, h * HD)
    return np.clip(big + 0.5, 0, 255).astype(np.uint8)


def texels(page, layout, glows=()):
    """Box-filtered to SIDE x SIDE and packed as PS1 texels: opaque ones are
    never 0 (transparent); those of the squares named in `glows` have bit 15
    set, so a semi-transparent polygon blends them (their black, 0x8000, adds
    nothing)."""
    small = page.reshape(SIDE, HD, SIDE, HD, 3).astype(np.float32).mean(axis=(1, 3))
    rgb = np.clip(small + 0.5, 0, 255).astype(np.uint16) >> 3
    words = rgb[..., 0] | (rgb[..., 1] << 5) | (rgb[..., 2] << 10)
    words[words == 0] = 0x0421
    for name in glows:
        u, v, w, h = layout[name]
        region = rgb[v:v + h, u:u + w]
        words[v:v + h, u:u + w] = 0x8000 | region[..., 0] | (region[..., 1] << 5) | (region[..., 2] << 10)
    return words.astype("<u2")
