#!/usr/bin/env python3
"""Paints the ground: the pitch, the goals, the boards and the stand. All of it is drawn here, from numbers.

data/world.bin has 992 columns of 256 pixels, one byte for each pixel, for the 320x256 mode of Layer 2.
Column 0 is x 0x610 of the rules, and row 40 is y 0. The game shows rows 40 to 231, the 192 of the original. data/world.nxp has the 256 colours."""
import math
import os
import random
import sys

from PIL import Image, ImageDraw

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
W, H, X0, Y0 = 992, 256, 0x610, 40
CLEAR = 227

pal = [(0, 0, 0)] * 256
free = [1]


def ramp(*colours):
    first = free[0]
    for c in colours:
        pal[first] = c
        first += 1
    out = range(free[0], first)
    free[0] = first
    return list(out)


BLACK = 0
GRASS = ramp((0, 3, 0), (0, 4, 0), (1, 4, 0), (1, 5, 0), (1, 5, 1), (2, 6, 1))
LINE = ramp((4, 6, 4), (6, 7, 6), (7, 7, 7))
NET = ramp((2, 5, 2), (3, 5, 3), (4, 6, 4), (5, 6, 5))
POST = ramp((3, 3, 4), (5, 5, 5), (7, 7, 7))
TRACK = ramp((3, 1, 0), (4, 1, 0), (4, 2, 1), (5, 2, 1))
WALL = ramp((1, 1, 1), (2, 2, 2), (3, 3, 3), (4, 4, 4), (5, 5, 5))
STEP = ramp((0, 0, 1), (1, 1, 2), (1, 1, 3), (2, 2, 3))
BOARD = [ramp((1, 0, 0), (5, 0, 0), (7, 1, 0)), ramp((0, 0, 1), (0, 1, 4), (0, 2, 6)),
         ramp((2, 1, 0), (6, 5, 0), (7, 6, 1)), ramp((0, 1, 0), (0, 3, 1), (0, 5, 2)), ramp((2, 2, 2), (6, 6, 6), (7, 7, 7))]
SKIN = ramp((3, 2, 1), (5, 3, 2), (7, 5, 3), (6, 4, 2))
HAIR = ramp((1, 0, 0), (2, 1, 0), (4, 3, 0), (3, 1, 0), (0, 0, 0))
# The game gives these other colours all the time, so that the crowd moves.
WAVE = ramp(*[(7, 0, 0), (0, 2, 7), (7, 7, 7), (7, 6, 0), (7, 0, 0), (0, 2, 7), (7, 7, 7), (7, 6, 0)] * 2)
COAT = ramp((4, 0, 0), (0, 1, 4), (4, 4, 4), (4, 3, 0), (3, 0, 3), (0, 3, 3), (1, 1, 1), (5, 3, 0))

FONT = {  # 5 rows of 4 pixels
    'A': '6999F99', 'B': 'E99E99E', 'C': '7888887', 'D': 'E99999E', 'E': 'F88E88F', 'F': 'F88E888', 'G': '788B997',
    'H': '999F999', 'I': '7222227', 'J': '1111996', 'K': '99ACA99', 'L': '888888F', 'M': '9FF9999', 'N': '9DDBB99',
    'O': '6999996', 'P': 'E99E888', 'R': 'E99EA99', 'S': '7886117', 'T': 'F222222', 'U': '9999996', 'V': '9999966',
    'W': '9999FF9', 'X': '9966699', 'Y': '9997117', 'Z': 'F12448F', '0': '6999996', '8': '6996996', '2': '691248F', ' ': '0000000'}

rnd = random.Random(1987)
im = Image.new('P', (W, H), GRASS[1])
d = ImageDraw.Draw(im)
px = im.load()


def at(x, y):
    return x - X0, y + Y0


def line(a, b, c, wide=1):
    d.line([at(*a), at(*b)], fill=c, width=wide)


def grass():
    for y in range(64, H):
        for x in range(W):
            wx, wy = x + X0, y - Y0
            # Straight stripes that widen toward the viewer. The goal lines are two of their edges.
            band = math.floor((wx - 0x7FF) / (287 + wy - 39) * 12) & 1
            c = 3 if band else 1
            if rnd.random() < .05:
                c += 1
            elif rnd.random() < .04:
                c -= 1
            px[x, y] = GRASS[c]


def pitch():
    white = LINE[2]
    d.rectangle([at(0x6E0, 39), at(0x91F, 39)], fill=white)
    d.rectangle([at(0x651, 183), at(0x9AE, 183)], fill=white)
    d.rectangle([at(0x7FF, 40), at(0x800, 182)], fill=white)
    for flip in (0, 1):
        def m(x, y):
            return (0xFFF - x if flip else x), y

        def ln(a, b, wide=1):
            line(m(*a), m(*b), white, wide)
        ln((0x6E0, 39), (0x650, 183), 2)
        ln((0x6D0, 55), (0x73D, 55)), ln((0x668, 159), (0x709, 159)), ln((0x73D, 55), (0x709, 159), 2)
        ln((0x6C0, 71), (0x6D8, 71)), ln((0x680, 135), (0x698, 135)), ln((0x6D8, 71), (0x698, 135), 2)
        for dx in range(3):
            for dy in range(2):
                x, y = at(*m(0x704 + dx, 99 + dy))
                px[x, y] = white
        for i in range(2000):                   # the arc outside the box
            a = i * math.tau / 2000
            x, y = 0x704 + 57 * math.cos(a), 100 + 20 * math.sin(a)
            if x > 0x73D - (y - 55) / 2:
                u, v = at(*m(round(x), round(y)))
                px[u, v] = white
        for a, b, c in (((0x6E0, 39), 1, 1), ((0x651, 183), 1, -1)):    # the corners
            for i in range(0, 90):
                x, y = a[0] + 12 * math.cos(math.radians(i)), a[1] + c * 5 * math.sin(math.radians(i))
                u, v = at(*m(round(x), round(y)))
                px[u, v] = white
    for i in range(3000):
        a = i * math.tau / 3000
        x, y = at(round(0x7FF + .5 + 61 * math.cos(a)), round(100 + 20 * math.sin(a)))
        px[x, y] = white
    d.ellipse([at(0x7FD, 99), at(0x802, 101)], fill=white)


def goal(flip):
    def m(x, y):
        return (0xFFF - x if flip else x), y

    def mix(u, v):
        a, b = u, v
        return lambda t: (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)

    def thread(a, b, c):
        n = int(max(abs(a[0] - b[0]), abs(a[1] - b[1]))) + 1
        for i in range(n + 1):
            x, y = m(round(a[0] + (b[0] - a[0]) * i / n), round(a[1] + (b[1] - a[1]) * i / n))
            u, v = at(x, y)
            px[u, v] = c
    # Corners: near and far, front and back, foot and top.
    nf, nt, ff, ft = (0x68B, 125), (0x68B, 91), (0x6B7, 80), (0x6B7, 51)
    bnf, bnt, bff, bft = (0x67C, 125), (0x681, 92), (0x6AC, 80), (0x6AF, 54)
    shade = [at(*m(*p)) for p in (nf, ff, bff, bnf)]
    d.polygon(shade, fill=GRASS[0])
    line(m(0x6E0, 39), m(0x650, 183), LINE[2], 2)

    def sheet(a, b, c, e, n, k, col):
        """A net between the edges a-b and c-e."""
        p, q, r, s = mix(a, b), mix(c, e), mix(a, c), mix(b, e)
        for i in range(n + 1):
            thread(p(i / n), q(i / n), col)
        for i in range(k + 1):
            thread(r(i / k), s(i / k), col)
    sheet(bnf, bff, bnt, bft, 14, 8, NET[1])            # behind
    sheet(ff, bff, ft, bft, 3, 8, NET[1])               # the far side
    sheet(nt, ft, bnt, bft, 14, 2, NET[2])              # the roof
    sheet(nf, bnf, nt, bnt, 4, 9, NET[2])               # the near side
    for a, b in ((bnf, bnt), (bnt, bft), (bft, bff), (bnf, bff), (nf, bnf), (nt, bnt), (ft, bft), (ff, bff)):
        thread(a, b, NET[3])
    for a, b, wide in ((ff, ft, 2), (nt, ft, 3), (nf, nt, 3)):
        for k in range(wide):
            c = POST[2] if k < wide - 1 else POST[0]
            if (a, b) == (nt, ft):
                thread((a[0], a[1] + k - 1), (b[0], b[1] + k - 1), c)
            else:
                thread((a[0] + (k if not flip else -k + 1), a[1]), (b[0] + (k if not flip else -k + 1), b[1]), c)


def text(s, x, y, c, shade):
    for ch in s:
        for r, h in enumerate(FONT[ch]):
            for k in range(4):
                if int(h, 16) >> 3 - k & 1:
                    px[(x + k + 1) % W, y + r + 1] = shade
        for r, h in enumerate(FONT[ch]):
            for k in range(4):
                if int(h, 16) >> 3 - k & 1:
                    px[(x + k) % W, y + r] = c
        x += 5


def boards():
    d.rectangle([0, 60, W, 63], fill=TRACK[1])
    for x in range(W):
        for y in range(60, 64):
            px[x, y] = TRACK[1 + (rnd.random() < .3) + (y == 60 and rnd.random() < .5)] if y < 63 else TRACK[0]
    words = ['ZX NEXT', 'STALE PIXELS', 'SPOOGE', 'NEXTZXOS', 'LAYER 2', 'FOOTBALL', '8 BITS', 'COPPER']
    x = 0
    k = 0
    while x < W:
        wide = min(62, W - x)
        b = BOARD[k % 5]
        d.rectangle([x, 47, x + wide - 1, 59], fill=b[1])
        d.line([x, 47, x + wide - 1, 47], fill=b[2])
        d.line([x, 59, x + wide - 1, 59], fill=b[0])
        d.line([x, 47, x, 59], fill=BLACK)
        s = words[k * 3 % 8]
        dark = k % 5 in (2, 4)
        if wide == 62:
            text(s, x + 2 + (60 - 5 * len(s)) // 2, 50, BLACK if dark else POST[2], b[0] if not dark else b[2])
        x += wide
        k += 1


def stand():
    """The one row of people that the original shows. A coat of WAVE colours moves with the game."""
    d.rectangle([0, 0, W, 46], fill=STEP[1])
    for r in range(1):
        y = 41
        d.rectangle([0, y + 4, W, y + 5], fill=STEP[2 if r & 1 else 1])
        for x in range(r % 2 * 3, W, 6):
            if rnd.random() < .03 or x % 124 in range(56, 66):
                continue
            hair, skin = rnd.choice(HAIR), rnd.choice(SKIN[1:])
            wave = rnd.random() < .55
            coat = WAVE[(x // 12 + r * 3 + rnd.randrange(3)) % 16] if wave else rnd.choice(COAT)
            top = y - (1 if rnd.random() < .3 else 0)
            for a, b, c in ((1, 0, hair), (2, 0, hair), (3, 0, hair), (1, 1, skin), (2, 1, skin), (3, 1, skin),
                            (2, 2, skin), (0, 3, coat), (1, 3, coat), (2, 3, coat), (3, 3, coat), (4, 3, coat),
                            (0, 4, coat), (1, 4, coat), (2, 4, coat), (3, 4, coat), (4, 4, coat), (1, 5, coat), (2, 5, coat), (3, 5, coat)):
                if x + a < W and 0 <= top + b < 47:
                    px[x + a, top + b] = c
            if wave and rnd.random() < .3 and top > 1:
                px[min(x, W - 1), top + 1] = px[min(x, W - 1), top + 2] = skin
        for x in range(56, W, 124):             # the stairs
            for u in range(8):
                for v in range(6):
                    if x + u < W and y + v < 47:
                        px[x + u, y + v] = WALL[1 if v & 1 else 2] if 0 < u < 7 else WALL[3]


stand()
boards()
grass()
pitch()
goal(0)
goal(1)
d.rectangle([0, 0, W, Y0 - 1], fill=BLACK)
d.rectangle([0, Y0 + 192, W, H], fill=BLACK)
if free[0] > 192:
    sys.exit('too many colours')
flat = [round(v * 255 / 7) for c in pal for v in c]
im.putpalette(flat)
os.makedirs(os.path.join(ROOT, 'data'), exist_ok=True)
os.makedirs(os.path.join(ROOT, 'build'), exist_ok=True)
with open(os.path.join(ROOT, 'data', 'world.bin'), 'wb') as f:
    f.write(im.transpose(Image.Transpose.TRANSPOSE).tobytes())
with open(os.path.join(ROOT, 'data', 'world.nxp'), 'wb') as f:
    f.write(b''.join(bytes((r << 5 | g << 2 | b >> 1, b & 1)) for r, g, b in pal))
print('colours', free[0], 'wave', WAVE[0], 'crowd', len(WAVE))
im.convert('RGB').crop((0, 0, 992, 256)).resize((1984, 512), 0).save(os.path.join(ROOT, 'build', 'world.png'))
