"""w37: client temp entity effects (cl_tent.c)"""
import struct
from difftest import SCRATCH
from w5util import patch_printf, PRINTOUT
from w3lib import Stubs, logout, wr, f2i
from test_cl_parse_w21 import _fresh, I, F
from test_cl_tent_w35 import lists, TE, TS, N, TEOUT, rnd
D = lambda v: struct.pack('<d', v)
RNG = [(0x551EC0, 8, 'bytes'), (0x49EEB8, 0x80, 'bytes')]
ENT, MOD, TMOD = SCRATCH + 0x1000, SCRATCH + 0x400, SCRATCH + 0x600
def rng(r, u):
    wr(u, 0x551EC0, 'ii', r.randrange(-5, 1 << 30), r.choice([0, r.randrange(1, 1 << 30)]))
    u.mem_write(0x49EEB8, rnd(r, 0x80))
def base(r, u, nfree=None):
    """the pool, the random generator, cl.time, the models CL_GetModelByIndex (TMOD) and ModelFrameCount return"""
    patch_printf(u); lists(r, u, nfree); rng(r, u)
    s = Stubs(u); s.add(0x02C200, ['edi'], eax=r.choice([0, TMOD, TMOD, TMOD])); s.add(0x08BF20, ['ecx'], eax=r.choice([1, 2, 7]))
    u.mem_write(TMOD, rnd(r, 0x200))
    return s
OUT = TEOUT + RNG + [logout(8)]
def vec(r, a=4000): return [r.uniform(-a, a) for _ in range(3)]
def fizz(r, u):
    base(r, u, r.choice([2, 5, 12]))
    u.mem_write(MOD, rnd(r, 0x100)); mn = vec(r); sz = [r.uniform(1, 300) for _ in range(3)]
    u.mem_write(MOD + 0x54, F(*mn)); u.mem_write(MOD + 0x60, F(*[a + b for a, b in zip(mn, sz)]))
    u.mem_write(ENT, rnd(r, 0x74C)); u.mem_write(ENT + 0x70C, I(r.choice([0, MOD, MOD, MOD])))
    u.mem_write(ENT + 0x6D0, F(r.choice([0.0, 90.0, r.uniform(-360, 360)])))
    return [ENT, r.choice([0, 1, 5, 5]), r.choice([0, 1, 3, 6])]
CASES = [
    dict(orig=0x034920, new='R_FizzEffect', args=_fresh(fizz), out=OUT, n=200),
]
