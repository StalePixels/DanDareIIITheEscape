#!/usr/bin/env python3
"""What the program sends to sprite memory, against the painted pictures.

    sprites.py [FILE ...]       build/test/next/NAME.sprites, from a run with `sprites` in its plan

Each visible sprite must have the pattern of a known picture, in the colours of
that picture. Things and the player come in fours, at the right distance."""
import glob
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
from items import THINGS                                                    # noqa: E402

CLEAR = 227


def tiles():
    """{128 bytes of pattern: (picture, part, group)}."""
    known = {}
    names = ['things/' + n for n in THINGS] + ['player/' + n for n in ('stand', 'fly', 'dead', 'fall')]
    for name in names:
        im = Image.open(os.path.join(ROOT, 'art', name + '.png'))
        for part in range(4):
            x, y = part % 2 * 16, part // 2 * 16
            px = im.crop((x, y, x + 16, y + 16)).tobytes()
            groups = {v >> 4 for v in px if v != CLEAR}
            if not groups:
                continue
            if len(groups) > 1:
                raise SystemExit('%s part %d has colours of two groups' % (name, part))
            b = bytes((3 if a == CLEAR else a & 15) << 4 | (3 if c == CLEAR else c & 15) for a, c in zip(px[::2], px[1::2]))
            known.setdefault(b, []).append((name, part, groups.pop()))
    return known


def main(files):
    known, bad = tiles(), 0
    for path in files:
        data = open(path, 'rb').read()
        size = 16384 + 640
        for n in range(len(data) // size):
            patterns, attributes = data[n * size:n * size + 16384], data[n * size + 16384:(n + 1) * size]
            count, seen, small = 0, {}, 0
            for s in range(128):
                x, y, look, vis, ext = attributes[5 * s:5 * s + 5]
                if not vis & 0x80:
                    continue
                count += 1
                x |= (look & 1) << 8
                at = (vis & 63) * 256 + (128 if ext & 0x40 else 0)
                group = look >> 4
                if group >= 10:
                    small += 1          # the tube, bubbles, sparks, smoke, and the flyer in the tunnel
                    continue
                hits = known.get(patterns[at:at + 128])
                if not hits:
                    print('%s %d: sprite %d at %d,%d has no known pattern' % (os.path.basename(path), n, s, x, y))
                    bad += 1
                elif group not in [h[2] for h in hits]:
                    print('%s %d: sprite %d of %s has group %d' % (os.path.basename(path), n, s, hits[0][0], group))
                    bad += 1
                else:
                    seen[hits[0][0]] = seen.get(hits[0][0], 0) + 1
            print('%s %d: %d sprites, %d small, %s' % (os.path.basename(path), n, count, small,
                                                      ', '.join('%s x%d' % i for i in sorted(seen.items()))))
    print('sprites:', 'all known' if not bad else '%d WRONG' % bad)
    return bad


if __name__ == '__main__':
    files = sys.argv[1:] or sorted(glob.glob(os.path.join(ROOT, 'build', 'test', 'next', '*.sprites')))
    sys.exit(bool(main(files) or not files))
