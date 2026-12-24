#!/usr/bin/env python3
"""d3d_audit.py (p3): what each original XDK D3D / XG function in default.xbe touches, for comparing with the Vita
backend (docs/d3d_side_effects.md).

    python3 tools/d3d_audit.py [NAME ...]        (default: every D3D / XG name in src/platform/provided.txt)

For each function (address from docs/missing_named_lib.tsv, size from ghidra/export/functions.tsv) it disassembles the
original code and lists:
  calls     the functions it calls, by name where one is known (other D3D entry points are the hidden side effects)
  methods   NV2A push-buffer methods it writes (an immediate dword that looks like a method header: count << 18 |
            method, subchannel 0), with names for the NV097 (Kelvin) methods that matter here
  globals   absolute addresses it reads / writes in the D3D library's data (D3D__RenderState, D3D__DirtyFlags,
            D3D__TextureState ..., by name and offset)
  device    offsets of the device object (D3D__Device, 314B40) it writes through a register (device fields)."""
import os, re, struct, sys, csv
import capstone
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IMG = open(ROOT + '/ref/cs_image.bin', 'rb').read(); IB = 0xFFF8
names = {}
for l in open(ROOT + '/docs/missing_named_lib.tsv'):
    p = l.split()
    if len(p) >= 2: names[int(p[0], 16)] = p[1]
sizes = {int(r['addr'], 16): int(r['size']) for r in csv.DictReader(open(ROOT + '/ghidra/export/functions.tsv'), delimiter='\t')}
byname = {v: k for k, v in names.items()}
DATA = sorted((a, n) for a, n in names.items() if 0x314000 <= a < 0x318400)
DATA += [(0x316FE8, 'D3D__pDevice'), (0x314930, 'D3D__TextureState')]
DATA.sort()
NV = {0x0100: 'NOP', 0x0130: 'FLIP_STALL', 0x0180: 'SET_CONTEXT_DMA_NOTIFIES', 0x0200: 'SURFACE_CLIP_HORIZONTAL',
      0x0204: 'SURFACE_CLIP_VERTICAL', 0x0208: 'SURFACE_FORMAT', 0x020C: 'SURFACE_PITCH', 0x0210: 'SURFACE_COLOR_OFFSET',
      0x0214: 'SURFACE_ZETA_OFFSET', 0x0260: 'COMBINER_ALPHA_ICW', 0x0288: 'COMBINER_SPECULAR_FOG_CW0',
      0x0290: 'CONTROL0', 0x02A0: 'WINDOW_CLIP_TYPE', 0x02B4: 'WINDOW_CLIP_HORIZONTAL', 0x02D4: 'WINDOW_CLIP_VERTICAL',
      0x0300: 'ALPHA_TEST_ENABLE', 0x0304: 'BLEND_ENABLE', 0x0308: 'CULL_FACE_ENABLE', 0x030C: 'DEPTH_TEST_ENABLE',
      0x0310: 'DITHER_ENABLE', 0x0314: 'LIGHTING_ENABLE', 0x032C: 'STENCIL_TEST_ENABLE', 0x0354: 'DEPTH_FUNC',
      0x035C: 'COLOR_MASK', 0x0360: 'DEPTH_MASK', 0x0384: 'SHADE_MODEL', 0x039C: 'SET_CLIP_MIN', 0x03A0: 'SET_CLIP_MAX',
      0x0A20: 'VIEWPORT_OFFSET', 0x0AF0: 'VIEWPORT_SCALE', 0x0A78: 'LIGHT_MODEL?', 0x0B00: 'TRANSFORM_PROGRAM',
      0x0B80: 'TRANSFORM_CONSTANT', 0x1D6C: 'SET_SEMAPHORE_OFFSET', 0x1D70: 'BACK_END_WRITE_SEMAPHORE_RELEASE',
      0x1D78: 'SET_ZMIN_MAX_CONTROL', 0x1D7C: 'ANTI_ALIASING_CONTROL', 0x1D8C: 'SET_ZSTENCIL_CLEAR_VALUE',
      0x1D90: 'SET_COLOR_CLEAR_VALUE', 0x1D94: 'CLEAR_SURFACE', 0x1D98: 'SET_CLEAR_RECT_HORIZONTAL',
      0x1D9C: 'SET_CLEAR_RECT_VERTICAL', 0x1E60: 'SET_SHADER_CLIP_PLANE_MODE', 0x1E68: 'SET_SHADER_OTHER_STAGE_INPUT',
      0x1E70: 'SET_SHADER_STAGE_PROGRAM', 0x1E78: 'SET_SHADER_OTHER_STAGE_INPUT?', 0x1E94: 'SET_TRANSFORM_EXECUTION_MODE',
      0x1E98: 'SET_TRANSFORM_PROGRAM_CXT_WRITE_EN', 0x1E9C: 'SET_TRANSFORM_PROGRAM_LOAD', 0x1EA0: 'SET_TRANSFORM_PROGRAM_START',
      0x1EA4: 'SET_TRANSFORM_CONSTANT_LOAD', 0x17FC: 'SET_BEGIN_END', 0x1710: 'SET_VERTEX_DATA_ARRAY_FORMAT?'}
def nvname(m):
    if m in NV: return NV[m]
    if 0x1B00 <= m < 0x1C00: return 'TEXTURE%d+%02X' % ((m - 0x1B00) // 0x40, (m - 0x1B00) % 0x40)
    if 0x1720 <= m < 0x1760: return 'VERTEX_DATA_ARRAY_OFFSET'
    if 0x1760 <= m < 0x17A0: return 'VERTEX_DATA_ARRAY_FORMAT'
    if 0x0A60 <= m < 0x0A80 or 0x1E40 <= m < 0x1E60: return 'COMBINER/FACTOR'
    if 0x0260 <= m < 0x0280 or 0x0AC0 <= m < 0x0AE0: return 'COMBINER'
    return '%04X' % m
def dname(a):
    best = None
    for b, n in DATA:
        if b <= a: best = (b, n)
    if best and a - best[0] < 0x400: return '%s+%X' % (best[1], a - best[0]) if a != best[0] else best[1]
    return '%06X' % a
def audit(name):
    a = byname.get(name)
    if a is None: return '%s: no address' % name
    size = sizes.get(a, 0x200); md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); md.detail = False
    calls, methods, gl_w, gl_r, dev = [], [], set(), set(), set()
    for i in md.disasm(IMG[a - IB:a - IB + size], a):
        op = i.op_str
        if i.mnemonic == 'call' and op.startswith('0x'):
            t = int(op, 16); n = names.get(t, 'FUN_%06X' % t)
            if n not in calls: calls.append(n)
        for imm in re.findall(r'0x([0-9a-f]+)', op):
            v = int(imm, 16)
            if i.mnemonic == 'mov' and op.startswith('dword ptr [e') and (v & 0xE0000003) == 0 and (v >> 18) & 0x7FF and (v >> 18) <= 0x80 and (v & 0x1FFC) >= 0x100 and not (v >> 13) & 7:
                m = '%s x%d' % (nvname(v & 0x1FFC), (v >> 18) & 0x7FF)
                if m not in methods: methods.append(m)
        m = re.match(r'(?:dword|word|byte) ptr \[0x([0-9a-f]+)\]', op)
        if m:
            g = int(m.group(1), 16)
            if 0x313000 <= g < 0x318400: (gl_w if i.mnemonic in ('mov', 'or', 'and', 'inc', 'dec', 'add', 'sub') else gl_r).add(dname(g))
        m = re.search(r'\[0x([0-9a-f]+)\]', op)
        if m and not op.startswith(('dword ptr [0x', 'word ptr [0x', 'byte ptr [0x')):
            g = int(m.group(1), 16)
            if 0x313000 <= g < 0x318400: gl_r.add(dname(g))
        m = re.match(r'dword ptr \[e(?:si|di|bx|bp)(?: \+ 0x([0-9a-f]+))?\]', op)
        if m and i.mnemonic == 'mov' and m.group(1) and int(m.group(1), 16) >= 0x900: dev.add(int(m.group(1), 16))
    out = ['%s (%06X, %d bytes)' % (name, a, size)]
    if calls: out.append('  calls:   ' + ', '.join(calls))
    if methods: out.append('  methods: ' + ', '.join(methods))
    if gl_w: out.append('  writes:  ' + ', '.join(sorted(gl_w)))
    if gl_r - gl_w: out.append('  reads:   ' + ', '.join(sorted(gl_r - gl_w)))
    if dev: out.append('  fields:  ' + ' '.join('+%X' % d for d in sorted(dev)))
    return '\n'.join(out)
if __name__ == '__main__':
    want = sys.argv[1:] or [l.strip() for l in open(ROOT + '/src/platform/provided.txt') if re.match(r'(D3D|XG)\w*', l.strip()) and not l.startswith('D3D__')]
    for n in want: print(audit(n))
