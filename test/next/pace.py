#!/usr/bin/env python3
"""The frame rate in a busy round: two players that blow all the time.

usage: pace.py [ROUND ...]     each at 50 and at 60 Hz
A frame with no new picture is a fault.
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
WORK = os.path.join(ROOT, 'build', 'test', 'next')


def offset(field):
    """The place of a field of g, with the layout of zsdcc."""
    os.makedirs(WORK, exist_ok=True)
    with open(WORK + '/offset%d.c' % os.getpid(), 'w') as f:
        f.write('#include <stdio.h>\n#include <stddef.h>\n#include "rules/rules.h"\nint main(void) { printf("%%d", (int)offsetof(game_t, %s)); }\n' % field)
    subprocess.run(['cc', '-fpack-struct=1', '-I' + ROOT + '/src', '-o', WORK + '/offset%d' % os.getpid(), WORK + '/offset%d.c' % os.getpid()], check=True)
    return subprocess.run([WORK + '/offset%d' % os.getpid()], capture_output=True, text=True).stdout


if __name__ == '__main__':
    bad = 0
    umbrella = offset('umbrella')
    for r in sys.argv[1:] or ['13', '28', '65']:
        for hz in ('50', '60'):
            env = dict(os.environ, BUBBLE_ROUND=r, BUBBLE_UMBRELLA=umbrella, BUBBLE_LUA=HERE + '/pace.lua', BUBBLE_HZ=hz)
            name = 'pace%s-%s' % (r, hz)
            subprocess.run([HERE + '/look.sh', name, '52', '15:2 17:2 20:2', '', os.environ.get('BUBBLE_BUILD', 'release')], env=env,
                           check=True, stdout=subprocess.DEVNULL)
            log = open(ROOT + '/build/test/look/%s.log' % name).read()
            new, missed, gap = map(int, re.search(r'pace new (\d+) missed (\d+) longest gap (\d+)', log).groups())
            print('round %s, %s Hz: %d new pictures, %d frames without one, %s' % (r, hz, new, missed, 'right' if not missed else 'WRONG'))
            for line in re.findall(r'pace (\w+ +mean.*)', log):
                print('   ', line)
            bad |= missed > 0
    sys.exit(bad)
