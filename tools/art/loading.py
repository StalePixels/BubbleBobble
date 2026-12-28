#!/usr/bin/env python3
"""Paints art/loading/screen.png from the original's pixels and colours.

usage: tools/art/loading.py [--sheet]

Each pixel first gets a material: from its colour in the original, from flood
fills, and from where it is. A material has a ramp of colours, from dark to
light, and a rule for the step. Light comes from the top left. At the end, the
edges between two materials get one pixel of a colour between the two.
--sheet also writes build/sheets/loading.png, the original beside the result.
"""
import math
import os
import sys

sys.dont_write_bytecode = True
TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(TOP, 'tools'))
import config  # noqa: E402
import originals  # noqa: E402
import pictures  # noqa: E402
from PIL import Image  # noqa: E402

W, H, CLEAR = 256, 192, 227
ALL = [(x, y) for y in range(H) for x in range(W)]
SIDES = ((1, 0), (-1, 0), (0, 1), (0, -1))
AROUND = SIDES + ((1, 1), (-1, -1), (1, -1), (-1, 1))
LIGHT = (-.6, -.8)

BLACK, BLUE, RED, PINK, GREEN, CYAN, YELLOW, WHITE = range(8)


def ramp(text):
    """Colours as three digits: the levels of red, green and blue, 0 to 7."""
    return [tuple(int(n) for n in c) for c in text.split()]


SKY = ramp('001 001 002 002 102 102 102 203 203')
STAR = ramp('325 547 777')
RIM = ramp('510 620 730 740 751 762 774 776')
CLOUD = ramp('610 620 630 740 750 760 761 762 763 774 775')
LINE = ramp('200 310')
LETTER = ramp('002 003 004 005 015 026 037 157 377')
GLINT = ramp('367 777')
GREENS = ramp('010 020 030 040 150 160 261 372 474 675')
BLUES = ramp('003 004 014 025 026 036 047 157 267 477')
ORANGE = ramp('400 510 620 730 740 751 763')
ROSE = ramp('302 403 513 624 635 746 757')
HAND = ramp('300 400 500 600 610 721 743')
CREAM = ramp('531 642 753 764 775 776')
YELLOW_CHEEK = ramp('620 730 750 762 775')
CYAN_CHEEK = ramp('036 047 157 267 577')
GLASS_BLUE = ramp('002 003 004 015 026 037 157 377')
GLASS_GREEN = ramp('010 020 030 040 051 162 373 575')
MIKE = ramp('776 764 753 743 634 635 625 515')
SOFT = ramp('677 477 367 257 147 047 037 036')
BIRD = ramp('771 760 750 730 710 600 500')
STEEL = ramp('777 777 777 677 667 567 556 456')
BADGE = ramp('742 720 700 600 500')


def original():
    """The Spectrum's colour of each pixel, 0 to 7. A dict by (x, y)."""
    cfg = config.load(pictures.CONFIG)
    tables = pictures.Tables(pictures.TABLES)
    tables.configure(cfg)
    files = originals.Originals(os.path.join(TOP, 'original'), cfg)
    screen = next(p for p in tables.pictures if p.id == pictures.LOADING_ID)
    data = b''.join(files[f][o:o + n] for f, o, n in screen.pieces)
    hue = {}
    for x, y in ALL:
        bit = data[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1
        cell = data[6144 + (y >> 3) * 32 + (x >> 3)]
        hue[x, y] = cell & 7 if bit else cell >> 3 & 7
    return hue


def parts(points, steps=SIDES):
    """The connected parts of a set of pixels, the largest first."""
    left, found = set(points), []
    while left:
        part, new = set(), [left.pop()]
        while new:
            x, y = new.pop()
            part.add((x, y))
            for dx, dy in steps:
                q = x + dx, y + dy
                if q in left:
                    left.remove(q)
                    new.append(q)
        found.append(part)
    return sorted(found, key=lambda p: (-len(p), min(p)))


def box(part):
    xs, ys = [x for x, _ in part], [y for _, y in part]
    return min(xs), min(ys), max(xs), max(ys)


def step(colours, t):
    """The colour at t, 0 for the first and 1 for the last."""
    return colours[max(0, min(len(colours) - 1, int(t * len(colours))))]


def tidy(steps, times=3):
    """Takes single pixels out of a dict of steps: a pixel gets the step that
    most of the pixels around it have."""
    for _ in range(times):
        new = {}
        for x, y in steps:
            near = [steps[q] for q in ((x + dx, y + dy) for dx, dy in AROUND + ((0, 0),)) if q in steps]
            most = max(sorted(set(near)), key=near.count)
            new[x, y] = most if near.count(most) > near.count(steps[x, y]) + 1 else steps[x, y]
        steps = new
    return steps


def edges(part, reach):
    """For each pixel, the distance to the nearest pixel outside the part, and
    how much that side faces the light, -1 to 1."""
    near = sorted((math.hypot(dx, dy), dx, dy) for dx in range(-reach, reach + 1)
                  for dy in range(-reach, reach + 1) if dx or dy)
    out = {}
    for x, y in part:
        first, sx, sy = None, 0, 0
        for d, dx, dy in near:
            if first is not None and d > first + .8:
                break
            q = x + dx, y + dy
            if q not in part and 0 <= q[0] < W and q[1] < H:
                first = d if first is None else first
                sx, sy = sx + dx / d, sy + dy / d
        size = math.hypot(sx, sy) or 1
        out[x, y] = (first or reach + 1, (sx * LIGHT[0] + sy * LIGHT[1]) / size)
    return out


class Picture:
    def __init__(self):
        self.hue = original()
        self.kind = {p: 'sky' for p in ALL}
        self.colour = {}

    def put(self, points, kind, rule):
        """rule is a colour, or a function of x and y."""
        for x, y in points:
            self.kind[x, y] = kind
            self.colour[x, y] = rule(x, y) if callable(rule) else rule

    def of(self, *hues):
        return {p for p in ALL if self.hue[p] in hues}

    # Behind everything

    def sky(self):
        self.put(ALL, 'sky', lambda x, y: step(SKY, min(1, y / 176) + .09 * (1 - y / 176 if y < 176 else 0) * ((x - 128) / 128) ** 2))
        small = ((58, 5), (100, 3), (203, 14), (8, 60), (32, 84), (46, 92), (14, 118), (62, 122), (52, 137), (236, 86),
                 (206, 100), (250, 66), (244, 118), (196, 124), (180, 131), (166, 118), (70, 150), (74, 165), (184, 158),
                 (176, 170), (225, 28), (4, 140), (30, 66), (218, 106))
        large = ((22, 72), (220, 92), (50, 114), (240, 58), (180, 146), (206, 4))
        self.put(small, 'star', lambda x, y: STAR[(x + y) % 2])
        for x, y in large:
            self.put([(x + dx, y + dy) for dx, dy in SIDES], 'star', STAR[0])
            self.put([(x, y)], 'star', STAR[2])

    # The logo

    def cloud(self):
        area = {(x, y) for x, y in ALL if 40 < x < 213 and y < 116}
        shown = {p for p in area & self.of(YELLOW, BLUE, WHITE) if not (p[0] < 49 and p[1] < 40)}
        groups = [g for g in parts(shown, AROUND) if len(g) > 20]
        drop = min(groups, key=len)
        solid = set().union(*groups)
        # black that the sky does not reach is a line or a hole of the cloud
        dark = [g for g in parts({p for p in ALL if p not in solid}) if (0, 100) not in g]
        lines = {p for g in dark for p in g if p in area}
        letters = {p for p in solid if self.hue[p] == BLUE}
        yellow = solid - letters
        fields = parts(yellow)
        holes = [g for g in fields if len(g) > 1 and all(
            (x + dx, y + dy) in letters | g for x, y in g for dx, dy in SIDES)]
        inner = fields[0].union(*holes)
        shape = edges(solid | lines, 4)
        x0, y0, x1, y1 = box(solid)

        near_letters = {(x + dx, y + dy) for x, y in letters for dx in range(-2, 3) for dy in range(-2, 3)}
        thin = {(x, y) for x, y in yellow & near_letters
                if not any(all((x + a + i, y + b + j) in yellow for i in (0, 1) for j in (0, 1))
                           for a in (-1, 0) for b in (-1, 0))}
        body = edges(inner | letters, 13)
        glints = [g for g in parts(yellow & near_letters - thin) if len(g) < 7]
        lit = set().union(*glints)
        thin |= lit

        def light(x, y):
            d, face = body[x, y]
            t = .74 - .34 * (y - y0) / (y1 - y0) + face * max(0, 1 - d / 13) * .36
            return max(0, min(10, int(t * 11)))

        tone = tidy({p: light(*p) for p in inner})

        def edge(x, y):
            d, face = shape[x, y]
            return step(RIM, .62 + face * .42 - .12 * (y - y0) / (y1 - y0))

        self.put(yellow - inner, 'rim', edge)
        self.put(inner, 'cloud', lambda x, y: CLOUD[tone[x, y]])
        self.put(lines, 'line', lambda x, y: LINE[1 if y < 60 else 0])
        # the shadow of the letters on the cloud
        shade = {(x, y) for x, y in inner - thin if (x - 1, y - 1) in letters or (x - 2, y - 2) in letters and
                 (x - 1, y - 1) in inner}
        self.put(shade, 'shade', lambda x, y: (5, 2, 0) if (x - 1, y - 1) in letters else (6, 3, 0))
        self.letters(letters, thin, lit)
        self.ball(drop, 'drop', CLOUD)
        self.solid = solid | lines

    def letters(self, letters, thin, lit):
        def across(x, y):
            up = next(n for n in range(1, 40) if (x - n * .6, y - n) and
                      (round(x - n * .6), y - n) not in letters)
            down = next(n for n in range(1, 40) if (round(x + n * .6), y + n) not in letters)
            t = (up - .5) / (up + down - 1)
            if up == 1:
                return LETTER[7]
            if down == 1:
                return LETTER[1]
            return step(LETTER[2:7], 1 - t)

        self.put(letters, 'letter', across)
        # a line of one pixel is an overlap or a gap, and a wider spot is a glint
        near = {(x + dx, y + dy) for x, y in lit for dx, dy in AROUND}
        self.put(thin, 'glint', lambda x, y: GLINT[1 if (x, y) in lit | near else 0])

    # Bubbles

    def ball(self, part, kind, colours, glass=False):
        x0, y0, x1, y1 = box(part)
        cx, cy, r = (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0 + 1) / 2

        def rule(x, y):
            u, v = (x - cx) / r, (y - cy) / r
            far = math.hypot(u, v)
            if not glass:
                return step(colours, .72 - .5 * (u * .6 + v * .8))
            if far > .84:
                return step(colours, .30 - .2 * (u * .6 + v * .8))
            # light that comes through the glass collects low on the right
            if u * .6 + v * .8 > .5 and far < .8:
                return colours[6]
            return step(colours, max(.38, .72 - .42 * (1 - far)) if u + v > -.5 else .5)

        self.put(part, kind, rule)

    def bubbles(self):
        rest = {p for p in self.of(BLUE, GREEN, YELLOW) - self.solid if p[1] < 148}
        for part in parts(rest):
            if not 100 < len(part) < 200:
                continue
            blue = sum(self.hue[p] == BLUE for p in part) > 50
            colours = GLASS_BLUE if blue else GLASS_GREEN
            self.ball(part, 'bubble', colours, True)
            shine = {p for p in part if self.hue[p] == YELLOW}
            self.put(shine, 'shine', (7, 7, 7))
            x0, y0, x1, y1 = box(shine)
            self.put([(x1, y1 - 1), (x1 - 1, y1)], 'shine', colours[7])

    # The dragons

    def dragon(self, mirror, skin, spine, cheek):
        def at(x):
            return 255 - x if mirror else x
        zone = {(x, y) for x, y in ALL if at(x) < 64 and y > 128}
        flesh = {p for p in zone if self.hue[p] == (BLUE if mirror else GREEN) and p in self.free}
        pupils = {(x, y) for x, y in flesh if 156 <= y <= 164 and
                  (39 <= at(x) <= 43 or (47 if y < 163 else 48) <= at(x) <= 51)}
        teeth = {(x, y) for x, y in flesh if 171 <= y <= 173 and 46 <= at(x) <= 50}
        flesh -= pupils | teeth
        groups = parts(flesh)
        body = groups[0]
        spikes = [g for g in groups[1:] if box(g)[3] < 184 and all(at(x) < 45 for x, _ in g) and len(g) > 5]
        small = flesh - body - set().union(*spikes)
        white = {p for p in zone if self.hue[p] == WHITE}
        eyes = {p for p in white if p[1] < 170}
        belly = white - eyes
        red = {p for p in zone if self.hue[p] == RED}
        spot = {p for p in zone if self.hue[p] == (CYAN if mirror else YELLOW)}
        whole = flesh | pupils | teeth | white | red | spot
        # black with the dragon on two opposite sides is a line of the drawing
        inside = set()
        for x, y in zone - whole:
            for dx, dy, far in ((1, 0, 3), (0, 1, 5), (1, 1, 2), (1, -1, 2)):
                if all(any((x + s * n * dx, y + s * n * dy) in whole for n in range(1, far + 1)) for s in (1, -1)):
                    inside.add((x, y))
        mouth = {(x, y) for x, y in zone - whole if 170 <= y <= 174 and 35 <= at(x) <= 59 and (x, y) in inside}
        form = edges(whole | inside, 12)

        def round_(x, y):
            d, face = form[x, y]
            t = .60 - .22 * (y - 135) / 56 + face * max(0, 1 - d / 12) * .42
            return max(2, min(9, int(t * 10)))

        tone = tidy({p: round_(*p) for p in body | small})
        self.put(inside, 'outline', skin[0] if not mirror else (0, 0, 2))
        self.put(mouth, 'mouth', lambda x, y: (2, 0, 0) if y < 173 else (4, 0, 1))
        self.put(body | small, 'skin', lambda x, y: skin[tone[x, y]])
        for g in spikes:
            x0, y0, x1, y1 = box(g)
            lit = edges(g, 6)
            self.put(g, 'spike', lambda x, y: step(spine, .62 - .3 * (y - y0) / (y1 - y0 + 1) + lit[x, y][1] *
                                                   max(0, 1 - lit[x, y][0] / 5) * .4))
        self.put(eyes, 'eye', (7, 7, 7))
        self.put(pupils, 'pupil', (0, 0, 1))
        self.put(teeth, 'tooth', lambda x, y: (7, 7, 6) if y < 173 else (7, 6, 5))
        soft = edges(belly, 8)
        self.put(belly, 'belly', lambda x, y: step(CREAM, .8 + soft[x, y][1] * max(0, 1 - soft[x, y][0] / 7) * .4
                                                   - .2 * (y - 178) / 14))
        for g in parts(red, AROUND):
            lit = edges(g, 6)
            self.put(g, 'red', lambda x, y: step(HAND, .55 + lit[x, y][1] * max(0, 1 - lit[x, y][0] / 6) * .5))
        self.ball(spot, 'cheek', cheek)

    # The names of the companies and of the musician

    def names(self):
        def rows(points, kind, colours, y0, y1):
            self.put(points, kind, lambda x, y: step(colours, (y - y0) / (y1 - y0 + 1)))

        red, white, cyan = self.of(RED), self.of(WHITE), self.of(CYAN, GREEN)
        rows({p for p in red if p[0] < 50 and p[1] < 17}, 'name', BIRD, 1, 15)
        rows({p for p in white if p[0] < 50 and p[1] < 26}, 'name', STEEL, 16, 23)
        badge = {p for p in red if p[0] > 205 and p[1] < 26}
        sky = parts({p for p in ALL if p not in badge})[0]
        self.put({p for p in ALL if p not in sky and p not in badge}, 'plate', (2, 0, 0))
        rows(badge, 'name', BADGE, 3, 22)
        rows({p for p in red if p[0] > 240 and 40 < p[1] < 52}, 'name', BADGE, 42, 49)
        for y0, y1 in ((113, 117), (119, 126), (128, 135)):
            rows({p for p in self.of(PINK) if y0 <= p[1] <= y1}, 'name', MIKE, y0, y1)
        # up by 3 rows: the program writes in the rows from 176
        logo = {(x, y - 3) for x, y in cyan if 82 < x < 162 and y > 150}
        rows(logo, 'name', SOFT, 149, 175)

    # Edges

    HARD = {'star', 'name', 'plate', 'eye', 'pupil', 'tooth', 'shine', 'glint', 'mouth'}
    KEEP = HARD | {'line'}         # no other material cuts into these

    def smooth(self):
        """Doubles the materials three times with the rule of Scale2x, which cuts
        the corners of steps. Each pixel is then 8x8 dots, and gets the mean of the
        colours that are in it."""
        grid, w, h = [[self.kind[x, y] for x in range(W)] for y in range(H)], W, H
        for _ in range(3):
            new = [[None] * (2 * w) for _ in range(2 * h)]
            for y in range(h):
                for x in range(w):
                    e = grid[y][x]
                    b, d = grid[max(0, y - 1)][x], grid[y][max(0, x - 1)]
                    f, n = grid[y][min(w - 1, x + 1)], grid[min(h - 1, y + 1)][x]
                    a = [e] * 4
                    if b != n and d != f and e not in self.KEEP:
                        a = [d if d == b else e, f if b == f else e, d if d == n else e, f if n == f else e]
                        a = [e if k in self.HARD else k for k in a]
                    new[2 * y][2 * x:2 * x + 2] = a[:2]
                    new[2 * y + 1][2 * x:2 * x + 2] = a[2:]
            grid, w, h = new, 2 * w, 2 * h
        result = {}
        for x, y in ALL:
            count = {}
            for row in grid[8 * y:8 * y + 8]:
                for k in row[8 * x:8 * x + 8]:
                    count[k] = count.get(k, 0) + 1
            total = [0, 0, 0]
            for kind, n in count.items():
                near = [(x, y)] + [(x + dx, y + dy) for dx, dy in AROUND]
                c = next(self.colour[q] for q in near if self.kind.get(q) == kind)
                total = [t + n * v for t, v in zip(total, c)]
            result[x, y] = tuple(int(t / 64 + .5) for t in total)
        self.colour = result

    def paint(self):
        self.sky()
        self.cloud()
        self.free = set(ALL) - self.solid
        self.bubbles()
        self.names()
        self.dragon(False, GREENS, ORANGE, YELLOW_CHEEK)
        self.dragon(True, BLUES, ROSE, CYAN_CHEEK)
        self.smooth()

    def save(self, path):
        used = sorted(set(self.colour.values()))
        assert len(used) <= 255, f'{len(used)} colours'
        assert not any(r == 7 and g == 0 and b >= 6 for r, g, b in used)
        index = {c: n if n < CLEAR else n + 1 for n, c in enumerate(used)}
        palette = [0] * 768
        for (r, g, b), n in index.items():
            palette[3 * n:3 * n + 3] = [(v * 255 + 3) // 7 for v in (r, g, b)]
        palette[3 * CLEAR:3 * CLEAR + 3] = 255, 0, 255
        image = Image.new('P', (W, H))
        image.putpalette(palette)
        image.putdata([index[self.colour[p]] for p in ALL])
        os.makedirs(os.path.dirname(path), exist_ok=True)
        image.save(path)
        print(f'{len(used)} colours')
        return image


def sheet(picture, image):
    big = image.convert('RGB').resize((W * 3, H * 3), Image.NEAREST)
    old = Image.new('RGB', (W, H))
    old.putdata([tuple(255 * (picture.hue[p] >> n & 1) for n in (1, 2, 0)) for p in ALL])
    both = Image.new('RGB', (W * 6 + 8, H * 3), (90, 90, 90))
    both.paste(old.resize((W * 3, H * 3), Image.NEAREST), (0, 0))
    both.paste(big, (W * 3 + 8, 0))
    path = os.path.join(TOP, 'build', 'sheets', 'loading.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    both.save(path)


if __name__ == '__main__':
    p = Picture()
    p.paint()
    done = p.save(os.path.join(TOP, 'art', 'loading', 'screen.png'))
    if '--sheet' in sys.argv[1:]:
        sheet(p, done)
