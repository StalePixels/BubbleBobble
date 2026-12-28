#!/usr/bin/env python3
"""The rules on the Next against the same rules on this computer, call by call.

usage: rules.py [ROUND ...]
PINESY_HARNESS and PINESY_HARNESS_IMAGES are needed, and BUBBLE_BUILD says which build.
"""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
WORK = os.path.join(ROOT, 'build', 'test', 'next')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
sys.dont_write_bytecode = True
from orig import MEM  # noqa: E402

os.makedirs(WORK, exist_ok=True)
open(WORK + '/memory.bin', 'wb').write(bytes(MEM))
src = ROOT + '/src/rules/'
subprocess.run(['cc', '-DHOST', '-fpack-struct=1', '-Wall',      # the layout of zsdcc
                 '-O1', '-I' + ROOT + '/src', '-o', WORK + '/replay', HERE + '/replay.c',
                *(src + n for n in sorted(os.listdir(src)) if n.endswith('.c'))], check=True, stderr=subprocess.DEVNULL)
size = subprocess.run([WORK + '/replay', 'size'], capture_output=True, text=True).stdout.strip()
bad = 0
for r in sys.argv[1:] or ['1', '27', '80']:
    log = '%s/calls%s' % (WORK, r)
    env = dict(os.environ, BUBBLE_CALLS=log, BUBBLE_ROUND=r, BUBBLE_G=size, BUBBLE_LUA=HERE + '/rules.lua')
    subprocess.run([HERE + '/look.sh', 'rules' + r, '75', '17:2 18.5:2 20:2', '', os.environ.get('BUBBLE_BUILD', 'release')],
                   env=env, check=True, stdout=subprocess.DEVNULL)
    p = subprocess.run([WORK + '/replay', log, WORK + '/memory.bin'], capture_output=True, text=True)
    print('round %s: %s' % (r, p.stdout.strip()))
    bad |= p.returncode
    os.remove(log)
sys.exit(bad != 0)
