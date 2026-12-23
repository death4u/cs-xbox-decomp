"""w33: client prediction (cl_pred.c)"""
import struct
from difftest import SCRATCH
from w5util import patch_printf, PRINTOUT
from w4util import jmp, sym
from test_cl_parse_w21 import _fresh, I, F
import w18util
from w18util import clear_trace, TRACEOUT
st = w18util.stub
def rnd(r, k): return bytes(r.randrange(256) for _ in range(k))
FB = lambda v: struct.unpack('<I', struct.pack('<f', v))[0]
D = lambda v: struct.pack('<d', v)
PM = SCRATCH + 0x40000
def interp(r, u):
    u.mem_write(SCRATCH + 0x100, F(*[r.uniform(-1e4, 1e4) for _ in range(6)]) + rnd(r, 12))
    return [FB(r.choice([0.0, 1.0, r.uniform(-1, 2)])), SCRATCH + 0x100, SCRATCH + 0x10C, SCRATCH + 0x118]
def pushpop(r, u):
    patch_printf(u); u.mem_write(0x552C34, I(PM)); u.mem_write(PM + 0x240, I(r.randrange(600))); u.mem_write(PM + 0x22828, I(r.randrange(64)))
    u.mem_write(0x5518DC, I(r.choice([0, 1, 2]))); u.mem_write(0x3AEEF4, I(r.randrange(600))); u.mem_write(0x3AEEF8, I(r.randrange(64)))
    return []
PPOUT = PRINTOUT + [(PM + 0x240, 4, 'bytes'), (PM + 0x22828, 4, 'bytes'), (0x5518DC, 4, 'bytes'), (0x3AEEF4, 8, 'bytes')]
def specon(r, u):
    clear_trace(u); st(u, SCRATCH + 0x7000, 1); u.mem_write(0x378620, I(SCRATCH + 0x7000)); u.mem_write(0x78578C, I(r.choice([0, 1, 7])))
    return []
def devov(r, u):
    u.mem_write(0x372000, F(r.choice([0.0, 1.0, 2.0]))); u.mem_write(0x638198, I(r.choice([0, 1]))); u.mem_write(0x78578C, I(r.choice([0, 1])))
    return []
CASES = [
    dict(orig=0x032E80, new='InterpolateVector', args=interp, orig_regs={'eax': 1, 'edx': 2, 'ecx': 3}, out=[(SCRATCH + 0x118, 12, 'bytes')], n=300),
    dict(orig=0x033550, new='CL_PushPMStates', args=_fresh(pushpop), out=PPOUT, n=100),
    dict(orig=0x033590, new='CL_PopPMStates', args=_fresh(pushpop), out=PPOUT, n=100),
    dict(orig=0x0335D0, new='CL_IsSpectateOnly', args=_fresh(specon), out=TRACEOUT, ret='eax', n=50),
    dict(orig=0x0335F0, new='CL_IsDevOverviewMode', args=_fresh(devov), ret='eax', n=100),
]
