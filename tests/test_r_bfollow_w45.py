"""agent w45: R_DrawBeamFollow"""
import struct, os
from difftest import SCRATCH
from w3lib import Stubs, wr, f2i
from w45util import big, bigout
from test_r_tracer_w43 import view
from test_r_bseg_w45 import tri
from test_r_beam_w42 import rnd
BM, PS = SCRATCH + 0x3000, SCRATCH + 0x4000
N = int(os.environ.get('W45N', 600))
def _follow(r, u):
    s = tri(r, u); s.add(0x083170, ['eax'])
    org = view(r, u); t = r.uniform(1, 3000); wr(u, 0x74A290, 'dd', t, t - r.choice([0.0, 0.01, 0.1]))
    u.mem_write(BM, rnd(r, 0x7C)); src = [o + r.uniform(-500, 500) for o in org]
    wr(u, BM + 8, 'I', r.choice([0, 1, 1, 3])); wr(u, BM + 0xC, '3f', *src)
    wr(u, BM + 0x38, 'f', t + r.uniform(0, 3)); wr(u, BM + 0x3C, 'ff', r.uniform(0, 20), r.choice([r.uniform(0.1, 3), 1.0]))
    n = r.choice([0, 1, 2, 3, 6, 12]); nf = r.choice([0, 1, 2])
    u.mem_write(PS, rnd(r, 0x38 * 20)); last = src
    for i in range(n):
        a = PS + 0x38 * i
        p = [x + r.choice([r.uniform(-40, 40), r.uniform(-5, 5)]) for x in last]; last = p
        wr(u, a, '3f', *p); wr(u, a + 0x10, 'I', a + 0x38 if i + 1 < n else 0)
        wr(u, a + 0x14, '3f', *[r.uniform(-50, 50) for _ in range(3)]); wr(u, a + 0x24, 'f', t + r.uniform(0, 3))
    for i in range(nf):
        a = PS + 0x38 * (15 + i); wr(u, a + 0x10, 'I', a + 0x38 if i + 1 < nf else 0)
    wr(u, BM + 0x78, 'I', PS if n else 0); wr(u, 0x6A81A8, 'I', PS + 0x38 * 15 if nf else 0)
    return [BM]
CASES = [dict(orig=0x088B00, new='R_DrawBeamFollow', args=_follow, orig_regs={'edi': 0},
              out=[bigout(0x8000), (BM, 0x7C, 'bytes'), (PS, 0x38 * 20, 'bytes'), (0x6A81A8, 4, 'bytes')], n=N)]
