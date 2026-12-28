# Bubble Bobble Enhancer

The ZX Spectrum's Bubble Bobble of 1987, by Software Creations for Firebird, as a program of its own for the ZX Spectrum Next. It is the same game: the same 80 rounds, rules, timing, controls and tunes, for one or two players. Everything now has 256 colours, the monsters and the bubbles are hardware sprites that go smoothly at 50 or 60 pictures a second, and Tim Follin's music and the sound effects play at the same time. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/title.png" width="256" height="192" alt="The title: the logo on a yellow cloud, with Bub and Bob"> <img src="docs/screenshots/round13.png" width="256" height="192" alt="Round 13: Bub, Bob and the monsters around a wall like a heart"> <img src="docs/screenshots/round14.png" width="256" height="192" alt="Round 14: monsters in bubbles around a big stone monster">

Blow bubbles at the monsters, then burst the bubbles with the monsters in them. Lightning, water and fire come in bubbles too. The letters E X T E N D give a life. Super Drunk waits in round 80.

## Get the game

The game is on SPUN, the Next's package manager: [Bubble Bobble Enhancer](https://spun.nextbestnetwork.com/catalogue/rlcmm1). On a Next with SPUN:

```
.spun get rlcmm1
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/rlcmm1/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/bubble_bobble](https://www.stalepixels.com/dev/spooge/bubble_bobble/).

## What you need

- A ZX Spectrum Next.
- `BubbleBobble.nex`.
- The original disk file, `Bubble Bobble.dsk`, 78080 bytes. The program reads its pictures, rounds and tunes from it. Put it in the folder of `BubbleBobble.nex`. When it is not there and the Next is on a WiFi network, the program downloads it at the first start.

You must own the original or be allowed to use it. It belongs to its owners.

## Controls

The first pages ask for the controls of each player: keys of your choice, a Sinclair joystick, a Kempston joystick, or the cursor keys. The second player cannot take the same as the first, but there are two Sinclair joysticks.

| | Left, right | Jump | Bubble |
|---|---|---|---|
| Sinclair, player 1 | 6, 7 | 9 | 0 |
| Sinclair, second player with it | 1, 2 | 4 | 5 |
| Kempston | left, right | up | fire |
| Cursor | 5, 8 | 0 | 7 |

On the title, 1 or 2 starts a game for so many players. In a game, the same key lets the other player come in. SYMBOL SHIFT is the pause, and CAPS SHIFT goes on. CAPS SHIFT with SPACE ends the game.

Hold the jump key to jump from the top of a bubble.

## Build

You need Docker, git, GNU make and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/BubbleBobble.nex
make release    build/release/BubbleBobble.nex
```

The build does not need the original. The tools for the pictures, the map and the tests read it in `original/`, which git ignores.

## More

- [AGENTS.md](AGENTS.md): how the program works.
- [docs/map.md](docs/map.md): the original, its data and its rules. [docs/sound.md](docs/sound.md): its tunes and sounds.
- [gfx/README.md](gfx/README.md): pictures and masks. [tools/art/README.md](tools/art/README.md): the programs that paint them.
- [test/README.md](test/README.md): the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
