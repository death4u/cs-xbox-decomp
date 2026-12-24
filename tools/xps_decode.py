#!/usr/bin/env python3
"""xps_decode.py: Xbox D3DPIXELSHADERDEF (NV2A register combiners, 0xF0 bytes) -> readable text, and -> Cg for the
GXM backend (src/platform/vita/gxm/gxm_backend.h "Pixel programs").

usage: xps_decode.py VA            (a definition in ref/cs_image.bin, file offset = VA - 0xFFF8)"""
import struct, sys, os
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FIELDS = [('PSAlphaInputs', 8), ('PSFinalCombinerInputsABCD', 1), ('PSFinalCombinerInputsEFG', 1), ('PSConstant0', 8),
          ('PSConstant1', 8), ('PSAlphaOutputs', 8), ('PSRGBInputs', 8), ('PSCompareMode', 1),
          ('PSFinalCombinerConstant0', 1), ('PSFinalCombinerConstant1', 1), ('PSRGBOutputs', 8), ('PSCombinerCount', 1),
          ('PSTextureModes', 1), ('PSDotMapping', 1), ('PSInputTexture', 1), ('PSC0Mapping', 1), ('PSC1Mapping', 1),
          ('PSFinalCombinerConstants', 1)]
CONST_FIELDS = ('PSConstant0', 'PSConstant1', 'PSFinalCombinerConstant0', 'PSFinalCombinerConstant1')

def parse(raw):
    w = struct.unpack('<60I', raw[:0xF0]); d = {}; i = 0
    for name, n in FIELDS:
        d[name] = list(w[i:i + n]) if n > 1 else w[i]; i += n
    return d

def pack(d):
    out = []
    for name, n in FIELDS: out += d[name] if n > 1 else [d[name]]
    return struct.pack('<60I', *out)

def from_image(va):
    img = open(ROOT + '/ref/cs_image.bin', 'rb').read()
    return img[va - 0xFFF8:va - 0xFFF8 + 0xF0]

def from_fields(**kw):
    d = parse(b'\0' * 0xF0)
    for k, v in kw.items():
        if isinstance(d[k], list):
            for i, x in v.items() if isinstance(v, dict) else enumerate(v): d[k][i] = x
        else: d[k] = v
    return pack(d)

REG = {0: 'zero', 1: 'c0', 2: 'c1', 3: 'fog', 4: 'v0', 5: 'v1', 8: 't0', 9: 't1', 10: 't2', 11: 't3', 12: 'r0', 13: 'r1',
       14: 'v1r0sum', 15: 'efprod'}
MAP = ['unsigned', 'unsigned_invert', 'expand_normal', 'expand_negate', 'halfbias_normal', 'halfbias_negate',
       'signed', 'signed_negate']
TEXMODE = ['none', 'project2d', 'project3d', 'cubemap', 'passthru', 'clipplane', 'bumpenvmap', 'bumpenvmap_lum', 'brdf',
           'dot_st', 'dot_zw', 'dot_rflct_diff', 'dot_rflct_spec', 'dot_str_3d', 'dot_str_cube', 'dpndnt_ar', 'dpndnt_gb',
           'dotproduct', 'dot_rflct_spec_const']

def inp(b, alpha_portion):
    reg = b & 0xF; a = b >> 4 & 1; m = b >> 5 & 7
    ch = ('a' if a else 'b') if alpha_portion else ('a' if a else 'rgb')
    return reg, ch, m

def inp_str(b, alpha_portion):
    reg, ch, m = inp(b, alpha_portion)
    if reg == 0 and m in (0, 6): return '0'
    if reg == 0 and m == 1: return '1'
    return '%s(%s.%s)' % (MAP[m], REG.get(reg, '?%d' % reg), ch)

def out_flags(o):
    f = o >> 12 & 0xFF
    scale = {0: '', 1: ' bias', 2: ' x2', 3: ' (x-0.5)*2', 4: ' x4', 6: ' /2'}.get(f >> 3 & 7, ' shift?%d' % (f >> 3 & 7))
    return dict(cd_dot=f & 1, ab_dot=f >> 1 & 1, mux=f >> 2 & 1, shift=f >> 3 & 7, cd_b2a=f >> 6 & 1, ab_b2a=f >> 7 & 1,
                text=scale + (' mux' if f & 4 else '') + (' ab_dot' if f & 2 else '') + (' cd_dot' if f & 1 else '')
                + (' ab_blue_to_alpha' if f & 0x80 else '') + (' cd_blue_to_alpha' if f & 0x40 else ''))

def describe(raw, name=''):
    d = parse(raw); L = []
    n = d['PSCombinerCount'] & 0xFF; cf = d['PSCombinerCount'] >> 8
    L.append('; pixel shader %s' % name)
    L.append('combiners %d%s%s%s' % (n, ' mux_msb' if cf & 1 else ' mux_lsb', ' unique_c0' if cf & 0x10 else '',
                                     ' unique_c1' if cf & 0x100 else ''))
    tm = d['PSTextureModes']
    L.append('textures: ' + ', '.join('t%d %s' % (i, TEXMODE[tm >> 5 * i & 0x1F] if (tm >> 5 * i & 0x1F) < len(TEXMODE)
                                                   else '?') for i in range(4)))
    if d['PSDotMapping'] or d['PSInputTexture'] or d['PSCompareMode']:
        L.append('dot mapping %08X, input texture %08X, compare mode %08X' % (d['PSDotMapping'], d['PSInputTexture'], d['PSCompareMode']))
    for i in range(n):
        for portion, ins, outs in (('rgb', d['PSRGBInputs'][i], d['PSRGBOutputs'][i]), ('a', d['PSAlphaInputs'][i], d['PSAlphaOutputs'][i])):
            al = portion == 'a'
            A, B, C, D = (inp_str(ins >> s & 0xFF, al) for s in (24, 16, 8, 0))
            f = out_flags(outs); ab, cd, sm = outs >> 4 & 0xF, outs & 0xF, outs >> 8 & 0xF
            parts = []
            if ab: parts.append('%s.%s = %s %s %s' % (REG[ab], portion, A, '.' if f['ab_dot'] else '*', B))
            if cd: parts.append('%s.%s = %s %s %s' % (REG[cd], portion, C, '.' if f['cd_dot'] else '*', D))
            if sm: parts.append('%s.%s = %s' % (REG[sm], portion, ('mux(%s*%s, %s*%s)' if f['mux'] else '%s*%s + %s*%s') % (A, B, C, D)))
            L.append('stage %d %-3s %08X %08X: %s%s' % (i, portion, ins, outs, '; '.join(parts) or '(nothing)', f['text']))
        L.append('        c0 %08X c1 %08X' % (d['PSConstant0'][i], d['PSConstant1'][i]))
    abcd, efg = d['PSFinalCombinerInputsABCD'], d['PSFinalCombinerInputsEFG']
    A, B, C, D = (inp_str(abcd >> s & 0xFF, False) for s in (24, 16, 8, 0))
    E, F = (inp_str(efg >> s & 0xFF, False) for s in (24, 16)); G = inp_str(efg >> 8 & 0xFF, True)
    fl = efg & 0xFF
    if abcd or efg:
        L.append('final %08X %08X: rgb = lerp(%s, %s, %s) + %s; alpha = %s; E = %s, F = %s%s%s%s' % (abcd, efg, C, B, A, D, G, E, F,
                 ' clamp_sum' if fl & 0x80 else '', ' complement_v1' if fl & 0x40 else '', ' complement_r0' if fl & 0x20 else ''))
    else:
        L.append('final: none (r0)')
    L.append('final constants c0 %08X c1 %08X, mapping %08X; C0 mapping %08X, C1 mapping %08X' % (
        d['PSFinalCombinerConstant0'], d['PSFinalCombinerConstant1'], d['PSFinalCombinerConstants'], d['PSC0Mapping'], d['PSC1Mapping']))
    return '\n'.join(L)

# ---------------------------------------------------------------- Cg
def to_cg(raw, name='', cube=()):
    # cube: stages the game binds a cube map to (project2d / project3d there is a cube lookup, gen_shaders.CUBE_STAGES)
    d = parse(raw)
    n = d['PSCombinerCount'] & 0xFF; cf = d['PSCombinerCount'] >> 8
    tm = d['PSTextureModes']; modes = [tm >> 5 * i & 0x1F for i in range(4)]
    body, decl, used = [], [], set()
    def reg(r):
        used.add(r)
        return {0: 'float4(0, 0, 0, 0)', 3: 'fogreg', 4: 'v0', 5: 'v1', 8: 'T0', 9: 'T1', 10: 'T2', 11: 'T3', 12: 'r0', 13: 'r1',
                14: 'v1r0sum', 15: 'efprod'}[r]
    def const(r, stage, final):
        if final: return 'ps_fc0' if r == 1 else 'ps_fc1'
        if r == 1: return 'ps_c0[%d]' % (stage if cf & 0x10 else 0)
        return 'ps_c1[%d]' % (stage if cf & 0x100 else 0)
    def src(b, alpha_portion, stage, final=False):
        r, ch, m = inp(b, alpha_portion)
        x = const(r, stage, final) if r in (1, 2) else reg(r)
        if r == 0: x = '0.0' if alpha_portion else 'float3(0, 0, 0)'
        else:
            x = '(%s).%s' % (x, {'rgb': 'rgb', 'a': ('a' if alpha_portion else 'aaa'), 'b': 'b'}[ch])
        if r == 0 and alpha_portion is False and ch == 'a': x = 'float3(0, 0, 0)'
        return {0: 'max(%s, 0.0)', 1: '(1.0 - saturate(%s))', 2: '(2.0 * max(%s, 0.0) - 1.0)', 3: '(1.0 - 2.0 * max(%s, 0.0))',
                4: '(max(%s, 0.0) - 0.5)', 5: '(0.5 - max(%s, 0.0))', 6: '%s', 7: '(-%s)'}[m] % x
    # textures
    tex_lines = []
    for i, m in enumerate(modes):
        if m == 0: continue
        if m in (1, 2) and i in cube: m = 3
        if m == 1: tex_lines.append('    float4 T%d = tex2Dproj(t%d, oT%d.xyw);' % (i, i, i)); decl.append(('sampler2D', i))
        elif m == 3: tex_lines.append('    float4 T%d = texCUBE(t%d, oT%d.xyz);' % (i, i, i)); decl.append(('samplerCUBE', i))
        elif m == 4: tex_lines.append('    float4 T%d = saturate(oT%d);' % (i, i)); decl.append((None, i))
        elif m == 2: tex_lines.append('    float4 T%d = tex2Dproj(t%d, oT%d.xyw);   /* 3D texture: as 2D */' % (i, i, i)); decl.append(('sampler2D', i))
        elif m in (15, 16):          # dependent: the colour of the input texture is the coordinate
            src_stage = (d['PSInputTexture'] >> (16 + 4 * (i - 2)) & (1 if i == 2 else 3)) if i >= 2 else i - 1
            tex_lines.append('    float4 T%d = tex2D(t%d, T%d.%s);' % (i, i, src_stage, 'ar' if m == 15 else 'gb')); decl.append(('sampler2D', i))
        elif m == 6 or m == 7:
            src_stage = (d['PSInputTexture'] >> (16 + 4 * (i - 2)) & (1 if i == 2 else 3)) if i >= 2 else i - 1
            tex_lines.append('    float2 du%d = T%d.rg * 2.0 - 1.0;   /* signed (COLORSIGN) */' % (i, src_stage))
            tex_lines.append('    float4 T%d = tex2D(t%d, oT%d.xy + float2(dot(du%d, ps_bumpenv[%d].xz), dot(du%d, ps_bumpenv[%d].yw)));'
                             % (i, i, i, i, i, i, i))
            if m == 7: tex_lines.append('    T%d.rgb *= saturate(T%d.b * ps_bumpenvl[%d].x + ps_bumpenvl[%d].y);' % (i, src_stage, i, i))
            decl.append(('sampler2D', i)); decl.append(('bump', i))
        else:
            tex_lines.append('    float4 T%d = float4(0, 0, 0, 1);   /* texture mode %s not translated */' % (i, TEXMODE[m] if m < len(TEXMODE) else m))
    body += tex_lines
    t0a = 'T0.a' if modes[0] else '0.0'
    body.append('    float4 r0 = float4(0, 0, 0, %s), r1 = float4(0, 0, 0, 0);' % t0a)
    body.append('    float4 v0 = saturate(oD0), v1 = saturate(oD1);')
    body.append('    float4 fogreg = float4(gxm_fogcolor.rgb, oFog);')
    for i in range(n):
        res = []
        for portion, ins, outs in (('rgb', d['PSRGBInputs'][i], d['PSRGBOutputs'][i]), ('a', d['PSAlphaInputs'][i], d['PSAlphaOutputs'][i])):
            al = portion == 'a'
            A, B, C, D = (src(ins >> s & 0xFF, al, i) for s in (24, 16, 8, 0))
            f = out_flags(outs); ab, cd, sm = outs >> 4 & 0xF, outs & 0xF, outs >> 8 & 0xF
            if not (ab or cd or sm): continue
            ty = 'float' if al else 'float3'
            p = 's%d%s' % (i, portion)
            scale = {0: '%s', 1: '(%s - 0.5)', 2: '(%s * 2.0)', 3: '((%s - 0.5) * 2.0)', 4: '(%s * 4.0)', 6: '(%s * 0.5)'}.get(f['shift'], '%s')
            abx = ('dot(%s, %s).xxx' % (A, B)) if (f['ab_dot'] and not al) else '%s * %s' % (A, B)
            cdx = ('dot(%s, %s).xxx' % (C, D)) if (f['cd_dot'] and not al) else '%s * %s' % (C, D)
            body.append('    %s %sab = %s, %scd = %s;' % (ty, p, abx, p, cdx))
            if sm:
                if f['mux']:
                    sel = 'r0.a >= 0.5' if cf & 1 else 'frac(r0.a * 255.0 / 2.0) >= 0.5'
                    body.append('    %s %ssum = (%s) ? %scd : %sab;' % (ty, p, sel, p, p))
                else:
                    body.append('    %s %ssum = %sab + %scd;' % (ty, p, p, p))
            for dst, val, b2a in ((ab, p + 'ab', f['ab_b2a']), (cd, p + 'cd', f['cd_b2a']), (sm, p + 'sum', 0)):
                if dst:
                    res.append((dst, portion, 'clamp(%s, -1.0, 1.0)' % (scale % val)))
                    if b2a and not al: res.append((dst, 'a', 'clamp(%s, -1.0, 1.0)' % (scale % (val + '.b'))))
        for dst, portion, val in res:      # all reads of the stage happen before its writes
            used.add(dst)
            body.append('    %s.%s = %s;' % (reg(dst), portion, val))
    abcd, efg = d['PSFinalCombinerInputsABCD'], d['PSFinalCombinerInputsEFG']
    if abcd or efg:
        fl = efg & 0xFF
        v1 = '(1.0 - v1.rgb)' if fl & 0x40 else 'v1.rgb'
        r0 = '(1.0 - r0.rgb)' if fl & 0x20 else 'r0.rgb'
        s = '%s + %s' % (v1, r0)
        body.append('    float4 v1r0sum = float4(%s, 0);' % ('saturate(%s)' % s if fl & 0x80 else s))
        E, F = (src(efg >> s & 0xFF, False, 0, True) for s in (24, 16))
        body.append('    float4 efprod = float4(%s * %s, 0);' % (E, F))
        A, B, C, D = (src(abcd >> s & 0xFF, False, 0, True) for s in (24, 16, 8, 0))
        G = src(efg >> 8 & 0xFF, True, 0, True)
        body.append('    float4 color = float4(saturate(lerp(%s, %s, %s) + %s), saturate(%s));' % (C, B, A, D, G))
    else:
        body.append('    float4 color = saturate(r0);')
    body.append('    return gxm_finish(color, oFog);')
    head = ['/* %s: generated by tools/xps_decode.py from the D3DPIXELSHADERDEF (docs/shaders/%s.txt) */' % (name, name),
            'uniform float4 ps_c0[8];', 'uniform float4 ps_c1[8];', 'uniform float4 ps_fc0;', 'uniform float4 ps_fc1;']
    for ty, i in decl:
        if ty == 'bump': head += ['uniform float4 ps_bumpenv[4];   /* BUMPENVMAT00 01 10 11 of each stage */',
                                  'uniform float4 ps_bumpenvl[4];  /* BUMPENVLSCALE, BUMPENVLOFFSET */']
        elif ty: head.append('uniform %s t%d;' % (ty, i))
    head = list(dict.fromkeys(head))
    sig = 'float4 main(float4 oD0 : COLOR0, float4 oD1 : COLOR1, float4 oT0 : TEXCOORD0, float4 oT1 : TEXCOORD1, ' \
          'float4 oT2 : TEXCOORD2, float4 oT3 : TEXCOORD3, float oFog : FOG) : COLOR'
    return '\n'.join(head + [sig, '{'] + body + ['}', ''])

if __name__ == '__main__':
    raw = from_image(int(sys.argv[1], 16))
    print(describe(raw, sys.argv[1]))
    if len(sys.argv) > 2 and sys.argv[2] == 'cg': print(to_cg(raw, sys.argv[1]))
