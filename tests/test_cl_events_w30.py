"""w30: client events (cl_events.c), svc_voicedata, PM_TraceTexture"""
import struct
from difftest import SCRATCH
from w11util import *
from w5util import patch_printf, PRINTOUT
from w4util import jmp, sym
from test_cl_parse_w21 import _fresh, I, F
import w18util
from w18util import clear_trace, TRACEOUT
st = w18util.stub
def rnd(r, k): return bytes(r.randrange(256) for _ in range(k))
def s0(b): return b + b'\0'
FB = lambda v: struct.unpack('<I', struct.pack('<f', v))[0]
EVOUT = [(0x77F7C4, 0x58 * 64, 'bytes')]
ENTS = 0x0C400000
def rf(r): return r.choice([0.0, 0.0, 1.5, -2.25, r.uniform(-4000, 4000), float('nan')])
def events(r, u):
    full = r.random() < 0.3
    for i in range(64):
        a = 0x77F7C4 + 0x58 * i
        u.mem_write(a, rnd(r, 0x58))
        u.mem_write(a, I(r.choice([0, 0, 5, 7, 2] if not full else [5, 7, 3]))[:2]); u.mem_write(a + 0x54, I(r.choice([0, 2, 3, 1])))
        u.mem_write(a + 8, F(r.choice([0.0, 0.0, 10.0, 500.0, 999.0, float('nan')])))
    u.mem_write(0x74A290, struct.pack('<d', r.uniform(0, 1000)))
def reset(r, u):
    u.mem_write(SCRATCH + 0x100, rnd(r, 0x60)); return [SCRATCH + 0x100 + r.choice([0, 2, 4])]
def fire(r, u):
    clear_trace(u); events(r, u)
    st(u, 0x031CC0, 1, logs=('r:ecx',), rets=(r.choice([0, SCRATCH + 0x3000, SCRATCH + 0x3000]),))
    st(u, 0x040C50, 2, logs=('s0', 'z1', 's2', 's3', 's4', 'z5'))
    st(u, SCRATCH + 0x7000, 3, logs=('s0',)); u.mem_write(SCRATCH + 0x3008, I(SCRATCH + 0x7000))
    for k in range(8): u.mem_write(0x771228 + 0x10 * k + 4, I(r.choice([0, SCRATCH + 0x200])))
    u.mem_write(SCRATCH + 0x200, b'events/ak47.sc\0'); u.mem_write(0x3719EC + 0xC, F(r.choice([0.0, 1.0])))
    return []
def setents(r, u):
    u.mem_write(0x551890, I(ENTS)); u.mem_write(0x778A5C, I(r.choice([1, 8, 32]))); u.mem_write(0x771224, I(r.randrange(8)))
    u.mem_write(0x74A064, I(m := r.randrange(4)))
    u.mem_write(0x74A2A0 + 0x1B60 * m + 0x10D0, rnd(r, 0x20))
    for e in range(34):
        b = ENTS + 0x74C * e
        for base in (0x103, 0x1FE):
            u.mem_write(b + base + 0x30, F(r.choice([1.0, 2.0, r.uniform(0, 5)])))
            u.mem_write(b + base + 0x67, F(rf(r), rf(r), rf(r)))
        if r.random() < 0.3: u.mem_write(b + 0x103 + 0x30, bytes(u.mem_read(b + 0x1FE + 0x30, 4)))
    return m
def velocity(r, u):
    setents(r, u); u.mem_write(SCRATCH + 0x100, rnd(r, 12))
    return [r.choice([-1, 0, 1, 2, 3, 5, 8, 9, 32, 33, u.mem_read(0x771224, 1)[0] + 1]), SCRATCH + 0x100]
CASES = [
    dict(orig=0x031170, new='CL_ResetEvent', args=_fresh(reset), orig_regs={'esi': 0}, out=[(SCRATCH + 0x100, 0x60, 'bytes')], n=20),
    dict(orig=0x0312D0, new='CL_FireEvents', args=_fresh(fire), out=EVOUT + TRACEOUT, n=300),
    dict(orig=0x0311D0, new='CL_GetEntityVelocity', args=_fresh(velocity), orig_regs={'eax': 0, 'edx': 1}, out=[(SCRATCH + 0x100, 12, 'bytes')], n=500),
]
def parseevent(r, u, reliable=False):
    clear_trace(u); patch_printf(u, 0x05BD30); events(r, u)
    m = setents(r, u)
    u.mem_write(SCRATCH + 0x40, I(0x5550))
    st(u, 0x046070, 1, logs=('r:ecx',), rets=(SCRATCH + 0x40,))
    jmp(u, 0x0448F0, sym('w30_parsedelta'))
    n = r.choice([0, 1, 3, 10]); pe = SCRATCH + 0x2000
    u.mem_write(0x74A2A0 + 0x1B60 * m + 0x1B20, I(n)); u.mem_write(0x74A2A0 + 0x1B60 * m + 0x1B20 + 0x24, I(pe))
    for i in range(n):
        a = pe + 0xFB * i; u.mem_write(a, rnd(r, 0xFB))
        u.mem_write(a + 0xA, I(r.choice([-1, 0, 1, 2, 5, 8, 20, 33]))[:2]); u.mem_write(a + 0x8F, I(r.choice([0, 1, 2])))
        u.mem_write(a + 0x44, F(*[rf(r) for _ in range(3)])); u.mem_write(a + 0x50, F(*[r.choice([0.0, 190.0, -200.0, r.uniform(-400, 400)]) for _ in range(3)]))
    b = Bits()
    def args():
        b.put(sel := r.randrange(16), 4)
        if sel & 1: b.put(r.randrange(64), 6)
        for bit in (2, 4):
            if sel & bit:
                for _ in range(3):
                    v = r.randrange(8); b.put(v, 3)
                    if v >= 2: b.put(r.randrange(4096), 12)
        if sel & 8:
            b.put(r.randrange(256), 8); v = r.randrange(8); b.put(v, 3)
            if v >= 2: b.put(r.randrange(4096), 12)
            b.put(r.randrange(256), 8)
    if reliable:
        b.put(r.randrange(1024), 10); args()
        b.put(d := r.randrange(2), 1)
        if d: b.put(r.choice([0, 50, 65535, r.randrange(65536)]), 16)
    else:
        b.put(k := r.randrange(0, 8), 5)
        for _ in range(k):
            b.put(r.randrange(1024), 10)
            b.put(h := r.choice([0, 1, 1]), 1)
            if h: b.put(r.choice([0, 1, 2, 5, 9, 2047]), 11)
            b.put(d := r.randrange(2), 1)
            if d: args()
            b.put(d := r.randrange(2), 1)
            if d: b.put(r.choice([0, 50, 65535, r.randrange(65536)]), 16)
    data = b.bytes() + bytes(4)
    set_msg(u, data[:r.choice([len(data)] * 6 + [r.randrange(len(data) + 1)])], bitreading=False)
    return []
CASES += [
    dict(orig=0x031420, new='CL_ParseEvent', args=_fresh(parseevent), out=PRINTOUT + MSGOUT + TRACEOUT + EVOUT, n=500),
    dict(orig=0x031780, new='CL_ParseReliableEvent', args=_fresh(lambda r, u: parseevent(r, u, True)), out=PRINTOUT + MSGOUT + TRACEOUT + EVOUT, n=300),
]
def voice(r, u):
    clear_trace(u)
    u.mem_write(0x74A064, I(m := r.randrange(4))); u.mem_write(0x74A2A0 + 0x1B60 * m + 0x1B56, rnd(r, 2))
    u.mem_write(0x778A70, I(r.choice([0, 10, 40]))); u.mem_write(0x771224, I(r.randrange(8)))
    st(u, 0x101F40, 1); st(u, 0x1026A0, 2, logs=('edx',), rets=(r.choice([-1, 3]),)); st(u, 0x102620, 3, logs=('edi',), rets=(r.choice([-1, 4]),))
    st(u, 0x102760, 4, logs=('s0', 'z1', 's2'))
    size = r.choice([0, 1, 16, 100, 0x2000, 0x2001, 0x8001, 0xFFFF])
    data = bytes([r.choice([0, 1, 2, 5, 9, 38, 39, 255])]) + I(size)[:2] + rnd(r, min(size, 0x2100))
    set_msg(u, data[:r.choice([len(data)] * 6 + [r.randrange(len(data) + 1)])], bitreading=False)
    return []
CASES += [
    dict(orig=0x031B80, new='CL_ParseVoiceData', args=_fresh(voice), out=MSGOUT + TRACEOUT + [(0x74A2A0, 0x1B60 * 4, 'bytes')], n=300),
]
PM = SCRATCH + 0x20000
def trace(r, u):
    clear_trace(u)
    u.mem_write(0x552C34, I(PM)); u.mem_write(PM + 0x240, I(np := r.choice([0, 1, 3, 4])))
    for k in range(4):
        pe = PM + 0x244 + 0xD4 * k; mod = SCRATCH + 0x30000 + 0x200 * k
        u.mem_write(pe, rnd(r, 0xD4)); u.mem_write(pe + 0x30, I(r.choice([0, mod, mod, mod])))
        u.mem_write(pe + 0x24, F(*[r.uniform(-500, 500) for _ in range(3)]))
        u.mem_write(pe + 0x54, F(*[r.choice([0.0, 0.0, r.uniform(-180, 180)]) for _ in range(3)]))
        u.mem_write(mod, rnd(r, 0x100)); u.mem_write(mod + 0x44, I(r.choice([0, 0, 0, 1]))); u.mem_write(mod + 0xA4, I(r.choice([0, 0x5000, 0x5000])))
        u.mem_write(mod + 0xD8, I(r.randrange(10))); u.mem_write(mod + 0xE0, F(*[r.uniform(-40, 40) for _ in range(3)]))
    patch_printf(u); jmp(u, 0x0770C0, sym('w30_surfatpoint')); u.mem_write(SCRATCH + 0xF0, I(r.choice([0, SCRATCH + 0x100])))
    u.mem_write(SCRATCH + 0x100 + 0x2C, I(SCRATCH + 0x140)); u.mem_write(SCRATCH + 0x140 + 0x24, I(0x12345678))
    u.mem_write(SCRATCH + 0x200, F(*[r.uniform(-4000, 4000) for _ in range(6)]))
    return [r.choice([-1, 0, 1, 2, 3, 4]), SCRATCH + 0x200, SCRATCH + 0x20C]
CASES += [
    dict(orig=0x031F40, new='PM_TraceTexture', args=_fresh(trace), ret='eax', out=PRINTOUT, n=500),
]
