#!/usr/bin/env python3
"""Plays scenes on the Next and checks what the program says about itself.

    scenes.py [NAME ...]        play play60 pad level shop end death items tour boss door worst missing

Pictures are in build/test/next/NAME/latest/snap. See next.py for what it needs."""
import os
import re
import sys
from concurrent.futures import ThreadPoolExecutor

import sprites
from next import OUT, run

LINE = re.compile(r'^([\d.]+) pass (\d+) clock (\d+) at (\d+),(\d+) pose (\d+) dying (\d+) energy (\d+) fuel (\d+),(\d+) ammo (\d+) '
                  r'weapon (\d+) power (\d+) score (\d+) lives (\d+) made (\d+) late (\d+) sprites (\d+) sent (\d+) '
                  r'pods (\d+) nukes (\d+) level (\d+)')
NAMES = 'time pass clock x y pose dying energy tens units ammo weapon power score lives made late sprites sent pods nukes level'.split()

# 22 things, 75 sparks and 16 puffs in view, which is all that the rules can have
def crowd():
    p, end = [], 14
    def poke(name, offset, value):
        p.append('{0.5,"%s",%d,%d,%d}' % (name, offset, value, end))
    x, y = 40, 150
    poke('px', 0, x), poke('py', 0, y), poke('energy', 0, 6), poke('safe', 0, 100), poke('fuel_tens', 0, 64), poke('boom_time', 0, 20)
    pictures = (0xD109, 0xD10D, 0xD11C, 0xD120, 0xD124, 0xD138, 0xD13C, 0xD14C)
    for i in range(22):
        a = pictures[i % 8]
        thing = (x + 4 + i % 6 * 4, y + 9 + i // 6 * 4, 1, 0, 0, 0, a & 255, a >> 8, 0x54, 0xD3, 0, 100, 255, 1, 0, 0)
        for o, v in enumerate(thing):
            poke('things', 16 * i + o, v)
    for i in range(75):
        for o, v in enumerate((2 + i % 25, 80 + i * 7 % 100, 0, 253, i % 8)):
            poke('sparks', 5 * i + o, v)
    for i in range(16):
        for o, v in enumerate((x + 3 + i, y + 10 + i % 8, 0x12)):
            poke('puffs', 3 * i + o, v)
    return ',\n'.join(p)


def thing(t, picture, item):
    """An item where the player stands at the start of a game: X 0, Y 10."""
    values = (15, 24, 0x11, 0, 0, 0, picture & 255, picture >> 8, 0x54, 0xD3, 0, 0, item, 1, 0, 0)
    return ','.join('{%s,"things",%d,%d}' % (t, o, v) for o, v in enumerate(values))


PLACES = [(16, 50), (26, 10), (100, 12), (150, 20), (210, 10), (150, 92), (16, 140), (100, 140), (216, 120), (160, 170),
          (60, 86), (30, 84), (190, 24), (56, 166), (110, 100), (130, 175)]

# seconds to run, seconds of play, keys, changes, pictures
SCENES = {
    'play': (45, 20, '{1,4,"p"},{4,6,"q"},{5,8,"p"},{8,8.7,"m"},{10,10.2,"m"},{11,14,"o"},{12,13,"q"},{15,19,"p"}', '',
             '0.5,1.5,2.5,4.5,6.5,8.6,9,11.5,13,16,17,19'),
    'pad': (60, 34, '{1.5,1.8,"a"}', '{1,"px",0,32},{1,"py",0,42},{1,"weapon",0,5},{1,"pad_now",0,49},{2,"energy",0,6,30},{2,"lives",0,4,30}',
            '1.3,5,8,12,16,20,24,28,32'),
    'shop': (68, 44, '{1.5,1.8,"a"},{12,12.2,"2"},{23,23.2,"1"},{27,27.2,"3"},{31,31.2,"4"},{35,35.2,"6"}',
             '{1,"px",0,60},{1,"py",0,14},{1,"ammo",0,20}', '1.3,3,6,10,14,20,23.5,27.5,31.5,38'),
    'death': (45, 20, '{4,5,"p"},{4,4.6,"q"},{15,15.2,"m"}',
              '{1,"energy",0,18},{1,"damage",0,12},{6,"energy",0,20},{6,"damage",0,9},{6,"lives",0,1}', '1.2,2,3,5,6.6,8,10,12,14,18'),
    'tour': (58, 33, '{0.2,0.3,"m"}', '{0.1,"safe",0,200,33},{0.1,"energy",0,6,33},' + ','.join(
        '{%d,"px",0,%d},{%d,"py",0,%d}' % (2 * i + 1, x, 2 * i + 1, y) for i, (x, y) in enumerate(PLACES)),
        ','.join('%.1f' % (2 * i + 1.6) for i in range(16))),
    'boss': (45, 20, '{1.2,4.5,"p"},{3,3.8,"m"},{4.2,5,"m"},{5.4,6.2,"m"},{6.6,7.4,"m"},{7.8,8.6,"m"},{9,9.8,"m"},{10.2,11,"m"},{11.4,12.2,"m"}',
             '{1,"px",0,48},{1,"py",0,10},{1,"energy",0,6,20}', '1.5,2.5,3.5,4,5.2,6.4,7,8,8.8,10,11.2,12.4,13,14,16'),
    'door': (40, 12, '{1.5,1.8,"a"},{6,6.3,"a"}', '{1,"px",0,68},{1,"py",0,110}', '1.3,2.2,4.5,6.6,10'),
    'end': (68, 44, '{1.5,1.8,"a"},{12,12.2,"5"},{34,34.2,"m"},{38,38.2,"m"}', '{1,"px",0,60},{1,"py",0,14},{1,"pods",0,50}',
            '1.3,3,11,14,17,20,24,30,36,42'),
    'level': (60, 34, '{1.5,1.8,"a"}', '{1,"px",0,32},{1,"py",0,42},{1,"weapon_on",6,1},{1,"weapon",0,6},{1,"level",0,49},{2,"energy",0,6,30},{2,"lives",0,4,30}',
              '1.3,8,24,28,32'),
    'items': (45, 20, '{12,12.3,"m"}', ','.join([thing(1, 0xD124, 2), thing(5, 0xD11C, 1), thing(8, 0xD120, 3),
                                                 '{11,"weapon_on",3,1},{11,"weapon",0,3},{11,"nukes",0,1}', '{0.5,"energy",0,6,19}']),
              '1.5,3,5.6,8.4,10,11.5,12.2,12.35,12.6,15'),
    'worst': (40, 14, '{2,9,"p"}', crowd(), '3,5,8'),
}


def case(name):
    if name == 'missing':
        log, folder = run(name, '{ stop = 1, seconds = 20 }', 16, original=False, more='snap 14\n')
        return not [l for l in log if ' pass ' in l], 'missing: with no original on the card it asks the server: see its picture'
    seconds, stop, keys, pokes, snaps = SCENES[name.replace('60', '')]      # play60: the same at 60 Hz
    log, folder = run(name, '{ play = true, hz60 = %s, parts = true, stop = %d, keys = {%s}, pokes = {%s}, snaps = {%s}, sprites = {%s},\n'
                      ' watch = {"pods", "nukes", "level"} }'
                      % ('true' if '60' in name else 'false', stop, keys, pokes, snaps, snaps), seconds)
    passes = [dict(zip(NAMES, map(float, m.groups()))) for m in map(LINE.match, log) if m]
    if not passes:
        return False, name + ': no pass'
    bad, a, b = [], passes[0], passes[-1]
    made, late = b['made'] - a['made'], b['late'] - a['late']
    most = max(p['sprites'] for p in passes)
    # the time of a pass, where nothing stops the play: 3 or 4 frames, 0.0765 s on average
    steps = [q['time'] - p['time'] for p, q in zip(passes, passes[1:])]
    steps = [t for t in steps if 0.055 < t < 0.09]
    middle = sum(steps) / len(steps)
    if name not in ('pad', 'level') and not 0.0755 < middle < 0.0775:      # a turn of the tunnel is shorter
        bad.append('a pass takes %.4f s, not 0.0765' % middle)
    if late > made * 0.02 + 8:
        bad.append('too many late pictures')
    last = lambda n: int(b[n])
    if name.startswith('play') and not any(p['x'] > 12 for p in passes):
        bad.append('the player did not move')
    if name == 'pad' and (last('x'), last('y')) != (34, 42) and (last('x'), last('y')) != (14, 82):
        bad.append('he is not at the other pad, but at %d,%d' % (b['x'], b['y']))
    if name == 'shop' and (last('power'), last('ammo')) != (20000 - 1000 - 150 - 100, 99):
        bad.append('power %d, ammo %d after the shop' % (b['power'], b['ammo']))
    if name == 'death' and not (min(p['lives'] for p in passes) <= 1 and last('lives') == 4):
        bad.append('no life lost, or no new game')
    if name == 'level' and (last('x'), last('y')) != (14, 82):
        bad.append('he is not at the pad of level 1, but at %d,%d' % (b['x'], b['y']))
    if name == 'items' and (last('pods'), last('score'), last('ammo'), last('nukes'), last('level')) != (10, 50, 99, 0, 49):
        bad.append('pods %d, score %d, ammo %d, nukes %d, level %d' % tuple(b[n] for n in ('pods', 'score', 'ammo', 'nukes', 'level')))
    if name == 'end' and not (max(p['pods'] for p in passes) == 50 and last('pods') == 0):
        bad.append('no new game after the end')
    if name == 'worst' and most < 120:
        bad.append('only %d sprites' % most)
    if sprites.main([os.path.join(OUT, name + '.sprites')]):
        bad.append('sprites that are not the painted pictures')
    parts = [l[5:] for l in log if l.startswith('part view 5') or l.startswith('part view 6') or l.startswith('part rules 2')]
    return not bad, '%s: %d passes of %.4f s, %d pictures, %d late, %d sprites at most. %s\n    %s' % (
        name, len(passes), middle, made, late, most, '; '.join(bad) or 'good', ' | '.join(parts))


if __name__ == '__main__':
    good = True
    with ThreadPoolExecutor(2) as pool:
        for ok, text in pool.map(case, sys.argv[1:] or list(SCENES) + ['play60', 'missing']):
            print(text, flush=True)
            good &= ok
    sys.exit(not good)
