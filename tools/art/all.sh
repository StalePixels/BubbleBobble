#!/bin/sh
# Paints every picture but the loading screen, and makes its palettes and masks.
set -e
cd "$(dirname "$0")/../.."
export PYTHONDONTWRITEBYTECODE=1
groups="bub walker thrower flyer whale hopper drunk wizard invader dead skull shot big item wall"
for p in players monsters things own; do python3 tools/art/$p.py; done
tools/masks.py palette sprites art/bub/stand_r1.png
tools/masks.py palette common art/item/00.png
tools/masks.py palette wall art/wall/0.png
tools/masks.py make $groups
tools/masks.py check $groups
python3 tools/art/sheet.py
