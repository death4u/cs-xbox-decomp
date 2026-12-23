"""w30: client entities (cl_ents.c)"""
import struct
from difftest import SCRATCH
from w11util import *
from w5util import patch_printf, PRINTOUT
from w4util import jmp, sym
from test_cl_parse_w21 import _fresh, I, F
import w18util
from w18util import clear_trace, TRACEOUT
st = w18util.stub
FB = lambda v: struct.unpack('<I', struct.pack('<f', v))[0]
def rnd(r, k): return bytes(r.randrange(256) for _ in range(k))
PART = SCRATCH + 0x8000
def ppoint(r, u):
    n = r.choice([0, 1, 3])
    for i in range(4): u.mem_write(PART + 0x40 * i, rnd(r, 0x40)); u.mem_write(PART + 0x40 * i + 0x10, I(PART + 0x40 * (i + 1) if i + 1 < n else 0))
    u.mem_write(0x6A81A8, I(PART if n else 0)); u.mem_write(0x6A8198, I(0x1234))
    u.mem_write(0x74A290, struct.pack('<d', r.uniform(0, 1e4)))
    u.mem_write(SCRATCH + 0x100, F(*[r.uniform(-4000, 4000) for _ in range(3)]))
    return [SCRATCH + 0x100, r.randrange(-40000, 40000) & 0xFFFF, FB(r.uniform(0, 30)), r.randrange(-100, 100), r.randrange(-500, 500)]
CASES = [
    dict(orig=0x024A90, new='R_ParticlePoint', args=_fresh(ppoint), out=[(PART, 0x100, 'bytes'), (0x6A81A8, 4, 'bytes'), (0x6A8198, 4, 'bytes')], n=200),
]
def trails(r, u):
    clear_trace(u); ent = SCRATCH + 0x1000; mod = SCRATCH + 0x3000; dl = SCRATCH + 0x3400
    u.mem_write(ent, rnd(r, 0x74C)); u.mem_write(ent + 0x70C, I(mod)); u.mem_write(mod + 0x50, I(r.choice([0, 1, 2, 4, 0x10, 0x20, 0x40, 0x80, 0x81, r.randrange(256)])))
    st(u, SCRATCH + 0x7000, 1, logs=('z0', 's1', 's2')); st(u, SCRATCH + 0x7100, 2, logs=('s0',), rets=(dl,))
    u.mem_write(0x3714C0, I(SCRATCH + 0x7000)); u.mem_write(0x371548, I(SCRATCH + 0x7100)); u.mem_write(dl, rnd(r, 0x20))
    u.mem_write(0x74A290, struct.pack('<d', r.uniform(0, 1e4)))
    return [r.choice([0, 1, 1, 1]), ent, r.randrange(1000)]
CASES += [
    dict(orig=0x024DA0, new='CL_EntityTrails', args=_fresh(trails), orig_regs={'eax': 0, 'ecx': 1}, out=TRACEOUT + [(SCRATCH + 0x3400, 0x20, 'bytes')], n=300),
]
ENTS = 0x0C400000
def beam(r, u):
    clear_trace(u); patch_printf(u, 0x0AC090); mod = SCRATCH + 0x3000
    u.mem_write(0x551890, I(ENTS)); i = r.randrange(4); ent = ENTS + 0x74C * i
    for k in range(4): u.mem_write(ENTS + 0x74C * k, I(r.choice([i, k])) + rnd(r, 0x74C - 4))
    u.mem_write(ent + 0x70C, I(r.choice([mod, mod, 0]))); u.mem_write(mod + 0x44, I(r.choice([1, 1, 0])))
    for k in range(4): u.mem_write(ENTS + 0x74C * k + 0x70C, I(r.choice([mod, 0]))) if k != i else None
    st(u, SCRATCH + 0x7000, 1, logs=('s0', 's1', 's2'), rets=(r.choice([0, 1]),)); st(u, SCRATCH + 0x7100, 2)
    u.mem_write(0x7D6CF0, I(r.choice([0, SCRATCH + 0x7000, SCRATCH + 0x7000]))); u.mem_write(0x378620, I(SCRATCH + 0x7100))
    u.mem_write(0x6A84C4, I(r.choice([0, 5, 63, 64]))); u.mem_write(0x6A81C0, bytes(0x104))
    u.mem_write(SCRATCH + 0x100, rnd(r, 0x20))
    return [SCRATCH + 0x100, ent]
CASES += [
    dict(orig=0x024EF0, new='CL_AddBeamEntity', args=_fresh(beam), orig_regs={'eax': 0, 'ecx': 1}, out=PRINTOUT + TRACEOUT + [(ENTS, 0x74C * 4, 'bytes'), (0x6A81C0, 0x108, 'bytes')], n=300),
]
