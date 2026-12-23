"""agent w43: R_AllocParticle, R_GetPackedColor, R_LookupColor"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i, fake
from test_r_part_w42 import pool, PGLOB, pout, rnd
PAL = SCRATCH + 0x8000
def _alloc(r, u):
    s = Stubs(u); s.add(0x040790, ['s0$']); wr(u, 0x74A290, 'd', r.uniform(0, 3000))
    pool(r, u, r.choice([0, 1, 3]), 2, 0); wr(u, 0x551DFC, '3f', *[r.choice([0.0, 1.5]) for _ in range(3)])
    return [fake(3)]
CASES = [dict(orig=0x089D70, new='R_AllocParticle', args=_alloc, ret='eax', out=[pout(8), PGLOB, logout(2)], n=100)]
def _packed(r, u):
    s = Stubs(u); s.add(0x040790, ['s0$']); wr(u, SCRATCH + 0x100, 'h', 1234)
    return [r.choice([0, SCRATCH + 0x100]), r.randrange(256)]
CASES += [dict(orig=0x089E00, new='R_GetPackedColor', args=_packed, out=[(SCRATCH + 0x100, 2, 'bytes'), logout(2)], n=30)]
def _lookup(r, u):
    k = r.choice([0, 1, 2])
    if k == 0: pal = [r.randrange(256) for _ in range(1024)]
    elif k == 1: pal = [r.choice([0, 10, 20, 255]) for _ in range(1024)]
    else: pal = [r.randrange(65536) for _ in range(1024)]
    wr(u, PAL, '1024H', *pal); wr(u, 0x6CE0A0, 'I', PAL)
    return [r.randrange(256), r.randrange(256), r.randrange(256)]
CASES += [dict(orig=0x089E20, new='R_LookupColor', args=_lookup, ret='eax', n=300)]
