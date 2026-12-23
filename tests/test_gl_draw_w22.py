"""agent w22: gl_draw.c helpers (GL_ComputeScaledSize 047990 ...)"""
from difftest import SCRATCH
from w3lib import Stubs, logout, wr
OUTS = SCRATCH + 0x100
def _css(r, u):
    wr(u, 0x37297C, 'f', r.choice([0.0, 1.0, 2.0, 3.0, -1.0, 1.5]))
    wr(u, 0x372990, 'f', r.choice([0.0, 0.0, 1.0, 2.0]))
    wr(u, 0x372968, 'f', r.choice([0.0, 256.0, 1024.0, 100.5]))
    wr(u, OUTS, 'ii', -1, -1)
    p = r.choice([0, 1, 2, 3])
    return [r.choice([1, 2, 3, 16, 17, 24, 31, 100, 256, 600, 2000, r.randrange(-5, 3000)]),
            r.choice([1, 2, 3, 16, 17, 24, 31, 100, 256, 600, 2000, r.randrange(-5, 3000)]),
            OUTS if p & 1 else 0, OUTS + 4 if p & 2 else 0]
CASES = [
    dict(orig=0x047990, new='GL_ComputeScaledSize', args=_css, orig_regs={'eax': 0, 'ebx': 1}, out=[(OUTS, 8, 'bytes'), (0x372968, 4, 'bytes')], n=1000),
]
