"""agent w45: R_DrawSegs (beam shapes)"""
import struct, os
MODE = os.environ.get('W45MODE', '')
from difftest import SCRATCH
from w3lib import Stubs, wr, f2i
from w45util import big, bigreset, bigout
from test_r_tracer_w43 import view, unit
from test_r_beam_w42 import rv, rnd
SRC, DLT = SCRATCH + 0x100, SCRATCH + 0x110
def tri(r, u):
    s = Stubs(u); bigreset(u)
    big(s, 0x093CB0, ['s0']); big(s, 0x093AB0, ['s0', 's1']); big(s, 0x093AD0, ['s0*12'])
    u.mem_write(0x6A82C0, struct.pack('<129f', *[r.uniform(-1, 1) for _ in range(129)]))
    return s
def _segs(r, u):
    tri(r, u); org = view(r, u)
    a = [o + r.uniform(-600, 600) for o in org]; wr(u, SRC, '3f', *a)
    wr(u, DLT, '3f', *r.choice([[r.uniform(-500, 500) for _ in range(3)], [r.uniform(-20, 20) for _ in range(3)], [0.0, 0.0, 0.0]]))
    sc = r.choice([0.0, r.uniform(0, 3)])
    if MODE == 'noscale': sc = 0.0
    fl = r.choice([0, 0x10, 0x40, 0x80, 0xC0, 0x50, 0x90]) | r.choice([0, 1, 0x20])
    return [SRC, DLT, f2i(r.uniform(0, 30)), f2i(sc), f2i(r.uniform(0, 300)),
            f2i(r.uniform(-5, 5)), r.choice([0, 1, 2, 3, 5, 10, 17, 40, 128, 200]), fl]
CASES = [dict(orig=0x087EA0, new='R_DrawSegs', args=_segs, orig_regs={'edi': 0}, out=[bigout(0x8000)], n=int(os.environ.get('W45N', 600)))]
