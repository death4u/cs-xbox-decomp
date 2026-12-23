"""agent w45: client studio rendering (r_studio.c)"""
import struct, os
from difftest import SCRATCH
from w3lib import Stubs, wr, f2i
from test_r_tracer_w43 import view, unit
from test_r_beam_w42 import rnd, rv
N = int(os.environ.get('W45N', 500))
HDR, ENT = SCRATCH + 0x10000, SCRATCH + 0x20000
def studio(r, u, nseq=None):
    """a studio header with nseq sequences at HDR, the current entity at ENT, a rotation matrix"""
    u.mem_write(HDR, rnd(r, 0xF4)); nseq = nseq or r.randrange(1, 6)
    for o in (0x58, 0x70):
        wr(u, HDR + o, '6f', *r.choice([[0.0] * 6, [r.uniform(-40, 0)] * 3 + [r.uniform(0, 40)] * 3,
                                        [0.0, r.uniform(-1, 1), 0.0] + [r.uniform(0, 40) for _ in range(3)]]))
    wr(u, HDR + 0xA4, 'ii', nseq, 0x100)
    for i in range(nseq):
        a = HDR + 0x100 + 0xB0 * i; u.mem_write(a, rnd(r, 0xB0))
        wr(u, a + 0x60, '6f', *[r.uniform(-60, 0) for _ in range(3)] + [r.uniform(0, 60) for _ in range(3)])
    wr(u, 0x4C12D8, 'I', HDR)
    u.mem_write(ENT, rnd(r, 0x74C)); wr(u, 0x6E7FA4, 'I', ENT)
    org = view(r, u); wr(u, ENT + 0x6C0, '3f', *[o + r.uniform(-800, 800) for o in org])
    wr(u, ENT + 0x203, 'B', r.choice([0, 1, 2, nseq - 1, nseq, 200]))
    f, rt, up = unit(r), unit(r), unit(r)
    wr(u, 0x6A61A0, '12f', *(f + [r.uniform(-500, 500) + org[0]] + rt + [org[1] + r.uniform(-500, 500)] + up + [org[2] + r.uniform(-300, 300)]))
    return org
def frustum(r, u, org):
    for i in range(4):
        n = unit(r); d = sum(a * b for a, b in zip(n, org)) + r.uniform(-100, 100)
        wr(u, 0x6E8840 + 0x14 * i, '4fBB', *n, d, r.choice([0, 1, 2, 3, 5]), sum((n[k] < 0) << k for k in range(3)))
def _bbox(r, u):
    org = studio(r, u); frustum(r, u, org)
    wr(u, 0x5EF7C0, 'i', r.choice([0, 1])); wr(u, 0x636CE8, 'i', r.choice([1, 8])); wr(u, 0x778A5C, 'i', r.choice([1, 8]))
    wr(u, 0x378AE8, 'f', r.choice([0.0, 1.0]))
    return []
CASES = [dict(orig=0x08BF60, new='R_StudioCheckBBox', args=_bbox, ret='eax', out=[(ENT + 0x1FE, 0x10, 'bytes')], n=N)]
