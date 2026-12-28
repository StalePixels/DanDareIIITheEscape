#!/usr/bin/env python3
"""Writes data/panel.msk and data/packed.msk: the masks of the pictures that are packed in the original.

A mask is the painted picture XOR the original's pixels, 0x00 for a clear bit
and 0xFF for a set one, as tools/masks.py makes them. panel.msk has the lines 0
to 63. packed.msk has the full tube, the empty tube, and the player's 4 frames.
"""
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, '..', 'map'))
from formats import player      # noqa: E402
from paint import panel_bits    # noqa: E402


def mask(id, bits):
    pixels = Image.open(os.path.join(HERE, '..', '..', 'art', id + '.png')).tobytes()
    plain = b''.join(b'\xFF' if v >> k & 1 else b'\0' for v in bits for k in range(7, -1, -1))
    if len(pixels) != len(plain):
        raise SystemExit(id + ' has the wrong size')
    return bytes(a ^ b for a, b in zip(pixels, plain))


def write(name, data):
    with open(os.path.join(HERE, '..', '..', 'data', name), 'wb') as f:
        f.write(data)


bits, _ = panel_bits()
write('panel.msk', mask('panel/top', bits[:64 * 32]))
side = b''.join(bits[y * 32 + 28:y * 32 + 32] for y in range(64, 192))
write('packed.msk', mask('panel/tube_full', side) + mask('panel/tube_empty', side)
      + b''.join(mask('player/' + n, player(f)[0]) for f, n in enumerate(('stand', 'fly', 'dead', 'fall'))))
