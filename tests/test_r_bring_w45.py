"""agent w45: R_DrawRing"""
import struct, os
from difftest import SCRATCH
from w3lib import Stubs, wr, f2i
from w45util import big, bigout
from test_r_tracer_w43 import view
from test_r_bseg_w45 import tri, SRC, DLT
from test_r_beam_w42 import rnd
N = int(os.environ.get('W45N', 400))
MOD = SCRATCH + 0x400
def _ring(r, u):
    s = tri(r, u); org = view(r, u)
    big(s, 0x0779E0, ['s0', 's1*12', 's2*12'], eax=r.choice([0, 1, 1, 1]))
    big(s, 0x04C320, ['edi*12', 'ebx*12'], eax=r.choice([0, 0, 0, 1]))
    big(s, 0x087CB0, ['s0', 's1'])
    u.mem_write(MOD, rnd(r, 0x200)); wr(u, 0x778A68, 'I', r.choice([0, MOD, MOD, MOD, MOD]))
    wr(u, SRC, '3f', *[o + r.uniform(-600, 600) for o in org])
    wr(u, DLT, '3f', *r.choice([[r.uniform(-500, 500) for _ in range(3)], [r.uniform(-20, 20) for _ in range(3)], [0.0, 0.0, 0.0]]))
    return [SRC, DLT, f2i(r.uniform(0, 30)), f2i(r.choice([0.0, r.uniform(0, 3)])), f2i(r.uniform(0, 3)), f2i(r.uniform(-5, 5)),
            r.choice([0, 1, 2, 3, 5, 10, 17, 40, 128, 400])]
CASES = [dict(orig=0x088F70, new='R_DrawRing', args=_ring, orig_regs={'ecx': 0, 'eax': 1}, out=[bigout(0x10000), (DLT, 12, 'bytes')], n=N)]
