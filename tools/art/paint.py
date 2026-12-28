#!/usr/bin/env python3
"""Paints art/tiles, art/things, art/menu and art/glyphs from the shapes in the player's file.

The shapes are read at run time, and nothing of them is in this program. What
is here is the colour and the light of each picture.
"""
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'map'))
from orig import mem                                                    # noqa: E402
from formats import player, panel                                              # noqa: E402
from items import TILES, THINGS                                         # noqa: E402
from colours import RAMPS, TILE_GROUPS, THING_GROUPS, TRANSPARENT, LAMPS, SPARK, rgb, flat, layer2, L2_FIRST   # noqa: E402
from shade import Bits, tones, light                                    # noqa: E402

ART = os.path.join(HERE, '..', '..', 'art')
SPECTRUM = ['black', 'blue', 'red', 'magenta', 'green', 'cyan', 'yellow', 'white']
USUAL = {'blue': 'blue', 'red': 'crimson', 'magenta': 'magenta', 'green': 'leaf', 'cyan': 'cyan', 'yellow': 'yellow', 'white': 'steel'}

# ---------------------------------------------------------------- one picture


def sample(name, t):
    """The colour of a ramp at tone t, as numbers 0 to 7."""
    r = RAMPS[name]
    p = max(0.0, min(1.0, t)) * (len(r) - 1)
    i = min(int(p), len(r) - 2)
    a, b = r[i], r[i + 1]
    return tuple(int(a[k]) + (int(b[k]) - int(a[k])) * (p - i) for k in range(3))


def nearest(colour, group):
    best = None
    for i, c in (group.items() if isinstance(group, dict) else enumerate(group)):
        if i == 3:
            continue
        d = sum(w * (int(c[k]) - colour[k]) ** 2 for k, w in enumerate((3, 4, 2)))
        if best is None or d < best[0]:
            best = (d, i)
    return best[1]


def outside(bits, attributes):
    """The black pixels that join the edge of the picture. A cell with a coloured paper has none."""
    edges = 'tblr'
    w, h = bits.w, bits.h
    todo = [(x, y) for x in range(w) for y in ([0] * ('t' in edges) + [h - 1] * ('b' in edges))]
    todo += [(x, y) for y in range(h) for x in ([0] * ('l' in edges) + [w - 1] * ('r' in edges))]
    seen = set()
    while todo:
        x, y = todo.pop()
        if (x, y) in seen or not (0 <= x < w and 0 <= y < h) \
                or (attributes[y // 8 * (w // 8) + x // 8] or 0x47) >> (0 if bits.b[y][x] else 3) & 7:
            continue
        seen.add((x, y))
        todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return seen


def paint(data, wb, h, attributes, group, first, ramps=None, solid=False, cell_ramps=None, gain=1.0, clear=None, body=None):
    """Rows of palette indexes. first is the index of the group's entry 0."""
    ramps = {**USUAL, **(ramps or {})}
    bits = Bits(data, wb, h)
    tone, mask = tones(bits)
    tone = light(bits, tone, mask)
    gone = set() if solid else {q for q in outside(bits, attributes) if not (body and body(*q))}
    out = []
    for y in range(h):
        row = []
        for x in range(wb * 8):
            if (x, y) in gone or (clear and clear(x, y)):
                row.append(TRANSPARENT)
                continue
            a = attributes[y // 8 * wb + x // 8] or 0x47
            ink, paper = SPECTRUM[a & 7], SPECTRUM[a >> 3 & 7]
            names = (cell_ramps or {}).get((x // 8, y // 8), {})
            ink_ramp, paper_ramp = [names.get(c, ramps.get(c)) for c in (ink, paper)]
            t = tone[y][x] * gain
            if not a & 0x40:
                t *= 0.82
            if paper == 'black' and ink != 'black':
                c = sample(ink_ramp, t) if t > 0 else (0, 0, 0)
            else:
                lo = sample(paper_ramp, 0.66 if a & 0x40 else 0.52) if paper_ramp else (0, 0, 0)
                hi = sample(ink_ramp, 0.80 if a & 0x40 else 0.64) if ink_ramp else (0, 0, 0)
                t = max(0.0, min(1.0, tone[y][x])) if mask[y][x] else float(bits.b[y][x])
                c = tuple(lo[k] + (hi[k] - lo[k]) * t for k in range(3))
            row.append(first + nearest(c, group))
        out.append(row)
    return out


def save(id, rows, palette):
    im = Image.new('P', (len(rows[0]), len(rows)))
    im.putpalette([v for c in palette for v in rgb(c)])
    im.putdata([v for r in rows for v in r])
    path = os.path.join(ART, id + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)


# ---------------------------------------------------------------- the tiles

TILE = {}           # name: (group, options)
for names, g, o in (
        ('space', 0, {}),
        ('beam_v', 10, {}),
        ('lamp_top lamp_bottom', 2, dict(ramps={'yellow': 'yellow'})),
        ('cap_down cap_up hoop_left', 4, {}),
        ('pad_left pad_mid_left pad_mid_right pad_right pipe_a', 4, {}),
        ('hoop_right console_low ship_a ship_b', 5, {}),
        ('pad_base_left pad_base_right', 6, {}),
        ('plant_a post_right_a post_right_b plant_b plant_c plant_d post_left', 7, {}),
        ('lever_left lever_right', 8, {}),
        ('computer', 9, {}),
        ('node_yellow', 3, dict(solid=True, ramps={'white': 'white'})),
        ('node_grey', 4, dict(solid=True)),
        ('pipes_low column', 1, dict(solid=True, ramps={'blue': 'navy'})),
        ('pipes_top', 1, dict(ramps={'blue': 'navy'}))):
    for n in names.split():
        TILE[n] = (g, o)


def tiles():
    import structure
    palette = flat(TILE_GROUPS)
    for n, name in enumerate(TILES):
        data, attributes = mem(0x6280 + 128 * n, 128), mem(0x77F0 + 16 * n, 16)
        if name == 'space':
            rows = [[TRANSPARENT] * 32] * 32
        elif name in structure.PAINTERS:
            g, painter = structure.PAINTERS[name]
            rows = [[TRANSPARENT if c is None else g * 16 + nearest(tuple(map(int, c)) if isinstance(c, str) else c, TILE_GROUPS[g])
                     for c in r] for r in painter()]
        else:
            g, o = TILE[name]
            rows = paint(data, 4, 32, attributes, TILE_GROUPS[g], g * 16, **o)
        save('tiles/' + name, rows, palette)


# ---------------------------------------------------------------- the things

THING = {}
for names, g, o in (
        ('battery', 0, dict(ramps={'red': 'red', 'white': 'glow'}, body=lambda x, y: x > 8 and y > 8)),
        ('blast1 blast2 blast3 blast4 fire_right fire_left', 0, dict(ramps={'red': 'red', 'white': 'glow'})),
        ('bear warrior', 1, {}),
        ('wheel rifle nuke mouth1 mouth2', 2, {}),
        ('fuel flame_right flame_left dome1 dome2', 3, {}),
        ('bird_beak1 bird_top1 bird_top2', 4, dict(ramps={'white': 'white'})),
        ('bird_claw bird_neck bird_leg1 bird_leg2 shot', 5, {}),
        ('plasma_right plasma_left', 6, dict(ramps={'white': 'ice'})),
        ('worm1 worm2 tap', 7, dict(ramps={'white': 'white'})),
        ('frog1 frog2 frog3', 8, dict(ramps={'white': 'white'}))):
    for n in names.split():
        THING[n] = (g, o)


def things():
    palette = flat(THING_GROUPS)
    for n, name in enumerate(THINGS):
        g, o = THING[name]
        rows = paint(mem(0xA600 + 128 * n, 128), 4, 32, mem(0xB800 + 16 * n, 16), THING_GROUPS[g], g * 16, **o)
        save('things/' + name, rows, palette)


def figure():
    palette = flat(THING_GROUPS)
    for f, name in enumerate(('stand', 'fly', 'dead', 'fall')):
        bits, used, _ = player(f)
        rows = paint(bits, 4, 32, mem(0xE34A + 16 * f, 16), THING_GROUPS[9], 9 * 16, ramps={'magenta': 'skin', 'red': 'red', 'white': 'white'})
        save('player/' + name, rows, palette)


# ---------------------------------------------------------------- panel and menu

LAYER2 = {first + i: c for name, first in L2_FIRST.items() for i, c in enumerate(RAMPS[name])}


def menu():
    from space import palette
    colours = [c for c, _ in layer2(palette())]
    for n, name in enumerate('keyboard kempston interface2 cursor protek redefine'.split()):
        rows = paint(mem(0xFDFB + 72 * n, 72), 3, 24, mem(0xFC1B + 9 * n, 9), {**LAYER2, 0: '000'}, 0, solid=True)
        save('menu/' + name, rows, colours)


def panel_bits():
    cells, shapes, _ = panel()
    bits = bytes(shapes[cells[y // 8 * 32 + x] * 9 + 1 + (y & 7)] for y in range(192) for x in range(32))
    return bits, bytes(shapes[c * 9] for c in cells)


def panel_picture():
    from space import palette
    bits, attributes = panel_bits()
    colours = [c for c, _ in layer2(palette())]
    rows = paint(bits[:64 * 32], 32, 64, attributes[:256], {**LAYER2, 0: '000'}, 0, solid=True)
    for column in (8, 23):              # the bars that roll through colours
        for y in range(8, 56):
            for x in range(column * 8, column * 8 + 8):
                if bits[y * 32 + column] >> (7 - (x & 7)) & 1:
                    rows[y][x] = LAMPS + (y // 8 - 1) * 2 + (y & 1)
    for n, (x, y) in enumerate(((10, 5), (10, 7), (21, 7))):
        for j in range(8):
            for i in range(8):
                if bits[(y * 8 + j) * 32 + x] >> (7 - i) & 1:
                    rows[y * 8 + j][x * 8 + i] = SPARK + n
    save('panel/top', rows, colours)
    # the tube, full and empty, for sprites
    side = b''.join(bits[y * 32 + 28:y * 32 + 32] for y in range(64, 192))
    for name, tube in (('tube_full', None), ('tube_empty', (0x47, 0x07))):
        a = bytearray(b''.join(attributes[y * 32 + 28:y * 32 + 32] for y in range(8, 24)))
        if tube:
            for y in range(15):
                a[y * 4 + 2], a[y * 4 + 3] = tube
        rows = paint(side, 4, 128, a, THING_GROUPS[14], 14 * 16, solid=True, ramps={'cyan': 'cyan'})
        save('panel/' + name, rows, flat(THING_GROUPS))


def loading():
    from space import palette
    raw = mem(0x4000, 6912)
    bits = b''.join(raw[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2:][:32] for y in range(192))
    attributes = bytearray(raw[6144:])
    for n in range(768):                # his collar has one white
        if n % 32 >= 20 and (attributes[n] & 7 == 7 or attributes[n] & 0x38 == 0x38):
            attributes[n] |= 0x40
    colours = [c for c, _ in layer2(palette())]
    cells = {}
    for y in range(24):
        for x in range(32):
            if x >= 20 and not (y > 17 and x < 23):     # the man: hair, skin and lips
                cells[x, y] = {'yellow': 'skin', 'red': 'hair' if y < 11 else 'crimson', 'white': 'white'}
            elif x < 8 and y < 8:               # his enemy
                cells[x, y] = {'green': 'leaf', 'yellow': 'yellow', 'cyan': 'cyan'}
            else:
                cells[x, y] = {'white': 'white', 'red': 'red', 'green': 'leaf'}
    rows = paint(bits, 32, 192, attributes, {**LAYER2, 0: '000'}, 0, cell_ramps=cells)
    back = b''.join(open(os.path.join(HERE, '..', '..', 'data', 'space%d.bin' % n), 'rb').read() for n in (1, 2, 3))
    for y in range(192):
        for x in range(256):
            if rows[y][x] == TRANSPARENT:
                rows[y][x] = back[y * 256 + x]
    # the light on his face, from the left
    skin = L2_FIRST['skin']
    for y in range(192):
        for x in range(160, 256):
            if skin + 4 <= rows[y][x] <= skin + 6:
                d = ((x - 192) / 44) ** 2 + ((y - 82) / 66) ** 2
                rows[y][x] = skin + (6 if d < 0.55 else 5 if d < 1.05 else 4 if d < 1.7 else 3)
    save('loading/screen', rows, colours)


if __name__ == '__main__':
    loading()
    menu()
    panel_picture()
    tiles()
    things()
    figure()
