#!/usr/bin/env python3
"""Sheets to look at, build/sheets/<group>.png: the original, then ours on black
and on a wall, 6 times larger.

usage: sheet.py [GROUP ...]      sheet.py angry: the monsters and the second player
"""
import os
import sys

from PIL import Image

from canvas import CLEAR, HOLE, ROOT, TABLE, original
from palette import SPRITES, rgb

OUT = os.path.join(ROOT, 'build', 'sheets')
WALL = (72, 109, 182)


def ours(name, back, move=0):
    im = Image.open(os.path.join(ROOT, 'art', name + '.png'))
    pal, out = im.getpalette(), Image.new('RGB', im.size)
    px = [im.getpixel((x, y)) for y in range(im.height) for x in range(im.width)]
    if move:
        out.putdata([back if v == CLEAR else rgb(SPRITES[v + move(v)]) for v in px])
    else:
        out.putdata([back if v == CLEAR else tuple(pal[3 * v:3 * v + 3]) for v in px])
    return out


def theirs(name):
    ink, hole = original(name)
    im = Image.new('RGB', (len(ink[0]), len(ink)))
    im.putdata([(255,) * 3 if i else (60, 60, 90) if h else (0,) * 3 for a, b in zip(ink, hole) for i, h in zip(a, b)])
    return im


def sheet(path, columns, s=6, wide=8):
    """columns are lists of pictures, from the top down."""
    w = max(p.width for c in columns for p in c) * s + 8
    h = max(p.height for c in columns for p in c) * s + 8
    n = max(len(c) for c in columns)
    im = Image.new('RGB', (min(wide, len(columns)) * w, -(-len(columns) // wide) * (n * h + 12)), (40, 40, 40))
    for i, c in enumerate(columns):
        for k, p in enumerate(c):
            im.paste(p.resize((p.width * s, p.height * s), 0), (i % wide * w + 4, i // wide * (n * h + 12) + k * h + 4))
    os.makedirs(OUT, exist_ok=True)
    im.save(os.path.join(OUT, path + '.png'))


def main():
    groups = sys.argv[1:] or sorted({n.split('/')[0] for n in TABLE if n[:7] != 'loading'}) + ['angry']
    for g in groups:
        if g == 'angry':
            names = [n for n in TABLE if n.split('/')[0] in ('walker', 'thrower', 'flyer', 'whale', 'hopper', 'drunk', 'wizard', 'invader')
                     and n[-1] == '1'] + ['bub/stand_r1', 'bub/open_l', 'bub/dies1']
            columns = [[ours(n, b, lambda v: 16 if v < 16 else 64) for b in ((0, 0, 0), WALL)] for n in names]
        elif g == 'wall':
            columns = []
            for n in [n for n in TABLE if n[:5] == 'wall/']:
                pair = []
                for t in (theirs(n), ours(n, WALL)):
                    big = Image.new('RGB', (32, 32))
                    for k in range(16):
                        big.paste(t, (k % 4 * 8, k // 4 * 8))
                    pair.append(big)
                columns.append(pair)
        else:
            columns = [[theirs(n), ours(n, (0, 0, 0)), ours(n, WALL)] for n in TABLE if n.split('/')[0] == g]
        sheet(g, columns)


if __name__ == '__main__':
    main()
