"""The packed pictures of the original: the player's frames and the panel."""
from orig import mem, word

PLAYER, PANEL, PANEL_CELLS = 0xBB00, 0xEEE3, 768


def player(frame):
    """(32 rows of 4 bytes, the same of 1 where the frame has a byte, the end address)."""
    a = word(PLAYER + 2 * frame)
    row, bits, used = -1, bytearray(128), bytearray(128)
    while True:
        v = mem(a)[0]
        if v == 0:
            return bytes(bits), bytes(used), a + 1
        n = mem(a + 1)[0]
        row += v >> 2
        at = row * 4 + (v & 3)
        bits[at:at + n] = mem(a + 2, n)
        used[at:at + n] = b'\1' * n
        a += 2 + n


def panel():
    """(768 cell numbers, the cells of 9 bytes: attribute and 8 rows, the end address)."""
    a, out = PANEL + 1, bytearray()
    mark = mem(PANEL)[0]
    while True:
        v = mem(a)[0]
        a += 1
        if v != mark:
            out.append(v)
            continue
        v = mem(a)[0]
        if v == mark:
            return bytes(out[:PANEL_CELLS]), bytes(out[PANEL_CELLS:]), a + 1
        out += bytes([v]) * mem(a + 1)[0]
        a += 2


def lines(address, ends=(0xFF,)):
    """The bytes of a print string and the address after it."""
    a = address
    while mem(a)[0] not in ends:
        a += 1
    return mem(address, a - address), a + 1
