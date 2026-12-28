; sp.py asset: src/art/bubbles.bin
; symbol: own_bubbles
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove own_bubbles own
; own_bubbles is the first byte of src/art/bubbles.bin. No length is stored after the data.

SECTION BANK_21_H

PUBLIC _own_bubbles

_own_bubbles:
    BINARY "../art/bubbles.bin"
