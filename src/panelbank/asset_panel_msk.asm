; sp.py asset: data/panel.msk
; symbol: panel_msk
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove panel_msk panelbank
; panel_msk is the first byte of data/panel.msk. No length is stored after the data.

SECTION BANK_36

PUBLIC _panel_msk

_panel_msk:
    BINARY "../../data/panel.msk"
