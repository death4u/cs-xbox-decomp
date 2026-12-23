"""agent w31: gl_rsurf.c continued (blended lightmaps, texture chains, water chain, render modes, brush models)"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr
from w22env import qgl, rf, vec, QFAKE
POLYS = SCRATCH + 0x100     # glpoly_t 0x14 each (64)
VERTS = SCRATCH + 0x800     # 7 floats each
SURF = SCRATCH + 0x3000     # msurface_t 0x5C each (16)
TEXI = SCRATCH + 0x3800     # mtexinfo_t
TEX = SCRATCH + 0x3A00      # texture_t 0x50 each (8)
TEXP = SCRATCH + 0x6000     # model->textures
WMODEL = SCRATCH + 0x3E00   # model_t
ENT = SCRATCH + 0x4000      # cl_entity_t
LMAPS = SCRATCH + 0x5000
G_LMPOLYS, G_LMMOD, G_TIME, G_CURENT = 0x6D5960, 0x6E7800, 0x74A290, 0x6E7FA4
CV = lambda a: a + 0xC      # cvar_t.value
def poly(r, u, k, nv, flags, nxt=0, chain=0):
    a = POLYS + 0x14 * k; v = VERTS + 0x1C * 8 * k
    wr(u, a, 'IIiiI', nxt, chain, nv, flags, v)
    for i in range(nv * 7): wr(u, v + 4 * i, 'f', r.choice([rf(r), rf(r, -1, 1), 0.0]))
    return a
BLQGL = ['glDepthMask', 'glBlendFunc', 'glTexEnvf', 'glColor4f', 'glEnable', 'glDisable', 'glTexParameterf', 'glTexSubImage2D',
         'glBegin', 'glEnd', 'glTexCoord2f', 'glVertex3fv', 'glColor3f']
def _blend(r, u):
    s = Stubs(u); qgl(s, u, BLQGL); s.add(0x046900, ['ecx']); s.add(0x050CD0, ['ebx'])
    wr(u, 0x551994, 'i', r.choice([0, 0, 0, 0, 1])); wr(u, CV(0x3772E4), 'f', r.choice([0.0] * 6 + [1.0]))
    wr(u, 0x3775DC, 'i', r.choice([1, 1, 1, 1, 0])); wr(u, 0x3729AC, 'i', r.choice([0x1909, 0x1908, 0x1908, 0x8049, 0x1907]))
    wr(u, CV(0x3775B4), 'f', r.choice([0.0, 0.0, 1.0])); wr(u, CV(0x377578), 'f', r.choice([0.0, 1.0]))
    wr(u, CV(0x377320), 'f', r.choice([0.0, 0.0, 1.0])); wr(u, CV(0x3774C4), 'f', r.choice([0.3, rf(r, 0, 3)]))
    wr(u, G_TIME, 'd', r.choice([0.0, rf(r, 0, 1000)]))
    wr(u, 0x6E7A04, 'i', r.randrange(100, 200)); wr(u, 0x55199C, 'I', LMAPS); wr(u, 0x6E6380, 'i', r.choice([1, 3, 4]))
    u.mem_write(G_LMPOLYS, b'\0' * 512)
    for i in range(128): wr(u, G_LMMOD + 4 * i, 'i', r.choice([0, 0, 1]))
    k = 0
    for pg in r.sample(range(128), r.randrange(0, 4)):
        head = 0
        for j in range(r.randrange(1, 3)):
            if k >= 60: break
            f = r.choice([0, 0, 0x80, 0x10, 0x10])
            nxt = 0
            if f == 0x10 and r.random() < 0.5:
                nxt = poly(r, u, k, r.randrange(0, 4), 0x10); k += 1
            head = poly(r, u, k, r.randrange(0, 5), f, nxt, head); k += 1
        wr(u, G_LMPOLYS + 4 * pg, 'I', head)
    return []
CASES = [dict(orig=0x051000, new='R_BlendLightmaps', args=_blend, out=[(G_LMMOD, 512, 'bytes'), logout(0x60)], n=3000)]
def surf(r, u, i=0):
    a = SURF + 0x5C * i; u.mem_write(a, b'\0' * 0x5C)
    wr(u, a + 8, 'i', r.choice([0, 0, 0, 4, 0x10, 0x80, 0x20, 0x22, 0x90]))
    wr(u, a + 0x1C, 'ii', r.randrange(128), r.randrange(128))
    wr(u, a + 0x24, 'I', poly(r, u, i, r.randrange(4), 0, 0x1111, 0x2222)); wr(u, a + 0x2C, 'I', TEXI)
    wr(u, a + 0x30, 'i', r.choice([5, 6]))
    wr(u, a + 0x38, 'i', r.randrange(64))
    st = [r.choice([0, 1, 5, 63]) for _ in range(4)]; n = r.choice([0, 1, 1, 2, 4])
    for k in range(n, 4): st[k] = 255
    u.mem_write(a + 0x3C, bytes(st))
    wr(u, a + 0x40, '4i', *[r.choice([0, 22, 256, 264]) for _ in range(4)])
    wr(u, a + 0x50, 'i', r.choice([0, 0, 1])); wr(u, a + 0x58, 'I', r.choice([0, 0, SCRATCH + 0x9000]))
    return a
def lightstyles(r, u):
    wr(u, 0x6E7BA0, '256i', *[r.choice([0, 22, 256, 264, 256]) for _ in range(256)])
def texs(r, u):
    for k in range(8):
        a = TEX + 0x50 * k; u.mem_write(a, b'\0' * 0x50); wr(u, a + 0x18, 'i', r.choice([r.randrange(1, 3000), 0x30005]))
    wr(u, TEXI + 0x24, 'I', TEX)
def _rbpts(r, u):
    s = Stubs(u); qgl(s, u, ['glDisable', 'glEnable'])
    s.add(0x046900, ['ecx']); s.add(0x050180, ['s0'], eax=TEX + 0x50 * r.randrange(8)); s.add(0x015BC0, ['eax'])
    s.add(0x057660, ['eax', 's0']); s.add(0x050C10, ['ebx']); s.add(0x050ED0, ['esi']); s.add(0x050E60, ['ecx', 'eax'])
    s.add(0x050D90, ['ebx']); s.add(0x0AC090, ['s0$']); s.add(0x04FD80, ['s0', 'eax', 's1'])
    texs(r, u); lightstyles(r, u); a = surf(r, u)
    u.mem_write(ENT, b'\0' * 0x300); wr(u, ENT + 0x226, 'i', r.choice([0, 0, 1, 4])); wr(u, G_CURENT, 'I', ENT)
    wr(u, 0x6E7FA0, 'i', 5); wr(u, CV(0x37735C), 'f', r.choice([0.0, 1.0, 1.0]))
    wr(u, 0x6E6380, 'i', r.choice([1, 3, 4])); wr(u, 0x55199C, 'I', LMAPS)
    wr(u, 0x43CD60, 'i', r.choice([0, 3, 499, 500])); wr(u, 0x6E8824, 'i', r.randrange(1000))
    for i in range(64): wr(u, G_LMPOLYS + 4 * i, 'I', r.randrange(1 << 32))
    return [a]
RBPOUT = [(G_LMPOLYS, 256, 'bytes'), (G_LMMOD, 256, 'bytes'), (POLYS, 0x14, 'bytes'), (0x43CD60, 4, 'bytes'), (0x43D740, 0x7E0, 'bytes'),
          (0x6E8824, 4, 'bytes'), logout(0x20)]
def _water(r, u):
    s = Stubs(u); qgl(s, u, ['glColor4ub', 'glBindTexture']); s.add(0x015BC0, ['eax']); s.add(0x057660, ['eax', 's0'])
    s.add(QFAKE + 0x800, ['s0', 's1', 's2', 's3', 's4', 's5'], retn=24); wr(u, 0x6A88D8, 'I', r.choice([0, QFAKE + 0x800]))
    texs(r, u)
    n = r.randrange(0, 5); prev = 0
    for i in range(n):
        a = surf(r, u, i); wr(u, a + 0x28, 'I', prev); ti = TEXI + 0x2C * (i + 1); wr(u, a + 0x2C, 'I', ti)
        wr(u, ti + 0x24, 'I', TEX + 0x50 * r.randrange(8)); prev = a
    wr(u, 0x372954, 'f', r.choice([0.0, 0.0, 1.0])); wr(u, 0x741F30, 'i', 77); wr(u, 0x372A20, 'i', r.choice([-1, 2, 4]))
    for i in range(8): wr(u, 0x741F40 + 12 * i, 'iiI', i, 1, 0x1000 + i)
    return [prev]
def _mode(r, u):
    s = Stubs(u); qgl(s, u, ['glColor4f', 'glBlendFunc', 'glEnable', 'glDisable', 'glAlphaFunc', 'glTexEnvi', 'glTexEnvf', 'glDepthMask'])
    u.mem_write(ENT, b'\0' * 0x300); wr(u, ENT + 0x226, 'i', r.choice([0, 1, 2, 3, 4, 5, 6]))
    wr(u, 0x69DFA0, 'f', r.random()); wr(u, CV(0x37753C), 'f', r.random())
    return [ENT]
def _chains(r, u):
    s = Stubs(u); qgl(s, u, ['glDisable']); s.add(0x046970, ['esi']); s.add(0x058970, ['ecx']); s.add(0x051550, ['eax'])
    s.add(0x0513C0, ['s0']); s.add(0x1045B0, ['s0'], retn=4)
    texs(r, u); nt = r.randrange(0, 8)
    for k in range(nt):
        wr(u, TEXP + 4 * k, 'I', r.choice([TEX + 0x50 * k] * 4 + [0]))
        head = 0
        for j in range(r.choice([0, 1, 2])):
            i = k * 2 + j; a = SURF + 0x5C * i; u.mem_write(a, b'\0' * 0x5C)
            wr(u, a + 4, 'I', 0x700 + i); wr(u, a + 8, 'i', r.choice([0, 0x10])); wr(u, a + 0x28, 'I', head); head = a
        wr(u, TEX + 0x50 * k + 0x1C, 'I', head)
    if r.random() < 0.3:   # many textures: S_ExtraUpdate every 100
        a = SURF + 0x5C * 15; u.mem_write(a, b'\0' * 0x5C)
        for k in range(nt, nt + 210):
            t = SCRATCH + 0x10000 + 0x50 * k; u.mem_write(t, b'\0' * 0x50); wr(u, t + 0x1C, 'I', a); wr(u, TEXP + 4 * k, 'I', t)
        nt += 210
    u.mem_write(WMODEL, b'\0' * 0x188); wr(u, WMODEL + 0x170, 'iI', nt, TEXP); wr(u, 0x778A68, 'I', WMODEL)
    wr(u, 0x551890, 'I', ENT); wr(u, 0x3775DC, 'i', r.choice([0, 1])); wr(u, 0x377630, 'i', r.choice([0, 1])); wr(u, 0x377790, 'i', 0x835E)
    wr(u, 0x5519A0, 'II', r.choice([0, 0x1234]), r.choice([0, 0x5678]))
    wr(u, 0x6E77E4, 'i', r.randrange(-1, 8)); wr(u, 0x6E877C, 'i', r.randrange(-1, 8))
    wr(u, CV(0x377334), 'f', r.choice([1.0, 0.5])); wr(u, CV(0x377348), 'f', r.choice([1.0, 0.5]))
    wr(u, 0x6E7FA8, 'i', r.choice([0, 1])); wr(u, 0x6E7AB0, 'I', 0)
    return []
CASES += [
    dict(orig=0x0513C0, new='R_RenderBrushPolyTexSort', args=_rbpts, out=RBPOUT, n=3000),
    dict(orig=0x051550, new='R_DrawWaterChain', args=_water, orig_regs={'eax': 0}, out=[(0x372A24, 4, 'bytes'), (0x372A20, 4, 'bytes'), logout(0x30)], n=1000),
    dict(orig=0x051780, new='R_SetRenderMode', args=_mode, orig_regs={'eax': 0}, out=[logout(0x10)], n=300),
    dict(orig=0x051630, new='DrawTextureChains', args=_chains, out=[(0x6E7FA4, 4, 'bytes'), (0x5519A0, 8, 'bytes'), (0x377630, 4, 'bytes'),
         (TEX, 0x50 * 8, 'bytes'), (0x6E7FA8, 4, 'bytes'), (0x6E7AB0, 4, 'bytes'), logout(0x40)], n=2000),
]
PLANES = SCRATCH + 0x7000
def _brush(r, u):
    s = Stubs(u)
    qgl(s, u, ['glColor3f', 'glPushMatrix', 'glPopMatrix', 'glTexEnvf', 'glDisable', 'glDepthFunc', 'glDepthMask', 'glAlphaFunc'])
    s.add(0x04B870, ['s0*12', 's1', 's2']); s.add(0x04C350, ['eax', 'ecx']); s.add(0x051780, ['eax'])
    s.add(0x196240, ['s0'], eax=r.choice([0, 1, 1, 2])); s.add(0x0513C0, ['s0']); s.add(0x050420, ['s0', 'eax'])
    s.add(0x054E60, ['s0']); s.add(0x051000); s.add(0x014430)
    u.mem_write(ENT, b'\0' * 0x750)
    vec(u, ENT + 0x6C0, *[rf(r, -500, 500) for _ in range(3)])
    vec(u, ENT + 0x6CC, *[r.choice([0.0, 0.0, rf(r, -180, 180)]) for _ in range(3)])
    wr(u, ENT + 0x226, 'i', r.choice([0, 0, 1, 2, 4, 5])); wr(u, ENT + 0x70C, 'I', WMODEL)
    u.mem_write(WMODEL, b'\0' * 0x188)
    vec(u, WMODEL + 0x54, *[rf(r, -200, 0) for _ in range(3)]); vec(u, WMODEL + 0x60, *[rf(r, 0, 200) for _ in range(3)])
    wr(u, WMODEL + 0x6C, 'f', rf(r, 0, 300))
    ns = r.randrange(0, 12); wr(u, WMODEL + 0x70, 'ii', r.choice([0, 1, 2]), ns)
    wr(u, WMODEL + 0xA4, 'I', 0x100000); wr(u, WMODEL + 0xD8, 'i', r.randrange(10)); wr(u, WMODEL + 0xB4, 'I', SURF)
    for i in range(16):
        a = SURF + 0x5C * i; u.mem_write(a, b'\0' * 0x5C); p = PLANES + 0x14 * i
        wr(u, a + 4, 'I', p); wr(u, a + 8, 'i', r.choice([0, 2, 0x10, 0x12, 0x80, 4, 0x20]))
        t = r.randrange(4); n = [0.0] * 3
        if t < 3: n[t] = r.choice([1.0, -1.0])
        else: n = [r.uniform(-1, 1) for _ in range(3)]
        wr(u, p, '4f4B', *n, rf(r, -300, 300), min(t, 3), 0, 0, 0)
    for i in range(4):   # frustum: mostly passing planes
        n = [r.uniform(-1, 1) for _ in range(3)]
        wr(u, 0x6E8840 + 0x14 * i, '4f4B', *n, r.choice([-5000.0, -5000.0, -5000.0, rf(r, -300, 300)]), 3, r.randrange(8), 0, 0)
    vec(u, 0x6E7A90, *[rf(r, -800, 800) for _ in range(3)])
    wr(u, CV(0x377460), 'f', r.choice([0.0, 0.0, 1.0])); wr(u, G_TIME, 'd', 100.0)
    for i in range(32):
        a = 0x780DE0 + 0x28 * i
        wr(u, a, '4f', *[rf(r, -500, 500) for _ in range(3)], r.choice([0.0, 100.0, 300.0]))
        wr(u, a + 0x14, 'f', r.choice([50.0, 100.0, 200.0]))
    wr(u, CV(0x3771F4), 'f', r.choice([0.0, 1.0])); wr(u, 0x3775DC, 'i', r.choice([0, 1]))
    wr(u, CV(0x377564), 'f', r.choice([0.0, 1.0])); wr(u, CV(0x377514), 'f', r.choice([0.0, 1.0]))
    wr(u, CV(0x377748), 'f', r.choice([0.0, 1.0])); wr(u, 0x6CE1F8, 'f', r.choice([0.0, 0.5, 0.6]))
    for i in range(128): wr(u, G_LMPOLYS + 4 * i, 'I', 0xDEAD)
    return [ENT]
CASES += [dict(orig=0x051900, new='R_DrawBrushModel', args=_brush, out=[(G_LMPOLYS, 512, 'bytes'), (0x6E8000, 12, 'bytes'),
          (0x6E7FA4, 4, 'bytes'), (0x372A24, 4, 'bytes'), (0x780DE0, 0x500, 'bytes'), logout(0x50)], n=3000)]
