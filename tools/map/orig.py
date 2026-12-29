#!/usr/bin/env python3
"""The original in memory. mem() is the 64K when the loader starts the game, run() the 64K after
the start-up has moved its low part. where(address) gives the offset in the file of a byte of run()."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
FILE = os.path.join(HERE, '..', '..', 'original', 'Matchday 2.dsk')


def track_pieces(data):
    """{track: [(offset, length), ...]}, in the order of the sector numbers."""
    out, at = {}, 256
    for t in range(data[0x30]):
        size = data[0x34 + t] * 256
        if not size:
            continue
        o, s = at + 256, []
        for i in range(data[at + 0x15]):
            h = data[at + 0x18 + 8 * i:at + 0x20 + 8 * i]
            n = h[6] | h[7] << 8
            s.append((h[2], o, n))
            o += n
        out[t] = [(o, n) for _, o, n in sorted(s)]
        at += size
    return out


DATA = open(FILE, 'rb').read()
TRACKS = track_pieces(DATA)
# The loader's table at 0xFEE4: track, sector, sectors, address.
FILES = {'screen': (1, 1, 7, 0x4000), 'high': (2, 3, 16, 0xC000), 'low': (5, 4, 18, 0x7800)}
START = 0xA05C


def pieces(name):
    """[(offset in the file, length, address)] of one of FILES, one for each sector."""
    t, s, n, a = FILES[name]
    out, s = [], s - 1
    while n:
        o, size = TRACKS[t][s]
        out.append((o, size, a))
        a, n, s = a + size, n - 1, s + 1
        if s == len(TRACKS[t]):
            t, s = t + 1, 0
    return out


def mem():
    m = bytearray(65536)
    for f in FILES:
        for o, n, a in pieces(f):
            m[a:a + n] = DATA[o:o + n]
    return m


# The moves of the start-up: from, to, length.
MOVES = [(0x78FB, 0x5C00, 0x1DF8), (0x9FB4, 0xF17A, 0x5A)]
SETS = 0x79F8                                   # the players 2, 4 and 6 pixels to the right


def run():
    m = mem()
    for a, b, n in MOVES:
        m[b:b + n] = bytes(m[a:a + n])
    for i in range(256):
        m[0x5B00 + i] = int(format(i, '08b')[::-1], 2)
    for s in range(3):                          # column after column, 26 bytes each
        for f in range(42):
            for i in range(26):
                a = 0x7170 + 52 * f + i
                w = (m[a] << 16 | m[a + 26] << 8) >> (2 * (s + 1))
                for c in range(3):
                    m[SETS + (s * 42 + f) * 78 + c * 26 + i] = w >> (16 - 8 * c) & 255
    return m


def music():
    """Bank 1 of a 128K: the player of the AY music at 0xC000."""
    b = bytearray(16384)
    b[:0x77A] = mem()[0x983A:0x983A + 0x77A]
    return b


def place():
    """For each address of run(), the offset in the file, or None."""
    p = [None] * 65536
    for f in FILES:
        for o, n, a in pieces(f):
            p[a:a + n] = range(o, o + n)
    for a, b, n in MOVES:
        p[b:b + n] = p[a:a + n]
    for i in list(range(0x5B00, 0x5C00)) + list(range(SETS, SETS + 3 * 42 * 78)):
        p[i] = None
    return p
