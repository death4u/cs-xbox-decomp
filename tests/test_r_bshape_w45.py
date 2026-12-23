"""agent w45: R_DrawTorus, R_DrawDisk, R_DrawCylinder"""
import struct, os
from difftest import SCRATCH
from w3lib import Stubs, wr, f2i
from w45util import big, bigreset, bigout
from test_r_tracer_w43 import view
from test_r_bseg_w45 import tri, SRC, DLT
N = int(os.environ.get('W45N', 400))
def common(r, u):
    tri(r, u); org = view(r, u)
    wr(u, SRC, '3f', *[o + r.uniform(-600, 600) for o in org])
    wr(u, DLT, '3f', *r.choice([[r.uniform(-500, 500) for _ in range(3)], [r.uniform(-20, 20) for _ in range(3)], [0.0, 0.0, 0.0]]))
def seg(r): return r.choice([0, 1, 2, 3, 5, 10, 17, 40, 128, 200])
def _torus(r, u):
    common(r, u)
    return [SRC, DLT, f2i(r.uniform(0, 30)), f2i(r.choice([0.0, r.uniform(0, 3)])), f2i(r.uniform(0, 3)), f2i(r.uniform(-5, 5)), seg(r)]
def _disk(r, u):
    common(r, u)
    return [SRC, DLT, f2i(r.uniform(0, 3)), f2i(r.uniform(-5, 5)), seg(r)]
def _cyl(r, u):
    common(r, u)
    return [SRC, DLT, f2i(r.uniform(0, 30)), f2i(r.uniform(0, 3)), f2i(r.uniform(-5, 5)), seg(r)]
CASES = [dict(orig=0x0884B0, new='R_DrawTorus', args=_torus, orig_regs={'ebx': 0}, out=[bigout(0x8000)], n=N),
         dict(orig=0x0887D0, new='R_DrawDisk', args=_disk, orig_regs={'esi': 0, 'ecx': 1, 'eax': 4}, out=[bigout(0x8000)], n=N),
         dict(orig=0x088950, new='R_DrawCylinder', args=_cyl, orig_regs={'esi': 0}, out=[bigout(0x8000)], n=N)]
