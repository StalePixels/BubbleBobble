# Tests

They need the original at `original/Bubble Bobble.dsk`, and [Pinesy](https://github.com/StalePixels/pinesy) or another MAME with Lua. A test stops and names the variable that is missing.

| Variable | What it is |
|---|---|
| `BUBBLE_ROMS` | a folder with MAME's ROM set `specpls3`, for the tests that run the original |
| `PINESY` | the Pinesy binary. It has a default |
| `PINESY_HARNESS` | the folder of pinesy-harness, for the tests on the Next |
| `PINESY_HARNESS_IMAGES` | a folder for the clones of the SD card, outside the project |
| `BUBBLE_BUILD` | `release`, or `debug` |

| Test | What it checks |
|---|---|
| `rules/run.py [ROUND[+][:ITEM] ...]` | `src/rules/`, compiled on this computer, against the original in a +3. Both get the same keys and random numbers, and the state must be equal at every pass. The keys hunt monsters |
| `sound/run.py` | the music and the effects against the original, by the registers of the AY |
| `sound/next/run.py` | the same as zsdcc compiles it, on the Next |
| `next/rules.py` | the rules on the Next against those on this computer |
| `next/picture.py` | a round on Layer 2 against the PNGs, and the places of the monsters' sprites against the state |
| `next/pace.py` | pictures without a gap and the speed of the clock, in the busiest scene, at 50 and at 60 Hz |
| `next/whole.py` | the release as a player gets it: the menus, a game to its end, the title again, and the download of the disk |

`tools/map/check.py` checks the map of the disk, and `tools/masks.py check` the masks.

`next/look.sh NAME SECONDS KEYS SNAPS [debug]` is one run on the Next. `next/look.lua` says what its variables are. The log and the snapshots are in `build/test/look/NAME`.
