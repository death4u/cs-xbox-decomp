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
FB = lambda v: struct.unpack('<I', struct.pack('<f', v))[0]
EVOUT = [(0x77F7C4, 0x58 * 64, 'bytes')]
def events(r, u):
    full = r.random() < 0.5
    for i in range(64):
        a = 0x77F7C4 + 0x58 * i
        u.mem_write(a, rnd(r, 0x58))
        u.mem_write(a, I(r.choice([0, 0, 5, 7] if not full else [5, 7, 300]))[:2]); u.mem_write(a + 0x54, I(r.choice([0, 2, 3, 1])))
    u.mem_write(0x74A290, struct.pack('<d', r.uniform(0, 1000)))
    u.mem_write(SCRATCH + 0x100, rnd(r, 0x48))
def queue(r, u):
    events(r, u)
    return [r.choice([0, 2, 3, 0x22, 1]), r.choice([1, 300, 0x12345]), FB(r.choice([0.0, 0.0, 0.5, r.uniform(0, 3)])), SCRATCH + 0x100]
HOOKS = [b'events/ak47.sc', b'EVENTS/AK47.SC', b'events/usp.sc', b'', b'a']
def hooks(r, u):
    n = r.randrange(0, 5); base = SCRATCH + 0x3000
    u.mem_write(0x5518C0, I(base if n else 0))
    for i in range(n):
        a = base + 0x40 * i; u.mem_write(a + 0x10, s0(r.choice(HOOKS))); u.mem_write(a, I(a + 0x40 if i + 1 < n else 0, a + 0x10, 0x1000 + i))
    u.mem_write(SCRATCH + 0x200, s0(r.choice(HOOKS + [b'events/m4a1.sc'])))
def findhook(r, u):
    hooks(r, u); return [r.choice([SCRATCH + 0x200] * 5 + [0])]
def hookevent(r, u):
    clear_trace(u); patch_printf(u); patch_heap(u); hooks(r, u)
    st(u, SCRATCH + 0x7000, 1, logs=('z0',)); u.mem_write(0x3785D4, I(SCRATCH + 0x7000))
    return [r.choice([SCRATCH + 0x200] * 5 + [0]), r.choice([0x5555, 0x5555, 0])]
def freehooks(r, u):
    clear_trace(u); hooks(r, u); st(u, 0x22C609, 1, logs=('s0',)); return []
def txfer(r, u):
    clear_trace(u); patch_printf(u, 0x05BD30); st(u, 0x0285F0, 1, logs=('s0', 'z1'))
    set_msg(u, r.choice([b'file.wad\0', b'\0', b'']), bitreading=False); return []
def playback(r, u):
    events(r, u)
    u.mem_write(SCRATCH + 0x200, F(*[r.uniform(-1e3, 1e3) for _ in range(6)]))
    return [r.choice([0, 2, 0x20, 0x22, 3]), 0x1234, r.choice([1, 300]), FB(r.choice([0.0, 0.25])), SCRATCH + 0x200, SCRATCH + 0x20C,
            FB(r.uniform(-9, 9)), FB(r.uniform(-9, 9)), r.randrange(1 << 31), r.randrange(-5, 5), r.choice([0, 1]), r.choice([0, 1, 7])]
CASES += [
    dict(orig=0x031390, new='CL_QueueEvent', args=_fresh(queue), orig_regs={'ebx': 0}, out=EVOUT, n=300),
    dict(orig=0x031CC0, new='CL_FindEventHook', args=_fresh(findhook), orig_regs={'ecx': 0}, ret='eax', out=[], n=300),
    dict(orig=0x031D40, new='CL_HookEvent', args=_fresh(hookevent), out=PRINTOUT + TRACEOUT + HEAPOUT + [(SCRATCH + 0x3000, 0x140, 'bytes'), (0x5518C0, 4, 'bytes')], n=300),
    dict(orig=0x031DD0, new='CL_FreeEventHooks', args=_fresh(freehooks), out=TRACEOUT + [(0x5518C0, 4, 'bytes')], n=50),
    dict(orig=0x031E10, new='CL_ParseFileTxferFailed', args=_fresh(txfer), out=PRINTOUT + TRACEOUT + MSGOUT, n=30),
    dict(orig=0x031E40, new='CL_PlaybackEvent', args=_fresh(playback), out=EVOUT, n=300),
]
def pings(r, u):
    u.mem_write(0x7791F0, rnd(r, 0x24C * 32))
    b = Bits()
    for j in range(r.randrange(0, 6)): b.put(1, 1).put(r.randrange(32), 5).put(r.randrange(4096), 12).put(r.randrange(128), 7)
    b.put(0, 1)
    data = b.bytes() + bytes(4)
    # (never cut short: past the end the original's MSG_ReadBit returns 1 (and sets msg_badread), so the 1-bit loop
    # never ends on either side; a cut message used to run both into the instruction limit and compare as equal)
    set_msg(u, data, bitreading=False); u.mem_write(0x748404, I(0))
    return []
def director(r, u):
    clear_trace(u); st(u, SCRATCH + 0x7000, 1, logs=('s0', 'z1')); u.mem_write(0x7D6D38, I(r.choice([0, SCRATCH + 0x7000])))
    data = bytes([r.randrange(20)]) + rnd(r, 20)
    set_msg(u, data[:r.choice([len(data)] * 5 + [0])], bitreading=False); return []
def timescale(r, u):
    u.mem_write(0x78578C, I(r.choice([0, 1]))); u.mem_write(0x785458, I(r.choice([0, 1])))
    set_msg(u, F(r.choice([0.1, 0.05, 1.0, 2.0, 0.5, float('nan'), -1.0])), bitreading=False); return []
CASES += [
    dict(orig=0x0319A0, new='CL_ParsePings', args=_fresh(pings), out=MSGOUT + [(0x7791F0, 0x24C * 32, 'bytes')], n=300),
    dict(orig=0x031AA0, new='CL_ParseDirector', args=_fresh(director), out=MSGOUT + TRACEOUT, n=100),
    dict(orig=0x031B00, new='CL_ParseTimeScale', args=_fresh(timescale), out=MSGOUT + [(0x377D00, 4, 'bytes')], n=100),
]
