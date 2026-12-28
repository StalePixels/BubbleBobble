#!/usr/bin/env python3
"""Decodes the music of the original, and lists where each part of it is.

usage: sound.py
Follows every tune to its end, prints a table of them, and stops with an error on
anything that the format does not have. The format is in docs/sound.md.

As a module: items() is the list for tools/map/map.json, tunes() the decoded tunes.
All addresses are in the file's memory, as orig.py has it.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from orig import MEM                                            # noqa: E402

FIRST, LAST = 0xE6A8, 0xF5BB    # the part that the start-up copies to bank 1
MOVED = 0x2358                  # from an address in bank 1 to one in the file's memory
CODE_FRAME, CODE_START, STATE = 0xF2D8, 0xF4BF, 0xF53A
TABLE, TUNES = 0xF546, 7
END, LOOP_END, LOOP, REGISTERS, ENVELOPE = 0xFF, 1, 2, 3, 4
USE = {
    1: 'the levels', 2: 'the word EXTEND is complete', 3: 'the scenes of EXTEND, of an item and of the end',
    4: 'an item for both players, and the second part of an item\'s scene',
    5: 'the title', 6: 'the last level', 7: 'the start of a game',
}


class BadMusic(Exception):
    pass


def word(a):
    return MEM[a] | MEM[a + 1] << 8


def need(condition, a, text):
    if not condition:
        raise BadMusic('0x%04X: %s' % (a, text))


def track(start):
    """(the parts of a track, the address after its last byte). A part is
    ('note', period, frames), ('registers', [(register, value)]), ('envelope',),
    ('loop', times), ('loop end',) or ('end',)."""
    out, a, inside = [], start, False
    while True:
        need(FIRST <= a <= LAST, a, 'the track leaves the music')
        b = MEM[a]
        if b == END:            # a loop that is still open plays once
            return out + [('end',)], a + 1
        if b == LOOP:
            need(not inside, a, 'a loop inside a loop')
            inside = True
            out.append(('loop', MEM[a + 1] or 256))
            a += 2
        elif b == LOOP_END:
            need(inside, a, 'a loop ends that did not start')
            inside = False
            out.append(('loop end',))
            a += 1
        elif b == ENVELOPE:
            out.append(('envelope',))
            a += 1
        elif b == REGISTERS:
            a += 1
            pairs = []
            while True:
                need(MEM[a] < 14, a, 'register %d' % MEM[a])
                pairs.append((MEM[a], MEM[a + 1]))
                a += 2
                if MEM[a] == REGISTERS:
                    break
            a += 1
            out.append(('registers', pairs))
        else:
            need(b > 4 and MEM[a + 1] < 16, a, 'the period of a note')
            out.append(('note', b | MEM[a + 1] << 8, MEM[a + 2] or 256))
            a += 3


def frames(parts):
    """The number of frames that a track plays before its end."""
    total, i, back, times = 0, 0, 0, 0
    while parts[i][0] != 'end':
        kind = parts[i][0]
        if kind == 'note':
            total += parts[i][2]
        elif kind == 'loop':
            back, times = i, parts[i][1]
        elif kind == 'loop end':
            times -= 1
            if times:
                i = back
        i += 1
    return total


def tunes():
    """Every tune: {'number', 'tracks': [{'channel', 'start', 'end', 'parts', 'frames'}], 'frames'}."""
    out = []
    for n in range(TUNES):
        tracks = []
        for c in range(3):
            a = TABLE + n * 12 + c * 4
            start, again = word(a) + MOVED, word(a + 2) + MOVED
            need(start == again, a, 'the tune starts again in another place')
            parts, end = track(start)
            tracks.append({'channel': 'ABC'[c], 'start': start, 'end': end, 'parts': parts, 'frames': frames(parts)})
        # The first track that ends starts the tune again, and that takes one call.
        out.append({'number': n + 1, 'tracks': tracks, 'frames': min(t['frames'] for t in tracks) + 1})
    return out


def items():
    """The items of FIRST to LAST, for the map."""
    out = []

    def add(name, kind, a, end, used):
        out.append({'id': 'music/' + name, 'kind': kind, 'address': '0x%04X' % a, 'length': end - a, 'used_by': used})

    for t in tunes():
        for c in t['tracks']:
            add('tune-%d-%s' % (t['number'], c['channel'].lower()), 'music', c['start'], c['end'], USE[t['number']])
    add('player', 'code', CODE_FRAME, CODE_START, 'the interrupt, 50 times a second')
    add('start', 'code', CODE_START, STATE, 'the start and the end of a tune')
    add('state', 'variables', STATE, TABLE, 'the player')
    add('table', 'table', TABLE, TABLE + TUNES * 12, 'the start of a tune')
    out.sort(key=lambda i: i['address'])
    for one, two in zip(out, out[1:]):
        need(int(one['address'], 16) + one['length'] <= int(two['address'], 16), int(two['address'], 16), 'two items overlap')
    return out


def unused():
    """The runs (first, last) of the music that are in no item."""
    out, a = [], FIRST
    for i in items() + [{'address': hex(LAST + 1), 'length': 0}]:
        start = int(i['address'], 16)
        if start > a:
            out.append((a, start - 1))
        a = start + i['length']
    return out


if __name__ == '__main__':
    try:
        for t in tunes():
            print('tune %d: %5d frames, %6.1f s  %s' % (t['number'], t['frames'], t['frames'] / 50, USE[t['number']]))
            for c in t['tracks']:
                print('   %s 0x%04X-0x%04X (bank 1: 0x%04X) %5d frames' % (
                    c['channel'], c['start'], c['end'] - 1, c['start'] - MOVED, c['frames']))
        for i in items():
            print('%-18s %-9s %s %5d' % (i['id'], i['kind'], i['address'], i['length']))
        for a, b in unused():
            print('in no item: 0x%04X-0x%04X (%d)%s' % (a, b, b - a + 1, '' if any(MEM[a:b + 1]) else ', all zero'))
    except BadMusic as e:
        sys.exit('sound.py: %s' % e)
