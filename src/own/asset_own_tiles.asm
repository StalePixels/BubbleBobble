; sp.py asset: src/art/tiles.bin
; symbol: own_tiles
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove own_tiles own
; own_tiles is the first byte of src/art/tiles.bin. No length is stored after the data.

SECTION BANK_21_H

PUBLIC _own_tiles

_own_tiles:
    BINARY "../art/tiles.bin"
