"""agent w43: ScreenTransform, ScreenToWorld, R_DrawTracers"""
import struct, math
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i
from test_r_part_w42 import POOL, PSZ, rnd, rv
PT, SC = SCRATCH + 0x100, SCRATCH + 0x120
def unit(r):
    v = [r.gauss(0, 1) for _ in range(3)]; l = math.sqrt(sum(x * x for x in v)) or 1
    return [x / l for x in v]
def view(r, u):
    org = rv(r, 2000); f, rt, up = unit(r), unit(r), unit(r)
    wr(u, 0x6E7FD0, '3f', *org); wr(u, 0x6E8890, '3f', *f); wr(u, 0x6E7AC0, '3f', *rt); wr(u, 0x6E7FE0, '3f', *up)
    m = [r.uniform(-2, 2) for _ in range(16)]
    if r.random() < 0.8:
        for row, v in ((0, rt), (1, up), (3, f)):
            for j in range(3): m[4 * j + row] = v[j]
            m[12 + row] = -sum(a * b for a, b in zip(v, org))
    if r.random() < 0.05: m[3] = m[7] = m[11] = m[15] = 0.0
    wr(u, 0x6E7B20, '16f', *m); wr(u, 0x6E87A0, '16f', *[r.uniform(-2, 2) for _ in range(16)])
    return org
def _st(r, u):
    org = view(r, u); wr(u, PT, '3f', *[o + r.uniform(-500, 500) for o in org]); u.mem_write(SC, rnd(r, 16))
    return [PT, SC]
CASES = [dict(orig=0x087D20, new='ScreenTransform', args=_st, orig_regs={'eax': 0, 'ecx': 1}, ret='eax', out=[(SC, 16, 'f32')], n=300)]
def _sw(r, u):
    view(r, u); wr(u, PT, '3f', *[r.uniform(-2, 2) for _ in range(3)]); u.mem_write(SC, rnd(r, 16))
    return [PT, SC]
CASES += [dict(orig=0x087DD0, new='ScreenToWorld', args=_sw, orig_regs={'eax': 0, 'ecx': 1}, out=[(SC, 16, 'f32')], n=300)]
TRI = {0x93D00: ['s0'], 0x93A80: ['s0'], 0x93AA0: [], 0x93C20: ['s0', 's1', 's2', 's3'], 0x93AB0: ['s0', 's1'],
       0x93AE0: ['s0', 's1', 's2'], 0x93CB0: ['s0'], 0x93E00: ['s0']}
def _draw(r, u):
    s = Stubs(u)
    for a, g in TRI.items(): s.add(a, g)
    s.add(0x093E30, ['s0', 's1'], eax=r.choice([0, 1, 1, 1, 1]))
    s.add(0x083170, ['eax'])
    org = view(r, u); t = r.uniform(1, 3000)
    wr(u, 0x74A290, 'dd', t, t - r.choice([0.0, 0.01, 0.05, 0.3, 2.0]))
    wr(u, 0x6A9500, 'f', r.choice([800.0, r.uniform(-1000, 1000)])); wr(u, 0x7486D4, 'I', 0x1234)
    for a in (0x37208C, 0x372050, 0x372064, 0x372078): wr(u, a, 'f', r.uniform(0, 1))
    n = r.choice([0, 1, 2, 3]); u.mem_write(POOL, rnd(r, (n + 1) * PSZ))
    for i in range(n):
        a = POOL + PSZ * i
        wr(u, a + 0x10, 'I', a + PSZ if i + 1 < n else 0)
        wr(u, a, '3f', *[o + r.uniform(-400, 400) for o in org]); wr(u, a + 0x14, '3f', *rv(r, 3000))
        wr(u, a + 0xC, 'hh', r.randrange(5), r.randrange(-300, 300))
        wr(u, a + 0x20, 'ff', r.uniform(0, 0.1), t + r.choice([-0.05, 0.05, 0.09, 0.11, 0.5, r.uniform(-1, 1)]))
        wr(u, a + 0x28, 'i', r.choice([0, 1, 1, 2, 3]))
    wr(u, 0x6A819C, 'I', POOL if n else 0)
    return []
CASES += [dict(orig=0x086AD0, new='R_DrawTracers', args=_draw, out=[(POOL, 4 * PSZ, 'bytes'), (0x378A4C, 15, 'bytes'), logout(0x40)], n=500)]
