"""Paints over a picture of the original, a region at a time.

A Canvas has the original's pixels, ink (True where a bit is set) and hole
(True where the picture is transparent). A cell is a number, the index inside
the picture's group, or a letter, a material. shade() gives each material the
steps of its ramp, with the light from the top left.
"""
import os
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(1, os.path.join(ROOT, 'tools', 'map'))
import orig  # noqa: E402
import pictures  # noqa: E402

from palette import CLEAR  # noqa: E402

TABLE = {p['id']: p for p in pictures.table()['pictures']}
HOLE = None


def original(name):
    """(ink, hole) of a picture, rows of True and False."""
    p = TABLE[name]
    at, wide, masked = int(p['address'], 16), p['width_bytes'], p.get('masked')
    ink, hole = [], []
    for y in range(p['height']):
        a, b = [], []
        for x in range(wide * 8):
            n = y * wide + x // 8
            bit = 7 - x % 8
            if masked:
                b.append(bool(orig.MEM[at + 2 * n] >> bit & 1))
                a.append(bool(orig.MEM[at + 2 * n + 1] >> bit & 1))
            else:
                b.append(False)
                a.append(bool(orig.MEM[at + n] >> bit & 1))
        ink.append(a)
        hole.append(b)
    return ink, hole


class Canvas:
    def __init__(self, name, base=0):
        """base is added to every index when the picture is saved."""
        self.ink, self.hole = original(name)
        self.h, self.w = len(self.ink), len(self.ink[0])
        self.base = base
        # masked: where a hole has ink, the original XORs a pixel. It is part of it.
        self.cell = [[HOLE if self.hole[y][x] and not self.ink[y][x] else (1 if self.ink[y][x] else 0)
                      for x in range(self.w)] for y in range(self.h)]
        self.ramps = {}

    def cells(self, box=None):
        x0, y0, x1, y1 = box or (0, 0, self.w - 1, self.h - 1)
        return [(x, y) for y in range(y0, y1 + 1) for x in range(x0, x1 + 1)]

    def at(self, x, y):
        return self.cell[y][x] if 0 <= x < self.w and 0 <= y < self.h else HOLE

    def lit(self, what, box=None):
        """what on the set bits of the original."""
        for x, y in self.cells(box):
            if self.ink[y][x]:
                self.cell[y][x] = what

    def unlit(self, what, box=None):
        """what on the clear bits that are part of the picture."""
        for x, y in self.cells(box):
            if not self.ink[y][x] and self.cell[y][x] is not HOLE:
                self.cell[y][x] = what

    def solid(self, what, box=None):
        """what on all of the picture in a box."""
        for x, y in self.cells(box):
            if self.cell[y][x] is not HOLE:
                self.cell[y][x] = what

    def flood(self, what, *seeds):
        """what on the area of equal bits around each seed."""
        for sx, sy in seeds:
            bit, todo, seen = self.ink[sy][sx], [(sx, sy)], set()
            while todo:
                x, y = todo.pop()
                if (x, y) in seen or not (0 <= x < self.w and 0 <= y < self.h):
                    continue
                if self.ink[y][x] != bit or self.cell[y][x] is HOLE:
                    continue
                seen.add((x, y))
                todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
            for x, y in seen:
                self.cell[y][x] = what

    def put(self, what, *places):
        for x, y in places:
            if 0 <= x < self.w and 0 <= y < self.h:
                self.cell[y][x] = what

    def row(self, y, x, what):
        """Digits of indexes and letters of materials; . keeps, _ is a hole."""
        for n, c in enumerate(what):
            if c != '.' and 0 <= x + n < self.w:
                self.cell[y][x + n] = HOLE if c == '_' else int(c, 16) if c in '0123456789abcdef' else c

    def cut(self, line=0):
        """A plain picture: its paper becomes a hole, but for a line around the ink."""
        todo = [(x, y) for x, y in self.cells() if x in (0, self.w - 1) or y in (0, self.h - 1)]
        seen = set()
        while todo:
            x, y = todo.pop()
            if (x, y) in seen or not (0 <= x < self.w and 0 <= y < self.h) or self.ink[y][x]:
                continue
            seen.add((x, y))
            todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
        for x, y in seen:
            near = any(0 <= x + i < self.w and 0 <= y + j < self.h and self.ink[y + j][x + i]
                       for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            self.cell[y][x] = line if near else HOLE

    def ramp(self, letter, steps, how='edge', *a):
        """How shade() paints a material: steps from dark to light, and
        edge: from the lit edge of the area to the far one
        plane x0 y0 x1 y1: bands across a line from the light to the dark
        ball cx cy r: a sphere"""
        self.ramps[letter] = (steps, how, a)

    def level(self, x, y, letter):
        """0 dark to 1 light"""
        steps, how, a = self.ramps[letter]
        if how == 'edge':
            near = far = 0
            while near < 9 and self.at(x - near - 1, y - near - 1) == letter and self.at(x, y - near - 1) == letter:
                near += 1
            while far < 9 and self.at(x + far + 1, y + far + 1) == letter and self.at(x, y + far + 1) == letter:
                far += 1
            return 1 - (near + .5) / (near + far + 1)
        if how == 'plane':
            x0, y0, x1, y1 = a
            dx, dy = x1 - x0, y1 - y0
            return 1 - ((x - x0) * dx + (y - y0) * dy) / (dx * dx + dy * dy)
        cx, cy, r = a
        dx, dy = (x - cx) / r, (y - cy) / r
        z = max(0, 1 - dx * dx - dy * dy) ** .5
        return max(0, .30 - .52 * dx - .56 * dy + .38 * z)

    def shade(self):
        new = [r[:] for r in self.cell]
        for x, y in self.cells():
            c = self.cell[y][x]
            if isinstance(c, str):
                steps = self.ramps[c][0]
                new[y][x] = steps[max(0, min(len(steps) - 1, int(self.level(x, y, c) * len(steps))))]
        self.cell = new
        return self

    def copy(self):
        c = Canvas.__new__(Canvas)
        c.__dict__.update(self.__dict__)
        c.cell = [r[:] for r in self.cell]
        c.ramps = dict(self.ramps)
        return c

    def mirror(self):
        """The other way round. Do it before shade(), to keep the light at the left."""
        c = self.copy()
        c.cell = [r[::-1] for r in self.cell]
        w = self.w - 1
        for k, (steps, how, a) in self.ramps.items():
            if how == 'ball':
                c.ramps[k] = (steps, how, (w - a[0], a[1], a[2]))
            elif how == 'plane':
                c.ramps[k] = (steps, how, (w - a[2], a[1], w - a[0], a[3]))
        return c

    def move(self, box, dx, dy, fill=HOLE):
        """Takes what is in a box to another place."""
        had = {(x, y): self.cell[y][x] for x, y in self.cells(box)}
        for x, y in had:
            self.cell[y][x] = fill
        for (x, y), v in had.items():
            if v is not HOLE and 0 <= x + dx < self.w and 0 <= y + dy < self.h:
                self.cell[y + dy][x + dx] = v

    def swap(self, change):
        """Other numbers for some cells, {old: new}."""
        self.cell = [[change.get(c, c) for c in r] for r in self.cell]

    def save(self, name, palette):
        im = Image.new('P', (self.w, self.h))
        im.putpalette(palette)
        im.putdata([CLEAR if c is HOLE else self.base + c for r in self.cell for c in r])
        path = os.path.join(ROOT, 'art', name + '.png')
        os.makedirs(os.path.dirname(path), exist_ok=True)
        im.save(path)
