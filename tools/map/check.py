#!/usr/bin/env python3
"""Decodes every item of tools/map/map.json, and writes pictures and texts to build/map/items/.

It stops when an item is outside the file or over another one, or when a table
leads to something that is no item. Then it lists the bytes in no item.
"""
import json
import os
import sys

from PIL import Image

from orig import DATA, OUT, ROOT

ITEMS = json.load(open(os.path.join(ROOT, 'tools', 'map', 'map.json')))
WHERE = os.path.join(OUT, 'items')
taken = [None] * len(DATA)
by_id, by_address = {}, {}


def fail(*what):
    sys.exit('check: ' + ' '.join(map(str, what)))


def bytes_of(item):
    return b''.join(DATA[p['offset']:p['offset'] + p['length']] for p in item['pieces'])


def bitmap(item, data):
    wide, high, step = item['width_bytes'], item['height'], 2 if item['masked'] else 1
    if len(data) != wide * high * step:
        fail(item['id'], 'has another size')
    im = Image.new('RGB', (wide * 8, high))
    for n in range(wide * high):
        v, m = data[n * step + step - 1], data[n * step] if step == 2 else 0
        for b in range(8):
            on, see = v >> (7 - b) & 1, m >> (7 - b) & 1
            im.putpixel((n % wide * 8 + b, n // wide), (255,) * 3 if on else (60, 60, 160) if see else (0, 0, 0))
    return im


def screen(data):
    im = Image.new('RGB', (256, 192))
    for y in range(192):
        for x in range(256):
            a = data[6144 + (y >> 3) * 32 + (x >> 3)]
            on = data[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1
            c, v = a & 7 if on else a >> 3 & 7, 255 if a & 64 else 200
            im.putpixel((x, y), ((c >> 1 & 1) * v, (c >> 2 & 1) * v, (c & 1) * v))
    return im


def walls(item, data):
    wide = 14 if item['symmetrical'] else 28
    bits = ''.join(format(b, '08b') for b in data)
    rows = [bits[n * wide:n * wide + wide] for n in range(22)]
    if len(rows[-1]) != wide or len(bits) - 22 * wide >= 8:
        fail(item['id'], 'does not end with its data')
    if wide == 14:
        rows = [r + r[::-1] for r in rows]
    return '\n'.join('##' + r.replace('0', '.').replace('1', '#') + '##' for r in rows)


def monsters(item, data):
    out = []
    for n in range(7):
        if not data[2 * n] & 0xF8:
            break
        out.append('type %d at %d, %d %s' % (data[2 * n] & 7, data[2 * n] & 0xF8, data[2 * n + 1] & 0xF8, 'right' if data[2 * n + 1] & 1 else 'left'))
    return '\n'.join(out + ['delays %d, a bubble holds for %d' % (data[14] & 7, data[15] if len(data) > 15 else 0)])


def air(item, data):
    if data[0] >= 0xF0:
        if 'round/air%02d' % data[1] not in by_id:
            fail(item['id'], 'leads to no item')
        return 'as round %d' % data[1]
    n = (data[0] & 15) + 1
    start = len(data) - 2 * n
    if start < 1 + (n + 1) // 2:
        fail(item['id'], 'has no room for its directions')
    bits = [data[1 + i // 4] >> (6 - 2 * (i % 4)) & 3 for i in range(2 * n)]
    return '\n'.join('%s at row %d, column %d, %d x %d' % (('up', 'right', 'down', 'left')[bits[2 * i + 1]], bits[2 * i] << 3 | data[start + 2 * i + 1] & 7,
                     data[start + 2 * i] & 15, data[start + 2 * i] >> 4, data[start + 2 * i + 1] >> 3) for i in range(n))


for item in ITEMS:
    if item['id'] in by_id:
        fail('two items', item['id'])
    by_id[item['id']] = item
    by_address[item.get('address')] = item
    for p in item['pieces']:
        if p['offset'] < 0 or p['length'] < 1 or p['offset'] + p['length'] > len(DATA):
            fail(item['id'], 'is outside the file')
        for n in range(p['offset'], p['offset'] + p['length']):
            if taken[n]:
                fail(item['id'], 'is over', taken[n], 'at', n)
            taken[n] = item['id']

os.makedirs(WHERE, exist_ok=True)
for item in ITEMS:
    data, name = bytes_of(item), os.path.join(WHERE, item['id'].replace('/', '_'))
    text = {'walls': walls, 'monsters': monsters, 'air': air}.get(item['kind'])
    if item['kind'] == 'bitmap':
        bitmap(item, data).save(name + '.png')
    elif item['kind'] == 'screen':
        screen(data).save(name + '.png')
    elif text or item['kind'] == 'text':
        with open(name + '.txt', 'w') as f:
            f.write((text(item, data) if text else ''.join(chr(b) if 32 <= b < 127 else '\n' for b in data)) + '\n')
    elif item['kind'] == 'empty' and len(set(data) - {0, 0xE5}) and item['id'].startswith('disk/track'):
        fail(item['id'], 'is not empty')
if 'music/unused' in by_id:
    pass
import sound  # noqa: E402
sound.items()

start = None
for n in range(len(DATA) + 1):
    free = n < len(DATA) and not taken[n]
    if free and start is None:
        start = n
    elif not free and start is not None:
        print('in no item: %d to %d' % (start, n - 1))
        start = None
print(len(ITEMS), 'items are right')
