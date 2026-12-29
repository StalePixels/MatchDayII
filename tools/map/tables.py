#!/usr/bin/env python3
"""Writes gfx/pictures.json: the regions of the disk, the pictures and the data."""
import json
import os

import orig

ROOT = os.path.join(orig.HERE, '..', '..')
KEEPERS = 0xA9EF
SHIFT = 0x78FB - 0x5C00         # the start-up of the original moves this part down

m = orig.run()


def join(pieces):
    out = []
    for o, n, _ in pieces:
        if out and out[-1]['offset'] + out[-1]['length'] == o:
            out[-1]['length'] += n
        else:
            out.append({'file': 1, 'offset': o, 'length': n})
    return out


def picture(i, region, address, width, height, count, sets):
    kind = {'kind': 'font', 'count': count} if count > 1 else {'kind': 'bitmap'}
    return dict(id=i, region=region, address='0x%04X' % address, width_bytes=width, height=height, **kind, sets=[sets])


pics = [dict(picture('player/f%02d' % i, 'low', 0x7170 + SHIFT + 52 * i, 1, 26, 2, 'kit'), rows='bottom-up')
        for i in range(42)]
for i in range(14):
    _, w, h, lo, hi = m[KEEPERS + 5 * i:KEEPERS + 5 * i + 5]
    pics.append(dict(picture('keeper/f%02d' % i, 'low', (hi << 8 | lo) + SHIFT, 1, h, w, 'kit'), rows='bottom-up'))
pics.append(picture('font/chars', 'low', 0x5DD4 + SHIFT, 1, 8, 42, 'text'))

table = {
    'regions': [
        {'name': 'high', 'page': 48, 'first': '0xC000', 'pieces': join(orig.pieces('high'))},
        {'name': 'low', 'page': 50, 'first': '0x7800', 'pieces': join(orig.pieces('low'))},
    ],
    'groups': [
        {'name': 'high', 'region': 'high', 'page': 53, 'pages': 0, 'pictures': []},
        {'name': 'people', 'region': 'low', 'page': 53, 'pages': 6, 'pictures': ['player', 'keeper', 'font']},
    ],
    'sets': [
        {'name': 'world', 'first': 0, 'count': 192},
        {'name': 'kit', 'first': 192, 'count': 16},
        {'name': 'text', 'first': 240, 'count': 16},
    ],
    'pictures': pics,
    'data': [
        {'id': 'high', 'region': 'high', 'address': '0xC000', 'length': 16384},
        {'id': 'low', 'region': 'low', 'address': '0x7800', 'length': 18432},
    ],
}
with open(os.path.join(ROOT, 'gfx', 'pictures.json'), 'w') as f:
    f.write('{\n')
    for k, name in enumerate(table):
        f.write(' "%s": [\n' % name + ',\n'.join('  ' + json.dumps(x) for x in table[name]) + '\n ]' + (',\n' if k < 4 else '\n'))
    f.write('}\n')
