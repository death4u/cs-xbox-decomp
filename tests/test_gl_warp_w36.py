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
