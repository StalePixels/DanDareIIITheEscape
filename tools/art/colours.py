"""The colours of the program: ramps from dark to light, and the palettes made from them.

A colour is three digits 0 to 7, red, green and blue, as the Next has them.
Index 227 is transparent on Layer 2. The tilemap and the sprites have 16 groups
of 16 colours, and entry 3 of each group is transparent.
"""

RAMPS = {
    'grey':    '000 111 222 333 444 555 666 777'.split(),
    'steel':   '001 112 223 334 445 556 667 777'.split(),
    'cyan':    '001 012 023 034 145 256 467 677'.split(),
    'blue':    '001 002 003 004 015 026 147 367'.split(),
    'navy':    '001 001 002 012 013 113 224 335'.split(),
    'magenta': '101 201 302 413 514 625 736 757'.split(),
    'violet':  '001 102 203 314 425 536 647 757'.split(),
    'red':     '100 200 300 410 510 610 730 752'.split(),
    'crimson': '100 200 300 400 500 611 722 744'.split(),
    'orange':  '100 210 310 420 530 640 750 763'.split(),
    'yellow':  '110 210 320 430 540 650 760 773'.split(),
    'green':   '010 010 020 030 140 251 361 673'.split(),
    'leaf':    '010 010 020 130 140 250 361 573'.split(),
    'skin':    '100 210 310 421 532 643 754 765'.split(),
    'glow':    '640 750 760 771 773 775 777 777'.split(),
    'ice':     '146 156 267 377 477 577 677 777'.split(),
    'white':   '111 222 333 444 555 666 777 777'.split(),
    'hair':    '100 200 210 310 410 520 630 741'.split(),
}
TRANSPARENT = 227


def rgb(c):
    return tuple(int(d) * 255 // 7 for d in c)


def ramp(name, n):
    """n colours of a ramp, from its second darkest to its lightest."""
    r = RAMPS[name]
    if n == 1:
        return [r[5]]
    return [r[1 + round(i * 6 / (n - 1))] for i in range(n)]


def group(*parts):
    """15 colours at most: ('steel', 6), ... or single colours. Entry 3 stays free."""
    out = ['000']
    for p in parts:
        out += ramp(*p) if isinstance(p, tuple) else [p]
    seen = []
    for c in out:
        if c not in seen:
            seen.append(c)
    if len(seen) > 15:
        raise SystemExit('%d colours in a group: %s' % (len(seen), parts))
    seen += ['000'] * (15 - len(seen))
    return seen[:3] + ['707'] + seen[3:]


# The tilemap: one group for each kind of tile.
TILE_GROUPS = [
    group('100', '200', '300', '400', '510', ('green', 4), ('steel', 5)),              # 0 the red hull and its edges
    group(('navy', 4), ('steel', 6), ('cyan', 4)),                  # 1 the blue hull, columns, pipes
    group(('blue', 4), ('red', 4), ('steel', 3), '240', '750', '770'),  # 2 lamps
    group(('yellow', 5), ('magenta', 5), '777', '555', '333'),      # 3 yellow corners
    group(('steel', 7), ('cyan', 7)),                               # 4 chrome
    group(('steel', 4), ('cyan', 4), '430', '761', '774', '140', '361', '610'),  # 5 chrome with lights
    group(('steel', 4), ('blue', 4), ('magenta', 3), '540', '770', '432'),  # 6 the pad's foot
    group(('yellow', 7), ('leaf', 7)),                              # 7 the domes
    group(('steel', 6), '300', '610', '744', '030', '251', '673'),  # 8 levers
    group(('steel', 4), ('yellow', 5), ('leaf', 4)),                # 9 the terminal
    group('001', '013', '024', '135', '302', '514', '736', '640', '761', '774', '777', '246'),  # 10 the beam
    group('761', '750', '640', '630', '621', '512', '413', '313', '213', '113', '013', '012', '002', '001'),  # 11 the dusk
] + [group() for _ in range(4)]

THING_GROUPS = [
    group(('red', 6), '640', '650', '760', '771', '773', '775', '777'),     # 0 fire
    group(('crimson', 4), ('yellow', 4), ('magenta', 3), '030', '251', '777'),  # 1 bear and warrior
    group(('steel', 5), ('yellow', 3), ('cyan', 3), '300', '610', '625'),  # 2 machines
    group(('yellow', 6), ('leaf', 5), '777', '510'),                 # 3 yellow and green
    group(('magenta', 4), ('blue', 4), '777', '444', '540', '760', '130', '250'),                # 4 the bird's head
    group(('green', 4), ('magenta', 5), ('yellow', 4)),              # 5 the bird's body
    group(('blue', 6), '146', '256', '267', '377', '577', '777'),                          # 6 plasma
    group(('leaf', 5), ('cyan', 4), ('yellow', 3), '777', '555'),    # 7 worm and tap
    group(('leaf', 7), ('crimson', 4), '777', '555'),                # 8 frogs
    group(('leaf', 5), '430', '650', '773', ('skin', 3), '610', '777', '555'),  # 9 the player
    group('300', '610', '740', '770', '777'),                        # 10 sparks, hot
    group('013', '035', '257', '577', '777'),                        # 11 sparks, cold
    group('302', '514', '725', '361', '774'),                        # 12 sparks, others
    group('777', '772', '750', '620', '410', '222', '333', '444'),   # 13 the jet
    group('200', '300', '400', '510', '622', '744', '223', '445', '667', '777', '023', '145', '256', '467'),                      # 14 the tube
    group(('green', 5), ('skin', 3), ('yellow', 3), '777', '555'),   # 15 the flyer in the tunnel
]


def flat(groups):
    return [c for g in groups for c in g]


# Layer 2 in the game: 0 black, then ramps for the panel and the icons, text, and space.
L2_RAMPS = ['steel', 'cyan', 'blue', 'magenta', 'yellow', 'red', 'green', 'crimson', 'leaf', 'skin', 'orange', 'grey']
L2_FIRST = {name: 8 + 8 * i for i, name in enumerate(L2_RAMPS)}         # 8 to 103
TEXT_FIRST = 104            # 8 colours of 4 shades, in front of everything: 104 to 135
TEXT = [['000', '000', '000', '000'], ['257', '146', '035', '024'], ['755', '733', '710', '600'], ['757', '736', '725', '614'],
        ['573', '361', '251', '140'], ['677', '467', '256', '145'], ['775', '772', '761', '650'], ['777', '777', '666', '555']]
SPACE_FIRST, SPACE = 136, 56     # 136 to 191, set by space.py
STAR_FIRST = 192            # 4 stars of 2 shades
LAMPS = 236                 # 6 rows of 2 shades: their colours roll
SPARK = 248                 # 3 lights of the panel that blink
BOX = 200                   # behind the text, in front of everything
TUNNEL_FIRST = 208          # 16 shades of the squares


def layer2(space):
    """256 entries of (colour, in front)."""
    out = [('000', False)] * 256
    for name, first in L2_FIRST.items():
        for i, c in enumerate(RAMPS[name]):
            out[first + i] = (c, False)
    for n, shades in enumerate(TEXT):
        for i, c in enumerate(shades):
            out[TEXT_FIRST + 4 * n + i] = (c, True)
    for i, c in enumerate(space):
        out[SPACE_FIRST + i] = (c, False)
    for i, c in enumerate('223 445 334 667 335 557 555 777'.split()):
        out[STAR_FIRST + i] = (c, False)
    out[BOX] = ('001', True)
    out[BOX + 1] = ('400', True)
    for i, c in enumerate('001 002 012 013 023 024 034 035 145 146 256 257 367 467 577 777'.split()):
        out[TUNNEL_FIRST + i] = (c, False)
    for i in range(12):
        out[LAMPS + i] = ('555' if i & 1 else '333', False)
    for i in range(3):
        out[SPARK + i] = ('750', False)
    out[TRANSPARENT] = ('707', False)
    return out
