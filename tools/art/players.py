#!/usr/bin/env python3
"""Paints art/bub/*.png, colour group 0."""
from canvas import HOLE, Canvas
from palette import SPRITES, table

PALETTE = table(SPRITES)
BODY, BELLY, SPINE, BOOT = [1, 2, 4], [6, 7], [8, 9, 10], [11, 12]


def start(name):
    c = Canvas('bub/' + name)
    c.ramp('G', BODY, 'plane', 5, 0, 13, 14)
    c.ramp('W', BELLY, 'plane', 7, 9, 12, 14)
    c.ramp('S', SPINE)
    c.ramp('B', BOOT)
    c.lit(5)
    # dark areas that are not at the edge are the body
    for x, y in c.cells():
        if c.cell[y][x] == 0:
            near = [c.at(x + i, y + j) for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1))]
            if x > 4 and None not in near:
                c.cell[y][x] = 'G'
    c.lit('S', (0, 1, 3, 8))
    c.lit('S', (4, 1, 5, 2))
    return c


def belly(c, first):
    """The front of the body and the boots, from the original's light parts."""
    c.lit('W', (6, first, 13, 13))
    c.solid('W', (9, 13, 12, 13))
    c.lit('B', (6, 14, 9, 15))
    c.lit('B', (10, 15, 13, 15))
    c.put(4, (13, 11), (13, 13), (13, 14), (13, 15))


def standing():
    c = start('stand_r1')
    belly(c, 10)
    c.lit('B', (7, 13, 8, 13))
    c.lit(13, (7, 5, 13, 8))
    c.lit('W', (8, 9, 14, 9))
    c.put(4, (13, 4), (13, 5), (12, 3))
    c.put(14, (8, 6), (8, 7), (12, 6), (12, 7))
    c.put(15, (14, 8), (14, 9), (7, 8))
    return c


def step(c):
    """The other foot is in front: the near boot goes down and the far one up."""
    c.move((6, 13, 9, 14), 0, 1, 0)
    c.row(13, 6, 'GGWW')
    c.row(14, 9, '0BBB')
    c.row(15, 10, '000')
    return c


def breathing():
    c = start('breath_r')
    belly(c, 10)
    c.lit('B', (8, 13, 8, 13))
    c.lit(13, (7, 4, 13, 7))
    c.put(14, (8, 5), (8, 6), (11, 5), (12, 6))
    c.lit(15, (8, 8, 10, 9))
    return c


def mouth_open():
    c = start('open_r')
    belly(c, 11)
    c.lit('B', (8, 13, 8, 13))
    c.lit(13, (8, 2, 11, 4))
    c.put(14, (9, 3), (10, 3))
    c.lit(15, (6, 5, 10, 9))
    c.put(4, (12, 2), (12, 3), (7, 4), (11, 4))
    c.lit(4, (0, 11, 2, 15))
    return c


def dying(name, dome, back, eyes):
    """dome is the row where the body starts, below the stars. The spines are
    from column back on, and eyes are the middles of the crossed eyes."""
    c = Canvas('bub/' + name)
    c.ramp('G', [2, 4, 5], 'plane', 4, 6, 12, 16)
    c.ramp('S', SPINE)
    c.lit(10)
    c.lit('G', (3, dome, 15, 15))
    c.lit('G', (0, dome + 3, 3, 15))
    for x, y in c.cells((1, dome + 1, 14, 15)):
        if c.cell[y][x] == 0 and HOLE not in (c.at(x - 1, y), c.at(x + 1, y), c.at(x, y - 1)):
            c.cell[y][x] = 1
    c.lit('S', (back, dome + 1, 15, 15))
    for ex, ey in eyes:
        for x, y in c.cells((ex - 1, ey - 1, ex + 1, min(15, ey + 1))):
            c.cell[y][x] = 13 if c.ink[y][x] else 14
    return c


def pictures():
    out = {'dies1': dying('dies1', 7, 9, ((4, 14), (4, 10))), 'dies2': dying('dies2', 7, 10, ((6, 10), (6, 13)))}
    for name, c in (('stand_r1', standing()), ('stand_r2', step(standing())),
                    ('breath_r', breathing()), ('open_r', mouth_open())):
        out[name] = c
        out[name.replace('_r', '_l')] = c.mirror()
    return out


if __name__ == '__main__':
    for name, c in pictures().items():
        c.shade().save('bub/' + name, PALETTE)
