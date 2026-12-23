"""agent w36: gl_warp.c (EmitWaterPolys, polygon subdivision, sky)"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i
from w22env import rf, vec, qgl
SURF = SCRATCH + 0x100; ENT = SCRATCH + 0x1000; POLYS = SCRATCH + 0x2000; VERTS = SCRATCH + 0x3000
def _emit(r, u):
    s = Stubs(u); qgl(s, u, ['glBegin', 'glEnd', 'glVertex3fv', 'glColor3f', 'glEnable', 'glDisable'])
    wr(u, 0x3775D4, 'f', r.choice([0.0, 1.0, 2.0, 2.0])); wr(u, 0x6E7FA4, 'I', ENT); wr(u, ENT + 0x222, 'f', r.choice([0.0, 1.0, 5.5, rf(r, -10, 10)]))
    wr(u, 0x74A290, 'd', r.choice([0.0, rf(r, 0, 3000)])); vec(u, 0x6E7A90, rf(r, -500, 500), rf(r, -500, 500), rf(r, -500, 500))
    np = r.choice([1, 1, 2, 3]); nxt = 0; va = VERTS
    for k in reversed(range(np)):
        a = POLYS + 0x20 * k; n = r.randrange(3, 8)
        wr(u, a, 'IIiiI', nxt, 0, n, 0, va); nxt = a
        for j in range(n): wr(u, va + 0x1C * j, '7f', *[rf(r, -1000, 1000) for _ in range(3)], 0, 0, 0, 0)
        va += 0x1C * n
    wr(u, SURF + 0x24, 'I', POLYS)
    for i in range(256): wr(u, 0x3777C0 + 4 * i, 'f', 8 * __import__('math').sin(i * 3.14159265 * 2 / 256))
    return [SURF, r.choice([0, 1])]
CASES = [dict(orig=0x057660, new='EmitWaterPolys', args=_emit, orig_regs={'eax': 0}, out=[logout(0x60)], n=1000)]
IN = SCRATCH + 0x4000; MINS = SCRATCH + 0x4800; MAXS = SCRATCH + 0x4810
def _bound(r, u):
    n = r.randrange(0, 10)
    for i in range(n * 3): wr(u, IN + 4 * i, 'f', r.choice([rf(r, -20000, 20000), rf(r, -500, 500), 0.0]))
    return [n, IN, MINS, MAXS]
CASES += [dict(orig=0x056CD0, new='BoundPoly', args=_bound, orig_regs={'eax': 0, 'edx': 2, 'esi': 3}, out=[(MINS, 0x20, 'bytes')], n=500)]
HEAP = SCRATCH + 0x20000; WF = SCRATCH + 0x5000; WTEX = SCRATCH + 0x5100
def allocfn():
    st = [HEAP]
    def f(uc, regs, esp):
        n = struct.unpack('<i', uc.mem_read(esp + 4, 4))[0]
        p = st[0]; st[0] += 0x20 + 0x1C * max(n, 0); uc.mem_write(p, b'\0' * 0x14); wr(uc, p + 0x10, 'I', p + 0x20); return p
    return f
def warp(r, u, s):
    s.add(0x0B34E0, ['s0'], fn=allocfn()); s.add(0x0AC090, ['s0$', 's1'])
    u.mem_write(HEAP, b'\0' * 0x10000)
    wr(u, 0x6CE180, 'I', WF); wr(u, WF + 8, 'i', r.getrandbits(8)); wr(u, WF + 0x14, 'hh', r.randrange(-300, 300), r.randrange(-300, 300))
    wr(u, WF + 0x1C, 'ii', r.randrange(128), r.randrange(128)); wr(u, WF + 0x24, 'I', r.choice([0, SCRATCH + 0x5800])); wr(u, WF + 0x2C, 'I', WTEX)
    wr(u, WTEX, '8f', *[r.choice([0.0, 1.0, -1.0, r.uniform(-1, 1)]) for _ in range(3)], rf(r, -100, 100), *[r.choice([0.0, 1.0, -1.0, r.uniform(-1, 1)]) for _ in range(3)], rf(r, -100, 100))
def poly(r, n):
    # a convex polygon in a random plane
    import math
    c = [rf(r, -1000, 1000) for _ in range(3)]; rad = r.choice([10, 50, 100, 300])
    a = [r.uniform(-1, 1) for _ in range(3)]; b = [r.uniform(-1, 1) for _ in range(3)]
    if r.random() < 0.4: a = [1, 0, 0]; b = [0, 1, 0]
    return [[c[k] + rad * (math.cos(2 * math.pi * i / n) * a[k] + math.sin(2 * math.pi * i / n) * b[k]) for k in range(3)] for i in range(n)]
WOUT = [(HEAP, 0x10000, 'f32'), (WF, 0x5C, 'bytes'), logout(4)]
def _subdiv(r, u):
    s = Stubs(u); warp(r, u, s); n = r.choice([3, 4, 5, 8, 61])
    for i, p in enumerate(poly(r, n)): wr(u, IN + 12 * i, '3f', *p)
    return [n, IN]
def _surf(r, u):
    s = Stubs(u); warp(r, u, s); n = r.choice([3, 4, 5, 8]); LM = SCRATCH + 0x6000
    pts = poly(r, n); ne = n
    wr(u, 0x723224, 'I', LM); wr(u, LM + 0x94, 'I', LM + 0x200); wr(u, LM + 0x9C, 'I', LM + 0x400); wr(u, LM + 0xBC, 'I', LM + 0x600)
    for i, p in enumerate(pts): wr(u, LM + 0x200 + 12 * i, '3f', *p)
    for i in range(n):
        if r.random() < 0.5: wr(u, LM + 0x400 + 8 * (i + 1), 'HH', i, (i + 1) % n); wr(u, LM + 0x600 + 4 * (10 + i), 'i', i + 1)
        else: wr(u, LM + 0x400 + 8 * (i + 1), 'HH', (i + 1) % n, i); wr(u, LM + 0x600 + 4 * (10 + i), 'i', -(i + 1))
    wr(u, WF + 0x0C, 'ii', 10, n)
    return [WF]
CASES += [dict(orig=0x056D70, new='SubdividePolygon', args=_subdiv, out=WOUT + [(IN, 0x400, 'f32')], n=800),
          dict(orig=0x057480, new='GL_SubdivideSurface', args=_surf, out=WOUT + [(0x6CE180, 4, 'bytes')], n=800)]
