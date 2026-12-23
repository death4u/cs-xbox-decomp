#!/usr/bin/env python3
"""xvs_disasm.py: NV2A (Xbox) vertex program microcode -> readable assembly, and the instruction list for xvs_to_cg.py.

A compiled Xbox vertex shader ("function" of D3DDevice_CreateVertexShader / LoadVertexShaderProgram) is one header
DWORD (low 16 bits: type 0x2078 program / 0x7778 write / 0x7378 state; high 16 bits: instruction count) followed by
count 128-bit instructions (4 DWORDs, the first always 0).  Field layout as the NV2A decodes it (same as xemu's vsh.c).

usage: xvs_disasm.py VA [name]        (VA in ref/cs_image.bin, file offset = VA - 0xFFF8)"""
import struct, sys, os
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IMG = None

def image():
    global IMG
    if IMG is None: IMG = open(ROOT + '/ref/cs_image.bin', 'rb').read()
    return IMG

def dwords(va, n):
    o = va - 0xFFF8
    return list(struct.unpack('<%dI' % n, image()[o:o + 4 * n]))

def fld(ins, dw, pos, size): return (ins[dw] >> pos) & ((1 << size) - 1)

MAC = ['NOP', 'MOV', 'MUL', 'ADD', 'MAD', 'DP3', 'DPH', 'DP4', 'DST', 'MIN', 'MAX', 'SLT', 'SGE', 'ARL', 'MAC14', 'MAC15']
ILU = ['NOP', 'MOV', 'RCP', 'RCC', 'RSQ', 'EXP', 'LOG', 'LIT']
MAC_ARGS = {'MOV': 'A', 'MUL': 'AB', 'ADD': 'AC', 'MAD': 'ABC', 'DP3': 'AB', 'DPH': 'AB', 'DP4': 'AB', 'DST': 'AB',
            'MIN': 'AB', 'MAX': 'AB', 'SLT': 'AB', 'SGE': 'AB', 'ARL': 'A'}
OUTREG = {0: 'oPos', 3: 'oD0', 4: 'oD1', 5: 'oFog', 6: 'oPts', 7: 'oB0', 8: 'oB1', 9: 'oT0', 10: 'oT1', 11: 'oT2', 12: 'oT3'}
SWZ = 'xyzw'

def decode(ins):
    """one instruction -> dict (operands as (kind, index, swizzle, neg) with kind R/V/C)"""
    d = {}
    d['ilu'] = ILU[fld(ins, 1, 25, 3)]
    d['mac'] = MAC[fld(ins, 1, 21, 4)]
    d['const'] = fld(ins, 1, 13, 8)
    d['v'] = fld(ins, 1, 9, 4)
    def operand(neg, sx, sy, sz, sw, r, mux):
        kind = {1: 'R', 2: 'V', 3: 'C'}.get(mux, '?')
        idx = r if kind == 'R' else d['v'] if kind == 'V' else d['const']
        return dict(kind=kind, index=idx, swz=SWZ[sx] + SWZ[sy] + SWZ[sz] + SWZ[sw], neg=neg)
    d['A'] = operand(fld(ins, 1, 8, 1), fld(ins, 1, 6, 2), fld(ins, 1, 4, 2), fld(ins, 1, 2, 2), fld(ins, 1, 0, 2),
                     fld(ins, 2, 28, 4), fld(ins, 2, 26, 2))
    d['B'] = operand(fld(ins, 2, 25, 1), fld(ins, 2, 23, 2), fld(ins, 2, 21, 2), fld(ins, 2, 19, 2), fld(ins, 2, 17, 2),
                     fld(ins, 2, 13, 4), fld(ins, 2, 11, 2))
    d['C'] = operand(fld(ins, 2, 10, 1), fld(ins, 2, 8, 2), fld(ins, 2, 6, 2), fld(ins, 2, 4, 2), fld(ins, 2, 2, 2),
                     fld(ins, 2, 0, 2) << 2 | fld(ins, 3, 30, 2), fld(ins, 3, 28, 2))
    d['mac_mask'] = fld(ins, 3, 24, 4)
    d['out_r'] = fld(ins, 3, 20, 4)
    d['ilu_mask'] = fld(ins, 3, 16, 4)
    d['o_mask'] = fld(ins, 3, 12, 4)
    d['orb'] = fld(ins, 3, 11, 1)          # 1: output register, 0: constant (context) write
    d['out_addr'] = fld(ins, 3, 3, 8)
    d['out_mux'] = fld(ins, 3, 2, 1)       # 0: the MAC result goes to the output, 1: the ILU result
    d['a0x'] = fld(ins, 3, 1, 1)
    d['final'] = fld(ins, 3, 0, 1)
    return d

def mask_str(m): return ''.join(c for c, b in zip('xyzw', (8, 4, 2, 1)) if m & b)

def creg(index, a0x):
    n = index - 96                          # D3D numbering: c-96 .. c95
    return 'c[a0.x%+d]' % n if a0x else 'c%d' % n

def opstr(o, a0x):
    if o['kind'] == 'R': name = 'oPos' if o['index'] == 12 else 'r%d' % o['index']   # r12 reads oPos
    elif o['kind'] == 'V': name = 'v%d' % o['index']
    elif o['kind'] == 'C': name = creg(o['index'], a0x)
    else: name = '?'
    s = o['swz']
    if s == 'xyzw': sw = ''
    elif len(set(s)) == 1: sw = '.' + s[0]
    else: sw = '.' + s
    return ('-' if o['neg'] else '') + name + sw

def outputs(d):
    """the destinations of each unit: list of (unit, name, mask)"""
    res = []
    if d['mac'] != 'NOP':
        if d['mac'] == 'ARL': res.append(('mac', 'a0', 8))
        elif d['mac_mask']: res.append(('mac', 'oPos' if d['out_r'] == 12 else 'r%d' % d['out_r'], d['mac_mask']))
    if d['ilu'] != 'NOP' and d['ilu_mask']:
        res.append(('ilu', 'r1' if d['mac'] != 'NOP' else ('oPos' if d['out_r'] == 12 else 'r%d' % d['out_r']), d['ilu_mask']))
    if d['o_mask']:
        unit = 'ilu' if d['out_mux'] else 'mac'
        name = OUTREG.get(d['out_addr'], 'o[%d]' % d['out_addr']) if d['orb'] else creg(d['out_addr'], d['a0x'])
        res.append((unit, name, d['o_mask']))
    return res

def disasm(ins_list):
    lines = []
    for i, ins in enumerate(ins_list):
        d = decode(ins)
        parts = []
        for unit, name, m in outputs(d):
            op = d[unit]
            args = MAC_ARGS.get(op, 'A') if unit == 'mac' else 'C'
            ms = mask_str(m)
            parts.append('%s %s%s, %s' % (op.lower(), name, '' if ms == 'xyzw' else '.' + ms,
                                          ', '.join(opstr(d[a], d['a0x']) for a in args)))
        text = ' : '.join(parts) if parts else 'nop'
        lines.append('%3d  %08X %08X %08X  %s%s' % (i, ins[1], ins[2], ins[3], text, '   ; final' if d['final'] else ''))
    return lines

def read_program(va):
    h = dwords(va, 1)[0]
    typ, n = h & 0xFFFF, h >> 16
    raw = dwords(va + 4, 4 * n)
    return typ, [raw[4 * i:4 * i + 4] for i in range(n)]

if __name__ == '__main__':
    va = int(sys.argv[1], 16)
    typ, prog = read_program(va)
    print('; %s  VA %06X  type %04X  %d instructions' % (sys.argv[2] if len(sys.argv) > 2 else '', va, typ, len(prog)))
    print('\n'.join(disasm(prog)))
