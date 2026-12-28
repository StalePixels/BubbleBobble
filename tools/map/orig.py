"""The original's memory as the game starts, with the file offset of every byte.

MEM is the 64K and SRC has the offset in the file for each address, or -1.

The disk has tracks with 9 sectors of 512 bytes. The loader reads 80 sectors, from
the first one of track 31, to 0x6000 and jumps to 0xF5BC. Nothing is packed.
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', 'map')
FILE = os.path.join(ROOT, 'original', 'Bubble Bobble.dsk')
FIRST, SIZE, START = 0x6000, 0xA000, 0xF5BC
TRACK31 = 34304                 # the track's header in the file


def offset(n):
    """The offset in the file of byte n of the game."""
    return TRACK31 + n // 4608 * 4864 + 256 + n % 4608


with open(FILE, 'rb') as f:
    DATA = f.read()
MEM = bytearray(65536)
SRC = [-1] * 65536
for n in range(SIZE):
    SRC[FIRST + n] = offset(n)
    MEM[FIRST + n] = DATA[SRC[FIRST + n]]
os.makedirs(OUT, exist_ok=True)


def pieces(address, length):
    """The pieces in the file of a run of memory."""
    out = []
    for a in range(address, address + length):
        if out and out[-1]['offset'] + out[-1]['length'] == SRC[a]:
            out[-1]['length'] += 1
        else:
            out.append({'file': 1, 'offset': SRC[a], 'length': 1})
    return out
