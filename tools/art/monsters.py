#!/usr/bin/env python3
"""Paints the monsters: walker, thrower, flyer, whale, hopper, drunk, wizard,
invader, dead and skull. Each has half of a colour group, palette.py says what
its indexes are. The pictures that look to the left are those to the right,
turned before the light is put on.
"""
from canvas import HOLE, Canvas
from palette import SPRITES, table

PALETTE = table(SPRITES)


def pair(group, first, second):
    return {group + '/r1': first, group + '/r2': second,
            group + '/l1': first.mirror(), group + '/l2': second.mirror()}


def walker():
    c = Canvas('walker/r1', 32)
    c.ramp('B', [2, 4, 5], 'plane', 2, 1, 13, 11)
    c.ramp('D', [1, 2], 'plane', 2, 9, 13, 15)
    c.ramp('Y', [7, 6])
    c.lit('B')
    # the lower part is one darker band
    c.solid('D', (2, 11, 13, 13))
    c.put(0, (1, 11), (1, 12), (1, 13), (14, 11), (14, 12), (14, 13), (15, 11), (15, 13))
    c.row(11, 14, '0_')
    c.row(13, 14, '0_')
    # the key at its back
    c.lit('Y', (1, 8, 2, 9))
    c.lit('Y', (4, 8, 5, 9))
    c.lit('Y', (2, 14, 5, 15))
    c.lit('Y', (1, 15, 1, 15))
    c.lit('Y', (9, 14, 13, 14))
    two = c.copy()
    # the far foot is down, the near one up; the key turns
    two.row(14, 1, '00YYYY0000YYYY0')
    two.row(15, 0, '___0000_0YYYYY0')
    two.row(7, 1, '000B')
    two.row(8, 0, '_0YY0Y0')
    two.row(9, 0, '_0YY0Y0')
    two.row(10, 1, '000B')
    return pair('walker', c, two)


def thrower():
    c = Canvas('thrower/r1', 40)
    c.ramp('W', [1, 2, 3, 3], 'plane', 2, 0, 13, 14)
    c.ramp('F', [5, 4])
    c.ramp('B', [7, 6])
    c.lit('W')
    c.lit('B', (0, 13, 3, 14))
    c.lit('B', (9, 13, 14, 15))
    c.lit('F', (10, 10, 14, 11))        # the hand
    c.lit(3, (8, 5, 11, 6))             # the eye
    c.put(7, (9, 6), (10, 6))
    c.put(6, (10, 5))
    two = c.copy()
    two.row(12, 0, '_0WW')
    two.row(13, 0, '_00BBB')
    two.row(14, 0, '_0BBBB0W0BBBB00_')
    two.row(15, 0, '__0000_00BBBBB0_')
    return pair('thrower', c, two)


def flyer():
    c = Canvas('flyer/r1', 48)
    c.ramp('P', [1, 2, 2, 4, 5], 'ball', 8, 8, 9)
    c.ramp('F', [2, 4, 5])
    c.lit('P')
    c.put(6, (7, 6), (7, 7), (6, 5), (7, 5))
    c.put(7, (11, 9), (12, 9), (13, 9), (14, 9))        # the lips
    c.put(7, (11, 11), (12, 11), (13, 11), (14, 11))
    two = c.copy()
    # the fin: down, then up
    for y, x, w in ((12, 1, 4), (13, 0, 5), (14, 0, 4)):
        c.row(y, x, 'F' * w)
    c.row(12, 4, '0')
    c.row(13, 5, '0')
    c.row(14, 4, '0')
    two.row(8, 0, '000')
    two.row(9, 0, 'FFF0')
    two.row(10, 0, '0FFFF0')
    two.row(11, 0, '_0FFF0')
    two.row(12, 0, '__0000')
    two.row(13, 0, '__0')
    two.row(14, 0, '__0')
    two.row(15, 0, '___0')
    return pair('flyer', c, two)


def whale():
    c = Canvas('whale/1', 56)
    c.ramp('P', [1, 2, 2, 3, 3, 4], 'ball', 7.5, 8, 9)
    c.ramp('Y', [6, 5])
    c.lit('P')
    c.solid('Y', (2, 13, 3, 14))
    c.solid('Y', (12, 13, 13, 14))
    c.put(7, (6, 7), (6, 8), (9, 7), (9, 8))
    c.put(4, (5, 7), (8, 7))
    out = {}
    # what spins on the head, and the fins
    for n, spin in enumerate(('55', '56', '66', '65')):
        d = c.copy()
        for y in range(4):
            d.row(y, 7, spin)
        for y, bright in ((6, n in (0, 1)), (7, n in (1, 2))):
            for x in (1, 14):
                d.cell[y][x] = 5 if bright else 6
            for x in (2, 13):
                d.cell[y][x] = 6 if bright else 0
        if n % 2:
            d.row(15, 0, '__000______000__')
        out['whale/%d' % (n + 1)] = d
    return out


def hopper():
    c = Canvas('hopper/r1', 64)
    c.ramp('O', [1, 2, 2, 4, 4, 5], 'ball', 7.5, 7, 9)
    c.ramp('S', [7, 6, 5], 'plane', 2, 11, 13, 11)
    c.lit('O')
    c.lit('S', (0, 11, 15, 15))
    c.lit(5, (6, 6, 8, 7))
    c.lit(5, (10, 6, 12, 7))
    two = c.copy()
    # the spring is pressed
    two.move((0, 0, 15, 11), 0, 2)
    return pair('hopper', c, two)


def drunk():
    c = Canvas('drunk/r1', 72)
    c.ramp('G', [1, 2, 3], 'plane', 2, 0, 13, 10)
    c.ramp('A', [1, 2, 3], 'plane', 0, 8, 6, 15)
    c.ramp('F', [5, 4, 4], 'plane', 7, 8, 14, 12)
    c.ramp('B', [5, 4])
    c.lit('G')
    c.lit('A', (0, 8, 6, 15))
    c.lit('F', (6, 9, 15, 11))
    c.lit('F', (9, 4, 13, 5))
    c.lit(6, (8, 6, 13, 7))
    c.put(7, (10, 8), (11, 8), (10, 9), (11, 9))        # the nose
    c.put(5, (11, 10), (13, 10))
    c.lit('B', (6, 13, 15, 15))
    two = c.copy()
    two.move((6, 13, 10, 15), 0, -1, 0)
    two.row(15, 6, '000')
    two.move((11, 13, 15, 14), 0, 1, 0)
    return pair('drunk', c, two)


def wizard():
    c = Canvas('wizard/r1', 80)
    c.ramp('Y', [1, 2, 4], 'plane', 2, 1, 13, 11)
    c.ramp('H', [2, 4])
    c.lit('Y')
    c.lit(5, (8, 6, 12, 7))
    c.solid(7, (6, 11, 12, 11))         # the mouth
    c.solid(6, (7, 11, 11, 11))
    c.solid(4, (5, 12, 11, 13))         # the belly
    c.solid(2, (5, 14, 11, 14))
    c.lit('H', (0, 7, 3, 9))
    c.lit('H', (0, 12, 3, 14))
    c.lit('H', (12, 11, 15, 15))
    two = c.copy()
    two.move((0, 11, 3, 15), 0, -1)
    two.row(15, 1, '_00000')
    two.row(14, 1, '00HH0')
    two.move((12, 11, 15, 14), 0, 1)
    two.row(11, 12, '00__')
    return pair('wizard', c, two)


def invader():
    c = Canvas('invader/1', 88)
    c.ramp('C', [1, 2, 2, 3], 'plane', 3, 1, 12, 11)
    c.ramp('M', [6, 5])
    c.lit('C')
    c.lit('M', (0, 12, 15, 15))
    c.lit('M', (0, 0, 3, 1))
    c.lit('M', (12, 0, 15, 1))
    c.put(4, (5, 7), (5, 8), (5, 9), (10, 7), (10, 8), (10, 9))
    two = c.copy()
    # the arms are up and the legs together
    two.move((0, 5, 1, 10), 0, -1)
    two.move((14, 5, 15, 10), 0, -1)
    two.move((0, 13, 5, 15), 1, 0)
    two.move((10, 13, 15, 15), -1, 0)
    return {'invader/1': c, 'invader/2': two}


def dead():
    out = {}
    feet = {1: ((4, 1, 6, 2), (10, 1, 13, 2)), 2: ((11, 7, 15, 10), (10, 11, 12, 13)), 3: ((11, 6, 13, 8), (0, 9, 3, 11))}
    for n in (1, 2, 3):
        c = Canvas('dead/%d' % n, 232)
        c.cut()
        c.ramp('P', [1, 2, 2, 3, 4], 'ball', 8, 8, 7.5)
        c.ramp('Y', [6])
        c.lit('P')
        for box in feet[n]:
            c.lit('Y', box)
        out['dead/%d' % n] = c
    # the crossed eyes
    for x, y in out['dead/1'].cells((3, 8, 8, 10)):
        out['dead/1'].cell[y][x] = 5 if out['dead/1'].ink[y][x] else 0
    return out


def skull():
    c = Canvas('skull/1', 224)
    c.ramp('W', [1, 2, 4, 5, 5], 'ball', 8, 8, 9)
    c.lit('W')
    # the small marks are not as dark as the eye and the jaw
    for x, y in c.cells((3, 4, 14, 15)):
        if c.cell[y][x] == 0 and all(c.at(x + i, y + j) == 'W' for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1))):
            c.cell[y][x] = 1
    c.put(6, (7, 7), (7, 8))
    two = c.copy()
    two.put(7, (7, 7), (7, 8))
    for x, y in two.cells((7, 10, 14, 12)):     # the jaw is shut
        if two.cell[y][x] is HOLE:
            two.cell[y][x] = 4
    return {'skull/1': c, 'skull/2': two}


if __name__ == '__main__':
    for make in (walker, thrower, flyer, whale, hopper, drunk, wizard, invader, dead, skull):
        for name, c in make().items():
            c.shade().save(name, PALETTE)
