"""w27: temporary entity messages (cl_tent.c) and events"""
import struct
from difftest import SCRATCH
from w11util import *
from w5util import patch_printf, PRINTOUT
from w4util import jmp, sym, patch_heap
from test_cl_parse_w21 import _fresh, I, F, HEAPOUT
import w18util
from w18util import clear_trace, stubc, TRACEOUT, fld1
st = w18util.stub
def rnd(r, k): return bytes(r.randrange(256) for _ in range(k))
def s0(b): return b + b'\0'
def textmsg(r, u):
    clear_trace(u); st(u, 0x02C5E0, 1, logs=('z0', 's1', 'z2'))
    u.mem_write(0x37A024, rnd(r, 0x14) + I(0x33A14C) + I(0x33A13C, 0x33A12C, 0x33A11C, 0x33A10C) + rnd(r, 0x2C * 4)); u.mem_write(0x33A14C, b'name-1\0'); u.mem_write(0x5E6460 - 0x200, rnd(r, 0x200 * 5))
    eff = r.choice([0, 1, 2, 2])
    data = bytes([r.choice([0, 1, 2, 3, 4, 7, 254])]) + rnd(r, 4) + bytes([eff]) + rnd(r, 8) + rnd(r, 8) + s0(r.choice([b'hello', b'', b'x' * 600]))
    set_msg(u, data[:r.choice([len(data)] * 5 + [r.randrange(1, len(data) + 1)])], bitreading=False)
    return []
CASES = [
    dict(orig=0x038310, new='CL_ParseTextMessage', args=_fresh(textmsg), out=MSGOUT + TRACEOUT + [(0x37A024, 0x2C * 5, 'bytes'), (0x5E6460 - 0x200, 0x200 * 5, 'bytes')], n=300),
]
