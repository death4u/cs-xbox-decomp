"""w33: CL_Move (cl_main.c)"""
import struct
from difftest import SCRATCH
from w5util import patch_printf, PRINTOUT
from w4util import jmp, sym
from test_cl_parse_w21 import _fresh, I, F
import w18util
from w18util import clear_trace, TRACEOUT
st = w18util.stub
def rnd(r, k): return bytes(r.randrange(256) for _ in range(k))
D = lambda v: struct.pack('<d', v)
def move(r, u):
    clear_trace(u); patch_printf(u)
    jmp(u, 0x0698D0, sym('w33_nettransmit')); jmp(u, 0x040CE0, sym('w33_nxprintf')); jmp(u, 0x03E080, sym('w33_writeusercmd'))
    u.mem_write(0x7812E0, I(r.choice([0, 1, 3, 4, 5, 5, 5, 5]))); u.mem_write(0x551854, I(r.choice([0, 0, 1])))
    u.mem_write(0x785788, I(r.choice([0, 0, 0, 1]))); u.mem_write(0x3719E4, F(r.choice([-2.0, 0.0, 2.0, 3.7, 8.0, 12.0])))
    u.mem_write(0x781330, I(seq := r.randrange(100, 100000))); u.mem_write(0x371CF0, I(64)); u.mem_write(0x371CF4, I(63))
    u.mem_write(0x765890, rnd(r, 0x4C * 66)); rt = r.uniform(10, 1000); u.mem_write(0x6CE040, D(rt))
    u.mem_write(0x785458, I(r.choice([0, 0, 0, 1]))); u.mem_write(0x784800, I(r.choice([1, 2, 2]))); u.mem_write(0x771224, I(r.randrange(16)))
    u.mem_write(0x6CE0E0, D(r.choice([0.0, 0.016, 0.1, 0.3, r.uniform(0, 0.5)]))); u.mem_write(0x74A278, I(r.randrange(256)))
    u.mem_write(0x785618, F(r.uniform(-5, 150))); u.mem_write(0x37B1A0, F(r.choice([0.0, 0.0, 1.0])))
    u.mem_write(0x371B38, F(r.choice([0.0, 5.0, 30.0, 100.0, -1.0]))); u.mem_write(0x778A5C, I(r.choice([1, 16, 16])))
    u.mem_write(0x7812EC, I(r.choice([0, 1, 2]))); u.mem_write(0x377DE0, F(r.choice([0.0, 1.0])))
    u.mem_write(0x785248, F(rt + r.choice([-1.0, 0.0, 1.0]))); u.mem_write(0x78524C, I(r.choice([-1, seq - 1, seq - 3, seq - 30])))
    u.mem_write(0x78578C, I(r.choice([0, 0, 0, 1]))); u.mem_write(0x781324, I(seq - r.choice([1, 5, 63, 70])))
    u.mem_write(0x781304, F(rt - r.choice([0.0, 1.0, 20.0]))); u.mem_write(0x74A05C, I(r.choice([0, 7, 300])))
    u.mem_write(0x371A98, F(r.choice([0.0, 0.0, 1.0]))); u.mem_write(0x785454, I(r.choice([0, 1]))); u.mem_write(0x785474, I(r.choice([0, 1])))
    u.mem_write(0x771220, I(5)); u.mem_write(0x783810, I(0x78381C)); u.mem_write(0x78381C, rnd(r, 0x100))
    u.mem_write(0x783818, I(r.choice([0, 0, 3, 50, 2040]))); u.mem_write(0x74A0EC, bytes(0x34)); u.mem_write(0x7D6D4C, I(9))
    st(u, 0x02A920, 1); st(u, 0x02AB50, 2, logs=('s0',)); st(u, 0x025BF0, 3); st(u, 0x033550, 4); st(u, 0x026000, 5, logs=('s0',))
    st(u, 0x033590, 6); st(u, 0x032EB0, 7, logs=('s0',)); st(u, 0x0421D0, 8, logs=('r:eax', 'z0')); st(u, 0x069730, 9, logs=('ecx',), rets=(r.choice([0, 1]),))
    st(u, 0x05D120, 10, logs=('s0',)); st(u, 0x06B1B0, 11, logs=('edi',))
    st(u, SCRATCH + 0x7000, 12, logs=('s0', 's1', 's2', 'm:0x7D6D4C')); u.mem_write(0x7D6CD8, I(r.choice([0, SCRATCH + 0x7000, SCRATCH + 0x7000])))
    return []
CASES = [
    dict(orig=0x02AC80, new='CL_Move', args=_fresh(move), out=PRINTOUT + TRACEOUT + [(0x765890, 0x4C * 66, 'bytes'), (0x74A0EC, 0x34, 'bytes'), (0x781330, 4, 'bytes'),
         (0x785248, 8, 'bytes'), (0x771220, 4, 'bytes'), (0x74A05C, 4, 'bytes'), (0x783818, 4, 'bytes'), (0x7D6D4C, 4, 'bytes')], n=600),
]
