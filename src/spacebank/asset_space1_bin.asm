; sp.py asset: data/space1.bin
; symbol: space1_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove space1_bin spacebank
; space1_bin is the first byte of data/space1.bin. No length is stored after the data.

SECTION BANK_33

PUBLIC _space1_bin

_space1_bin:
    BINARY "../../data/space1.bin"
