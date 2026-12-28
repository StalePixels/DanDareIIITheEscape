"""From the original's one bit pictures to tones.

tones(bits) gives each pixel a tone from 0 to 1. Dither patterns become the
shade that they stand for, and lines and solid areas stay sharp. light() makes
solid areas round, with the light from the top left.
"""


class Bits:
    def __init__(self, data, width_bytes, height):
        self.w, self.h = width_bytes * 8, height
        self.b = [[data[y * width_bytes + (x >> 3)] >> (7 - (x & 7)) & 1 for x in range(self.w)] for y in range(height)]

    def at(self, x, y):
        x, y = min(max(x, 0), self.w - 1), min(max(y, 0), self.h - 1)
        return self.b[y][x]


NEAR = ((1, 0), (-1, 0), (0, 1), (0, -1))


def lone(bits, x, y):
    """A pixel with at most one neighbour of its own kind: a dot of a pattern."""
    v = bits.at(x, y)
    same = 0
    for dx, dy in NEAR:
        if 0 <= x + dx < bits.w and 0 <= y + dy < bits.h:
            same += bits.b[y + dy][x + dx] == v
    return same == 0


def dithered(bits):
    w, h = bits.w, bits.h
    dots = [[lone(bits, x, y) for x in range(w)] for y in range(h)]
    out = [[False] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            n = sum(dots[j][i] for j in range(max(0, y - 2), min(h, y + 3)) for i in range(max(0, x - 2), min(w, x + 3)))
            near = sum(dots[j][i] for j in range(max(0, y - 1), min(h, y + 2)) for i in range(max(0, x - 1), min(w, x + 2)))
            out[y][x] = near >= 1 and n >= 3
    return out


def tones(bits):
    w, h = bits.w, bits.h
    mask = dithered(bits)
    out = [[float(bits.b[y][x]) for x in range(w)] for y in range(h)]
    for y in range(h):
        for x in range(w):
            if not mask[y][x]:
                continue
            total = weight = 0
            for j in range(-2, 3):
                for i in range(-2, 3):
                    if 0 <= x + i < w and 0 <= y + j < h and (mask[y + j][x + i] or abs(i) + abs(j) <= 1):
                        k = (3 - abs(i)) * (3 - abs(j))
                        total += k * bits.b[y + j][x + i]
                        weight += k
            out[y][x] = total / weight
    # once more, so that thin patterns leave no dots
    again = [r[:] for r in out]
    for y in range(h):
        for x in range(w):
            if mask[y][x]:
                near = [(i, j) for j in range(y - 1, y + 2) for i in range(x - 1, x + 2)
                        if 0 <= i < w and 0 <= j < h and mask[j][i]]
                again[y][x] = sum(out[j][i] for i, j in near) / len(near)
    return again, mask


def light(bits, tone, mask, strength=0.18):
    """Lighter at the top left edges of solid areas, darker at the others."""
    w, h = bits.w, bits.h
    out = [r[:] for r in tone]
    for y in range(h):
        for x in range(w):
            if mask[y][x] or not bits.b[y][x]:
                continue
            up = bits.at(x, y - 1) + bits.at(x - 1, y)
            down = bits.at(x, y + 1) + bits.at(x + 1, y)
            out[y][x] = 0.80 + strength * ((up < 2) - (down < 2))
    return out
