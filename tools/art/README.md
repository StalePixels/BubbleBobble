# The pictures

The programs here paint the PNGs in `art/` from the original's pixels, so that a colour or a group can be made again. They have no shape of the original in them. `tools/masks.py` then makes the masks. `own.py` draws what the original has no picture for, and its results are in git.

## Run

Python 3 with Pillow, and the original disk in `original/`. From the folder of the game:

```
tools/art/all.sh            every picture but the loading screen, the palettes, the masks, src/art/ and the sheets
tools/art/sheet.py bub      the sheet of one group
```

| Program | What it does |
|---|---|
| `palette.py` | all the colours, in one place for all pictures of a set |
| `canvas.py` | the original's pixels, and the ways to paint them: by area, by box, by row, with a ramp lit from the top left |
| `players.py` | `bub` |
| `monsters.py` | `walker` to `invader`, `dead`, `skull` |
| `things.py` | `shot`, `big`, `item`, `wall` |
| `own.py` | the files in `src/art/` |
| `sheet.py` | `build/sheets/<group>.png`: the original, then ours on black and on a wall. `angry.png` has the second player and the angry monsters |

A picture that looks to the left is the one to the right, turned before the light is put on. Its outline can differ by a pixel from the original's own picture to the left.

## The files in src/art

A pixel has 4 bits, the high half first.

**bubbles.bin**: 16x16 sprites, 128 bytes each, colour group 10, transparent is 3.

| Tile | What |
|---|---|
| 0, 1 | a bubble that grows |
| 2, 3 | full, two frames |
| 4, 5 | old, two frames, red |
| 6 to 8 | it bursts |
| 9 to 13 | with E, X, T, N, D |
| 14, 15, 16 | with water, lightning, fire |

**tiles.bin**: 8x8 tiles for the tilemap, 32 bytes each, transparent is 0.

| Tile | What | Palette |
|---|---|---|
| 0 to 95 | the letters, ASCII 32 to 127. 1 to 7 are the rows from the top, 8 is the edge. 127 is a small bubble | 0 to 5, 12 to 15 |
| 96, 97 | flames on the floor | 6 |
| 98, 99 | water | 7 |
| 100, 101 | the top row of water | 7 |
| 102 | a drop of fire | 6 |
| 103 | a life | 8 green, 9 blue |
| 104 to 108 | E, X, T, N, D in a small bubble | 10 green, 11 blue |
| 109 | a small bubble, dim | 10, 11 |

**tilepal.bin**: 16 palettes of 16 colours, 2 bytes a colour: RRRGGGBB, then the low bit of blue. 0 white, 1 green, 2 blue, 3 red, 4 yellow, 5 magenta, 6 fire, 7 water, 8 and 9 lives, 10 and 11 letters, 12 to 15 text that glows: yellow, orange, pink, cyan.

## Palettes

**Sprites** (`sprites`, 256 indexes): the hardware uses 4 bits for a pixel, so each picture stays in one group of 16. In every group the index with the low half 3 is transparent and has no picture on it. In a PNG the transparent index is 227.

| Group | What | Low halves |
|---|---|---|
| 0 | the first player, green | all |
| 1 | the second player: the pictures of group 0 in blue | all |
| 2 | walker, thrower | 0 to 7, 8 to 15 |
| 3 | flyer, whale | 0 to 7, 8 to 15 |
| 4 | hopper, drunk | 0 to 7, 8 to 15 |
| 5 | wizard, invader | 0 to 7, 8 to 15 |
| 6 to 9 | the pictures of groups 2 to 5 when the monster is angry | the same |
| 10 | bubbles, letters, bursts | all |
| 11 | shots, lightning | all |
| 12 | the boss | all |
| 13 | the two prizes | all |
| 14 | skull, dead monsters | 0 to 7, 8 to 15 |
| 15 | free | |

No picture uses the groups 1 and 6 to 9. The program shows the same tiles with them.

**Layer 2 in the game**: `common`, 0 to 159, for the items: a line colour, then ramps of 5 steps. `wall`, 160 to 167, one ramp from dark to light. The program gives this ramp the colours of the round. The program uses 168 to 255 but 227.

**Loading screen**: `loading`, all 256, but 227.

## Loading screen

```
tools/art/loading.py --sheet
tools/masks.py palette loading art/loading/screen.png
tools/masks.py make loading
tools/masks.py check loading
```

`loading.py` paints `art/loading/screen.png` from the original loading screen. `--sheet` also writes `build/sheets/loading.png`, the original beside the result at three times the size.

The ramps are at the top of the program. The program numbers the colours itself, so run `palette` and `make` after each change.

The SOFTWARE CREATIONS logo is 3 rows higher than in the original. Rows 176 to 191 are then only sky from column 72 to 183, where the program writes its text.
