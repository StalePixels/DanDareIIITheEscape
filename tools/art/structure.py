"""The walls, floors and edges, drawn from nothing: 32 x 32 tiles that join with themselves.

Each painter gives rows of colours, or None for what shows the space behind.
"""


def grid(f):
    return [[f(x, y) for x in range(32)] for y in range(32)]


# ---------------------------------------------------------------- the red hull

def pad(x, y):
    """Padded plates of 16 x 16 with a bolt in each crossing."""
    x, y = x & 15, y & 15
    if x == 0 or y == 0:
        return '000'
    if x == 1 or y == 1:
        return '510' if x + y < 12 else '300'
    if x == 15 or y == 15:
        return '100'
    if (x in (3, 4) or x in (12, 13)) and (y in (3, 4) or y in (12, 13)):
        return '500' if (x in (3, 12)) and (y in (3, 12)) else '100'
    if x == 2 or y == 2:
        return '500' if x + y < 16 else '400'
    if x == 14 or y == 14:
        return '200'
    d = x + y
    return '400' if d < 11 else '300' if d < 21 else '200'


def rib(s, depth):
    """Ribs across the edge, 8 pixels each. depth is 0 to 13."""
    s &= 7
    if s == 7:
        return '000'
    if depth in (0, 13):
        return '010' if s else '020'
    if s == 0:
        return '251'
    if s == 1:
        return '361'
    if s == 2:
        return '140' if depth < 10 else '030'
    if s == 3:
        return '030' if depth < 7 else '020'
    if s == 4:
        return '020'
    return '010'


RAIL = ['001', '777', '667', '445', '223']


def edge(d, s, x, y):
    """The colour d pixels in from the space, s pixels along."""
    if d < 5:
        return RAIL[d]
    if d < 8:
        return ('667' if d == 5 else '334') if s & 3 in (0, 1) else '000'
    if d == 8:
        return '334'
    if d == 9:
        return '000'
    if d < 24:
        return rib(s, d - 10)
    if d == 24:
        return '000'
    return pad(x, y)


def rail_dark(c):
    """The same rail on the side that the light does not reach."""
    return {'777': '556', '667': '445', '445': '334'}.get(c, c)


def floor():
    return grid(lambda x, y: edge(y, x, x, y))


def ceiling():
    return grid(lambda x, y: rail_dark(edge(31 - y, x, x, y)))


def edge_left():
    return grid(lambda x, y: edge(31 - x, y, x, y))


def edge_right():
    return grid(lambda x, y: edge(x, y, x, y))


def edge_both():
    def f(x, y):
        d = min(x, 31 - x)
        if d < 9:
            c = edge(d, y, x, y)
            return c if x < 16 else rail_dark(c)
        if d == 9:
            return '000'
        return rib(y, x - 9)
    return grid(f)


# ---------------------------------------------------------------- the blue hull

def brace(x, y):
    """Crossed girders on dark plates, with a hub in the middle of each 32 x 32."""
    cx, cy = x - 15.5, y - 15.5
    r = cx * cx + cy * cy
    if r < 6:
        return '335' if cx + cy < 0 else '224'
    if r < 16:
        return '224' if cx + cy < 0 else '012'
    if r < 24:
        return '000'
    best = '001'
    for d, lit in ((cx - cy, 1), (cx + cy, 0)):
        k = abs(d)
        if k < 3.6:
            side = d if lit else -d
            if k > 2.6:
                return '000' if side < 0 else '000'
            if side < -1:
                return '113'
            if side < 1:
                return '224' if lit else '113'
            return '113' if lit else '012'
    if x in (0, 31) or y in (0, 31):
        return '000'
    # plates between the girders, with a seam and rivets
    if abs(cx) > abs(cy):
        k = abs(cx)
    else:
        k = abs(cy)
    if 12.4 < k < 13.4:
        return '012'
    if k > 13.4:
        return '012' if (x + y) & 7 == 0 else best
    return '002' if k > 10 else best


def wall_blue():
    return grid(brace)


# ---------------------------------------------------------------- the dusk

DUSK = '774 761 761 750 750 640 640 630 630 621 621 512 512 512 413 413 413 313 313 313 213 213 213 113 113 113 013 013 012 012 002 001'.split()


def sunset():
    def f(x, y):
        # long flat waves, the same at both ends of the tile
        wave = [0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, -1, -1, -1, -1, -1, -1, -1, 0, 0, 0, 0, 0, 0][x]
        y = min(31, max(0, y + (wave if 4 < y < 28 else 0)))
        return DUSK[y] if DUSK[y] != '774' else '761'
    return grid(f)


PAINTERS = {
    'wall_red': (0, lambda: grid(pad)), 'floor': (0, floor), 'ceiling': (0, ceiling), 'edge_left': (0, edge_left),
    'edge_right': (0, edge_right), 'edge_both': (0, edge_both), 'wall_blue': (1, wall_blue), 'sunset': (11, sunset),
}
