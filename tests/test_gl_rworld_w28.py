"""agent w28: the world's BSP walk and R_DrawWorld (gl_rsurf.c)"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr
from w22env import qgl, rf, vec, world, WORLD, NODES, LEAFS, SURFS, TEXI, PLANES
MARK = SCRATCH + 0x50000     # marksurface pointers
TEXS = SCRATCH + 0x52000     # texture_t x 8 (0x50 apart)
TEXP = SCRATCH + 0x52400     # model->textures[]
VIS = SCRATCH + 0x53000
FUNC = SCRATCH + 0xA7000
G_VISFRAME, G_FRAME, G_TEXSORT = 0x6E7AEC, 0x6E7FA0, 0x3775DC
def bsp(r, u, depth=None):
    depth = depth or r.choice([1, 2, 3, 4, 5])
    world(r, u, depth=depth, nsurf=40)
    nn = (1 << depth) - 1; nl = 1 << depth
    vf = r.randrange(1, 1000); fr = r.randrange(1, 1000)
    wr(u, G_VISFRAME, 'i', vf); wr(u, G_FRAME, 'i', fr)
    for i in range(nn):   # parents, visframes, bounds
        a = NODES + 0x34 * i
        wr(u, a + 4, 'i', r.choice([vf, vf, vf, vf - 1]))
        wr(u, a + 0x20, 'I', NODES + 0x34 * ((i - 1) // 2) if i else 0)
        for k in (2 * i + 1, 2 * i + 2):
            if k >= nn: wr(u, LEAFS + 0x3C * (k - nn) + 0x20, 'I', a)
    for i in range(nl):
        a = LEAFS + 0x3C * i
        wr(u, a + 4, 'i', r.choice([vf, vf, vf - 1]))
        n = r.randrange(0, 5); wr(u, a + 0x2C, 'Ii', MARK + 0x20 * i, n)
        for k in range(n): wr(u, MARK + 0x20 * i + 4 * k, 'I', SURFS + 0x5C * r.randrange(40))
        wr(u, a + 0x28, 'I', r.choice([0, 0, SCRATCH + 0x60000 + i]))
    for i in range(40):
        a = SURFS + 0x5C * i
        wr(u, a, 'i', r.choice([fr, fr, fr - 1]))
        wr(u, a + 8, 'i', r.choice([0, 0, 2, 2, 0x80, 0x82, 4, 0x10, 0x12, 0x14]))
        wr(u, a + 0x28, 'I', 0x77777777)
    for k in range(8):
        u.mem_write(TEXS + 0x50 * k, b'\0' * 0x50); wr(u, TEXS + 0x50 * k + 0x1C, 'I', r.choice([0, 0x5555]))
        wr(u, TEXP + 4 * k, 'I', TEXS + 0x50 * k)
    for i in range(16): wr(u, TEXI + 0x2C * i + 0x24, 'I', TEXS + 0x50 * (i % 8))
    wr(u, WORLD + 0x170, 'iI', 8, TEXP)
    vec(u, 0x6E8000, *[rf(r, -600, 600) for _ in range(3)])
    if r.random() < 0.2:   # the view on a plane
        p = PLANES + 0x14 * r.randrange(nn); n = struct.unpack('<4f', u.mem_read(p, 16))
        vec(u, 0x6E8000, n[0] * n[3], n[1] * n[3], n[2] * n[3])
    return nn, nl
def _walk(r, u):
    s = Stubs(u); s.add(FUNC, ['s0']); bsp(r, u); wr(u, 0x6E7A00, 'I', FUNC)
    return [NODES]
def cullfn(r):
    def f(uc, regs, esp): return 1 if r.random() < 0.15 else 0
    return f
def _rwn(r, u):
    s = Stubs(u); s.add(0x04C320, ['edi', 'ebx'], fn=cullfn(r)); s.add(0x04B4D0, ['eax']); s.add(0x050420, ['s0', 'eax'])
    bsp(r, u)
    wr(u, G_TEXSORT, 'i', r.choice([0, 1])); wr(u, 0x6E7FA8, 'i', r.choice([0, 1])); wr(u, 0x6E877C, 'i', r.randrange(8))
    wr(u, 0x5519A0, 'II', 0x1111, 0x2222); wr(u, 0x3771EC, 'f', r.choice([0.0, 1.0])); wr(u, 0x5519B0, 'i', 7)
    return [NODES]
RWNOUT = [(SURFS, 0x5C * 40, 'bytes'), (TEXS, 0x50 * 8, 'bytes'), (0x5519A0, 8, 'bytes'), (0x5519B0, 4, 'bytes'), logout(0x60)]
def pvsfn(r):
    def f(uc, regs, esp):
        uc.mem_write(VIS, bytes(r.choice([0, 0xFF, r.randrange(256)]) for _ in range(8))); return VIS
    return f
def _mark(r, u):
    s = Stubs(u); s.add(0x03CF30, ['eax', 'edx'], fn=pvsfn(r))
    nn, nl = bsp(r, u)
    wr(u, 0x778A68 + 0, 'I', WORLD); wr(u, WORLD + 0x88, 'iI', nl - 1, LEAFS)   # leafs[0] is the solid leaf
    vl = LEAFS + 0x3C * r.randrange(nl); wr(u, 0x6E7FEC, 'II', vl, r.choice([vl, 0, LEAFS]))
    wr(u, 0x377370 + 0xC, 'f', r.choice([0.0, 0.0, 1.0])); wr(u, 0x6E7FA8, 'i', r.choice([0, 0, 0, 1]))
    return []
MARKOUT = [(NODES, 0x34 * 31, 'bytes'), (LEAFS, 0x3C * 32, 'bytes'), (G_VISFRAME, 4, 'bytes'), (0x6E7FEC, 8, 'bytes'), logout(4)]
def _wnodes(r, u):
    s = Stubs(u); s.add(0x051F40, ['s0'])
    for a in (0x196AC0, 0x196D50): s.add(a, ['s0'])
    for a in (0x196D10, 0x1970D0, 0x1986E0): s.add(a)
    bsp(r, u); wr(u, 0x3771EC, 'f', r.choice([0.0, 1.0, 1.0])); wr(u, 0x5519B4, 'i', r.choice([0, 1]))
    return [NODES]
CASES = [
    dict(orig=0x051E80, new='R_WalkLeafSurfaces', args=_walk, out=[logout(0x60)], n=500),
    dict(orig=0x051F40, new='R_RecursiveWorldNode', args=_rwn, out=RWNOUT, n=2000),
    dict(orig=0x052380, new='R_MarkLeaves', args=_mark, out=MARKOUT, n=1000),
    dict(orig=0x051ED0, new='R_DrawWorldNodes', args=_wnodes, orig_regs={'esi': 0}, out=[(0x5519B4, 4, 'bytes'), (0x6E7A00, 4, 'bytes'), logout(0x60)], n=300),
]
ENTLOG = SCRATCH + 0x300
def entfn(uc, regs, esp):
    e = struct.unpack('<I', uc.mem_read(0x6E7FA4, 4))[0]
    uc.mem_write(ENTLOG, bytes(uc.mem_read(e, 0x74C)))
def _dw(r, u):
    s = Stubs(u); qgl(s, u, ['glColor3f', 'glColor4f', 'glBlendFunc', 'glTexEnvf', 'glEnable', 'glAlphaFunc'])
    s.add(0x051ED0, ['esi'], fn=entfn)
    for a in (0x058A40, 0x014430, 0x051630, 0x051000): s.add(a)
    s.add(0x1045B0, ['s0'], retn=4); s.add(0x054E60, ['s0'])
    wr(u, 0x778A68, 'I', WORLD); wr(u, WORLD + 0xA4, 'I', NODES)
    vec(u, 0x6E7A90, *[rf(r) for _ in range(3)]); wr(u, 0x6CE1C0, '3I', *[r.randrange(1 << 32) for _ in range(3)])
    wr(u, 0x6D5960, '128I', *[r.randrange(1 << 32) for _ in range(128)])
    wr(u, G_TEXSORT, 'i', r.choice([0, 0, 1])); wr(u, 0x3729AC, 'i', r.choice([0x1909, 0x8049, 0x1908, 0x1907]))
    wr(u, 0x377548, 'f', r.random()); wr(u, 0x43CD60, 'i', 77)
    wr(u, 0x372000, 'f', r.choice([0.0, 1.0])); wr(u, 0x638198, 'i', r.choice([0, 1])); wr(u, 0x78578C, 'i', r.choice([0, 1]))
    return []
CASES += [dict(orig=0x0521B0, new='R_DrawWorld', args=_dw, out=[(0x6E8000, 12, 'bytes'), (0x372A24, 4, 'bytes'), (0x6D5960, 0x200, 'bytes'),
          (0x43CD60, 4, 'bytes'), (ENTLOG, 0x74C, 'bytes'), logout(0x30)], n=500)]
