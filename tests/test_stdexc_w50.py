"""w50: std::logic_error / length_error members"""
import struct
from difftest import SCRATCH
from w9util import heap, HEAPOUT
from w3lib import wr
from test_mstring_w12 import Ctx, mstr, A, B, LONG, rstr
S = SCRATCH
E = S + 0x31000; SRC = S + 0x31100; WHAT = S + 0x31200
OUT = [(E, 0x28, 'bytes'), (SRC, 0x28, 'bytes'), (LONG, 0x2000, 'bytes')] + HEAPOUT
def rnd(r, n): return bytes(r.getrandbits(8) for _ in range(n))
def setup(r, u):
    heap(u); u.mem_write(E, rnd(r, 0x28)); return Ctx(r, u)
def _cons(r, u): c = setup(r, u); mstr(c, B); return [E, B]
def exc(r, u, c, a):
    u.mem_write(WHAT, rstr(r, 30).replace(b'\0', b'x') + b'\0')
    wr(u, a, 'III', 0x328540, r.choice([0, WHAT]), r.choice([0, 1])); mstr(c, a + 0xC)
    if struct.unpack('<I', u.mem_read(a + 4, 4))[0] == 0: wr(u, a + 8, 'I', 0)
def _dtor(r, u):
    c = setup(r, u); mstr(c, E + 0xC); wr(u, E + 4, 'II', 0, 0); return [E]
def _ddtor(r, u):
    c = setup(r, u); mstr(c, E + 0xC); wr(u, E + 4, 'II', 0, 0); return [E, r.choice([0, 1, 2, 3])]
def _copy(r, u): c = setup(r, u); exc(r, u, c, SRC); return [E, SRC]
CASES = [
    dict(orig=0x0122F0, new='StdLogicError_Construct', args=_cons, orig_regs={'ecx': 0}, ret='eax', out=OUT, n=200),
    dict(orig=0x012390, new='StdLogicError_Destruct', args=_dtor, orig_regs={'ecx': 0}, out=OUT, n=100),
    dict(orig=0x012360, new='StdLogicError_DeletingDestruct', args=_ddtor, orig_regs={'ecx': 0}, ret='eax', out=OUT, n=100),
    dict(orig=0x013440, new='StdLogicError_CopyConstruct', args=_copy, orig_regs={'ecx': 0}, ret='eax', out=OUT, n=200),
    dict(orig=0x014CD0, new='StdLengthError_CopyConstruct', args=_copy, orig_regs={'ecx': 0}, ret='eax', out=OUT, n=200),
]
