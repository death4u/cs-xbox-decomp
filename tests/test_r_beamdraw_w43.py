"""agent w43: R_DrawBeam"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i
from test_r_tracer_w43 import TRI, unit
from test_r_beam_w42 import rv, rnd
BM, MOD, ENT, POS, PART = SCRATCH + 0x3000, SCRATCH + 0x400, SCRATCH + 0x1000, SCRATCH + 0x200, SCRATCH + 0x2000
DRAW = {0x087EA0: ['edi*12', 's0*12', 's1', 's2', 's3', 's4', 's5', 's6'], 0x0884B0: ['ebx*12', 's0*12', 's1', 's2', 's3', 's4', 's5'],
        0x0887D0: ['esi*12', 'ecx*12', 's0', 's1', 'eax'], 0x088950: ['esi*12', 's0*12', 's1', 's2', 's3', 's4'],
        0x088B00: ['edi'], 0x088F70: ['ecx*12', 'eax*12', 's0', 's1', 's2', 's3', 's4']}
def _draw(r, u):
    s = Stubs(u)
    for a, g in list(TRI.items()) + list(DRAW.items()): s.add(a, g)
    s.add(0x093B00, ['s0', 's1', 's2', 's3']); s.add(0x093E30, ['s0', 's1'], eax=r.choice([0, 1, 1, 1]))
    s.add(0x02C200, ['edi'], eax=r.choice([0, MOD, MOD, MOD, MOD])); s.add(0x087CB0, ['s0', 's1'])
    s.add(0x087390, ['eax'], eax=r.choice([0, ENT, ENT, ENT])); s.add(0x0873D0, ['eax', 'ecx'], eax=POS)
    s.add(0x0894C0, ['edx*12', 'ecx*12', 's0'], eax=r.choice([0, 1, 1]))
    s.add(0x083EB0, ['s0*12', 's1*12', 's2'], eax=r.choice([0, PART]))
    t = r.uniform(1, 3000); wr(u, 0x74A290, 'd', t)
    for a in (0x6E7AC0, 0x6E7FE0): wr(u, a, '3f', *unit(r))
    wr(u, 0x3720A0, 'f', r.choice([0.0, 0.5, -1.0, r.uniform(0, 3)]))
    u.mem_write(PART, rnd(r, 0x38)); u.mem_write(0x6A82C0, rnd(r, 129 * 4)); wr(u, POS, '3f', *rv(r))
    wr(u, ENT + 0x70C, 'I', r.choice([0, MOD, MOD + 4]))
    u.mem_write(BM, rnd(r, 0x7C))
    wr(u, BM + 4, 'iI', r.choice([0, 0, 19, 20, 21, 22, 24, 23, 1, 30]),
       r.choice([0, 1, 2, 3]) | (r.randrange(16) << 2) | r.choice([0, 0x10000000, 0x20000000]) | r.choice([0, 0x80000000]))
    a = rv(r); wr(u, BM + 0xC, '3f', *a); wr(u, BM + 0x18, '3f', *[x + r.uniform(-500, 500) for x in a])
    wr(u, BM + 0x30, '6f', r.random(), r.uniform(0, 100), t + r.choice([-1, 0, 1, r.uniform(-3, 3)]), r.uniform(0, 50),
       r.choice([0.0, 0.0, 0.5, 0.49, r.uniform(0, 2)]), r.uniform(0, 255))
    wr(u, BM + 0x44, '4f', r.random(), r.random(), r.random(), r.random())
    wr(u, BM + 0x54, '3f', r.uniform(-50, 50), r.uniform(0, 30), r.uniform(0, 20))
    wr(u, BM + 0x60, '5i', r.randrange(2, 40), r.choice([0, 1, 5, 0x3001]), r.choice([0, 2, -3]), r.choice([0, 3, 3, 3, -1]),
       r.randrange(1, 9))
    wr(u, BM + 0x74, 'I', r.choice([0, 0, MOD, MOD + 8]))
    return [BM, f2i(r.choice([0.0, 0.01, r.uniform(0, 0.2)]))]
CASES = [dict(orig=0x0896E0, new='R_DrawBeam', args=_draw, out=[(BM, 0x7C, 'bytes'), (0x6A82C0, 129 * 4, 'bytes'), (PART, 0x38, 'bytes'), logout(0x10)], n=1500)]
