#!/usr/bin/env python3
"""The small sprites and the tiles of the panel, drawn here as text: data/small.bin and data/panel.bin.

A digit or a letter is a colour of the sprite's or the tile's 16. A dot is transparent, entry 3."""
import os

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')

BALL = ["""
..000.......
.02220......
0212120.....
0222220.....
0212110.....
.01110......
..000.......""", """
..000.......
.01220......
0222120.....
0212220.....
0221210.....
.02110......
..000......."""]
SHADOW = ["""
.555........
5555........""", """
.5.5........
5.5.........""", """
.5..........
..5........."""]
UNDER = """
..5555555...
.555555555..
..5555555..."""


def aim(n):
    rows = ['.................'] * (9 - 2 * n)
    for k in range(n):
        w = 3 + 2 * (n - k - 1)
        rows += [' '.replace(' ', '.') * (6 - w // 2) + 'A' * w, '.' * (6 - w // 2) + '0' * w]
    return rows


AIMS = [aim(n) + ['.0000000000.', '.0899999990.', '..08999990..', '...089990...', '....0890....', '.....00.....'] for n in range(1, 5)]
BACK = ['.' * 12] * 5 + ['...0....0...', '..080..090..', '.0880000990.', '088888999990', '.0880000990.', '..080..090..', '...0....0...']


def pattern(rows, w=16, h=16):
    rows = rows.split() if isinstance(rows, str) else rows
    v = [[3] * w for _ in range(h)]
    for y, r in enumerate(rows):
        for x, c in enumerate(r[:w]):
            if c != '.':
                v[y][x] = int(c, 16)
    return b''.join(bytes(v[y][x] << 4 | v[y][x + 1] for x in range(0, w, 2)) for y in range(h))


# The panel: a lamp that is off and on, a mark under it for each pair, the ends, and a plain box.
TILES = [
    ['00000000', '01111110', '01222210', '01222210', '01222210', '01222210', '01111110', '00000000'],
    ['00000000', '05555550', '05666650', '05677750', '05677750', '05666650', '05555550', '00000000'],
    ['00000000'] * 8,
    ['00000000', '00099000', '00099000', '00099000', '00000000', '00000000', '00000000', '00000000'],
    ['00000000', '00990990', '00990990', '00990990', '00000000', '00000000', '00000000', '00000000'],
    ['00000000', '09099090', '09099090', '09099090', '00000000', '00000000', '00000000', '00000000'],
    ['00000000', '00000000', '09999990', '00000000', '00000000', '00000000', '00000000', '00000000'],
]

os.makedirs(os.path.join(ROOT, 'data'), exist_ok=True)
with open(os.path.join(ROOT, 'data', 'small.bin'), 'wb') as f:
    f.write(b''.join(pattern(p) for p in BALL + SHADOW + [UNDER] + AIMS + [BACK]))
with open(os.path.join(ROOT, 'data', 'panel.bin'), 'wb') as f:
    f.write(b''.join(pattern(t, 8, 8) for t in TILES))
