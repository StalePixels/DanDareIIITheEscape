#!/usr/bin/env python3
"""Writes gfx/pictures.json from tools/map/map.json, and stops when they disagree."""
import json
import os

from orig import HERE, pieces, place

FIRST = 0x6000                          # the region has 0x6000 to 0xFFFF, page by page
PAGE = {'original': 48, 'tiles': 53, 'things': 59, 'menu': 64}

items = json.load(open(os.path.join(HERE, 'map.json')))
region = pieces(0x1958, 0x7958 - 0x1958) + pieces(0x7A00, 0x4000)       # the end of the screen comes first
flat = [o + n for o, l in region for n in range(l)]


def check(item):
    a = int(item['address'], 16)
    if place(a, 1)[0][0] != flat[a - FIRST]:
        raise SystemExit('tables: the region and the map differ at ' + item['id'])


pictures, sets = [], {'tiles': 'tiles', 'things': 'things', 'menu': 'space'}
for i in items:
    kind = i['id'].split('/')[0]
    if kind in sets and i['kind'] == 'bitmap':
        check(i)
        pictures.append({'id': i['id'], 'region': 'original', 'address': i['address'], 'kind': 'bitmap',
                         'width_bytes': i['width_bytes'], 'height': i['height'], 'sets': [sets[kind]]})
data = []
for i in items:
    if i['id'] in ('world/map', 'world/codes', 'world/objects', 'world/pads', 'things/spawns', 'things/templates',
                   'panel/packed', 'fuel/digits', 'glyphs/all', 'stars/start', 'panel/weapons', 'tables/lamps',
                   'music/songs', 'music/periods', 'scripts/pictures'):
        check(i)
        data.append({'id': i['id'].replace('/', '_'), 'region': 'original', 'address': i['address'], 'length': i['length']})

out = {
    'regions': [{'name': 'original', 'page': PAGE['original'], 'first': '0x%04X' % FIRST,
                 'pieces': [{'file': 1, 'offset': o, 'length': l} for o, l in region]}],
    'groups': [{'name': 'tiles', 'region': 'original', 'page': PAGE['tiles'], 'pages': 6, 'pictures': ['tiles']},
               {'name': 'things', 'region': 'original', 'page': PAGE['things'], 'pages': 5, 'pictures': ['things']},
               {'name': 'menu', 'region': 'original', 'page': PAGE['menu'], 'pages': 1, 'pictures': ['menu']}],
    'sets': [{'name': n, 'first': 0, 'count': 256} for n in ('tiles', 'things', 'space')],
    'pictures': pictures, 'data': data}


def lines(name):
    return '[\n  ' + ',\n  '.join(json.dumps(v) for v in out[name]) + '\n ]'


with open(os.path.join(HERE, '..', '..', 'gfx', 'pictures.json'), 'w') as f:
    f.write('{\n ' + ',\n '.join('"%s": %s' % (n, lines(n)) for n in out) + '\n}\n')
print(len(pictures), 'pictures')
