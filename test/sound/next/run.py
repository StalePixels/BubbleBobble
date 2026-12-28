#!/usr/bin/env python3
"""Runs the sound code on the Next, and compares it with this computer's run.

usage: run.py [release]
Builds a small NEX with src/tune/ and main.c of this folder, starts it from
NextZXOS in MAME, and compares every write to the three AYs of every frame with
the build that ../run.py compares with the original. Prints the size of the code
and the time of sound_frame. The NEX goes in build/sound/next/. "release"
compiles as `make release` does.

PINESY_HARNESS         the folder of the pinesy test harness
PINESY_HARNESS_IMAGES  a folder for the SD card's image
"""
import concurrent.futures
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import run                                                      # noqa: E402

ROOT = run.ROOT
OUT = os.path.join(ROOT, 'build', 'sound', 'next')
IMAGE = os.environ.get('Z88DK_IMAGE', 'z88dk/z88dk:latest')
LINE = 1824                     # clocks of 28 MHz in a line of the display
HEADER = '#define CASES %d\nstatic const uint8_t fast[] = {%s};\nstatic const struct part parts[] = {%s};\n'


def build(cases, release):
    os.makedirs(OUT, exist_ok=True)
    parts = ['{%d, %d}' % p for c in cases for p in c[1] + [(0, 0)]]
    with open(os.path.join(OUT, 'parts.h'), 'w') as f:
        f.write(HEADER % (len(cases), ', '.join(c[0] for c in cases), ', '.join(parts)))
    zcc = ['docker', 'run', '--rm', '--user', '%d:%d' % (os.getuid(), os.getgid()), '-e', 'HOME=/tmp',
           '-v', '%s:%s' % (ROOT, ROOT), '-w', OUT, IMAGE, 'zcc', '+zxn', '-vn', '-startup=31', '-clib=sdcc_iy',
           '-SO3', '--opt-code-size', *(['--max-allocs-per-node200000'] if release else []),
           '-I' + os.path.join(ROOT, 'src'), '-I' + OUT, '-pragma-include:%s/zpragma.inc' % ROOT,
           '-pragma-define:CRT_ORG_BANK_15_H=0xC000']
    src = os.path.join(ROOT, 'src', 'tune')
    page = ['--codesegBANK_15_H', '--constsegBANK_15_H', '--datasegBANK_15_H', '--bsssegBANK_15_H']

    def compiler(command):
        done = subprocess.run(zcc + command, capture_output=True, text=True)
        # appmake says how much of a bank is free. Anything else is a warning.
        text = re.sub(r'(?m)^Bank \d+, .* free\n', '', done.stdout + done.stderr).strip()
        if done.returncode or text:
            raise SystemExit('the compiler says:\n' + text)

    with concurrent.futures.ThreadPoolExecutor(2) as pool:
        list(pool.map(compiler, (
            ['-c', *page, *(os.path.join(src, f) for f in ('sound.c', 'music.c', 'effects.c')), '-opage.o'],
            ['-c', os.path.join(HERE, 'main.c'), os.path.join(src, 'request.c'), '-omain.o'])))
    compiler(['-m', 'main.o', 'page.o', '-osound', '-create-app', '-subtype=nex', '-Cz--clean'])


def play():
    scenario = os.path.join(OUT, 'bubble-sound.scn')
    with open(scenario, 'w') as f:
        f.write('put %s /test/sound.nex\nautostart .nexload /test/sound.nex\nno-network\nmame -nothrottle\n'
                'seconds 60\ntimeout 55\n' % os.path.join(OUT, 'sound.nex'))
    log = os.path.join(OUT, 'log')
    if os.path.exists(log):
        os.remove(log)
    env = dict(os.environ, OUT=log, MAP=os.path.join(OUT, 'sound.map'), MEMORY=os.path.join(run.BUILD, 'memory.bin'),
               PINESY_HARNESS_PROBE=os.path.join(HERE, 'probe.lua'), PINESY_HARNESS_RUNS=os.path.join(OUT, 'runs'))
    done = subprocess.run([sys.executable, os.path.join(os.environ['PINESY_HARNESS'], 'run.py'), scenario],
                          env=env, capture_output=True, text=True)
    lines = open(log).read().split('\n') if os.path.exists(log) else []
    if lines[-2:] != ['end', '']:
        sys.exit('no full log from the Next:\n' + done.stdout[-2000:] + done.stderr[-2000:])
    return lines[:-2]


def main():
    for v in ('PINESY_HARNESS', 'PINESY_HARNESS_IMAGES'):
        if v not in os.environ:
            sys.exit('run.py: set %s' % v)
    run.compile_host()
    named = [(n, c) for n, c in run.cases().items() if c]
    build([c for _, c in named], 'release' in sys.argv[1:])
    text = open(os.path.join(OUT, 'sound.map')).read()
    print('page: %d bytes' % int(re.search(r'^__BANK_15_H_size\s*=\s*\$(\w+)', text, re.M).group(1), 16))

    theirs, times, bad = [], [], False
    for line in play():
        if line == 'case':
            theirs.append([])
        else:
            time, _, writes = line.partition(' ')
            theirs[-1].append(writes)
            times.append(int(time))
    ours = [[re.sub(r'(\w+)=', r'0.\1=', w[1:].rpartition(' end=')[0].strip())
             for w in run.host(c[0], *('%d:%d' % p for p in c[1]))] for _, c in named]
    ours.append([w.partition(' ')[2] for w in run.host('effects')])
    for name, a, b in zip([n for n, _ in named] + ['effects'], theirs, ours):
        if name == 'effects':           # the host logs only the chips of the effects
            a = [' '.join(w for w in x.split() if w[0] != '0') for x in a]
        else:
            a = [' '.join(w for w in x.split() if w[0] == '0') for x in a]
        wrong = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), None)
        good = wrong is None and len(a) == len(b)
        bad |= not good
        print('%-4s %-10s %d frames%s' % ('ok' if good else 'FAIL', name, len(a),
              '' if good else ', frame %s: "%s", expected "%s"' % (wrong, a[wrong or 0], b[wrong or 0])))
    print('sound_frame: mean %.1f lines, longest %.1f' % (sum(times) / len(times) / LINE, max(times) / LINE))
    sys.exit(bad or len(theirs) != len(ours))


if __name__ == '__main__':
    main()
