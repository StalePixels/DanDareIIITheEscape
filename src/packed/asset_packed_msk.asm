; sp.py asset: data/packed.msk
; symbol: packed_msk
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove packed_msk packed
; packed_msk is the first byte of data/packed.msk. No length is stored after the data.

SECTION BANK_22

PUBLIC _packed_msk

_packed_msk:
    BINARY "../../data/packed.msk"
