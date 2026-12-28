#!/usr/bin/env python3
"""memory.py FILE: writes the 64K of the running game to FILE, for the tests. Never for git."""
import sys

from orig import BLOCKS, mem

m = bytearray(65536)
for first, _, n in BLOCKS:
    m[first:first + n] = mem(first, n)
open(sys.argv[1], 'wb').write(m)
