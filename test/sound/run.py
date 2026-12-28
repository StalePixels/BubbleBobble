#!/usr/bin/env python3
"""Compares the sound code with the original's, frame by frame.

usage: run.py [CASE ...]
Compiles src/tune/ on this computer, runs the original's player in MAME, and
compares every write to the AY of every frame. A case is a tune, "tune1-fast",
"changes" (one tune after another, each cut off) or "effects" (pitches and times
against the edges of the original's beeper). The cases run at the same time.

BUBBLE_ROMS   a folder with MAME's specpls3 set
PINESY        the Pinesy binary
"""
import concurrent.futures
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
BUILD = os.path.join(ROOT, 'build', 'sound', 'host')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import orig                                                     # noqa: E402
import sound                                                    # noqa: E402

CLOCK = 3546900                 # the 128K's Z80; its AY runs at half of that


def cases():
    out = {}
    for t in sound.tunes():
        n, length = t['number'], t['frames']
        # Twice through and a little more. The tune of the levels plays 2 frames of 3.
        out['tune%d' % n] = ('0', [(n, (length * 2 + 60) * (3 if n == 1 else 2) // 2)])
    out['tune1-fast'] = ('1', [(1, sound.tunes()[0]['frames'] * 2 + 60)])
    out['changes'] = ('0', [(1, 500), (3, 100), (2, 250), (6, 700), (7, 300), (5, 600), (4, 300), (1, 400), (2, 30), (1, 90)])
    out['effects'] = None
    return out


def original(name, case):
    """The lines that the original gives for a case."""
    folder = os.path.join(BUILD, name)
    shutil.rmtree(folder, ignore_errors=True)
    os.makedirs(folder)
    disk = os.path.join(folder, 'disk.dsk')
    shutil.copy(orig.FILE, disk)
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', OUT=os.path.join(folder, 'log'))
    if case:
        env.update(FAST=case[0], TUNES=' '.join('%d:%d' % p for p in case[1]))
    else:
        env['EFFECTS'] = '1'
    command = [os.environ['PINESY'], '--', 'specpls3', '-flop1', disk, '-rompath', os.environ['BUBBLE_ROMS'],
               '-video', 'none', '-sound', 'none', '-nothrottle', '-skip_gameinfo', '-noplugins',
               '-seconds_to_run', '300', '-autoboot_script', os.path.join(HERE, 'original.lua'), '-autoboot_delay', '0']
    for d in ('cfg', 'nvram', 'snapshot', 'diff'):
        command += ['-%s_directory' % d, folder]
    subprocess.run(command, env=env, timeout=50, check=False, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    with open(env['OUT']) as f:
        lines = f.read().split('\n')
    if lines[-2:] != ['end', ''] or lines[0].startswith('ERROR'):
        raise RuntimeError('the original gave no full log: %s' % lines[0])
    shutil.rmtree(folder)
    return lines[:-2]


def host(*args):
    return subprocess.run([os.path.join(BUILD, 'host'), os.path.join(BUILD, 'memory.bin'), *args],
                          check=True, capture_output=True, text=True).stdout.splitlines()


def tune(name, case):
    theirs, ours = original(name, case), host(case[0], *('%d:%d' % p for p in case[1]))
    if len(theirs) != len(ours):
        return False, '%d frames, the original has %d' % (len(ours), len(theirs))
    ends = 0
    for n, (a, b) in enumerate(zip(theirs, ours)):
        end, _, writes = a.partition(' ')
        b, _, our_end = b[1:].rpartition(' end=')
        ends += end == '1'
        if b.strip() != writes or our_end != ('1' if end == '1' else '0'):
            return False, 'frame %d: "%s end=%s", the original "%s"' % (n, b.strip(), our_end, a)
    return True, '%d frames equal, %d ends' % (len(ours), ends)


def effects():
    edges, text = {}, []
    for line in original('effects', None):
        name, time, _ = line.split()
        edges.setdefault(name, []).append(int(time))
    ours = {}
    for line in host('effects'):
        name, *writes = line.split()
        ours.setdefault(name, []).append(dict(w.split('=') for w in writes))
    bad = 0

    def compare(what, period, clocks):
        """An AY tone of a period against a beeper tone of so many clocks."""
        nonlocal bad
        off = period * 32 / clocks - 1
        bad += abs(off) > 0.06
        text.append('%s: %.0f Hz, the original %.0f Hz' % (what, CLOCK / period / 32, CLOCK / clocks))

    # A whole wave of the original's is two steps. The item's sweep: its two halves by time.
    e = edges['item']
    half = (e[0] + e[-1]) / 2
    for i, part in enumerate(([t for t in e if t <= half], [t for t in e if t > half])):
        steps = [b - a for a, b in zip(part, part[1:])]
        mean = sum(s * s for s in steps) / sum(steps)           # by the time that each pitch lasts
        compare('item %d' % (i + 1), int(ours['item'][i]['1.2'], 16), mean * 2)
    text.append('item: the original lasts %.1f ms' % ((e[-1] - e[0]) / CLOCK * 1000))
    for phase in range(1, 33):
        name = 'jump%02d' % phase
        compare(name, int(ours[name][0]['2.0'], 16), edges[name][2] - edges[name][0])
    return not bad, '; '.join(text[:3]) + '; %d of %d tones off by over 6%%' % (bad, len(text) - 1)


def run(name):
    case = cases()[name]
    try:
        return (name, *(tune(name, case) if case else effects()))
    except Exception as e:                                      # one case must not stop the others
        return name, False, '%s: %s' % (type(e).__name__, e)


def compile_host():
    os.makedirs(BUILD, exist_ok=True)
    tune_dir = os.path.join(ROOT, 'src', 'tune')
    sources = [os.path.join(tune_dir, f) for f in sorted(os.listdir(tune_dir)) if f.endswith('.c')]
    subprocess.run(['cc', '-std=c99', '-Wall', '-Wextra', '-Werror', '-fno-common', '-DHOST', '-I' + os.path.join(ROOT, 'src'),
                    '-o', os.path.join(BUILD, 'host'), os.path.join(HERE, 'host.c'), *sources], check=True)
    with open(os.path.join(BUILD, 'memory.bin'), 'wb') as f:
        f.write(orig.MEM)


def main():
    for v in ('BUBBLE_ROMS', 'PINESY'):
        if v not in os.environ:
            sys.exit('run.py: set %s' % v)
    compile_host()
    names = sys.argv[1:] or list(cases())
    with concurrent.futures.ThreadPoolExecutor(5) as pool:
        results = list(pool.map(run, names))
    for name, good, text in results:
        print('%-4s %-10s %s' % ('ok' if good else 'FAIL', name, text))
    sys.exit(not all(r[1] for r in results))


if __name__ == '__main__':
    main()
