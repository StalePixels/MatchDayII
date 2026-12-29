#!/usr/bin/env python3
"""A small Z80 disassembler. As a module: ins(mem, pc) -> (length, text, flow, target)."""
R = ['b', 'c', 'd', 'e', 'h', 'l', '(hl)', 'a']
P = ['bc', 'de', 'hl', 'sp']
Q = ['bc', 'de', 'hl', 'af']
CC = ['nz', 'z', 'nc', 'c', 'po', 'pe', 'p', 'm']
AL = ['add a,', 'adc a,', 'sub ', 'sbc a,', 'and ', 'xor ', 'or ', 'cp ']
RT = ['rlc', 'rrc', 'rl', 'rr', 'sla', 'sra', 'sll', 'srl']


def ins(m, pc):
    b = lambda i: m[(pc + i) & 65535]
    w = lambda i: b(i) | b(i + 1) << 8
    s8 = lambda v: v - 256 if v > 127 else v
    op, ix, n = b(0), None, 1
    if op in (0xdd, 0xfd):
        ix = 'ix' if op == 0xdd else 'iy'
        op, n = b(1), 2
        if op in (0xdd, 0xfd, 0xed):
            return 1, 'db $%02x' % b(0), '', None
    x, y, z = op >> 6, op >> 3 & 7, op & 7
    disp = [False]

    def r(i, plain=False):
        if ix and not plain:
            if i == 6:
                disp[0] = True
                return '(%s%+d)' % (ix, s8(b(2)))
            if i in (4, 5):
                return ix + 'hl'[i - 4]
        return R[i]

    def p(i, t=P):
        return ix if ix and i == 2 else t[i]
    H = ix or 'hl'
    if op == 0xcb:
        if ix:
            o = b(3)
            t = '(%s%+d)' % (ix, s8(b(2)))
            n = 4
        else:
            o = b(1)
            t = R[o & 7]
            n = 2
        x, y = o >> 6, o >> 3 & 7
        return n, (RT[y] + ' ' if x == 0 else '%s %d,' % (['', 'bit', 'res', 'set'][x], y)) + t, '', None
    if op == 0xed:
        o = b(1)
        x, y, z = o >> 6, o >> 3 & 7, o & 7
        if x == 1:
            if z == 0:
                return 2, 'in %s,(c)' % R[y], '', None
            if z == 1:
                return 2, 'out (c),%s' % R[y], '', None
            if z == 2:
                return 2, ('adc' if y & 1 else 'sbc') + ' hl,' + P[y >> 1], '', None
            if z == 3:
                return 4, ('ld %s,($%04x)' % (P[y >> 1], w(2))) if y & 1 else 'ld ($%04x),%s' % (w(2), P[y >> 1]), '', None
            if z == 4:
                return 2, 'neg', '', None
            if z == 5:
                return 2, 'reti' if y == 1 else 'retn', 'ret', None
            if z == 6:
                return 2, 'im %d' % [0, 0, 1, 2][y & 3], '', None
            return 2, ['ld i,a', 'ld r,a', 'ld a,i', 'ld a,r', 'rrd', 'rld', 'nop', 'nop'][y], '', None
        if x == 2 and z < 4 and y > 3:
            return 2, [['ldi', 'cpi', 'ini', 'outi'], ['ldd', 'cpd', 'ind', 'outd'], ['ldir', 'cpir', 'inir', 'otir'],
                       ['lddr', 'cpdr', 'indr', 'otdr']][y - 4][z], '', None
        return 2, 'db $ed,$%02x' % o, '', None
    k = n                                   # the first byte after the opcode
    if x == 0:
        if z == 0:
            if y == 0:
                return n, 'nop', '', None
            if y == 1:
                return n, "ex af,af'", '', None
            t = (pc + k + 1 + s8(b(k))) & 65535
            return k + 1, ('djnz ' if y == 2 else 'jr ' if y == 3 else 'jr %s,' % CC[y - 4]) + '$%04x' % t, 'jp' if y == 3 else 'jc', t
        if z == 1:
            if y & 1:
                return n, 'add %s,%s' % (H, p(y >> 1)), '', None
            return k + 2, 'ld %s,$%04x' % (p(y >> 1), w(k)), '', None
        if z == 2:
            if y < 4:
                return n, ['ld (bc),a', 'ld a,(bc)', 'ld (de),a', 'ld a,(de)'][y], '', None
            return k + 2, ['ld ($%04x),' + H, 'ld ' + H + ',($%04x)', 'ld ($%04x),a', 'ld a,($%04x)'][y - 4] % w(k), '', None
        if z == 3:
            return n, ('dec ' if y & 1 else 'inc ') + p(y >> 1), '', None
        if z in (4, 5):
            t = r(y)
            return n + disp[0], ('inc ' if z == 4 else 'dec ') + t, '', None
        if z == 6:
            t = r(y)
            k += disp[0]
            return k + 1, 'ld %s,$%02x' % (t, b(k)), '', None
        return n, ['rlca', 'rrca', 'rla', 'rra', 'daa', 'cpl', 'scf', 'ccf'][y], '', None
    if x == 1:
        if op == 0x76:
            return n, 'halt', '', None
        mem = 6 in (y, z)
        a, c = r(y, mem and y != 6), r(z, mem and z != 6)
        return n + disp[0], 'ld %s,%s' % (a, c), '', None
    if x == 2:
        t = r(z)
        return n + disp[0], AL[y] + t, '', None
    if z == 0:
        return n, 'ret ' + CC[y], 'rc', None
    if z == 1:
        if y & 1:
            return n, ['ret', 'exx', 'jp (%s)' % H, 'ld sp,' + H][y >> 1], ['ret', '', 'ret', ''][y >> 1], None
        return n, 'pop ' + p(y >> 1, Q), '', None
    if z == 2:
        return k + 2, 'jp %s,$%04x' % (CC[y], w(k)), 'jc', w(k)
    if z == 3:
        if y == 0:
            return k + 2, 'jp $%04x' % w(k), 'jp', w(k)
        if y in (2, 3):
            return k + 1, ('out ($%02x),a' if y == 2 else 'in a,($%02x)') % b(k), '', None
        return n, ['', '', '', '', 'ex (sp),' + H, 'ex de,hl', 'di', 'ei'][y], '', None
    if z == 4:
        return k + 2, 'call %s,$%04x' % (CC[y], w(k)), 'call', w(k)
    if z == 5:
        if y & 1:
            return k + 2, 'call $%04x' % w(k), 'call', w(k)
        return n, 'push ' + p(y >> 1, Q), '', None
    if z == 6:
        return k + 1, AL[y] + '$%02x' % b(k), '', None
    return n, 'rst $%02x' % (y * 8), 'call', y * 8
