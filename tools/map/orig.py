"""The memory of the running game, from the player's file, with the place of each byte.

mem(address, n) gives bytes, place(address, n) the pieces in the file as (offset, length).
Addresses are those of the 48K Spectrum when the game starts at 0xEE00.
"""
import os

NAME = 'Dan Dare III - The Escape.dsk'
HERE = os.path.dirname(os.path.abspath(__file__))
FILE = os.path.join(HERE, '..', '..', 'original', NAME)
TRACK1, TRACK, HEAD, SECTOR = 0x1400, 6400, 256, 6144

# address, offset in the joined tracks 1 to 9, length
BLOCKS = [(0x4000, 0x0000, 0x1B00), (0x61A8, 0x1B00, 0x5E58), (0xC000, 0x7A00, 0x4000)]
GAP = (0x7958, 0x7A00)          # zeros between the two blocks of the game
END = 0xBA00                    # after the game, the disk has only the filler 0xE5

_data = None


def data():
    global _data
    if _data is None:
        with open(FILE, 'rb') as f:
            _data = f.read()
    return _data


def offset(joined):
    """The offset in the file of a byte of the joined tracks."""
    return TRACK1 + joined // SECTOR * TRACK + HEAD + joined % SECTOR


def joined(address):
    for first, at, size in BLOCKS:
        if first <= address < first + size:
            return at + address - first
    raise ValueError('0x%04X is not in the file' % address)


def pieces(at, n):
    out = []
    while n:
        take = min(n, SECTOR - at % SECTOR)
        out.append((offset(at), take))
        at, n = at + take, n - take
    return out


def place(address, n):
    out = []
    while n:
        at = joined(address)
        first, start, size = next(b for b in BLOCKS if b[0] <= address < b[0] + b[2])
        take = min(n, first + size - address)
        for o, l in pieces(at, take):
            if out and sum(out[-1]) == o:
                out[-1] = (out[-1][0], out[-1][1] + l)
            else:
                out.append((o, l))
        address, n = address + take, n - take
    return out


def mem(address, n=1):
    d = data()
    return b''.join(d[o:o + l] for o, l in place(address, n))


def word(address):
    m = mem(address, 2)
    return m[0] | m[1] << 8
