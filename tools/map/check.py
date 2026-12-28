#!/usr/bin/env python3
"""Decodes every item of map.json, writes what it finds to build/map/, and lists what is in no item."""
import json
import os
import sys

from PIL import Image

from orig import HERE, FILE, data, mem, word
from formats import player, panel, lines

OUT = os.path.join(HERE, '..', '..', 'build', 'map', 'items')
INK = [(0, 0, 0), (0, 0, 205), (205, 0, 0), (205, 0, 205), (0, 205, 0), (0, 205, 205), (205, 205, 0), (205, 205, 205),
       (0, 0, 0), (0, 0, 255), (255, 0, 0), (255, 0, 255), (0, 255, 0), (0, 255, 255), (255, 255, 0), (255, 255, 255)]
items = json.load(open(os.path.join(HERE, 'map.json')))
by_address = {int(i['address'], 16): i for i in items if 'address' in i}


def fail(text):
    raise SystemExit('check: ' + text)


def bytes_of(item):
    d = data()
    return b''.join(d[p['offset']:p['offset'] + p['length']] for p in item['pieces'])


def save(id, image):
    path = os.path.join(OUT, id + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    image.save(path)


def draw(bits, w, h, attributes=None, order=lambda y: y):
    im = Image.new('RGB', (w * 8, h))
    for y in range(h):
        for x in range(w):
            v, a = bits[order(y) * w + x], attributes[y // 8 * w + x] if attributes else 0x47
            for k in range(8):
                n = a & 7 if v >> (7 - k) & 1 else a >> 3 & 7
                im.putpixel((x * 8 + k, y), INK[n | (a >> 3 & 8)])
    return im


def script(start, kind):
    """Follows a script to its jump, its end or an address that was already seen."""
    seen, a = set(), start
    first, last = (0xD0EF, 0xD466)
    while a not in seen:
        if not first <= a <= last:
            fail('script 0x%04X leaves the scripts at 0x%04X' % (start, a))
        seen.add(a)
        v = mem(a)[0]
        if v == 0x80:
            a = word(a + 1)
        elif 0x82 <= v < (0x96 if kind == 'pictures' else 0xD2):
            op = min(v, 0x8C) - 0x82
            if op == 5:
                return
            if op == 4:
                script(word(a + 1), 'pictures')
            a += {0: 2, 4: 3, 6: 2}.get(op, 1)
        elif kind == 'pictures':
            if v >= 35:
                fail('script 0x%04X has picture %d' % (start, v))
            a += 1
        else:
            a += 2


def main():
    size = len(data())
    for i in items:
        for p in i['pieces']:
            if p['offset'] + p['length'] > size:
                fail(i['id'] + ' is outside the file')
        b, k = bytes_of(i), i['kind']
        if k == 'bitmap':
            n = i['width_bytes'] * (i['height'] // 8)
            a = mem(int(i['attributes'], 16), n) if 'attributes' in i else None
            save(i['id'], draw(b, i['width_bytes'], i['height'], a))
        elif k == 'screen':
            save(i['id'], draw(b, 32, 192, b[6144:], lambda y: (y & 0xC0) | (y & 7) << 3 | y >> 3 & 7))
        elif k == 'font':
            save(i['id'], draw(b, 1, i['height'] * i['count']))
        elif k == 'runs':
            bits, _, end = player(i['frame'])
            if end != int(i['address'], 16) + i['length']:
                fail(i['id'] + ' does not end at the next item')
            save(i['id'], draw(bits, 4, 32, mem(int(i['attributes'], 16), 16)))
        elif k == 'packed':
            cells, shapes, end = panel()
            if len(cells) != 768 or len(shapes) != 123 * 9 or max(cells) > 122 or end != 0xF41D:
                fail('the panel does not unpack')
            im = Image.new('RGB', (256, 192))
            for n, c in enumerate(cells):
                im.paste(draw(shapes[c * 9 + 1:c * 9 + 9], 1, 8, shapes[c * 9:c * 9 + 1]), (n % 32 * 8, n // 32 * 8))
            save(i['id'], im)
        elif k == 'text':
            path = os.path.join(OUT, i['id'] + '.txt')
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, 'w') as f:
                f.write(''.join(chr(c) if 32 <= c < 91 else '<%02X>' % c for c in b) + '\n')

    # Pointers
    for f in range(4):
        if by_address.get(word(0xBB00 + 2 * f), {}).get('kind') != 'runs':
            fail('player frame %d' % f)
    starts = set()
    for n in range(4, 56):
        t = word(0xBD00 + 4 * n)
        if not 0xCBD3 <= t < 0xCD16:
            fail('spawn %d has no template' % n)
        starts.add(t)
    for t in starts | {word(0xBD00 + 4 * n) for n in range(4)} | {0xCCBB, 0xCD08, 0xCC4C}:
        script(word(t + 4), 'pictures')
        script(word(t + 6), 'moves')
    known = set(range(0x29)) | {0x9D}
    for n in range(100):
        a, code = word(0xE135 + 3 * n), mem(0xE137 + 3 * n)[0]
        if not 0x9400 <= a < 0xA000 or not (code in known or 0x29 <= code < 0x80):
            fail('object %d' % n)
    for n in range(7):
        a = 0xC750
        for _ in range(n):
            a = lines(lines(a + 6)[1])[1]
        if mem(a + 1)[0] != n or by_address.get(word(a + 2), {}).get('kind') != 'bitmap':
            fail('weapon %d' % n)

    # What is in no item
    used = bytearray(size)
    for i in items:
        for p in i['pieces']:
            used[p['offset']:p['offset'] + p['length']] = b'\1' * p['length']
    from orig import BLOCKS, place
    where = {}
    for first, _, n in BLOCKS:
        for a in range(first, first + n):
            where[place(a, 1)[0][0]] = a
    at, holes = 0, 0
    while at < size:
        if used[at]:
            at += 1
            continue
        end = at
        while end < size and not used[end]:
            end += 1
        b = data()[at:end]
        what = 'zeros' if not any(b) else 'not zero'
        print('  in no item: %d:%d  0x%04X  %s' % (at, end - at, where.get(at, 0), what))
        holes += end - at
        at = end
    print('check: %d items, no error, %d bytes in no item' % (len(items), holes))


main()
