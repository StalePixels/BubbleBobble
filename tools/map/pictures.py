#!/usr/bin/env python3
"""Writes gfx/pictures.json: every picture of the original that the game shows.

One picture of the original can have several here, each with a mask of its own:
the frames of a walk, for example.
"""
import json
import os

from orig import FIRST, ROOT, SIZE, pieces

SPRITES = [     # name, address, masked
    ('bub/stand_r1', 0xD7C0, 1), ('bub/stand_l1', 0xD920, 1), ('bub/breath_r', 0xDA80, 1), ('bub/breath_l', 0xDBE0, 1),
    ('bub/open_r', 0xDD40, 1), ('bub/open_l', 0xDEA0, 1), ('bub/stand_r2', 0xD7C0, 1), ('bub/stand_l2', 0xD920, 1),
    ('bub/dies1', 0xC6C0, 1), ('bub/dies2', 0xD300, 1),
    ('walker/r1', 0xE080, 1), ('walker/r2', 0xE080, 1), ('walker/l1', 0xC100, 1), ('walker/l2', 0xC100, 1),
    ('thrower/r1', 0xD040, 1), ('thrower/r2', 0xD040, 1), ('thrower/l1', 0xD1A0, 1), ('thrower/l2', 0xD1A0, 1),
    ('flyer/r1', 0xCD80, 1), ('flyer/r2', 0xCD80, 1), ('flyer/l1', 0xCEE0, 1), ('flyer/l2', 0xCEE0, 1),
    ('whale/1', 0xC260, 1), ('whale/2', 0xC260, 1), ('whale/3', 0xC260, 1), ('whale/4', 0xC260, 1),
    ('hopper/r1', 0xC3C0, 1), ('hopper/r2', 0xC3C0, 1), ('hopper/l1', 0xC520, 1), ('hopper/l2', 0xC520, 1),
    ('drunk/r1', 0xCAC0, 1), ('drunk/r2', 0xCAC0, 1), ('drunk/l1', 0xCC20, 1), ('drunk/l2', 0xCC20, 1),
    ('wizard/r1', 0xD500, 1), ('wizard/r2', 0xD500, 1), ('wizard/l1', 0xD660, 1), ('wizard/l2', 0xD660, 1),
    ('invader/1', 0xC680, 1), ('invader/2', 0xC680, 1),
    ('dead/1', 0xC700, 0), ('dead/2', 0xD340, 0), ('dead/3', 0xD360, 0),
    ('skull/1', 0xFF50, 1), ('skull/2', 0xFF50, 1),
    ('shot/stone1', 0xE500, 0), ('shot/stone2', 0xE520, 0),
    ('shot/fire_l1', 0xE540, 0), ('shot/fire_l2', 0xE560, 0), ('shot/fire_r1', 0xE580, 0), ('shot/fire_r2', 0xE5A0, 0),
    ('shot/bottle1', 0xE5C0, 0), ('shot/bottle2', 0xE5E0, 0), ('shot/bottle3', 0xE600, 0), ('shot/bottle4', 0xE620, 0),
    ('shot/beam1', 0xE640, 0), ('shot/beam2', 0xE660, 0), ('shot/bolt1', 0xA37D, 0), ('shot/bolt2', 0xA37D, 0),
]


def picture(name, address, wide, height, masked, group):
    p = {'id': name, 'region': 'orig', 'address': '0x%04X' % address, 'kind': 'bitmap', 'width_bytes': wide, 'height': height,
         'sets': [group]}
    if masked:
        p['masked'] = True
    return p


def table():
    pics = [picture(n, a, 2, 16, m, 'sprites') for n, a, m in SPRITES]
    pics += [picture('big/boss', 0xFE02, 4, 32, 0, 'sprites'), picture('big/diamond', 0xE000, 4, 32, 0, 'sprites'),
             picture('big/fruit', 0xC080, 4, 32, 0, 'sprites')]
    pics += [picture('item/%02d' % n, 0xE200 + 32 * n, 2, 16, 0, 'common') for n in range(22)]
    pics += [picture('wall/%d' % n, 0xE680 + 8 * n, 1, 8, 0, 'wall') for n in range(5)]
    first = []
    for p in pics:
        part = p['id'].split('/')[0]
        if part not in first:
            first.append(part)
    scenery = ['item', 'wall']
    return {
        'regions': [{'name': 'orig', 'page': 48, 'first': '0x%04X' % FIRST, 'pieces': pieces(FIRST, SIZE)}],
        'groups': [{'name': 'sprites', 'region': 'orig', 'page': 54, 'pages': 3, 'pictures': [p for p in first if p not in scenery]},
                   {'name': 'scenery', 'region': 'orig', 'page': 57, 'pages': 1, 'pictures': scenery}],
        'sets': [{'name': 'sprites', 'first': 0, 'count': 256}, {'name': 'common', 'first': 0, 'count': 160},
                 {'name': 'wall', 'first': 160, 'count': 8}],
        'pictures': pics,
        'data': [],
    }


if __name__ == '__main__':
    with open(os.path.join(ROOT, 'gfx', 'pictures.json'), 'w') as f:
        json.dump(table(), f, indent=1)
        f.write('\n')
