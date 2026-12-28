#!/usr/bin/env python3
"""Draws the space behind the world: data/space1.bin to
space3.bin, 256 x 64 each, one byte a pixel.

It joins with itself at every edge, because Layer 2 scrolls it round. Nothing
of the original is in it.
"""
import math
import os
import random
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from colours import SPACE, SPACE_FIRST, STAR_FIRST      # noqa: E402

W, H = 256, 192
HUES = 4                        # clouds: violet, blue, teal, rose
SHADES = SPACE // HUES


def palette():
    """HUES ramps of SHADES colours, all dark, so that what moves stays clear."""
    ends = [((0, 0, 0), (3, 1, 4)), ((0, 0, 0), (0.6, 1.5, 4.5)), ((0, 0, 0), (0.3, 2.6, 3.4)), ((0, 0, 0), (3.6, 1.0, 2.6))]
    out = []
    for lo, hi in ends:
        for i in range(SHADES):
            t = (i / (SHADES - 1)) ** 1.15
            out.append(''.join(str(int(lo[k] + (hi[k] - lo[k]) * t + 0.5)) for k in range(3)))
    return out


def noise(seed, cells_x, cells_y):
    r = random.Random(seed)
    g = [[r.random() for _ in range(cells_x)] for _ in range(cells_y)]

    def at(x, y):
        fx, fy = x / W * cells_x, y / H * cells_y
        ix, iy = int(fx), int(fy)
        tx, ty = fx - ix, fy - iy
        tx, ty = tx * tx * (3 - 2 * tx), ty * ty * (3 - 2 * ty)
        a, b = g[iy % cells_y], g[(iy + 1) % cells_y]
        i, j = ix % cells_x, (ix + 1) % cells_x
        return (a[i] * (1 - tx) + a[j] * tx) * (1 - ty) + (b[i] * (1 - tx) + b[j] * tx) * ty
    return at


def clouds(seed):
    octaves = [(noise(seed + n, 4 << n, 3 << n), 0.5 ** n) for n in range(5)]
    total = sum(k for _, k in octaves)
    return lambda x, y: sum(f(x, y) * k for f, k in octaves) / total


def main():
    thick, hue, warp = clouds(11), clouds(47), clouds(83)
    out = bytearray(W * H)
    order = (0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5)
    for y in range(H):
        for x in range(W):
            u, v = (x + 40 * warp(x, y)) % W, (y + 30 * warp(y * W / H, x * H / W)) % H
            t = max(0.0, (thick(u, v) - 0.41) * 3.8)
            t = min(1.0, t) * (0.75 + 0.25 * math.sin(6.2832 * x / W) * math.sin(6.2832 * y / H))
            h = min(HUES - 1, max(0, int((hue(x, y) - 0.28) * 9)))
            d = (order[(y & 3) * 4 + (x & 3)] + 0.5) / 16
            out[y * W + x] = SPACE_FIRST + h * SHADES + min(SHADES - 1, int(t * (SHADES - 1) + d * 0.9))
    r = random.Random(5)
    for n in range(150):                # far stars, that stand in the clouds
        x, y, k = r.randrange(W), r.randrange(H), r.randrange(4)
        out[y * W + x] = STAR_FIRST + 2 * (k & 1) + (n % 9 == 0)
        if n % 25 == 0:
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                out[(y + dy) % H * W + (x + dx) % W] = STAR_FIRST
    path = os.path.join(HERE, '..', '..', 'data')
    os.makedirs(path, exist_ok=True)
    for n in range(3):                  # one for each bank
        with open(os.path.join(path, 'space%d.bin' % (n + 1)), 'wb') as f:
            f.write(out[n * 16384:(n + 1) * 16384])


if __name__ == '__main__':
    main()
