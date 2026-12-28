#!/usr/bin/env python3
"""Paints the shots (group 11), the boss (12), the two prizes (13), the items
(the colours of `common`) and the walls (160 to 167).
"""
from canvas import Canvas
from palette import COMMON, ITEM, SPRITES, WALL, table

PALETTE = table(SPRITES)


def shots():
    out = {}

    def new(name, line):
        c = out['shot/' + name] = Canvas('shot/' + name, 176)
        c.cut(line)
        return c

    for n, cx in ((1, 5.5), (2, 9.5)):
        c = new('stone%d' % n, 0)
        c.unlit(1, (2, 5, 13, 14))
        c.ramp('S', [1, 2, 2, 4], 'ball', cx, 9.5, 6.5)
        c.lit('S')
        for x, y in c.cells():          # outside the stone again
            if (x - cx) ** 2 + (y - 9.5) ** 2 > 42 and not c.ink[y][x]:
                near = any(0 <= x + i < 16 and 0 <= y + j < 16 and c.ink[y + j][x + i] for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)))
                c.cell[y][x] = 0 if near else None
    for side in 'lr':
        for n in (1, 2):
            c = new('fire_%s%d' % (side, n), 5)
            # white hot in front, red at the tail
            c.ramp('F', [6, 6, 7, 7, 8, 8], 'plane', *((3, 8, 15, 8) if side == 'l' else (12, 8, 0, 8)))
            c.unlit(5)
            c.lit('F')
    for n in (1, 2, 3, 4):
        c = new('bottle%d' % n, 9)
        c.lit(11)
        around = outside(c)

        def deep(x, y, far):
            return not any((x + i, y + j) in around or not (0 <= x + i < 16 and 0 <= y + j < 16)
                           for i in range(-far, far + 1) for j in range(-far, far + 1) if abs(i) + abs(j) <= far)
        for x, y in c.cells():
            if deep(x, y, 1):
                c.cell[y][x] = 7 if deep(x, y, 3) else 10       # the drink, the glass
    for n in (1, 2):
        c = new('beam%d' % n, 12)
        for y in range(16):
            c.row(y, 6, 'dede'[y % 2:][:1] + ('ee' if n == 1 or y % 4 < 2 else 'dd') + 'd')
        c.row(15, 6, 'cddc')
    for n in (1, 2):
        c = new('bolt%d' % n, 6)
        c.unlit(8 if n == 1 else 15, (3, 2, 12, 13))
        c.lit(15 if n == 1 else 8)
        d = Canvas('shot/bolt1')
        d.cut()
        for x, y in c.cells():          # only what the line goes round is filled
            if not c.ink[y][x] and d.cell[y][x] is None:
                c.cell[y][x] = None
            elif not c.ink[y][x] and (x, y) in outside(d):
                c.cell[y][x] = 6
    return out


def outside(c):
    """The clear cells that can be reached from the edge of a picture."""
    todo, seen = [(0, 0), (c.w - 1, 0), (0, c.h - 1), (c.w - 1, c.h - 1)], set()
    while todo:
        x, y = todo.pop()
        if (x, y) in seen or not (0 <= x < c.w and 0 <= y < c.h) or c.ink[y][x]:
            continue
        seen.add((x, y))
        todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return seen


def big():
    b = Canvas('big/boss', 192)
    b.cut()
    b.ramp('R', [1, 2, 2, 4], 'plane', 9, 0, 30, 22)            # the hood
    b.ramp('T', [2, 4, 5], 'plane', 4, 5, 20, 14)               # its edge
    b.ramp('F', [7, 8, 8, 9], 'plane', 2, 16, 16, 25)           # the face
    b.ramp('N', [14, 15, 15, 15], 'ball', 2.8, 17.6, 3)          # the nose
    b.ramp('E', [7, 8, 9], 'ball', 20, 18, 4)
    b.ramp('B', [1, 2, 4, 4], 'plane', 2, 26, 14, 33)
    b.ramp('S', [10, 11], 'plane', 8, 26, 16, 31)
    for x, y in b.cells((4, 6, 23, 30)):                        # nothing is open inside the face
        if not b.ink[y][x]:
            b.cell[y][x] = 0
    b.flood('R', (12, 0), (29, 4), (30, 19))
    b.flood('T', (8, 4))
    b.flood(13, (8, 7), (14, 7))
    b.unlit(12, (7, 9, 14, 14))
    b.flood(13, (9, 10), (8, 11), (12, 10), (11, 11))
    b.flood('F', (5, 16), (12, 19), (9, 15), (8, 16), (18, 15))
    b.flood('N', (3, 16))
    b.flood('E', (20, 18))
    b.flood('B', (4, 28), (1, 27), (28, 29))
    b.flood('S', (10, 26))
    b.solid(14, (17, 23, 21, 28))                               # the open mouth
    b.solid(15, (17, 26, 19, 28))

    d = Canvas('big/diamond', 208)
    d.cut()
    # the facets of the crown, then those of the point, from the left
    for x, y, light in ((3, 14, 5), (12, 9, 6), (22, 12, 4), (28, 13, 5),
                        (3, 17, 4), (11, 18, 5), (18, 18, 2), (28, 17, 1)):
        d.flood(light, (x, y))
    d.lit(6, (2, 12, 4, 13))
    d.put(15, (12, 9), (13, 9), (12, 10), (24, 11), (25, 10), (3, 14), (4, 13))
    d.unlit(1, (1, 16, 30, 16))
    return {'big/boss': b, 'big/diamond': d, 'big/fruit': fruit()}


def fruit():
    c = Canvas('big/fruit', 208)
    c.cut(7)
    c.ramp('F', [7, 8, 9, 9, 10, 11], 'ball', 14, 18, 16)
    c.ramp('L', [12, 13, 14], 'plane', 19, 1, 29, 8)
    c.lit('F')
    c.lit('L', (17, 1, 31, 5))
    c.lit('L', (18, 6, 20, 8))
    for x, y in c.cells((15, 4, 24, 9)):
        if not c.ink[y][x]:
            c.cell[y][x] = 12
    c.unlit(15, (8, 9, 14, 14))
    return c


ITEMS = table(COMMON)
WALLS = table(WALL, 160)
LINE = ITEM['line'][0]


def items():
    out = {}

    def new(n, **ramps):
        """ramps: LETTER='name of a ramp' or (name, how, numbers ...)"""
        c = out['item/%02d' % n] = Canvas('item/%02d' % n)
        c.cut(LINE)
        c.unlit(LINE)
        for letter, r in ramps.items():
            name, how = (r, ()) if isinstance(r, str) else (r[0], r[1:])
            c.ramp(letter, ITEM[name][1:], *(how or ('plane', 2, 1, 14, 15)))
        return c

    grey, red, green, gold, cream = (ITEM[k] for k in ('grey', 'red', 'green', 'gold', 'cream'))

    c = new(0, P=('pink', 'ball', 8, 11, 6), W=('purple', 'plane', 0, 8, 15, 14))   # a sweet in its paper
    c.lit('P')
    c.lit('W', (0, 8, 3, 14))
    c.lit('W', (13, 8, 15, 14))

    c = new(1, B=('cyan', 'ball', 8, 9, 5.5), G='gold')                 # a teapot
    c.lit('B')
    c.lit('G', (0, 4, 3, 8))
    c.lit('G', (13, 4, 15, 12))
    c.lit('G', (6, 2, 9, 4))
    c.lit('G', (4, 14, 12, 14))

    c = new(2, R='gold', T='red')                                       # a cane
    c.lit('R')
    c.lit('T', (3, 7, 12, 10))

    c = new(3, R=('red', 'ball', 7.5, 7, 9), W=('grey', 'ball', 7.5, 7, 9), S='brown')      # an umbrella
    c.lit('R')
    c.flood('W', (7, 3))
    c.lit('S', (4, 9, 9, 15))

    c = new(4, G='gold', B=('blue', 'plane', 4, 4, 11, 11))             # a cross
    c.unlit('B', (7, 1, 8, 14))
    c.unlit('B', (1, 6, 14, 7))
    c.lit('G')

    c = new(5, P='pink', G='gold', R=('red', 'ball', 7.5, 9, 7))        # a heart to open
    c.unlit(ITEM['pink'][1])
    c.lit('P')
    c.lit('G', (5, 1, 10, 13))
    c.lit('P', (0, 0, 4, 9))
    c.lit('P', (11, 0, 15, 9))
    for x, y in outside(c):
        c.cell[y][x] = None
        if any((x + i, y + j) not in outside(c) and 0 <= x + i < 16 and 0 <= y + j < 16
               for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1))):
            c.cell[y][x] = LINE

    c = new(6, G='gold', R='red', W=('grey', 'plane', 0, 0, 18, 18))    # a clock
    for x, y in c.cells((4, 2, 13, 11)):
        c.cell[y][x] = 'W' if not c.ink[y][x] else c.cell[y][x]
    c.lit('G')
    c.lit(LINE, (8, 3, 11, 7))
    c.lit('R', (0, 13, 4, 15))
    c.lit('R', (12, 13, 15, 15))

    c = new(7, L=('purple', 'plane', 2, 8, 13, 15), G='cyan', C='brown')        # a potion
    c.lit('G')
    c.lit('L', (0, 8, 15, 15))
    c.lit('C', (5, 0, 10, 1))
    c.unlit(ITEM['cyan'][1], (6, 1, 8, 4))
    c.unlit(ITEM['purple'][4], (4, 9, 4, 14))

    c = new(8, R=('red', 'plane', 2, 5, 12, 15), W='grey', L='cream')   # a shoe
    c.lit('R')
    c.lit('W', (0, 13, 15, 15))
    c.lit('L', (7, 4, 11, 8))

    c = new(9, D=('cyan', 'ball', 8, 3, 5), G='gold')                   # a ring
    c.lit('G')
    c.lit('D', (3, 1, 12, 5))

    c = new(10, Y=('gold', 'plane', 6, 5, 12, 13), S='green')           # a banana
    c.lit('Y')
    c.lit('S', (9, 0, 15, 3))

    c = new(11, L='green')                                              # a peach
    c.ramp('P', [red[2], ITEM['orange'][3], red[3], red[4], ITEM['orange'][4]], 'ball', 7, 7, 8.5)
    c.lit('P')
    c.lit('L', (5, 13, 8, 14))
    c.lit('L', (6, 15, 10, 15))
    c.lit('L', (5, 12, 6, 12))

    c = new(12, O=('orange', 'plane', 4, 0, 13, 10), S='brown')         # an ice lolly
    c.lit('O')
    c.lit('S', (6, 11, 10, 15))
    c.unlit(ITEM['cream'][4], (5, 1, 6, 3))

    c = new(13, Y='gold', R=('red', 'plane', 3, 6, 13, 15))             # chips
    c.lit('Y')
    c.lit('R', (0, 6, 15, 15))
    c.unlit(cream[3], (6, 9, 10, 11))

    c = new(14, B=('orange', 'ball', 7.5, 6, 9), M=('brown', 'plane', 2, 9, 13, 11), L='green', U=('orange', 'plane', 2, 11, 13, 17))
    c.lit('B')                                                          # a burger
    c.lit('L', (0, 9, 15, 10))
    c.unlit(ITEM['brown'][1], (0, 9, 15, 13))
    c.lit('U', (0, 12, 15, 15))
    c.unlit(cream[4], (2, 1, 13, 6))

    c = new(15, C=('cream', 'plane', 0, 5, 20, 15), J='pink', S='red')  # a slice of cake
    c.lit('C')
    c.lit('J', (0, 9, 15, 11))
    c.unlit(ITEM['pink'][1], (0, 8, 15, 11))
    c.lit('S', (9, 0, 15, 4))
    c.unlit(ITEM['brown'][2], (1, 13, 15, 13))

    c = new(16, B=('red', 'plane', 2, 9, 13, 16), S='grey', W='gold')   # soup
    c.lit('B')
    c.lit('S', (0, 0, 15, 7))
    c.lit('W', (0, 8, 15, 8))
    c.unlit(ITEM['red'][1], (3, 11, 12, 11))

    c = new(17, C=('cream', 'plane', 2, 1, 14, 11), B=('orange', 'plane', 2, 8, 13, 14))        # a pudding
    c.lit('C')
    c.lit('B', (0, 10, 15, 13))
    c.unlit(ITEM['orange'][1], (2, 9, 13, 12))

    c = new(18, O=('orange', 'ball', 7.5, 8, 8.5), L='green')           # a fruit
    for x, y in c.cells((0, 4, 15, 9)):
        if c.ink[y][x] or c.cell[y][x] == LINE and x not in (0, 15):
            c.cell[y][x] = 'O'
    c.lit('O')
    c.lit('L', (6, 0, 13, 2))

    c = new(19, D='cyan')                                               # a diamond
    c.lit('D')
    c.unlit(ITEM['cyan'][1], (4, 4, 13, 7))
    c.put(ITEM['cyan'][4], (3, 3), (4, 3), (2, 4), (3, 4))

    c = new(20, G='gold')                                               # a crown
    c.lit('G')
    for x, y in c.cells((1, 7, 14, 10)):
        if not c.ink[y][x] and c.cell[y][x] is not None:
            c.cell[y][x] = red[2]
    c.unlit(ITEM['cyan'][2], (3, 14, 12, 14))

    c = new(21, G=('gold', 'plane', 2, 6, 13, 13), S='cream', B='brown')        # a pot with a shine
    c.lit('G')
    c.lit('S', (0, 0, 15, 4))
    c.solid(ITEM['brown'][1], (5, 14, 15, 15))
    c.lit('B', (0, 13, 15, 15))
    return out


def walls():
    """Ink stands up from the wall: a bright edge at its top and left, a dark one
    at its foot, and its shadow on the ground. The edges go round to the other
    side, so that the tiles join."""
    out = {}
    for n in range(5):
        c = out['wall/%d' % n] = Canvas('wall/%d' % n, 160)
        ink = c.ink
        for x, y in c.cells():
            up, left = ink[y - 1][x], ink[y][x - 1]
            down, right = ink[(y + 1) % 8][x], ink[y][(x + 1) % 8]
            if ink[y][x]:
                v = 5 + (not up) + (not left) - (not down) - (not right)
            else:
                v = 2 - up - left + (down and right and not up and not left)
            if n == 1:                      # too fine for all the steps
                v = (5 + (not up)) if ink[y][x] else 2 - up
            c.cell[y][x] = max(0, min(7, v))
    return out


if __name__ == '__main__':
    for pictures, palette in ((shots(), PALETTE), (big(), PALETTE), (items(), ITEMS), (walls(), WALLS)):
        for name, c in pictures.items():
            c.shade().save(name, palette)
