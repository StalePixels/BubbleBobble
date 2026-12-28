#!/usr/bin/env python3
"""A round on the Next: Layer 2 against the PNGs, the colours, and the sprites against the state.

usage: picture.py [ROUND ...]
"""
import os
import subprocess
import sys

from PIL import Image

from pace import HERE, ROOT, WORK, offset

sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
sys.dont_write_bytecode = True
from orig import MEM  # noqa: E402

SPECIAL = MEM[0x8639:0x8649]


def png(name):
    im = Image.open('%s/art/%s.png' % (ROOT, name))
    return im.width, list(im.tobytes())


def expected(cells, items, number, large):
    """Layer 2 as view_round and items_show make it."""
    def wall(r, c):
        return r >= 2 and ((r == 2 and c < 2) or cells[r * 32 + c] & 0x20)
    _, tile = png('wall/%d' % number)
    out = bytearray(256 * 192)
    for y in range(192):
        for x in range(256):
            r, c, v = y >> 3, x >> 3, 170
            j, i = y & 7, x & 7
            if wall(r, c):
                v = tile[((j >> 1) + (4 if r & 1 else 0)) * 8 + (i >> 1) + (4 if c & 1 else 0)] if large else tile[j * 8 + i]
            else:
                left, above = c and wall(r, c - 1), r > 2 and wall(r - 1, c)
                corner = r > 2 and c and wall(r - 1, c - 1)
                if left and i < (4 if corner or j >= 4 else j):
                    v = 168
                if j < 4 and above and i >= (0 if corner or left else j):
                    v = 169
                elif j < 4 and not above and corner and not left and i < 4 - j:
                    v = 169
            out[y * 256 + x] = v
    for n in range(31, -1, -1):
        a, b = items[2 * n], items[2 * n + 1] & 0xF8
        if a:
            k = a & 15
            _, p = png('item/%02d' % ((SPECIAL[k] if not n else k + 10 if k < 12 else 21)))
            for q in range(256):
                if p[q] != 227 and b + (q >> 4) < 192:
                    out[(b + (q >> 4)) * 256 + (a & 0xF0) + (q & 15)] = p[q]
    return out


bad = 0
for r in sys.argv[1:] or ['2', '3', '30']:
    name = 'picture' + r
    env = dict(os.environ, BUBBLE_ROUND=r, BUBBLE_UMBRELLA=offset('umbrella'), BUBBLE_LUA=HERE + '/picture.lua', BUBBLE_PICTURE=WORK + '/' + name + '_')
    subprocess.run([HERE + '/look.sh', name, '46', '15:2 17:2 20:1', '', os.environ.get('BUBBLE_BUILD', 'release')], env=env, check=True,
                   stdout=subprocess.DEVNULL)
    latest = ROOT + '/build/test/look/%s/latest/' % name
    # The patterns and the colours take turns, one for each round played: these are the second ones.
    for shot in range(1, 5):
        def part(what):
            return open('%s/%s_%d-%s' % (WORK, name, shot, what), 'rb').read()
        ram = open(latest + 'dump-%s_%d-ram.bin' % (name, shot), 'rb').read()[:49152]
        want = expected(part('cells'), part('items'), 1, 1)
        wrong = sum(a != b for a, b in zip(ram[4096:], want[4096:]))
        s, things, players = part('sprites'), part('things'), part('players')
        far = []
        for i in range(2, 9):                       # monsters: sprite 39 and on
            t, a = things[7 * i:7 * i + 7], s[5 * (37 + i):5 * (37 + i) + 5]
            on = a[3] & 0x80
            if t[4] & 0x80 and not t[4] & 8:
                x, y = a[0] + 256 * (a[2] & 1) - 32, a[1] - 32
                if not on or abs(x - t[2]) > 8 or abs((y - t[3] + 128) % 256 - 128) > 8:
                    far.append(i)
            elif not t[4] & 0x80 and on:
                far.append(i)
        ok = not wrong and not far
        print('round %s, picture %d: %d pixels are wrong, %s' % (r, shot, wrong, 'sprites are right' if not far else 'monsters %s are not in their places' % far))
        bad |= not ok
sys.exit(bad)
