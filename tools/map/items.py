#!/usr/bin/env python3
"""Writes tools/map/map.json: every item of the original, with its place in the file."""
import json
import os

import sound
from orig import DATA, MEM, ROOT, pieces

ITEMS = []


def add(name, kind, first, last, used, **more):
    """An item in memory, from first to last."""
    ITEMS.append(dict({'id': name, 'kind': kind, 'pieces': pieces(first, last - first + 1), 'address': '0x%04X' % first,
                       'used_by': used}, **more))


def in_file(name, kind, parts, used):
    ITEMS.append({'id': name, 'kind': kind, 'pieces': [{'file': 1, 'offset': o, 'length': n} for o, n in parts], 'used_by': used})


def bitmap(name, address, wide, height, used, masked=False):
    add(name, 'bitmap', address, address + wide * height * (2 if masked else 1) - 1, used, width_bytes=wide, height=height, masked=masked)


def symmetrical(n):
    return MEM[0x8543 + (n >> 3)] >> (7 - (n & 7)) & 1


def air_size(at):
    return 2 if MEM[at] >= 0xF0 else MEM[0x7C23 + (MEM[at] & 15)]


def disk():
    heads = [(0, 256)]
    tracks = list(range(6)) + list(range(30, 40))
    for n in range(len(tracks)):
        heads.append((256 + 4864 * n, 256))
    in_file('disk/headers', 'header', heads, 'the disk image')
    t = {track: 256 + 4864 * n + 256 for n, track in enumerate(tracks)}
    for track in (0, 4, 5, 30):
        in_file('disk/track%d' % track, 'empty', [(t[track], 4608)], 'nothing: no data')
    in_file('disk/directory', 'data', [(t[1], 2048)], '+3DOS')

    def block(b, first=0, size=1024):
        out = []
        for k in range(2):
            n = b * 2 + k
            out.append((t[1 + n // 9] + 512 * (n % 9), 512))
        return out
    in_file('loader/disk', 'basic', block(2)[:1], '+3DOS: starts the loader')
    in_file('loader/bubble', 'basic', block(3)[:1], 'the player: LOAD "BUBBLE"')
    in_file('loading/header', 'header', [(9472, 128)], '+3DOS')
    in_file('loading/screen', 'screen', [(9600, 384), (10240, 4608), (15104, 1920)], 'the loader, to 0x8000')
    in_file('loader/code', 'code', [(17152, 128 + 384), (17152 + 512, 512), (17152 + 1024, 512)], 'the BASIC loader, at 0xC000')
    # What +3DOS leaves of older files in the last blocks.
    used = [p for i in ITEMS for p in i['pieces']]
    for track in (1, 2, 3):
        at, end, free = t[track], t[track] + 4608, []
        taken = sorted((p['offset'], p['offset'] + p['length']) for p in used if p['offset'] < end and p['offset'] + p['length'] > at)
        for a, b in taken:
            if a > at:
                free.append((at, a - at))
            at = max(at, b)
        if at < end:
            free.append((at, end - at))
        if free:
            in_file('disk/rest%d' % track, 'empty', free, 'nothing: the ends of blocks and free sectors')
    in_file('disk/last_sector', 'empty', [(t[39] + 512 * 8, 512)], 'nothing: the loader stops before it')


def game():
    add('orig/before', 'empty', 0x6000, 0x61A7, 'nothing: 0')
    at = 0x61A8
    for n in range(81):
        size = 39 if symmetrical(n) else 77
        add('round/walls%02d' % (n + 1), 'walls', at, at + size - 1, 'round_start', symmetrical=symmetrical(n))
        at += size
    add('code/entry', 'code', at, 0x727A, 'the start')
    add('code/monsters_start', 'code', 0x727B, 0x7437 + 0x22, 'the start of a round')
    add('round/scratch', 'variables', 0x745A, 0x7460, 'the monsters of the round')
    add('round/delays', 'table', 0x7461, 0x74A0, 'the start of a round')
    for n in range(1, 81):
        a = 0x7491 + 16 * n
        add('round/monsters%02d' % n, 'monsters', a, min(a + 15, 0x79A0), 'the start of a round')
    add('code/round80', 'code', 0x79A1, 0x79AE, 'the start of a round')
    at, n = 0x79AF, 0
    while at < 0x7C23:
        add('round/air%02d' % n, 'air', at, at + air_size(at) - 1, 'the start of a round' if n else 'nothing')
        at += air_size(at)
        n += 1
    add('round/air_sizes', 'table', at, 0x7C42, 'the air')
    add('code/air', 'code', 0x7C43, 0x7E4A, 'the start of a round')
    add('round/specials', 'table', 0x7E4B, 0x7E7F, 'the start of a round')
    CODE = [('special_bubbles', 0x7E80, 0x7F1A), ('round_start', 0x7F1B, 0x8542), ('screen', 0x854D, 0x856B),
            ('items', 0x8669, 0x8838), ('items_taken', 0x8859, 0x8A61), ('dead_monsters', 0x8A76, 0x8CC2),
            ('main', 0x8CC3, 0x95D4), ('start', 0x95F3, 0x9A03), ('shots', 0x9AEB, 0xA37B), ('plot', 0xA3AD, 0xA890),
            ('prize', 0xA8C1, 0xAA4E), ('things', 0xAA57, 0xB54A), ('bubbles', 0xB62C, 0xBFF7), ('pops', 0xC000, 0xC067)]
    for name, a, b in CODE:
        add('code/' + name, 'code', a, b, 'the main loop or the interrupt')
    TABLES = [('symmetry', 0x8543, 0x854C, 'walls'), ('shadow', 0x856C, 0x8583, 'walls'), ('roll', 0x8584, 0x858B, 'the row under the roll'),
              ('colours', 0x858C, 0x859A, 'round_start'), ('spare', 0x859B, 0x85A0, 'nothing'), ('life', 0x85A1, 0x85B0, 'lives'),
              ('no_life', 0x85B1, 0x85C0, 'lives'), ('scores', 0x85C1, 0x8603, 'texts at the top, and their places'),
              ('round_scratch', 0x8604, 0x860E, 'variables'), ('places2', 0x860F, 0x861C, 'the places of items'),
              ('item_colours', 0x861D, 0x8638, 'items'), ('special_pictures', 0x8639, 0x8648, 'items'), ('points', 0x8649, 0x8668, 'items'),
              ('item_handlers', 0x8839, 0x8858, 'items'), ('item_rounds', 0x8A62, 0x8A75, 'items'), ('letters', 0x95D5, 0x95F2, 'the players\' letters'),
              ('texts', 0x9A04, 0x9AC0, 'texts'), ('clears', 0x9AC1, 0x9AEA, 'round_start'), ('fire_scratch', 0xA37C, 0xA37C, 'variables'),
              ('prize_colours', 0xA891, 0xA8C0, 'variables and the prize'), ('masks', 0xAA4F, 0xAA56, 'plot'),
              ('b_scratch', 0xB54B, 0xB57C, 'variables'), ('jumps', 0xB57D, 0xB5FC, 'players and monsters'),
              ('keys', 0xB5FD, 0xB60C, 'variables: the chosen keys'), ('b_scratch2', 0xB60D, 0xB623, 'variables'),
              ('bubble_masks', 0xBFF8, 0xBFFF, 'plot')]
    for name, a, b, used in TABLES:
        add('table/' + name, 'table', a, b, used)
    bitmap('shot/bolt', 0xA37D, 2, 16, 'the lightning')
    bitmap('fire/flame1', 0xA39D, 1, 8, 'the fire')
    bitmap('fire/flame2', 0xA3A5, 1, 8, 'the fire')
    bitmap('fire/drop', 0xB624, 1, 8, 'the fire')
    add('table/bubble_signs', 'table', 0xC068, 0xC07F, 'the special bubbles: their sign')
    bitmap('big/fruit', 0xC080, 4, 32, 'the prize of items 4 and 5')

    def thing(name, a, copies=True, both=True):
        for side in ('r', 'l') if both else ('',):
            bitmap('%s/%s' % (name, side or '1'), a, 2, 16, 'plot', True)
            if copies:
                add('%s/copies_%s' % (name, side or '1'), 'copies', a + 64, a + 351, 'plot: the picture 2, 4 and 6 pixels to the right')
            a += 352

    at = 0xC100
    bitmap('walker/l', 0xC100, 2, 16, 'plot', True)
    add('walker/copies_l', 'copies', 0xC140, 0xC25F, 'plot')
    thing('whale', 0xC260, both=False)
    thing('hopper', 0xC3C0)
    bitmap('invader/1', 0xC680, 2, 16, 'plot', True)
    bitmap('bub/dies1', 0xC6C0, 2, 16, 'plot', True)
    bitmap('dead/1', 0xC700, 2, 16, 'plot')
    add('free/c720', 'data', 0xC720, 0xC77F, 'the invader\'s copies are made here')
    add('bubble/plain', 'copies', 0xC780, 0xC8FF, 'the bubbles, 8 places')
    add('bubble/old', 'copies', 0xC900, 0xCA7F, 'a monster comes out soon')
    bitmap('burst/word', 0xCA80, 2, 16, 'pops')
    bitmap('burst/ring', 0xCAA0, 2, 16, 'pops')
    thing('drunk', 0xCAC0)
    thing('flyer', 0xCD80)
    thing('thrower', 0xD040)
    bitmap('bub/dies2', 0xD300, 2, 16, 'plot', True)
    bitmap('dead/2', 0xD340, 2, 16, 'plot')
    bitmap('dead/3', 0xD360, 2, 16, 'plot')
    add('bubble/special', 'copies', 0xD380, 0xD4FF, 'made at the start of a round')
    thing('wizard', 0xD500)
    thing('bub', 0xD7C0)
    thing('bub_breath', 0xDA80)
    thing('bub_open', 0xDD40)
    bitmap('big/diamond', 0xE000, 4, 32, 'the prize of item 3')
    bitmap('walker/r', 0xE080, 2, 16, 'plot', True)
    add('walker/copies_r', 'copies', 0xE0C0, 0xE1DF, 'plot')
    add('free/e1e0', 'empty', 0xE1E0, 0xE1FF, 'nothing')
    for n in range(24):
        bitmap('item/%02d' % n, 0xE200 + 32 * n, 2, 16, 'items' if n < 22 else 'nothing')
    for n, name in enumerate('stone1 stone2 fire_l1 fire_l2 fire_r1 fire_r2 bottle1 bottle2 bottle3 bottle4 beam1 beam2'.split()):
        bitmap('shot/' + name, 0xE500 + 32 * n, 2, 16, 'shots')
    for n in range(5):
        bitmap('wall/%d' % n, 0xE680 + 8 * n, 1, 8, 'walls')
    for i in sound.items():
        a = int(i['address'], 16)
        add(i['id'], i['kind'], a, a + i['length'] - 1, i['used_by'])
    add('code/menus', 'code', 0xF5BC, 0xF5D1, 'the start')
    add('text/music', 'text', 0xF5D2, 0xF5E4, 'nothing: a name')
    add('code/menus2', 'code', 0xF5E5, 0xF892, 'the start')
    add('text/menus', 'text', 0xF893, 0xF97A, 'the menus')
    add('menu/scratch', 'variables', 0xF97B, 0xF987, 'the menus')
    add('menu/keys', 'table', 0xF988, 0xF9F3, 'the menus: the port and the bit of each key')
    add('menu/kempston', 'table', 0xF9F4, 0xF9FB, 'the menus')
    add('text/message', 'text', 0xF9FC, 0xFA3A, 'nothing: a message of the author')
    add('code/machine', 'code', 0xFA3B, 0xFA80, 'the start: 48K or 128K')
    add('text/licence', 'text', 0xFA81, 0xFAC2, 'the menus')
    add('code/machine2', 'code', 0xFAC3, 0xFAF6, 'the start')
    add('free/faf7', 'empty', 0xFAF7, 0xFCFF, 'nothing: the vectors of the interrupt go over the end')
    add('start/state', 'variables', 0xFD00, 0xFE01, 'the state as it was when the program was saved. The start clears it')
    bitmap('big/boss', 0xFE02, 4, 32, 'the boss')
    add('code/stars', 'code', 0xFE82, 0xFEBC, 'the title, and the random numbers')
    add('table/bits', 'table', 0xFEBD, 0xFEC3, 'the title')
    add('start/state2', 'variables', 0xFEC4, 0xFF4F, 'variables, the bubbles')
    bitmap('skull/1', 0xFF50, 2, 16, 'the skull', True)
    add('round/places', 'table', 0xFF90, 0xFFE0, 'the places of the special items')
    add('start/scores', 'variables', 0xFFE1, 0xFFFF, 'variables: the scores')


disk()
game()

if __name__ == '__main__':
    with open(os.path.join(ROOT, 'tools', 'map', 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(json.dumps(i) for i in ITEMS) + '\n]\n')
    print(len(ITEMS), 'items')
