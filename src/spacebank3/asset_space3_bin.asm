; sp.py asset: data/space3.bin
; symbol: space3_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove space3_bin spacebank3
; space3_bin is the first byte of data/space3.bin. No length is stored after the data.

SECTION BANK_35

PUBLIC _space3_bin

_space3_bin:
    BINARY "../../data/space3.bin"
