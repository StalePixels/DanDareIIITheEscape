; sp.py asset: data/space2.bin
; symbol: space2_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove space2_bin spacebank2
; space2_bin is the first byte of data/space2.bin. No length is stored after the data.

SECTION BANK_34

PUBLIC _space2_bin

_space2_bin:
    BINARY "../../data/space2.bin"
