#!/usr/bin/env python3
"""Decodes every item of map.json from the original file, and lists the bytes that are in no item.

It writes the pictures and the texts to build/map/items/. It stops at an item outside the file, at two items with the
same bytes, and at a pointer that leads out of the pictures."""
import json
import os
import sys

import orig

HERE = orig.HERE
OUT = os.path.join(HERE, '..', '..', 'build', 'map', 'items')
items = json.load(open(os.path.join(HERE, 'map.json')))
data = orig.DATA
used = [None] * len(data)
bytes_of = {}
for i in items:
    b = b''
    for p in i['pieces']:
        o, n = p['offset'], p['length']
        if o < 0 or o + n > len(data):
            sys.exit('%s is outside the file' % i['id'])
        for k in range(o, o + n):
            if used[k]:
                sys.exit('%s and %s have byte %d' % (i['id'], used[k], k))
            used[k] = i['id']
        b += data[o:o + n]
    bytes_of[i['id']] = b


def pbm(name, rows):
    path = os.path.join(OUT, name.replace('/', '_') + '.pbm')
    with open(path, 'wb') as f:
        f.write(b'P4 %d %d\n' % (8 * len(rows[0]), len(rows)) + b''.join(bytes(255 - x for x in r) for r in rows))


os.makedirs(OUT, exist_ok=True)
pictures = bytes_of['pitch/pictures']
for i in items:
    b, kind, name = bytes_of[i['id']], i['kind'], i['id']
    if kind == 'columns':
        w, h = i['width_bytes'], i['height']
        if len(b) != w * h:
            sys.exit(name + ' has the wrong length')
        pbm(name, [bytes(b[c * h + h - 1 - r] for c in range(w)) for r in range(h)])
    elif kind == 'bitmap':
        pbm(name, [b[k:k + 1] for k in range(len(b))])
    elif kind == 'screen':
        pbm(name, [b[(y & 7) << 8 | (y & 56) << 2 | (y & 192) << 5:][:32] for y in range(192)])
    elif kind == 'pointers' and name.startswith('pitch'):
        for k in range(0, len(b), 2):
            if not 0xF36A <= b[k] | b[k + 1] << 8 < 0xF36A + len(pictures):
                sys.exit('%s: pointer %d leads to no picture' % (name, k // 2))
    elif kind == 'texts':
        if b[-1] != 0xFF and name != 'texts/pages':
            sys.exit(name + ' does not end where a text ends')
        with open(os.path.join(OUT, name.replace('/', '_') + '.txt'), 'w') as f:
            for t in b.split(b'\xff'):
                f.write(''.join(chr(c) if 32 <= c < 96 else '<%02X>' % c for c in t) + '\n')
# The three shifted sets of a goalkeeper are the first one, 2 pixels further each.
base = b''.join(bytes_of['keeper/f%02d' % k] for k in range(14))
print(len(items), 'items,', sum(u is not None for u in used), 'of', len(data), 'bytes')
at = 0
while at < len(data):
    if used[at]:
        at += 1
        continue
    e = at
    while e < len(data) and not used[e]:
        e += 1
    fill = set(data[at:e])
    print('no item: %6d to %6d, %5d bytes%s' % (at, e - 1, e - at, ', all 0x%02X' % fill.pop() if len(fill) == 1 else ''))
    at = e
