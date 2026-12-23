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
def fakeobj(u, at, slots):
    vt = at + 0x10; u.mem_write(at, I(vt)); u.mem_write(vt, bytes(0xC8))
    for k, (id, logs, pops) in slots.items():
        code = at + 0x200 + 0x10 * k; u.mem_write(vt + 4 * k, I(code)); st(u, code, id, logs=logs, pops=pops)
def restore(r, u):
    clear_trace(u); patch_printf(u)
    fakeobj(u, SCRATCH + 0x7800, {0x30 // 4: (16, ('s0',), 4), 0xC4 // 4: (17, ('s0', 's1', 's2', 's3'), 16)}); u.mem_write(0x438C28, I(SCRATCH + 0x7800))
    u.mem_write(SCRATCH + 0x7810 + 0x2C, I(sym('w27_fsopen'))); u.mem_write(SCRATCH + 0x7810 + 0x54, I(sym('w27_fsread')))
    st(u, 0x043310, 1, logs=('z0',), rets=(r.randrange(100),)); st(u, 0x043110, 2, logs=('s0',), rets=(r.randrange(100),)); st(u, 0x0431C0, 3, logs=('ecx',), rets=(0x4444,))
    st(u, 0x053A70, 4, logs=('eax', 'ebx', 's0', 's1', 'z2', 's3'))
    u.mem_write(0x3772F8 + 0xC, F(r.choice([0.0, 1.0, 1.0])))
    n = r.randrange(0, 5)
    stream = (b'VALV' if r.random() < 0.8 else b'XALV') + I(1, n) + b''.join((r.choice([b'{shot1', b'', b'abcdefghijklmnop']) + bytes(16))[:16] + rnd(r, 16) for _ in range(n))
    stream = stream[:r.choice([len(stream)] * 4 + [r.randrange(len(stream) + 1)])]
    u.mem_write(0x0C00E000, I(0, len(stream))); u.mem_write(0x0C00E100, stream)
    u.mem_write(SCRATCH + 0x100, r.choice([b'save.dat\0', b'nofile\0']))
    data = bytes([r.choice([0, 1, 3])]) + b'de_dust\0c1a0\0x\0'
    set_msg(u, data[:r.choice([len(data)] * 4 + [r.randrange(len(data) + 1)])], bitreading=False)
    return [SCRATCH + 0x100]
CASES += [
    dict(orig=0x02FCC0, new='CL_Restore', args=_fresh(restore), orig_regs={'edx': 0}, out=PRINTOUT + MSGOUT + TRACEOUT, n=300),
]
