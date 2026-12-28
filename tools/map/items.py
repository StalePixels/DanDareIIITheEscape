#!/usr/bin/env python3
"""Writes tools/map/map.json: every item of the original, with its place in the file."""
import json
import os

from orig import HERE, place
from formats import player, panel, lines

items, used = [], []


def add(id, kind, address, length, **more):
    item = {'id': id, 'kind': kind, 'address': '0x%04X' % address, 'length': length,
            'pieces': [{'file': 1, 'offset': o, 'length': l} for o, l in place(address, length)]}
    item.update(more)
    items.append(item)
    used.append((address, address + length, id))


def raw(id, kind, offset, length, **more):
    items.append({'id': id, 'kind': kind, 'length': length,
                  'pieces': [{'file': 1, 'offset': offset, 'length': length}], **more})


# The disk itself
raw('disk/header', 'format', 0, 256)
for t in range(10):
    at = 0x100 if t == 0 else 0x1400 + 6400 * (t - 1)
    raw('disk/track%d_header' % t, 'format', at, 256)
raw('disk/loader', 'code', 0x200, 4608, used_by='the ROM of the +3. Scrambled in part, and not needed')
raw('disk/gap', 'filler', 0x7800 + 256 + 0x158, 168, used_by='zeros between the two blocks of the game')
raw('disk/filler', 'filler', 0xC300 + 256 + 0x0A00, 6144 - 0x0A00)
raw('disk/filler_last', 'filler', 0xDC00 + 256, 6144)
add('loading/screen', 'screen', 0x4000, 6912, width_bytes=32, height=192, attributes='0x5800')

# Tiles and things
TILES = ('space beam_v wall_red lamp_top lamp_bottom node_yellow node_grey cap_down pad_left pad_mid_left pad_mid_right '
         'pad_right pad_base_left pad_base_right pipe_a hoop_left hoop_right console_low plant_a post_right_a cap_up '
         'post_right_b plant_b plant_c plant_d pipes_top wall_blue computer pipes_low column sunset post_left floor '
         'edge_left edge_right ceiling edge_both lever_right lever_left ship_a ship_b').split()
THINGS = ('blast1 blast2 blast3 blast4 bear warrior wheel rifle fuel nuke battery bird_beak1 bird_top1 bird_top2 bird_claw '
          'bird_neck bird_leg1 bird_leg2 shot plasma_right plasma_left flame_right flame_left fire_right fire_left '
          'dome1 dome2 worm1 worm2 mouth1 mouth2 frog1 frog2 frog3 tap').split()
assert len(TILES) == 41 and len(THINGS) == 35
for n, name in enumerate(TILES):
    add('tiles/' + name, 'bitmap', 0x6280 + 128 * n, 128, width_bytes=4, height=32,
        attributes='0x%04X' % (0x77F0 + 16 * n), used_by='the world map, code 0x%02X' % n)
add('attributes/tiles', 'attributes', 0x77F0, 41 * 16, used_by='4 x 4 cells for each tile')
for n, name in enumerate(THINGS):
    add('things/' + name, 'bitmap', 0xA600 + 128 * n, 128, width_bytes=4, height=32,
        attributes='0x%04X' % (0xB800 + 16 * n), used_by='thing picture %d' % n)
add('attributes/things', 'attributes', 0xB800, 35 * 16)
for f in range(4):
    a = 0xC066 if f == 0 else player(f - 1)[2]
    add('player/%s' % ('stand', 'fly', 'dead', 'fall')[f], 'runs', a, player(f)[2] - a, frame=f,
        attributes='0x%04X' % (0xE34A + 16 * f))
add('player/table', 'table', 0xBB00, 8)
add('attributes/player', 'attributes', 0xE34A, 64)
add('glyphs/all', 'font', 0xBF7E, 232, width_bytes=1, height=8, count=29)
add('glyphs/frame', 'font', 0xBF46, 56, width_bytes=1, height=8, count=7)
add('glyphs/logo', 'font', 0xF41D, 96, width_bytes=1, height=8, count=12)
for n, name in enumerate('keyboard kempston interface2 cursor protek redefine'.split()):
    add('menu/' + name, 'bitmap', 0xFDFB + 72 * n, 72, width_bytes=3, height=24, attributes='0x%04X' % (0xFC1B + 9 * n))
add('attributes/menu', 'attributes', 0xFC1B, 54)
add('panel/packed', 'packed', 0xEEE3, panel()[2] - 0xEEE3, used_by='768 cell numbers, then 123 cells of 9 bytes')
add('fuel/digits', 'bitmap', 0xA271, 88, width_bytes=1, height=88, used_by='the rolling digits 0 to 9 and 0')

# World and rules
add('world/map', 'map', 0x9400, 3072, width=64, height=48)
add('world/codes', 'table', 0xF500, 0x2A, used_by='the map codes are changed through it once: bit 7 is solid')
add('world/objects', 'table', 0xE135, 300, used_by='100 entries of address and code, put in the map at each new game')
add('world/pads', 'table', 0x9122, 19, used_by='6 entries of X, Y and the number of the next pad')
add('things/spawns', 'table', 0xBD00, 224, used_by='template, X, Y for the codes from 0x29')
add('things/templates', 'table', 0xCBD3, 323)
add('scripts/pictures', 'script', 0xD0EF, 117)
add('scripts/moves', 'script', 0xD354, 275)
add('scripts/operations', 'table', 0xE400, 22)
add('stars/start', 'table', 0xBB08, 192, used_by='X and Y of 96 stars')
add('tables/bits', 'table', 0xBC00, 8)
add('panel/weapons', 'table', 0xC750, 141, used_by='7 entries: number, pictures, two texts')

# Texts. A string can hold commands for colour and place, and ends with 0xFF.
for id, a in (('title', 0x7B48), ('shop', 0x7C17), ('have_ammo', 0x7D7C), ('have_bombs', 0x7D9D), ('ending', 0x7DC8),
              ('time_box', 0x7EEB), ('no_fuel', 0x9335), ('goes', 0xBAA9), ('no_count', 0xBAB4), ('clear_play', 0xBAB8),
              ('clear_line', 0xBAC4), ('clear_text', 0xBAC9), ('door_open', 0xBAD5), ('door_closed', 0xBAE1),
              ('life_on', 0xA4F5), ('life_off', 0xBAF7), ('bolt', 0xBBEE), ('aborted', 0xBEE1), ('over', 0xE561),
              ('have_lives', 0xE574), ('no_power', 0xE598), ('logo', 0xF52C), ('logo_off', 0xF542), ('controls', 0xFB2D),
              ('redefine', 0xFCE8), ('key_names', 0xFDB4)):
    n = lines(a)[1] - a
    if id == 'controls':
        n = 0xFBF1 - a
    if id == 'key_names':
        n = 0xFDD5 - a
    add('text/' + id, 'text', a, n)
for id, a, n in (('unused_ammo_game', 0x7A80, 0x7B48 - 0x7A80), ('unused_bar_game', 0x7CE4, 0x7D7C - 0x7CE4),
                 ('unused_lucky', 0xBBDA, 0xBBEE - 0xBBDA)):
    add('text/' + id, 'text', a, n, used_by='code that nothing calls')
for id, a, n in (('lamps', 0x82A6, 44), ('key_rows', 0x859A, 48)):
    add('tables/' + id, 'table', a, n)
add('tables/keys', 'table', 0xDEB9, 18, used_by='the redefined keys: port, bit, letter')
add('screen/rows', 'table', 0xD4D8, 0xDC60 - 0xD4D8, used_by='addresses of rows. Not needed on the Next')

# Sound
add('music/periods', 'table', 0xEA05, 60)
add('music/songs', 'table', 0xEA41, 42, used_by='6 tunes of 7 bytes: tempo, channel 1, channel 2, drums')
add('music/data', 'music', 0xEA6B, 0xEE00 - 0xEA6B)

CODE = [(0x7EFF, 0x82A6), (0x82D2, 0x859A), (0x85CA, 0x8887), (0x8887, 0x9122), (0x9135, 0x9335), (0xA246, 0xA271),
        (0xA2C9, 0xA4F5), (0xA53E, 0xA5F0), (0xBA30, 0xBAA9), (0xBBC8, 0xBBDA), (0xBC08, 0xBCDF), (0xBDE0, 0xBEE1),
        (0xC2B9, 0xC750), (0xC7DD, 0xCBD3), (0xCD16, 0xD0EF), (0xD164, 0xD354), (0xD467, 0xD4D8), (0xDC60, 0xDEB9),
        (0xDECB, 0xE135), (0xE261, 0xE34A), (0xE416, 0xE561), (0xE6D2, 0xEA05), (0xEE00, 0xEEE3), (0xF47D, 0xF48F),
        (0xFA43, 0xFB2D), (0xFBF1, 0xFC1B), (0xFC51, 0xFCE8), (0xFD42, 0xFDB4), (0xFDD5, 0xFDFB), (0xFFAB, 0xFFC0)]
for a, b in CODE:
    add('code/%04X' % a, 'code', a, b - a)
add('code/61A8', 'code', 0x61A8, 0x6280 - 0x61A8, used_by="the developers' downloader. Nothing calls it")

if __name__ == '__main__':
    used.sort()
    for (a, b, i), (c, d, j) in zip(used, used[1:]):
        if c < b and 'loading' not in i:
            raise SystemExit('%s and %s overlap at 0x%04X' % (i, j, c))
    with open(os.path.join(HERE, 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(json.dumps(i) for i in items) + '\n]\n')
    print(len(items), 'items')
