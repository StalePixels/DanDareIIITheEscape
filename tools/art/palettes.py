#!/usr/bin/env python3
"""Writes gfx/palettes/*.nxp from colours.py. Bit 7 of the second byte puts a colour in front of everything."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from colours import TILE_GROUPS, THING_GROUPS, flat, layer2     # noqa: E402
import space                                                    # noqa: E402

OUT = os.path.join(HERE, '..', '..', 'gfx', 'palettes')


def write(name, colours):
    b = bytearray()
    for c, front in colours:
        r, g, u = map(int, c)
        b += bytes([r << 5 | g << 2 | u >> 1, u & 1 | front << 7])
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, name + '.nxp'), 'wb') as f:
        f.write(b)


game = layer2(space.palette())
write('tiles', [(c, False) for c in flat(TILE_GROUPS)])
write('things', [(c, False) for c in flat(THING_GROUPS)])
write('space', game)
write('loading', [(c, False) for c, _ in game])

# The panel shows pictures of things on Layer 2: the entry there for each entry of the things.
ramps = [i for i in range(8, 104)] + [0]


def near(c):
    return min(ramps, key=lambda i: sum(w * (int(game[i][0][k]) - int(c[k])) ** 2 for k, w in enumerate((3, 4, 2))))


table = [near(c) for c in flat(THING_GROUPS)]
with open(os.path.join(HERE, '..', '..', 'src', 'flow', 'thing_colours.h'), 'w') as f:
    f.write('/* Written by tools/art/palettes.py. For each colour of a thing, the nearest on Layer 2. */\n'
            'static const uint8_t thing_colours_body[256] = {\n')
    for n in range(0, 256, 16):
        f.write('    ' + ', '.join('%d' % v for v in table[n:n + 16]) + ',\n')
    f.write('};\n')
