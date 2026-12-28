# BubbleBobble

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/BubbleBobble.nex`. `make release` builds `build/release/BubbleBobble.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How this game works

`docs/map.md` has the original's data and rules, and `docs/sound.md` its sound. Read them before you change `src/rules/` or `src/tune/`.

| Path | What it is |
|---|---|
| `src/main.c` | the start: what loads, then `flow` |
| `src/game/` | main memory: `machine.c` has the interrupt, keys and memory, `flow.c` the menus, the title, the rounds and the scenes |
| `src/rules/` | the rules. They change the state and never draw. `round.c` is in bank `round`, 18, `common.c` and `state.c` in main memory, the rest in bank `rules`, 16 |
| `src/view/` | bank `view`, 17: `view.c` has Layer 2 and the tilemap, `moves.c` the sprites. They read the state and never change it |
| `src/tune/` | page `tune`, 31: the music and the effects |
| `src/art/`, `src/own/` | page `own`, 43: tiles that are ours, made by `tools/art/own.py` |
| `tools/map/` | the map of the original. `items.py` writes `map.json`, `check.py` checks it, `pictures.py` writes `gfx/pictures.json` |
| `tools/art/` | the programs that paint the pictures |

`src/game/pages.h` has the plan of the RAM. Everything loads at the start, and nothing after it. From then on the low half of the memory is the game's: MMU0 and MMU1 are for the drawing, MMU2 has the tilemap in page 10, and MMU3 the original's 0x6000 to 0x7FFF at its own address. `orig_byte` reads any other byte of the original.

**Time.** A tick is 1/50 s. `tick` moves the players and the monsters on odd ticks and the bubbles on even ones, and `pass` then looks at what happened. At 60 Hz there are five ticks in six frames. `view_sprites` draws each thing on the way between its old and its new place, for each frame of the display.

**Scenes.** `pass` returns a `GO_` value when something else has to happen, and `flow.c` does it. In a scene `hold` lets the clocks go on.

**Picture.** The round is drawn once in pages 60 to 65, with no items. Layer 2 shows a copy with the items on it, and an item is rubbed out from the pages. A new round rolls in with the vertical scroll register. Texts, scores, lives, letters, water and fire are on the tilemap between Layer 2 and the sprites. Layer 2 palette 0 is the loading screen's and palette 1 the game's.

**Sprites.** All tiles are in the pattern RAM from the start, 4 bits a pixel: `src/view/tiles.h` has their order. Each kind of thing has its own sprite numbers. The interrupt sends the attributes.

**Faults.** The original's faults that a player can see are in the rules, each with a comment. The list is in `docs/map.md`.

### Rules for a change

- A variable in a bank has no starting value in the NEX. Set it where it is used first.
- `src/rules/` also compiles on a computer with `-DHOST`, for the tests. Keep the Next out of it.
- The order in which the rules ask for `rnd()` and `rnd_r()` is part of the game.
- Nothing that the interrupt uses can be in a bank, but for page `tune`, which it maps itself.
- Do not index a small table in a bank with a byte in a way that makes z80asm warn "integer range". Use a pointer.
- `make` does not compare the pages of the banks with those in `gfx/pictures.json`. Compare them with `src/game/pages.h`.
- Run the test that covers the change: `test/README.md`.
