#!/usr/bin/env python3
"""Draws what the original has no picture for, and writes src/art/: bubbles.bin,
tiles.bin and tilepal.bin. README.md has their formats. A picture of each is in
build/sheets/.
"""
import math
import os

from PIL import Image

from canvas import ROOT
from palette import BUBBLES, rgb

OUT = os.path.join(ROOT, 'src', 'art')
SHEETS = os.path.join(ROOT, 'build', 'sheets')


def grid(w, h, fill):
    return [[fill] * w for _ in range(h)]


def stamp(g, x, y, rows, key):
    """Letters of rows are looked up in key; a space or a dot keeps what is there."""
    for j, r in enumerate(rows):
        for i, ch in enumerate(r):
            if ch in key and 0 <= x + i < len(g[0]) and 0 <= y + j < len(g):
                g[y + j][x + i] = key[ch]


# ---- bubbles, 16x16, colour group 10, transparent is 3

NONE = 3
FRESH = (1, 2, 4, 5, 6)         # the rim from dark to light, then the highlight
WARM = (8, 9, 9, 10, 6)
RED = (7, 8, 9, 10, 6)


def bubble(rx, ry, rim, glow=True, cx=7.5, cy=7.5):
    """A round skin of one pixel, a second one inside it at the lit and at the far side."""
    g = grid(16, 16, NONE)
    dark, low, mid, light, shine = rim

    def inside(x, y, less=0.0):
        return ((x - cx) / (rx - less)) ** 2 + ((y - cy) / (ry - less)) ** 2 <= 1

    for y in range(16):
        for x in range(16):
            if not inside(x, y):
                continue
            edge = not all(inside(x + i, y + j) for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            side = ((x - cx) + (y - cy)) / (rx + ry)        # -.7 at the light to .7
            if edge:
                g[y][x] = light if side < -.45 else mid if side < .1 else low if side < .5 else dark
            elif not inside(x, y, 2) and side > .3:
                g[y][x] = mid if side > .5 else low         # light through the far side
    if glow:
        k = min(rx, ry)
        for a, r, c in ((215, .68, shine), (230, .68, shine), (200, .68, light), (247, .68, light), (222, .48, shine)):
            x, y = cx + r * k * math.cos(math.radians(a)), cy + r * k * math.sin(math.radians(a))
            g[round(y)][round(x)] = c
    return g


def burst(r, parts, size, colours):
    """The skin breaks into parts that fly out."""
    g = grid(16, 16, NONE)
    for n in range(parts):
        a = 2 * math.pi * (n + .5) / parts
        x, y = 7.5 + r * math.cos(a), 7.5 + r * math.sin(a)
        x0, y0 = round(x - size / 2), round(y - size / 2)
        for j in range(size):
            for i in range(size):
                if 0 <= x0 + i < 16 and 0 <= y0 + j < 16:
                    g[y0 + j][x0 + i] = colours[min(i + j, len(colours) - 1)]
    return g


LETTERS = {     # 6 wide, 8 high
    'E': ['######', '######', '##    ', '##### ', '##### ', '##    ', '######', '######'],
    'X': ['##  ##', '##  ##', ' #### ', '  ##  ', '  ##  ', ' #### ', '##  ##', '##  ##'],
    'T': ['######', '######', '  ##  ', '  ##  ', '  ##  ', '  ##  ', '  ##  ', '  ##  '],
    'N': ['##  ##', '### ##', '######', '######', '## ###', '##  ##', '##  ##', '##  ##'],
    'D': ['####  ', '##### ', '##  ##', '##  ##', '##  ##', '##  ##', '##### ', '####  '],
}


def lettered(ch):
    g = bubble(8, 8, FRESH)
    at = [(x + 5, y + 4) for y, r in enumerate(LETTERS[ch]) for x, c in enumerate(r) if c == '#']
    for x, y in at:                                 # the shadow first
        for i, j in ((1, 0), (0, 1), (1, 1), (-1, 0), (0, -1)):
            if (x + i, y + j) not in at:
                g[y + j][x + i] = 0
    for x, y in at:
        g[y][x] = 15 if y < 6 else 11 if y < 10 else 12
    return g


DROP = ['   a    ', '   ab   ', '  abb   ', '  abbc  ', ' aabbbc ', ' awbbbc ', ' abbbbc ', '  bbcc  ']
SPARK = ['    yyyo', '   yyyo ', '  yyyo  ', ' yyyyyyo', '   yyyo ', '  yyo   ', ' yyo    ', ' yo     ']
FLAME = ['   r    ', '   rr  r', ' r rfr r', ' rrfff r', 'rrffyfrr', 'rffyyffr', 'rffyyffr', ' rffffr ']


def bubbles():
    out = [bubble(3.9, 3.9, FRESH), bubble(5.9, 5.9, FRESH), bubble(8, 8, FRESH), bubble(8, 7.3, FRESH, cy=7.6),
           bubble(8, 8, WARM), bubble(8, 7.3, RED, cy=7.6),
           burst(6.2, 10, 3, (6, 5, 4)), burst(6.8, 10, 2, (6, 5, 4)), burst(7.4, 14, 1, (5,))]
    # the first burst still has most of the ring
    ring = bubble(7.4, 7.4, FRESH, glow=False)
    for y in range(16):
        for x in range(16):
            if ring[y][x] != NONE and out[6][y][x] == NONE and (x + y) % 5:
                out[6][y][x] = ring[y][x]
    out += [lettered(ch) for ch in 'EXTND']
    for rows, key in ((DROP, {'a': 5, 'b': 4, 'c': 13, 'w': 6}), (SPARK, {'y': 11, 'o': 12}),
                      (FLAME, {'r': 14, 'f': 11, 'y': 15})):
        g = bubble(8, 8, FRESH)
        stamp(g, 4, 4, rows, key)
        out.append(g)
    return out


# ---- the font: 7 rows of at most 6 pixels, with the dark edge below and right

FONT = """
! .##. .##. .##. .##. .... .##. .##.
" ##.## ##.## .#..# ..... ..... ..... .....
# .#.#. ##### ##### .#.#. ##### ##### .#.#.
$ ..#.. .#### ##... .###. ...## ####. ..#..
% ##..## ##.##. ...##. ..##.. .##... .##.## ##..##
& .###.. ##.##. .###.. ###.## ##.##. ##.##. .###.#
' .## .## ##. ... ... ... ...
( ..## .##. ##.. ##.. ##.. .##. ..##
) ##.. .##. ..## ..## ..## .##. ##..
* ...... ##..## .####. ###### .####. ##..## ......
+ ...... ..##.. ..##.. ###### ..##.. ..##.. ......
, ... ... ... ... .## .## ##.
- ..... ..... ..... ##### ##### ..... .....
. ... ... ... ... ... .## .##
/ ....## ...##. ...##. ..##.. .##... .##... ##....
0 .####. ##..## ##.### ###### ###.## ##..## .####.
1 ..##.. .###.. ####.. ..##.. ..##.. ..##.. ######
2 .####. ##..## ....## ..###. .###.. ##.... ######
3 .####. ##..## ....## ..###. ....## ##..## .####.
4 ...##. ..###. .####. ##.##. ###### ...##. ...##.
5 ###### ##.... #####. ....## ....## ##..## .####.
6 .####. ##.... #####. ##..## ##..## ##..## .####.
7 ###### ....## ...##. ..##.. ..##.. .##... .##...
8 .####. ##..## ##..## .####. ##..## ##..## .####.
9 .####. ##..## ##..## .##### ....## ....## .####.
: ... .## .## ... .## .## ...
; ... .## .## ... .## .## ##.
< ...## ..##. .##.. ##... .##.. ..##. ...##
= ..... ##### ##### ..... ##### ##### .....
> ##... .##.. ..##. ...## ..##. .##.. ##...
? .####. ##..## ....## ..###. ..##.. ...... ..##..
@ .####. ##..## ##.### ##.#.# ##.### ##.... .#####
A .####. ##..## ##..## ###### ##..## ##..## ##..##
B #####. ##..## ##..## #####. ##..## ##..## #####.
C .####. ##..## ##.... ##.... ##.... ##..## .####.
D ####.. ##.##. ##..## ##..## ##..## ##.##. ####..
E ###### ##.... ##.... #####. ##.... ##.... ######
F ###### ##.... ##.... #####. ##.... ##.... ##....
G .####. ##..## ##.... ##.### ##..## ##..## .####.
H ##..## ##..## ##..## ###### ##..## ##..## ##..##
I ###### ..##.. ..##.. ..##.. ..##.. ..##.. ######
J ..#### ....## ....## ....## ....## ##..## .####.
K ##..## ##.##. ####.. ###... ####.. ##.##. ##..##
L ##.... ##.... ##.... ##.... ##.... ##.... ######
M ##...## ###.### ####### ##.#.## ##...## ##...## ##...##
N ##..## ##..## ###.## ###### ##.### ##..## ##..##
O .####. ##..## ##..## ##..## ##..## ##..## .####.
P #####. ##..## ##..## #####. ##.... ##.... ##....
Q .####. ##..## ##..## ##..## ###### ##.##. .###.#
R #####. ##..## ##..## #####. ####.. ##.##. ##..##
S .####. ##..## ##.... .####. ....## ##..## .####.
T ###### ..##.. ..##.. ..##.. ..##.. ..##.. ..##..
U ##..## ##..## ##..## ##..## ##..## ##..## .####.
V ##..## ##..## ##..## ##..## ##..## .####. ..##..
W ##...## ##...## ##...## ##.#.## ####### ###.### ##...##
X ##..## ##..## .####. ..##.. .####. ##..## ##..##
Y ##..## ##..## ##..## .####. ..##.. ..##.. ..##..
Z ###### ....## ...##. ..##.. .##... ##.... ######
[ #### ##.. ##.. ##.. ##.. ##.. ####
\\ ##.... .##... .##... ..##.. ...##. ...##. ....##
] #### ..## ..## ..## ..## ..## ####
^ ..##.. .####. ##..## ...... ...... ...... ......
_ ...... ...... ...... ...... ...... ###### ######
` ##. .## ... ... ... ... ...
a ...... ...... .####. ....## .##### ##..## .#####
b ##.... ##.... #####. ##..## ##..## ##..## #####.
c ...... ...... .####. ##.... ##.... ##.... .####.
d ....## ....## .##### ##..## ##..## ##..## .#####
e ...... ...... .####. ##..## ###### ##.... .####.
f ..###. .##... #####. .##... .##... .##... .##...
g ...... .##### ##..## ##..## .##### ....## .####.
h ##.... ##.... #####. ##..## ##..## ##..## ##..##
i ..##.. ...... .###.. ..##.. ..##.. ..##.. .####.
j ...##. ...... ..###. ...##. ...##. ...##. .###..
k ##.... ##.... ##..## ##.##. ####.. ##.##. ##..##
l .###.. ..##.. ..##.. ..##.. ..##.. ..##.. .####.
m ....... ....... ######. ##.#.## ##.#.## ##.#.## ##.#.##
n ...... ...... #####. ##..## ##..## ##..## ##..##
o ...... ...... .####. ##..## ##..## ##..## .####.
p ...... #####. ##..## ##..## #####. ##.... ##....
q ...... .##### ##..## ##..## .##### ....## ....##
r ...... ...... ##.### ####.. ##.... ##.... ##....
s ...... ...... .##### ##.... .####. ....## #####.
t .##... .##... #####. .##... .##... .##... ..###.
u ...... ...... ##..## ##..## ##..## ##..## .#####
v ...... ...... ##..## ##..## ##..## .####. ..##..
w ....... ....... ##.#.## ##.#.## ##.#.## ####### .##.##.
x ...... ...... ##..## .####. ..##.. .####. ##..##
y ...... ##..## ##..## ##..## .##### ....## .####.
z ...... ...... ###### ...##. ..##.. .##... ######
{ ..### .##.. .##.. ##... .##.. .##.. ..###
| .##. .##. .##. .##. .##. .##. .##.
} ###.. ..##. ..##. ...## ..##. ..##. ###..
~ ...... ...... .##..# ###### #..##. ...... ......
"""


def font():
    shapes = {line[0]: line[2:].split(' ') for line in FONT.strip('\n').split('\n')}
    tiles = [grid(8, 8, 0)]
    for code in range(33, 127):
        rows, g = shapes[chr(code)], grid(8, 8, 0)
        left = (7 - len(rows[0])) // 2 + (len(rows[0]) < 6)
        left = min(left, 7 - len(rows[0]))
        for y, r in enumerate(rows):
            for x, c in enumerate(r):
                if c == '#':
                    g[y][x + left] = y + 1
        for y in range(7, 0, -1):               # the dark edge
            for x in range(7, 0, -1):
                if g[y][x] == 0 and any(0 < g[y - j][x - i] < 8 for i, j in ((1, 1), (0, 1), (1, 0))):
                    g[y][x] = 8
        tiles.append(g)
    ball = grid(8, 8, 0)                        # 127: a small bubble
    stamp(ball, 1, 1, [' ab ', 'a  c', 'b  c', ' cc '], {'a': 1, 'b': 3, 'c': 6})
    return tiles + [ball]


# ---- the other tiles

DIGIT = {c: int(c, 16) for c in '123456789abcdef'}


def tile(text):
    g = grid(8, 8, 0)
    stamp(g, 0, 0, text.split(), DIGIT)
    return g


def small(ch):
    """A round bubble with a letter of 4x5. 1 to 4 bubble, 5 to 7 letter, 8 its shadow."""
    g = tile('..1122.. .1....3. 1......3 1......3 2......4 2......4 .3....4. ..3344..')
    if ch:
        shape = {'E': '#### #... ###. #... ####', 'X': '#..# #..# .##. #..# #..#', 'T': '#### .##. .##. .##. .##.',
                 'N': '#..# ##.# #### #.## #..#', 'D': '###. #..# #..# #..# ###.'}[ch].split()
        for y in range(1, 7):
            for x in range(1, 7):
                if g[y][x] == 0:
                    g[y][x] = 8
        for y, r in enumerate(shape):
            for x, c in enumerate(r):
                if c == '#':
                    g[y + 2 - (y > 9)][x + 2] = 5 if y < 2 else 6 if y < 4 else 7
    else:
        for y in range(8):
            for x in range(8):
                g[y][x] = 9 if g[y][x] else 0
        g[2][2] = 10
    return g


def water(shift):
    """Flowing water: long waves that move to the right and join at the sides."""
    g = grid(8, 8, 6)
    for y in range(8):
        for x in range(8):
            w = (x - shift + (0, 1, 2, 2, 4, 5, 6, 6)[y]) % 8
            g[y][x] = (5, 4, 3, 4, 6, 7, 7, 6)[w] if y % 4 else (6, 5, 4, 5, 6, 7, 7, 7)[w]
    return g


def surface(shift):
    g = water(shift)
    for x in range(8):
        top = (2, 1, 1, 2, 3, 3, 3, 3)[(x - shift) % 8]
        for y in range(top + 2):
            g[y][x] = 0 if y < top else 1 if y == top else 3
    return g


def others():
    return [
        tile('...3.... ...32... .3.33..3 .3343.33 33454333 34565433 45676544 56777655'),
        tile('.....3.. ..3.33.. ..3343.. 3.34433. 33455433 34566543 45677654 56777665'),
        water(0), water(4), surface(0), surface(4),
        tile('...3.... ...33... ..3443.. ..3553.. .345643. .356753. .346643. ..3333..'),
        # a dragon's head that looks to the right: spines, eye, snout, jaw
        tile('..2.22.. .2.2223. ..229833 2.229833 .2222333 ..233383 2.33888. .333333.'),
        *[small(c) for c in 'EXTND'], small(None),
    ]


WHITE = [0x777, 0x777, 0x767, 0x667, 0x557, 0x446, 0x335, 0x112]
TEXT = {
    1: [0x777, 0x674, 0x572, 0x371, 0x260, 0x250, 0x140, 0x020],
    2: [0x777, 0x577, 0x477, 0x367, 0x257, 0x147, 0x036, 0x013],
    3: [0x776, 0x764, 0x753, 0x732, 0x721, 0x710, 0x600, 0x200],
    4: [0x777, 0x776, 0x774, 0x772, 0x760, 0x750, 0x640, 0x210],
    5: [0x777, 0x767, 0x757, 0x747, 0x736, 0x725, 0x614, 0x202],
}
FIRE = [0x200, 0x400, 0x700, 0x720, 0x740, 0x761, 0x775, 0x300]
WATER = [0x777, 0x677, 0x477, 0x267, 0x157, 0x146, 0x035, 0x013]
HEAD_GREEN = [0x774, 0x572, 0x260, 0x140, 0, 0, 0, 0x020, 0x777, 0x777]
HEAD_BLUE = [0x777, 0x477, 0x157, 0x035, 0, 0, 0, 0x003, 0x777, 0x777]
LETTER_GREEN = [0x777, 0x573, 0x360, 0x140, 0x777, 0x774, 0x760, 0x020, 0x131, 0x353]
LETTER_BLUE = [0x777, 0x477, 0x157, 0x035, 0x777, 0x774, 0x760, 0x003, 0x124, 0x346]


def glow(first, last):
    """Seven steps from one colour to the other, and a dark edge."""
    a, b = ([c >> s & 7 for s in (8, 4, 0)] for c in (first, last))
    steps = [sum(int(p + (q - p) * n / 6 + .5) << s for p, q, s in zip(a, b, (8, 4, 0))) for n in range(7)]
    return steps + [sum(q // 3 << s for q, s in zip(b, (8, 4, 0)))]


def palettes():
    out = [WHITE] + [TEXT[n] for n in range(1, 6)] + [FIRE, WATER, HEAD_GREEN, HEAD_BLUE, LETTER_GREEN, LETTER_BLUE,
                                                     glow(0x777, 0x760), glow(0x775, 0x730), glow(0x777, 0x724), glow(0x777, 0x067)]
    return [[0x707] + p + [0] * (15 - len(p)) for p in out]


# ---- the files

def pack(cells):
    flat = [v for r in cells for v in r]
    return bytes(a << 4 | b for a, b in zip(flat[::2], flat[1::2]))


def entry(c):
    r, g, b = c >> 8, c >> 4 & 7, c & 7
    return bytes((r << 5 | g << 2 | b >> 1, b & 1))


def show(path, tiles, colours, columns, s=6):
    """colours(n) is the list of colours of tile n, or None for a hole. On black, then on a wall."""
    size = len(tiles[0])
    rows = -(-len(tiles) // columns)
    im = Image.new('RGB', (columns * (size + 1), 2 * rows * (size + 1)))
    for k, back in enumerate(((0, 0, 0), (72, 109, 182))):
        im.paste(back, (0, k * rows * (size + 1), im.width, (k + 1) * rows * (size + 1)))
        for n, t in enumerate(tiles):
            for y, r in enumerate(t):
                for x, v in enumerate(r):
                    c = colours(n)[v]
                    if c is not None:
                        im.putpixel((n % columns * (size + 1) + x, (k * rows + n // columns) * (size + 1) + y), rgb(c))
    im.resize((im.width * s, im.height * s), 0).save(os.path.join(SHEETS, path))


def main():
    os.makedirs(OUT, exist_ok=True)
    os.makedirs(SHEETS, exist_ok=True)
    balls, tiles, pals = bubbles(), font() + others(), palettes()
    for name, data in (('bubbles.bin', b''.join(map(pack, balls))), ('tiles.bin', b''.join(map(pack, tiles))),
                       ('tilepal.bin', b''.join(entry(c) for p in pals for c in p))):
        with open(os.path.join(OUT, name), 'wb') as f:
            f.write(data)
        print(name, len(data))
    ball = [None if n == NONE else c for n, c in enumerate(BUBBLES)]
    show('own-bubbles.png', balls, lambda n: ball, 9, 7)
    use = {96: 6, 97: 6, 98: 7, 99: 7, 100: 7, 101: 7, 102: 6, 103: 8}

    def colours(n):
        p = use.get(n, 10) if n > 95 else (0, 1, 2, 3, 4, 5)[n // 16]
        return [None] + pals[p][1:]
    show('own-tiles.png', tiles, colours, 16, 7)
    show('own-text.png', [tiles[ord(c) - 32] if ord(c) < 128 else None for p in range(16) for c in 'ROUND 12 READY! Go'],
         lambda n: [None] + pals[n // 18][1:], 18, 4)
    show('own-blue.png', tiles[103:110] * 2, lambda n: [None] + pals[(8, 10, 9, 11)[n // 7 * 2 + (n % 7 > 0)]][1:], 7, 8)


if __name__ == '__main__':
    main()
