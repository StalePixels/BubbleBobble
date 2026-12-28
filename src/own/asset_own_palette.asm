; sp.py asset: src/art/tilepal.bin
; symbol: own_palette
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove own_palette own
; own_palette is the first byte of src/art/tilepal.bin. No length is stored after the data.

SECTION BANK_21_H

PUBLIC _own_palette

_own_palette:
    BINARY "../art/tilepal.bin"
