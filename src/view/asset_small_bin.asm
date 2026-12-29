; sp.py asset: data/small.bin
; symbol: small_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove small_bin view
; small_bin is the first byte of data/small.bin. No length is stored after the data.

SECTION BANK_17

PUBLIC _small_bin

_small_bin:
    BINARY "../../data/small.bin"
