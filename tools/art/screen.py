#!/usr/bin/env python3
"""Paints the loading screen and the font: art/loading/screen.png and art/font/chars.png.

The screen's attributes say what a cell is made of, and AREAS corrects the cells where two things meet. Its dots
are light and shade: how many of a pixel's neighbours are set gives the step in the ramp of the material."""
import os
import sys

from PIL import Image, ImageDraw

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import orig  # noqa: E402

CLEAR = 227
m = orig.run()
pal = [(0, 0, 0)] * 256
free = 1


def ramp(*c):
    global free
    pal[free:free + len(c)] = c
    free += len(c)
    return list(range(free - len(c), free))


SKIN = ramp((1, 0, 0), (2, 1, 0), (3, 1, 1), (4, 2, 1), (5, 3, 2), (6, 4, 2), (7, 5, 3), (7, 6, 4), (7, 7, 5))
GOLD = ramp((1, 0, 0), (3, 1, 0), (4, 2, 0), (5, 3, 0), (6, 4, 0), (7, 5, 0), (7, 6, 0), (7, 7, 1), (7, 7, 4))
RED = ramp((1, 0, 0), (2, 0, 0), (3, 0, 0), (4, 0, 0), (5, 0, 0), (6, 0, 0), (7, 0, 0), (7, 1, 1), (7, 3, 2))
WHITE = ramp((0, 0, 1), (1, 1, 2), (2, 2, 3), (3, 3, 4), (4, 4, 5), (5, 5, 6), (6, 6, 7), (7, 7, 7), (7, 7, 7))
GREEN = ramp((0, 1, 0), (0, 1, 0), (0, 2, 0), (0, 3, 1), (0, 4, 1), (1, 5, 1), (2, 6, 2), (3, 7, 3), (5, 7, 5))
HAIR = ramp((1, 0, 0), (1, 1, 0), (2, 1, 0), (3, 1, 0), (4, 2, 0), (5, 3, 0), (6, 4, 1), (7, 5, 2), (7, 6, 3))
DARK = ramp((0, 0, 0), (0, 0, 1), (1, 1, 1), (1, 1, 2), (2, 2, 2), (3, 3, 3), (4, 4, 4), (5, 5, 6), (7, 7, 7))
NIGHT = ramp((0, 0, 1), (0, 0, 2), (0, 1, 2), (0, 1, 3), (0, 2, 3), (0, 2, 4))
FIELD = ramp((0, 2, 0), (0, 3, 0), (1, 3, 0), (0, 4, 0), (1, 4, 0))
TITLE = ramp((7, 7, 7), (5, 7, 7), (3, 7, 7), (1, 6, 7), (0, 5, 7), (0, 4, 7), (0, 3, 6), (0, 2, 5))
LOGO = ramp((0, 0, 5), (0, 1, 7), (7, 7, 7), (2, 6, 7), (1, 5, 6))
INK = {1: LOGO, 2: RED, 3: RED, 4: GREEN, 5: TITLE, 6: SKIN, 7: WHITE, 14: GOLD}

AREAS = [
    (GREEN, [(41, 72), (60, 72), (84, 76), (88, 86), (76, 97), (52, 101), (42, 98)]),
    (SKIN, [(56, 100), (74, 97), (82, 104), (78, 143), (62, 143)]),
    (HAIR, [(74, 26), (75, 16), (82, 4), (94, 0), (114, 3), (114, 9), (103, 14), (97, 8), (90, 9), (88, 16), (84, 27)]),
    (SKIN, [(84, 27), (88, 16), (92, 9), (98, 8), (106, 14), (106, 26), (100, 37), (78, 38), (76, 30)]),
    (HAIR, [(117, 62), (118, 50), (126, 47), (132, 49), (129, 62), (131, 76), (124, 74), (124, 60)]),
    (SKIN, [(89, 64), (108, 66), (114, 61), (124, 62), (124, 74), (114, 74), (98, 80), (89, 80)]),
    (RED, [(89, 81), (98, 81), (113, 74), (120, 74), (130, 80), (140, 86), (139, 104), (124, 111), (104, 106), (96, 96)]),
    (WHITE, [(74, 88), (90, 88), (99, 96), (108, 110), (104, 119), (92, 112), (82, 100)]),
    (DARK, [(105, 110), (112, 104), (120, 104), (120, 118), (112, 124), (104, 120)]),
    (WHITE, [(139, 87), (150, 91), (153, 98), (144, 104), (139, 104)]),
    (RED, [(145, 104), (153, 97), (166, 104), (160, 114), (150, 113)]),
    (SKIN, [(166, 103), (208, 118), (206, 137), (160, 121), (160, 114)]),
    (DARK, [(22, 178), (22, 164), (28, 144), (36, 143), (43, 150), (34, 160), (32, 178)]),
    (RED, [(96, 132), (112, 124), (121, 122), (120, 152), (110, 168), (93, 172), (98, 150)]),
    (SKIN, [(120, 104), (128, 108), (134, 140), (133, 180), (124, 191), (112, 176), (113, 160), (121, 140)]),
    (DARK, [(89, 174), (96, 167), (107, 168), (110, 184), (104, 190), (92, 188)]),
]


def screen():
    bit = [[0] * 256 for _ in range(192)]
    mat = [[None] * 256 for _ in range(192)]
    for y in range(192):
        for x in range(256):
            a = 0x4000 | (y & 7) << 8 | (y & 56) << 2 | (y & 192) << 5 | x >> 3
            at = m[0x5800 + (y >> 3) * 32 + (x >> 3)]
            ink, paper = at & 7, at >> 3 & 7
            bit[y][x] = m[a] >> 7 - (x & 7) & 1 if ink != paper else 0
            c = paper if paper and paper != 7 else ink
            mat[y][x] = INK.get(14 if c == 6 and at & 64 else c)
    im = Image.new('L', (256, 192), 0)
    d = ImageDraw.Draw(im)
    for k, (_, p) in enumerate(AREAS):
        d.polygon(p, fill=k + 1)
    area = im.load()

    def set_(x, y):
        return bit[y][x] if 0 <= x < 256 and 0 <= y < 192 else 0
    # What is far from any set pixel, and joins the edge of the screen, is the night.
    near = [[any(set_(x + i, y + j) for i in (-1, 0, 1, 2) for j in (-1, 0, 1)) for x in range(256)] for y in range(192)]
    out = [[False] * 256 for _ in range(192)]
    todo = [(x, y) for x in range(256) for y in (0, 191)] + [(x, y) for y in range(192) for x in (0, 255)]
    while todo:
        x, y = todo.pop()
        if 0 <= x < 256 and 0 <= y < 192 and not out[y][x] and not near[y][x]:
            out[y][x] = True
            todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    im = Image.new('P', (256, 192), 0)
    px = im.load()

    def back(x, y):
        if y < 132:
            return NIGHT[min(5, y // 24)]
        return FIELD[(1 if ((x - 128) * 60 // (y - 60) + 640) // 14 & 1 else 3)]
    for y in range(192):
        for x in range(256):
            if x >= 176 and x < 249 and 144 <= y < 168:
                at = m[0x5800 + (y >> 3) * 32 + (x >> 3)]
                c = at & 7 if bit[y][x] else at >> 3 & 7
                px[x, y] = {0: 0, 1: LOGO[1], 5: LOGO[3], 7: LOGO[2]}.get(c, LOGO[0])
                continue
            ball = (x - 147) ** 2 + (y - 64) ** 2 <= 19 ** 2
            title = x >= 140 and y < 56 and not ball
            if title or (out[y][x] and not ball) or (x > 170 and y > 60 and not area[x, y]):
                px[x, y] = back(x, y)
                if title and bit[y][x]:
                    px[x, y] = TITLE[(y if y < 27 else y - 28) * 8 // 28]
                elif title and (set_(x - 1, y - 1) or set_(x - 1, y)):
                    px[x, y] = 0
                continue
            n = sum(set_(x + i, y + j) * w for i, j, w in (
                (0, 0, 4), (1, 0, 2), (-1, 0, 2), (0, 1, 2), (0, -1, 2), (1, 1, 1), (-1, 1, 1), (1, -1, 1), (-1, -1, 1)))
            r = WHITE if ball else AREAS[area[x, y] - 1][0] if area[x, y] else mat[y][x] or SKIN
            if r is TITLE or r is LOGO:
                r = SKIN
            step = n // 2
            if r is DARK:
                step = step * 3 // 4
            px[x, y] = r[step]
    flat = [round(v * 255 / 7) for c in pal for v in c]
    im.putpalette(flat)
    os.makedirs(os.path.join(ROOT, 'art', 'loading'), exist_ok=True)
    im.save(os.path.join(ROOT, 'art', 'loading', 'screen.png'))
    im.convert('RGB').resize((1024, 768), 0).save(os.path.join(ROOT, 'build', 'screen.png'))


def font():
    """Entries 4 to 8 from the top of a letter down, and a dark edge below and to the right where there is room."""
    im = Image.new('P', (8, 336), CLEAR)
    flat = [0] * 768
    for i, v in ((0, 0), (4, 255), (5, 230), (6, 200), (7, 170), (8, 140)):
        flat[3 * (240 + i):3 * (240 + i) + 3] = [v] * 3
    flat[3 * CLEAR:3 * CLEAR + 3] = [255, 0, 255]
    im.putpalette(flat)
    for c in range(42):
        rows = m[0x5DD4 + 8 * c:0x5DDC + 8 * c]
        for y in range(8):
            for x in range(8):
                if rows[y] >> 7 - x & 1:
                    im.putpixel((x, 8 * c + y), 244 + min(4, y * 5 // 7))
                elif any(0 <= x - i < 8 and 0 <= y - j < 8 and rows[y - j] >> 7 - (x - i) & 1 for i, j in ((1, 1), (1, 0), (0, 1))):
                    im.putpixel((x, 8 * c + y), 240)
    os.makedirs(os.path.join(ROOT, 'art', 'font'), exist_ok=True)
    im.save(os.path.join(ROOT, 'art', 'font', 'chars.png'))


screen()
font()
