"""agent w28: gl_rsurf.c (texture animation, multitexture switches, polygon emitters, R_RenderBrushPoly)"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, sym
from w22env import qgl, rf, vec, QFAKE
SURF = SCRATCH + 0x100      # msurface_t
TEXI = SCRATCH + 0x200      # mtexinfo_t
TEX = SCRATCH + 0x300       # texture_t x 6, 0x50 apart
POLY = SCRATCH + 0x600      # glpoly_t
VERTS = SCRATCH + 0x700     # 7 floats each
ENT = SCRATCH + 0x1000      # cl_entity_t
DEV = SCRATCH + 0x2000      # D3D device
LMAPS = SCRATCH + 0x4000    # lightmap pages (fake address only)
G_CURENT, G_TIME, G_RTABLE, G_REALTIME = 0x6E7FA4, 0x74A290, 0x43CD80, 0x6CE040
MTEX = QFAKE + 0xF00
def tex(r, u, n=6):
    for k in range(n):
        a = TEX + 0x50 * k; u.mem_write(a, b'\0' * 0x50)
        u.mem_write(a, r.choice([b'+0abc', b'-0abc', b'water', b'-1x', b'+a'])[:5])
        wr(u, a + 0x10, 'II', r.choice([16, 64, 128, 256, 0x80000010]), r.choice([16, 32, 64, 0x80000020]))
        wr(u, a + 0x18, 'i', r.randrange(1, 3000))
        tot = r.choice([0, 0, 2, 4, 10, 3])
        mn = r.randrange(0, max(tot, 1)); wr(u, a + 0x20, 'iii', tot, mn, mn + 1)
    for k in range(n):   # a cycle covering 0..tot-1 when the chain is built from 'tot' members
        a = TEX + 0x50 * k
        wr(u, a + 0x2C, 'I', TEX + 0x50 * ((k + 1) % n))
        wr(u, a + 0x30, 'I', r.choice([0, TEX + 0x50 * r.randrange(n)]))
    # make every member's [min, max) a partition 0..n-1 with total n for safety (no broken cycles)
    for k in range(n):
        a = TEX + 0x50 * k
        tot = struct.unpack('<i', u.mem_read(a + 0x20, 4))[0]
        wr(u, a + 0x20, 'iii', n if tot else 0, k, k + 1)
def surf(r, u, nv=None):
    u.mem_write(SURF, b'\0' * 0x5C)
    wr(u, SURF + 8, 'i', r.choice([0, 0, 0x20, 0x10, 0x4, 0x80, 0x30]))
    wr(u, SURF + 0x14, 'hh', r.randrange(-2000, 2000), r.randrange(-2000, 2000))
    wr(u, SURF + 0x24, 'I', POLY); wr(u, SURF + 0x2C, 'I', TEXI); wr(u, TEXI + 0x24, 'I', TEX + 0x50 * r.randrange(6))
    wr(u, SURF + 0x38, 'i', r.randrange(64)); wr(u, SURF + 0x58, 'I', r.choice([0, 0, SCRATCH + 0x5000]))
    n = r.randrange(0, 9) if nv is None else nv
    wr(u, POLY, 'IIiiI', 0, 0, n, 0, VERTS)
    for i in range(n * 7): wr(u, VERTS + 4 * i, 'f', r.choice([rf(r), rf(r, -1, 1), 0.0]))
def ent(r, u):
    u.mem_write(ENT, bytes(r.randrange(256) for _ in range(0x74C)))
    wr(u, ENT + 0x21E, 'f', r.choice([0.0, 0.0, 1.0, -0.0]))
    wr(u, ENT + 0x226, 'i', r.choice([0, 0, 0, 1, 2, 4, 4, 5]))
    if r.random() < 0.3: wr(u, ENT + 0x25A, 'B', 0)
    wr(u, G_CURENT, 'I', ENT)
def common(r, u):
    tex(r, u); surf(r, u); ent(r, u)
    wr(u, G_TIME, 'd', r.choice([0.0, rf(r, 0, 1000), 12345.678]))
    wr(u, G_REALTIME, 'd', rf(r, 0, 1000))
    if r.random() < 0.8: wr(u, G_RTABLE, '400i', *[r.randrange(0x8000) for _ in range(400)])
def _anim(r, u):
    s = Stubs(u); s.add(0x0AC090, ['s0$']); common(r, u)
    if r.random() < 0.1: wr(u, G_CURENT, 'I', 0)
    return [SURF]
POLYQGL = ['glBegin', 'glEnd', 'glTexCoord2f', 'glVertex3fv', 'glColor4f', 'glColor3f', 'glEnable', 'glDisable']
def _poly(r, u):
    s = Stubs(u); qgl(s, u, POLYQGL); common(r, u)
    wr(u, 0x3775D4, 'f', r.choice([0.0, 1.0, 2.0])); wr(u, 0x69DFA0, 'f', r.random())
    return [POLY]
def _scroll(r, u):
    a = _poly(r, u); return [SURF, ENT]
def _mt(r, u):
    s = Stubs(u); qgl(s, u, ['glEnable', 'glDisable']); s.add(0x046970, ['esi'])
    wr(u, 0x377630, 'i', r.choice([0, 1])); wr(u, 0x37778C, 'i', r.choice([0, 1])); wr(u, 0x377790, 'ii', 0x835E, 0x835F)
    return []
def _ps(r, u):
    s = Stubs(u); s.add(0x304F70, ['eax', 'eax*12'])
    wr(u, 0x316FE8, 'I', DEV); wr(u, 0x378878, 'i', 5)
    return [r.choice([0, 1, 7])]
MTOUT = [(0x377630, 4, 'bytes'), logout(8)]
POUT = [logout(0x40)]
CASES = [
    dict(orig=0x050180, new='R_TextureAnimation', args=_anim, ret='eax', out=[(G_RTABLE, 1600, 'bytes'), logout(4)], n=2000),
    dict(orig=0x050370, new='GL_DisableMultitexture', args=_mt, out=MTOUT, n=100),
    dict(orig=0x0503A0, new='GL_EnableMultitexture', args=_mt, out=MTOUT, n=100),
    dict(orig=0x0503D0, new='R_SetBrushPixelShader', args=_ps, orig_regs={'eax': 0}, out=[(DEV + 0x920, 0x10, 'bytes'), (0x378878, 4, 'bytes'), logout(2)], n=50),
    dict(orig=0x050C10, new='DrawGLWaterPoly', args=_poly, orig_regs={'ebx': 0}, out=POUT, n=500),
    dict(orig=0x050CD0, new='DrawGLWaterPolyLightmap', args=_poly, orig_regs={'ebx': 0}, out=POUT, n=500),
    dict(orig=0x050D90, new='DrawGLPoly', args=_poly, orig_regs={'ebx': 0}, out=POUT, n=300),
    dict(orig=0x050E60, new='DrawGLPolyScroll', args=_scroll, orig_regs={'ecx': 0, 'eax': 1}, out=POUT, n=1000),
    dict(orig=0x050ED0, new='DrawGLSolidPoly', args=_poly, orig_regs={'esi': 0}, out=POUT, n=500),
]
RBP_QGL = POLYQGL + ['glBlendFunc', 'glAlphaFunc', 'glTexEnvf', 'glTexSubImage2D']
def scale(r):
    w, h = r.choice([(1, 1), (128, 128), (256, 64)])
    def f(uc, regs, esp):
        uc.mem_write(regs['edx'], struct.pack('<i', w)); uc.mem_write(regs['ecx'], struct.pack('<i', h))
    return f
def _rbp(r, u):
    s = Stubs(u); qgl(s, u, RBP_QGL); common(r, u)
    s.add(0x046900, ['ecx']); s.add(0x046970, ['esi']); s.add(0x304F70, ['eax']); s.add(0x072F30, [], fn=scale(r))
    s.add(0x06ECA0, ['esi', 'edi']); s.add(0x015BC0, ['eax']); s.add(0x057660, ['eax', 's0']); s.add(0x054E60, ['s0'])
    s.add(0x014750, ['s0'], eax=r.choice([0, 0, 1, 0x1234])); s.add(0x014340, ['s0', 's1']); s.add(0x0AC090, ['s0$'])
    s.add(MTEX, ['s0', 's1', 's2'], retn=12); wr(u, 0x6A8B30, 'I', MTEX)
    wr(u, 0x316FE8, 'I', DEV); wr(u, 0x378878, 'i', 5)
    wr(u, 0x377630, 'i', r.choice([0, 1])); wr(u, 0x37778C, 'i', r.choice([1, 1, 1, 0])); wr(u, 0x377790, 'ii', 0x835E, 0x835F)
    wr(u, 0x551998, 'i', r.choice([0, 0, 1])); wr(u, 0x551994, 'i', r.choice([0, 0, 1])); wr(u, 0x741F24, 'i', 999)
    wr(u, 0x6E7A04, 'i', r.randrange(100, 200)); wr(u, 0x55199C, 'I', LMAPS); wr(u, 0x6E6380, 'i', r.choice([1, 3, 4]))
    wr(u, 0x3729AC, 'i', r.choice([0x1908, 0x1909]))
    for i in range(64): wr(u, 0x6E7800 + 4 * i, 'i', r.choice([0, 0, 1])); wr(u, 0x6E5B80 + 16 * i, '4i', *[r.randrange(128) for _ in range(4)])
    wr(u, 0x3775DC, 'i', r.choice([0, 0, 1])); wr(u, 0x43CD60, 'i', r.choice([0, 3, 499, 500]))
    skip = r.random() < 0.2; wr(u, 0x5519B0, 'i', int(skip))
    wr(u, 0x3775D4, 'f', 0.0 if skip else r.choice([0.0, 0.0, 1.0, 2.0]))
    if skip: wr(u, ENT + 0x226, 'i', r.choice([1, 2, 4, 5]))   # (the original reads an uninitialised polygon pointer when rendermode 0 skips)
    return [SURF, r.randrange(3)]
CASES += [dict(orig=0x050420, new='R_RenderBrushPoly', args=_rbp, orig_regs={'eax': 1},
               out=[(0x377630, 4, 'bytes'), (0x378878, 4, 'bytes'), (0x6E7800, 256, 'bytes'), (0x6E5B80, 1024, 'bytes'), (0x43CD60, 4, 'bytes'),
                    (0x43D740, 0x7E0, 'bytes'), (DEV + 0x920, 0x10, 'bytes'), logout(0x60)], n=3000)]
