#!/usr/bin/env python3
"""The title tune on the Next, against the original's data.

It works out the notes and their times from the patterns in the player's file,
and compares them with what the program writes to the first AY. docs/map.md has
the form of the tunes. next.py says what this needs."""
import os
import sys

from next import OUT, ROOT, run

sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
from orig import mem, word                                                  # noqa: E402

SONGS, PERIODS = 0xEA41, 0xEA05


def notes(song, ticks):
    """For each of the two voices, [(tick, AY period or 0)]."""
    at = SONGS + 7 * song
    tempo, move, out = mem(at)[0], 0, [[], []]
    voices = [{'list': word(at + 1 + 2 * i), 'left': 1, 'length': 14} for i in (0, 1)]

    def pattern(v, i):
        while True:
            a = word(v['list'])
            v['list'] += 2
            if a:
                v['at'] = a
                return
            v['list'] = word(at + 1 + 2 * i)

    for i, v in enumerate(voices):
        pattern(v, i)
    for tick in range(ticks):
        for i, v in enumerate(voices):
            v['left'] -= 1
            if v['left']:
                continue
            while True:
                c = mem(v['at'])[0]
                v['at'] += 1
                if c < 0x80:
                    out[i].append((tick, mem(PERIODS + (c + move & 255))[0] * 47 >> 3))
                    break
                if c == 0x80:
                    pattern(v, i)
                elif c == 0x81:
                    out[i].append((tick, 0))
                    break
                else:
                    n = mem(v['at'])[0]
                    v['at'] += 1
                    if c == 0x83:
                        v['length'] = tempo * n & 255
                    elif c == 0x84:
                        move = n
                    elif c != 0x82:
                        return out
            v['left'] = v['length']
    return out


def main():
    run('sound', '{ title = true, ay = true, stop = 40, seconds = 55 }', 55)
    writes = [l.split() for l in open(os.path.join(OUT, 'sound.ay'))]
    writes = [(float(t), int(c), int(r), int(v)) for t, c, r, v in writes]
    # the state of the first AY after each interrupt
    states, regs, last = [], [0] * 14, None
    for t, chip, reg, value in writes:
        if chip:
            continue
        if last is not None and t - last > 0.005:
            states.append((last, regs[:]))
        regs[reg] = value
        last = t
    first = next(t for t, r in states if r[8] or r[9])
    good = True
    for voice in (0, 1):
        mine, before = [], None
        for t, r in states:
            now = (r[2 * voice] | r[2 * voice + 1] << 8) if r[8 + voice] else 0
            if now != before and t >= first:
                mine.append(((t - first) / 0.02026, now))
            before = now
        want, before = [], None
        for tick, p in notes(0, int(mine[-1][0]) + 1)[voice]:
            if p != before:
                want.append((tick, p))
            before = p
        n = min(len(mine), len(want))
        wrong = [i for i in range(n) if mine[i][1] != want[i][1]]
        far = max(abs(mine[i][0] - want[i][0]) for i in range(n))
        ok = n > 20 and not wrong and far < 2.5
        good &= ok
        print('voice %d: %d changes, %d wrong, %.1f ticks apart at most: %s' % (voice + 1, n, len(wrong), far, 'good' if ok else 'DIFFERENT'))
    return good


if __name__ == '__main__':
    sys.exit(not main())
