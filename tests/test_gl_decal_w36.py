"""agent w36: decal clipping and drawing (gl_rsurf.c: R_DecalVertsClip and helpers, R_DecalPoly, R_DecalMPoly, R_DrawDecals)"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i
from w22env import rf, vec
CV, CV2, POOL, CACHE = 0x43A910, 0x43D3C0, 0x43AC90, 0x6CE540
V = SCRATCH + 0x100; V2 = SCRATCH + 0x400; OUT = SCRATCH + 0x800
SURF = SCRATCH + 0x1000; TEXI = SCRATCH + 0x1100; PTEX = SCRATCH + 0x1200; DTEX = SCRATCH + 0x1300; POLY = SCRATCH + 0x1400
PV = SCRATCH + 0x1500; CNT = SCRATCH + 0x1F00
def st(r): return r.choice([0.0, 1.0, r.uniform(-0.5, 1.5), r.uniform(0, 1), r.uniform(-3, 3)])
def verts(r, u, a, n):
    for i in range(n): wr(u, a + 0x1C * i, '7f', rf(r, -500, 500), rf(r, -500, 500), rf(r, -500, 500), st(r), st(r), r.random(), r.random())
def _inside(r, u):
    verts(r, u, V, 1); return [V, r.choice([0, 1, 2, 3, 4, -1])]
def _isect(r, u):
    verts(r, u, V, 2); return [V, V + 0x1C, r.randrange(4), OUT]
def _clip(r, u):
    n = r.randrange(0, 12); verts(r, u, V, n); u.mem_write(OUT, b'\xCC' * 0x1C * 32)
    return [r.randrange(4), V, n, OUT]
def surf(r, u):
    wr(u, SURF + 0x14, 'hh', r.randrange(-200, 200), r.randrange(-200, 200)); wr(u, SURF + 0x1C, 'ii', r.randrange(0, 128), r.randrange(0, 128))
    wr(u, SURF + 0x2C, 'I', TEXI); wr(u, SURF + 0x24, 'I', POLY)
    wr(u, TEXI, '8f', *[r.choice([0.0, 1.0, -1.0, r.uniform(-1, 1)]) for _ in range(3)], rf(r, -100, 100), *[r.choice([0.0, 1.0, -1.0, r.uniform(-1, 1)]) for _ in range(3)], rf(r, -100, 100))
    wr(u, TEXI + 0x24, 'I', PTEX); wr(u, PTEX + 0x10, 'II', r.choice([16, 64, 128, 256]), r.choice([16, 64, 128]))
def _light(r, u):
    n = r.randrange(0, 10); verts(r, u, V, n); surf(r, u); return [V, SURF, n]
def decal(r, u, d):
    wr(u, d, 'II3fhhh', 0, SURF, r.choice([0.0, r.random(), 0.25]), r.choice([0.0, r.random(), 0.5]), r.choice([1.0, 1.0, 0.5, 2.0]), 1,
       r.choice([0, 0x20, 0x28, 0x30, 0x38, 0x08, 0x10, 0x60]), 0)
def polysquare(r, u, n):
    # a surface polygon whose s t (texture fractions) are often exactly the decal square
    sw, th = struct.unpack('<II', u.mem_read(PTEX + 0x10, 8))
    dw, dh = struct.unpack('<II', u.mem_read(DTEX + 0x10, 8))
    if r.random() < 0.5 and n == 4:
        dx, dy = struct.unpack('<2f', u.mem_read(SCRATCH + 0x1D08, 8)); sc = struct.unpack('<f', u.mem_read(SCRATCH + 0x1D10, 4))[0]
        ss = dw / (sw * sc); ts = dh / (th * sc)
        c = [(0, 0), (1, 0), (1, 1), (0, 1)]
        for i, (a, b) in enumerate(c):
            wr(u, PV + 0x1C * i, '7f', rf(r, -500, 500), rf(r, -500, 500), rf(r, -500, 500), dx + a * ss, dy + b * ts, 0.0, 0.0)
    else:
        for i in range(n): wr(u, PV + 0x1C * i, '7f', rf(r, -500, 500), rf(r, -500, 500), rf(r, -500, 500), r.uniform(-0.5, 1.5), r.uniform(-0.5, 1.5), 0.0, 0.0)
def _vclip(r, u):
    surf(r, u); wr(u, DTEX + 0x10, 'II', r.choice([16, 32, 64]), r.choice([16, 32, 64]))
    d = SCRATCH + 0x1D00; decal(r, u, d)
    n = r.choice([3, 4, 4, 4, 5, 8]); wr(u, POLY, 'IIiiI', 0, 0, n, 0, PV); polysquare(r, u, n)
    u.mem_write(OUT, b'\xCC' * 0x1C * 32)
    return [r.choice([0, OUT, OUT]), d, SURF, DTEX, CNT]
VOUT = [(CV, 0x1C * 32, 'f32'), (CV2, 0x1C * 32, 'f32'), (OUT, 0x1C * 32, 'f32'), (CNT, 4, 'bytes'), (SCRATCH + 0x1D16, 2, 'bytes')]
def _noclip(r, u):
    surf(r, u); wr(u, DTEX + 0x10, 'II', r.choice([16, 32, 64]), r.choice([16, 32, 64]))
    i = r.randrange(300); d = POOL + 0x1C * i
    decal(r, u, SCRATCH + 0x1D00); u.mem_write(d, bytes(u.mem_read(SCRATCH + 0x1D00, 0x1C)))
    wr(u, SCRATCH + 0x1D08, '2f', *struct.unpack('<2f', u.mem_read(d + 8, 8)))
    n = r.choice([3, 4, 4, 4, 5]); wr(u, POLY, 'IIiiI', 0, 0, n, 0, PV); polysquare(r, u, n)
    wr(u, CACHE + 0x74 * (i & 0xFF), 'i', r.choice([i, i + 256, -1, i]))
    return [d, SURF, DTEX, r.choice([0, 1])]
CASES = [
    dict(orig=0x054270, new='R_DecalClipInside', args=_inside, orig_regs={'eax': 0, 'ecx': 1}, ret='eax', n=500),
    dict(orig=0x0542D0, new='R_DecalClipIntersect', args=_isect, orig_regs={'eax': 0, 'edx': 1, 'esi': 2, 'ecx': 3}, out=[(OUT, 0x1C, 'f32')], n=1000),
    dict(orig=0x054380, new='R_DecalClipEdge', args=_clip, orig_regs={'edx': 1, 'eax': 2, 'ecx': 3}, ret='eax', out=[(OUT, 0x1C * 32, 'f32')], n=2000),
    dict(orig=0x054500, new='R_DecalVertsLight', args=_light, orig_regs={'ecx': 1, 'edx': 2}, out=[(V, 0x1C * 10, 'f32')], n=1000),
    dict(orig=0x054800, new='R_DecalVertsClip', args=_vclip, orig_regs={'edi': 1, 'edx': 2, 'ecx': 3}, ret='eax', out=VOUT, n=2000),
    dict(orig=0x054BA0, new='R_DecalVertsNoclip', args=_noclip, orig_regs={'ecx': 0, 'ebx': 1}, ret='eax',
         out=[(CV, 0x1C * 32, 'f32'), (CV2, 0x1C * 32, 'f32'), (CACHE, 0x74 * 256, 'f32'), (POOL, 0x1C * 300, 'bytes')], n=1000),
]
from w22env import qgl
MTEX = SCRATCH + 0xA7000; SEL = SCRATCH + 0xA7010; DEV = SCRATCH + 0x6000
DQGL = ['glTexEnvf', 'glBegin', 'glEnd', 'glTexCoord2f', 'glVertex3fv', 'glEnable', 'glDisable', 'glAlphaFunc', 'glBlendFunc', 'glDepthMask']
def gl(r, u, s):
    qgl(s, u, DQGL); s.add(0x046900, ['ecx']); s.add(0x046970, ['esi']); s.add(0x304F70, ['eax'])
    s.add(MTEX, ['s0', 's1', 's2'], retn=12); wr(u, 0x6A8B30, 'I', MTEX); s.add(SEL, ['s0'], retn=4); wr(u, 0x5519AC, 'I', SEL)
    s.add(0x3042E0, ['ecx', 'edx'])
    wr(u, 0x316FE8, 'I', DEV); wr(u, 0x378878, 'i', 5)
    wr(u, 0x377630, 'i', r.choice([0, 1])); wr(u, 0x37778C, 'i', r.choice([1, 1, 1, 0])); wr(u, 0x377790, 'ii', 0x835E, 0x835F)
    wr(u, 0x3729B8, 'i', r.choice([0x835E, 0x835F])); wr(u, 0x372A24, 'i', r.randrange(50)); wr(u, 0x372A28, 'ii', 7, 9)
    wr(u, 0x6E7A04, 'i', r.randrange(100, 200))
    # XGL_GetTexCoordScale's tables: the active texture's slot, its description (linear: its size)
    wr(u, 0x45281C, 'i', 1); wr(u, 0x452810, 'i', 2); wr(u, 0x452E24 + 0x2C * 2, 'I', DEV + 0x100)
    wr(u, DEV + 0x110, 'i', r.choice([0, 1])); wr(u, 0x452E00 + 0x2C * 2, 'II', r.choice([128, 256, 0x80000000]), r.choice([64, 128]))
def _poly(r, u):
    s = Stubs(u); gl(r, u, s); n = r.randrange(0, 9); verts(r, u, V, n); wr(u, DTEX + 0x18, 'i', r.randrange(1000))
    return [V, DTEX, n]
def _mpoly(r, u):
    s = Stubs(u); gl(r, u, s); n = r.randrange(0, 9); verts(r, u, V, n); wr(u, DTEX + 0x18, 'i', r.randrange(1000))
    wr(u, SURF + 0x38, 'i', r.randrange(64)); return [V, DTEX, SURF, n]
GOUT = [(0x377630, 4, 'bytes'), (0x378878, 4, 'bytes'), (0x3729B8, 4, 'bytes'), (0x372A24, 12, 'bytes'), (DEV + 0x920, 0x10, 'bytes'), logout(0x60)]
CASES += [
    dict(orig=0x054C20, new='R_DecalPoly', args=_poly, orig_regs={'edx': 0, 'ecx': 2}, out=GOUT, n=300),
    dict(orig=0x054C80, new='R_DecalMPoly', args=_mpoly, orig_regs={'ecx': 0}, out=GOUT, n=600),
]
SURFS = SCRATCH + 0x20000; POLYS = SCRATCH + 0x21000; PVS = SCRATCH + 0x22000; TEXIS = SCRATCH + 0x24000
DTEXS = [SCRATCH + 0x25000 + 0x40 * i for i in range(4)]
def texfn(uc, regs, esp): return DTEXS[(regs['ecx'] & 0xFFFF) % 4]
def _draw(r, u):
    s = Stubs(u); gl(r, u, s); s.add(0x0431C0, ['ecx'], fn=texfn); s.add(0x200487, [])
    for i in range(300):
        a = POOL + 0x1C * i; u.mem_write(a, b'\0' * 0x1C)
    for k, d in enumerate(DTEXS): wr(u, d + 0x10, 'III', r.choice([16, 32, 64]), r.choice([16, 32, 64]), 100 + k)
    ns = r.choice([0, 1, 3, 6]); wr(u, 0x43CD60, 'i', ns)
    for i in range(256): wr(u, CACHE + 0x74 * i, 'i', -1)
    di = 0
    for k in range(6):
        sf = SURFS + 0x5C * k; ti = TEXIS + 0x2C * k; pt = TEXIS + 0x400 + 0x48 * k; pl = POLYS + 0x20 * k; pv = PVS + 0x200 * k
        wr(u, 0x43D740 + 4 * k, 'I', sf)
        wr(u, sf + 0x14, 'hh', r.randrange(-200, 200), r.randrange(-200, 200)); wr(u, sf + 0x1C, 'ii', r.randrange(128), r.randrange(128))
        wr(u, sf + 0x24, 'I', pl); wr(u, sf + 0x2C, 'I', ti); wr(u, sf + 0x38, 'i', r.randrange(64))
        wr(u, ti, '8f', 1.0, 0.0, 0.0, rf(r, -50, 50), 0.0, 1.0, 0.0, rf(r, -50, 50)); wr(u, ti + 0x24, 'I', pt)
        wr(u, pt + 0x10, 'II', r.choice([64, 128]), r.choice([64, 128]))
        n = r.choice([3, 4, 4, 6]); wr(u, pl, 'IIiiI', 0, 0, n, 0, pv)
        for j in range(n): wr(u, pv + 0x1C * j, '7f', rf(r, -500, 500), rf(r, -500, 500), rf(r, -500, 500), r.uniform(-0.5, 1.5), r.uniform(-0.5, 1.5), 0.0, 0.0)
        head = 0
        for j in range(r.choice([0, 1, 2, 4])):
            d = POOL + 0x1C * di; di += 7
            wr(u, d, 'II3fhhh', head, sf, r.uniform(-0.3, 0.8), r.uniform(-0.3, 0.8), r.choice([1.0, 0.5, 2.0]), r.randrange(8),
               r.choice([0, 0x20, 0x40, 0x60, 0x28]), 0); head = d
        wr(u, sf + 0x58, 'I', head)
    wr(u, 0x4529B0, '3i', *[r.choice([0, 1]) for _ in range(3)]); wr(u, 0x551E80, 'I', r.choice([0, 0xFFFFFFFF, 0x20000]))
    return [r.choice([0, 1])]
CASES += [dict(orig=0x054E60, new='R_DrawDecals', args=_draw,
               out=GOUT + [(0x43CD60, 4, 'bytes'), (POOL, 0x1C * 300, 'bytes'), (CACHE, 0x74 * 256, 'bytes'), (0x4529A0, 0x14, 'bytes'),
                           (0x551E80, 4, 'bytes'), (0x31712C, 0x14, 'bytes'), logout(0x200)], n=1000)]
