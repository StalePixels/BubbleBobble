#!/usr/bin/env python3
"""Compares the rules in src/rules/ with the original, state by state.

usage: run.py [ROUND[+][:ITEM] ...]
    + plays with two players. ITEM, a hexadecimal digit, gives player 1 that special
    item after a second. With no argument: a set of rounds

BUBBLE_ROMS is the folder with MAME's ROM set specpls3. PINESY is the emulator.
BUBBLE_PASSES is the length of a run, 2200 passes when it is not set.
BUBBLE_JOBS is how many run at the same time, 2 when it is not set.
BUBBLE_POKES goes to original.lua. BUBBLE_KEEP keeps the logs.
"""
import concurrent.futures
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
WORK = os.path.join(ROOT, 'build', 'test', 'rules')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
sys.dont_write_bytecode = True
from orig import FILE, MEM  # noqa: E402

DEFAULT = ['1', '3+', '7+', '13+', '22+', '30', '36+', '40', '45+', '48+', '50+', '55+', '59+', '65+', '67+', '75+', '80+', '81',
           '21+:6', '11+:7', '15+:8', '25+:9', '31+:A', '37+:B', '47+:C', '6+:D']


def run(name):
    number, _, item = name.partition(':')
    two, number = number.endswith('+'), int(number.rstrip('+'))
    work = os.path.join(WORK, name.replace(':', '-'))
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    shutil.copy(FILE, work + '/disk.dsk')
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', BUBBLE_LOG=work + '/log', BUBBLE_ROUND=str(number), BUBBLE_TWO='1' if two else '0',
               BUBBLE_PASSES=os.environ.get('BUBBLE_PASSES', '2200'))
    if item:
        env['BUBBLE_ITEM'] = item
    try:
        p = subprocess.run([PINESY, '--', 'specpls3', '-flop1', work + '/disk.dsk', '-rompath', ROMS, '-video', 'none', '-sound', 'none',
                            '-nothrottle', '-skip_gameinfo', '-noplugins', '-seconds_to_run', '400', '-autoboot_script', HERE + '/original.lua',
                            '-autoboot_delay', '0', '-cfg_directory', work, '-nvram_directory', work, '-diff_directory', work],
                           env=env, capture_output=True, text=True, timeout=110)
    except subprocess.TimeoutExpired:
        return name, 1, 'the emulator took too long'
    if 'rror' in p.stdout + p.stderr or not os.path.exists(work + '/log'):
        return name, 1, (p.stdout + p.stderr)[-600:]
    p = subprocess.run([WORK + '/host', work + '/log', WORK + '/memory.bin'], env=env, capture_output=True, text=True)
    if not os.environ.get('BUBBLE_KEEP'):
        shutil.rmtree(work)
    return name, p.returncode, p.stdout + p.stderr


if __name__ == '__main__':
    PINESY = os.environ.get('PINESY', '/Applications/Pinesy.app/Contents/MacOS/Pinesy')
    ROMS = os.environ.get('BUBBLE_ROMS') or sys.exit('BUBBLE_ROMS: the folder with the ROM set specpls3 of MAME')
    os.makedirs(WORK, exist_ok=True)
    open(WORK + '/memory.bin', 'wb').write(bytes(MEM))
    src = ROOT + '/src/rules/'
    subprocess.run(['cc', '-DHOST', '-Wall', '-O1', '-g', '-I' + ROOT + '/src', '-o', WORK + '/host', HERE + '/host.c',
                    *(src + n for n in sorted(os.listdir(src)) if n.endswith('.c'))], check=True)
    bad = 0
    with concurrent.futures.ThreadPoolExecutor(int(os.environ.get('BUBBLE_JOBS', '2'))) as pool:
        for name, code, text in pool.map(run, sys.argv[1:] or DEFAULT):
            bad |= code != 0
            print('round %s: %s' % (name, text.strip()))
    sys.exit(bad)
