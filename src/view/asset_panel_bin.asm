; sp.py asset: data/panel.bin
; symbol: panel_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove panel_bin view
; panel_bin is the first byte of data/panel.bin. No length is stored after the data.

SECTION BANK_17

PUBLIC _panel_bin

_panel_bin:
    BINARY "../../data/panel.bin"
