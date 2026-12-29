; sp.py asset: data/world.nxp
; symbol: world_nxp
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove world_nxp view
; world_nxp is the first byte of data/world.nxp. No length is stored after the data.

SECTION BANK_17

PUBLIC _world_nxp

_world_nxp:
    BINARY "../../data/world.nxp"
