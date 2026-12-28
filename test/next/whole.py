#!/usr/bin/env python3
"""The program as a player gets it.

menus     player 1 chooses keys of the keyboard, player 2 the Sinclair joystick. Then a
          game for one, player 2 comes in, the pause, the end by the keys, and the title
lost      a game ends when nobody has a life left, and the next one starts at round 1
download  the disk is not on the card. The program gets it from the NBN server, and
          goes on to the menus after its CRC32 is right. This one needs the network, at real speed
usage: whole.py [NAME ...]
"""
import os
import re
import subprocess
import sys

from pace import HERE, ROOT, offset
TESTS = {
    # name: seconds, keys, pokes, what the log must have, in this order
    'menus': (52, '15:1 16:o 16.5:p 17:m 17.5:q 18.5:y 20:2 22:1 27:p:100 29.5:m:6 32:2 35:SYMBOL:5 38:CAPS:5 42:CAPS:80 42.5:SPACE:40', '',
              [('title', 'sound_tune 05'), ('a game', 'sound_tune 07'), ('round 1', 'sound_tune 01'), ('player 1 walked', 'x1 [4-9a-d]'),
               ('player 2 came in', 'p2 [8-f]'), ('the pause', 'sound_tune 00'), ('goes on', 'sound_tune 01'), ('the end', 'sound_tune 05')]),
    'lost': (44, '15:2 17:2 20:1 39:1', '26:players+2=0 26:players+0=84 26:things+1=5',
             [('title', 'sound_tune 05'), ('a game', 'sound_tune 07'), ('nobody is left', 'over 01'), ('game over', 'sound_tune 05'),
              ('another game', 'sound_tune 07'), ('its round 1', 'round 01')]),
    'download': (75, '71:2', '', [('the menus, so the disk has the right CRC', 'menu 1')]),
}

bad = 0
for name in sys.argv[1:] or TESTS:
    seconds, keys, pokes, wants = TESTS[name]
    env = dict(os.environ, BUBBLE_POKES=pokes, BUBBLE_LUA=HERE + '/whole.lua', BUBBLE_OVER=offset('game_over'))
    if name == 'download':
        env.update(BUBBLE_NET='1')
    subprocess.run([HERE + '/look.sh', 'whole-' + name, str(seconds), keys, str(seconds - 2), os.environ.get('BUBBLE_BUILD', 'release')],
                   env=env, check=True, stdout=subprocess.DEVNULL)
    log = [x for x in open(ROOT + '/build/test/look/whole-%s.log' % name) if x.startswith('whole')]
    at = 0
    for what, pattern in wants:
        while at < len(log) and not re.search(pattern, log[at]):
            at += 1
        ok = at < len(log)
        bad |= not ok
        print('%s: %s %s' % (name, what, 'at %s s' % log[at].split()[1] if ok else 'NEVER'))
sys.exit(bad)
