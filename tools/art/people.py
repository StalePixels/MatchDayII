#!/usr/bin/env python3
"""Paints the players and the goalkeepers: art/player/*.png and art/keeper/*.png.

It reads the original's pixels from original/ and gives each a colour by its place on the body, between the
head and the feet. All the pictures use the 16 colours of KIT, so that the game can give each team its own."""
import os
import sys
from collections import deque

from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import orig  # noqa: E402

FIRST, CLEAR = 192, 227
# 3 bits each for red, green and blue. Entry 3 is the transparent one of the hardware.
KIT = [(0, 0, 0), (2, 1, 0), (4, 2, 0), (7, 0, 7), (7, 5, 3), (5, 3, 2), (7, 7, 7), (5, 6, 7),
       (3, 4, 6), (2, 3, 7), (1, 1, 4), (7, 7, 7), (4, 5, 7), (1, 1, 1), (3, 3, 3), (7, 2, 1)]
LINE, HAIR, HAIR2, _, SKIN, SKIN2, TOP, MID, LOW, PANTS, PANTS2, SOCK, SOCK2, BOOT, BOOT2, TRIM = range(16)

m = orig.run()

# The head and the feet of each goalkeeper, x and y, where he does not stand straight.
AXES = {4: ((18, 4), (5, 25)), 5: ((20, 5), (3, 23)), 8: ((9, 4), (19, 22)), 9: ((4, 5), (25, 10)),
        10: ((5, 13), (25, 3)), 11: ((5, 15), (17, 3)), 12: ((5, 5), (7, 20)), 6: ((6, 4), (5, 24)), 7: ((6, 4), (10, 25))}


def pixels(a, w, h):
    return [[m[a + c * h + h - 1 - r] >> 7 - x & 1 for c in range(w) for x in range(8)] for r in range(h)]


def inside(p):
    """The clear pixels that the lines of the picture enclose."""
    h, w = len(p), len(p[0])
    out = [[0] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            if not p[y][x]:
                near = lambda c: any(c[:11])
                left, right = p[y][:x][::-1], p[y][x + 1:]
                up, down = [p[k][x] for k in range(y - 1, -1, -1)], [p[k][x] for k in range(y + 1, h)]
                out[y][x] = near(left) and near(right) and any(up[:11]) and any(down[:9])
    # What touches the outside is outside.
    change = True
    while change:
        change = False
        for y in range(h):
            for x in range(w):
                if out[y][x]:
                    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                        u, v = x + dx, y + dy
                        if not (0 <= u < w and 0 <= v < h) or not p[v][u] and not out[v][u]:
                            out[y][x], change = 0, True
                            break
    return out


def groups(p, hole):
    """The size of the group of holes that each hole belongs to."""
    h, w = len(p), len(p[0])
    size = [[0] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            if hole[y][x] and not size[y][x]:
                q, seen = deque([(x, y)]), {(x, y)}
                while q:
                    a, b = q.popleft()
                    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                        u, v = a + dx, b + dy
                        if 0 <= u < w and 0 <= v < h and hole[v][u] and (u, v) not in seen:
                            seen.add((u, v))
                            q.append((u, v))
                for a, b in seen:
                    size[b][a] = len(seen)
    return size


def paint(p, head, feet, back, arms_up=False):
    h, w = len(p), len(p[0])
    hole = inside(p)
    ax, ay = feet[0] - head[0], feet[1] - head[1]
    length = (ax * ax + ay * ay) ** .5
    scale = 21 / length

    def along(x, y):                        # 0 at the middle of the head, 21 at the feet
        return ((x - head[0]) * ax + (y - head[1]) * ay) / length * scale

    def across(x, y):                       # below 0 on the side of the light
        return ((x - head[0]) * -ay + (y - head[1]) * ax) / length * (1 if ay > 0 else -1)

    for y in range(h):                      # the shorts are open between the legs
        for x in range(w):
            if not p[y][x] and 6.2 < along(x, y) < 9.9 and any(p[y][max(0, x - 8):x]) and any(p[y][x + 1:x + 9]) \
                    and (any(p[k][x] for k in range(max(0, y - 6), y)) or ay < 12):
                hole[y][x] = 1
    for y in range(h):                      # and the line around the hair has gaps
        for x in range(w):
            if not p[y][x] and along(x, y) < 3.8 and abs(across(x, y)) < 6 and any(p[k][x] for k in range(y)) and sum(
                    map(any, (p[y][max(0, x - 11):x], p[y][x + 1:x + 12], [p[k][x] for k in range(y + 1, min(h, y + 9))]))) >= 2:
                hole[y][x] = not arms_up or (y > 1 and 4 < x < 11)
    size = groups(p, hole)
    out = [[CLEAR - FIRST] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            t = along(x, y)
            open_ = sum(not (0 <= x + dx < w and 0 <= y + dy < h) or not p[y + dy][x + dx] and not hole[y + dy][x + dx]
                        for dx in (-1, 0, 1) for dy in (-1, 0, 1))
            side = across(x, y)
            if p[y][x]:
                hair = any(0 <= x + dx < w and 0 <= y + dy < h and hole[y + dy][x + dx] and size[y + dy][x + dx] >= 6
                           for dx in (-1, 0, 1) for dy in (-1, 0, 1))
                if t < (3.4 if back else 2.6) and not (arms_up and abs(side) > 3.4) and open_ and (hair or t < -1.5):
                    c = HAIR2
                elif t < 3.6 and arms_up and abs(side) > 3.4:
                    c = SKIN
                elif t < 3.6:
                    c = HAIR2 if back and t < 2.6 else SKIN if side < 3 else SKIN2
                elif t < 7.6:
                    c = SKIN if abs(side) > 5.6 else TOP if side < -1 else MID if side < 3 else LOW
                elif t < 9.6:
                    c = PANTS
                elif t < 13.4:
                    c = SKIN if side < 1 else SKIN2
                elif t < 17.4:
                    c = SOCK if side < 1 else SOCK2
                else:
                    c = BOOT2
            elif hole[y][x]:
                if t < 3.4:
                    c = HAIR if size[y][x] >= 6 or back else LINE
                elif t < 6.6:
                    c = LOW if size[y][x] < 8 else MID
                elif t < 10.5:
                    c = PANTS2 if side > 0 else PANTS
                else:
                    c = SKIN2 if t < 13.4 else SOCK2
            else:
                continue
            out[y][x] = c
    # A dark line around him, where the picture has room for it.
    for y in range(h):
        for x in range(w):
            if out[y][x] == CLEAR - FIRST and any(
                    0 <= x + dx < w and 0 <= y + dy < h and (p[y + dy][x + dx] or hole[y + dy][x + dx])
                    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                out[y][x] = LINE
    return out


def palette():
    out = [0] * 768
    for i, c in enumerate(KIT):
        out[3 * (FIRST + i):3 * (FIRST + i) + 3] = [round(v * 255 / 7) for v in c]
    out[3 * CLEAR:3 * CLEAR + 3] = [255, 0, 255]
    return out


def save(name, art):
    """The right column of 8 pixels is first in the PNG, because the original has its bytes from the bottom up."""
    h, w = len(art), len(art[0]) // 8
    im = Image.new('P', (8, h * w), CLEAR)
    im.putpalette(palette())
    for c in range(w):
        for y in range(h):
            for x in range(8):
                im.putpixel((x, (w - 1 - c) * h + y), FIRST + art[y][8 * c + x])
    path = os.path.join(ROOT, 'art', name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)


def main():
    arts, plain = [], []
    for i in range(42):
        p = pixels(0x7170 + 52 * i, 2, 26)
        art = paint(p, (7.5, 4), (7.5, 24 if i < 15 or 30 <= i < 41 else 22.5), 15 <= i < 30 or i == 41, i > 39)
        save('player/f%02d' % i, art)
        arts.append(art), plain.append(p)
    for i in range(14):
        _, w, h, lo, hi = m[0xA9EF + 5 * i:0xA9EF + 5 * i + 5]
        p = pixels(hi << 8 | lo, w, h)
        head, feet = AXES.get(i, ((7, 4), (8, h - 2)))
        art = paint(p, head, feet, False)
        save('keeper/f%02d' % i, art)
        arts.append(art), plain.append(p)
    sheet = Image.new('RGB', (14 * 42, 8 * 30), (36, 146, 36))
    for k, art in enumerate(arts):
        for y, line in enumerate(art):
            for x, c in enumerate(line):
                u, v = k % 14 * 42 + x, k // 14 * 30 + y
                if k < 42 and plain[k][y][x]:
                    sheet.putpixel((u + 18, v), (255, 255, 255))
                if c != CLEAR - FIRST:
                    sheet.putpixel((u, v), tuple(round(q * 255 / 7) for q in KIT[c]))
                if k >= 42:
                    sheet.putpixel((u, v + 60), (255, 255, 255) if plain[k][y][x] else (36, 146, 36))
    os.makedirs(os.path.join(ROOT, 'build'), exist_ok=True)
    sheet.crop((0, 0, 14 * 42, 6 * 30)).resize((14 * 42 * 3, 6 * 30 * 3), 0).save(os.path.join(ROOT, 'build', 'people.png'))


main()
