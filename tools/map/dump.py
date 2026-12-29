#!/usr/bin/env python3
"""Writes the memory of the game when it runs, 64K: dump.py FILE [MUSIC]. MUSIC gets bank 1."""
import sys

import orig

if len(sys.argv) < 2:
    sys.exit(__doc__)
open(sys.argv[1], 'wb').write(orig.run())
if len(sys.argv) > 2:
    open(sys.argv[2], 'wb').write(orig.music())
