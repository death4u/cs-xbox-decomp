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
def prederr(r, u):
    patch_printf(u, 0x040C50); u.mem_write(0x781324, I(r.randrange(10000))); u.mem_write(0x371CF0, I(64)); u.mem_write(0x771224, I(pl := r.randrange(17)))
    u.mem_write(0x74A064, I(m := r.randrange(64)))
    o = [r.uniform(-4000, 4000) for _ in range(3)]; u.mem_write(0x74A2A0 + 0x1B60 * m + 0x18 + 0xFB * pl + 0x44, F(*o))
    po = bytearray(rnd(r, 12 * 64))
    for k in range(64):
        e = r.choice([0.0, 0.1, 0.4, 1.0, 30.0, 63.9, 64.0, 100.0])
        po[12 * k:12 * k + 12] = F(*[o[j] + r.uniform(-e, e) / 1.8 for j in range(3)])
    u.mem_write(0x74A168, bytes(po)); u.mem_write(0x74A228, rnd(r, 12)); u.mem_write(0x5518D8, I(r.randrange(100))); u.mem_write(0x5518D0, D(-1.0))
    u.mem_write(0x371FBC, F(r.choice([0.0, 1.0]))); u.mem_write(0x371FE4, F(r.uniform(0, 1))); u.mem_write(0x778A5C, I(r.choice([1, 16])))
    return []
CASES += [
    dict(orig=0x0323B0, new='CL_CheckPredictionError', args=_fresh(prederr), out=PRINTOUT + [(0x74A168, 12 * 64 + 12, 'bytes'), (0x5518D0, 12, 'bytes')], n=400),
]
def idealpitch(r, u):
    patch_printf(u); jmp(u, 0x0756D0, sym('w33_tracext')); u.mem_write(SCRATCH + 0x5FFC, I(0))
    u.mem_write(0x74A260, I(r.choice([-1, 0, 0, 0, 5]))); u.mem_write(0x74A15C, F(*[r.uniform(-360, 360) for _ in range(3)]))
    u.mem_write(0x74A144, F(*[r.uniform(-4000, 4000) for _ in range(3)])); u.mem_write(0x74A238, F(0, 0, r.uniform(0, 30)))
    u.mem_write(0x552C34, I(PM)); u.mem_write(PM + 0x240, I(r.randrange(600)))
    u.mem_write(0x371AAC, F(r.uniform(0, 2))); u.mem_write(0x74A234, F(5.0))
    mode = r.randrange(4); base = r.uniform(0, 1)
    for k in range(8):
        tr = bytearray(rnd(r, 0x44)); tr[0:4] = I(r.choice([0] * 12 + [1]))
        if mode == 0: fr = r.choice([0.0, 0.3, 0.5, 1.0, r.random()])
        elif mode == 1: fr = base
        elif mode == 2: fr = min(1.0, base + 0.04 * k)
        else: fr = min(0.999, base + 0.07 * k * r.choice([1, 1, 1, 2]))
        tr[0x10:0x14] = F(fr); u.mem_write(SCRATCH + 0x6000 + 0x44 * k, bytes(tr))
    return []
CASES += [
    dict(orig=0x032CA0, new='CL_SetIdealPitch', args=_fresh(idealpitch), out=PRINTOUT + [(0x74A234, 4, 'bytes')], n=500),
]
