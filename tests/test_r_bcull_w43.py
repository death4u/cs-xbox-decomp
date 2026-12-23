"""agent w43: R_BeamCull, R_DrawShadowQuad"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i
from test_r_tracer_w43 import TRI, unit
from test_r_beam_w42 import rv
A, B, MOD = SCRATCH + 0x100, SCRATCH + 0x110, SCRATCH + 0x400
def planes(r, u):
    for i in range(4):
        n = unit(r) if r.random() < 0.8 else [1.0 if j == i % 3 else 0.0 for j in range(3)]
        typ = (i % 3) if n.count(0.0) == 2 else 3
        sb = sum(1 << j for j in range(3) if n[j] < 0)
        wr(u, 0x6E8840 + 0x14 * i, '4fBBxx', *n, r.uniform(-3000, 3000), typ, sb)
def _cull(r, u):
    s = Stubs(u); planes(r, u)
    wr(u, 0x778A68, 'I', r.choice([0, MOD, MOD, MOD])); wr(u, MOD + 0xA4, 'I', 0x5678)
    s.add(0x0779E0, ['s0', 's1*12', 's2*12'], eax=r.choice([0, 1, 1]))
    a = rv(r); wr(u, A, '3f', *a)
    wr(u, B, '3f', *[x + r.choice([0.0, r.uniform(-100, 100), r.uniform(-3000, 3000)]) for x in a])
    return [A, B, r.choice([0, 0, 1])]
CASES = [dict(orig=0x0894C0, new='R_BeamCull', args=_cull, orig_regs={'edx': 0, 'ecx': 1}, ret='eax', out=[logout(4)], n=500)]
P = [SCRATCH + 0x200 + 0x10 * i for i in range(4)]
def _shadow(r, u):
    s = Stubs(u)
    for a, g in TRI.items(): s.add(a, g)
    s.add(0x093B00, ['s0', 's1', 's2', 's3']); s.add(0x093AD0, ['s0*12'])
    s.add(0x093E30, ['s0', 's1'], eax=r.choice([0, 1, 1]))
    s.add(0x02C200, ['edi'], eax=r.choice([0, MOD, MOD]))
    wr(u, 0x551ED4, 'i', r.randrange(3)); wr(u, 0x378AB0, 'i4f', r.randrange(6), *[r.random() for _ in range(4)])
    for p in P: wr(u, p, '3f', *rv(r))
    return P + [r.choice([0, 1, 5, 0x10000, 0x10003, -2, 300])]
CASES += [dict(orig=0x089600, new='R_DrawShadowQuad', args=_shadow, orig_regs={'eax': 4}, out=[logout(0x14)], n=300)]
