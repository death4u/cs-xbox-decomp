"""w33: client entities (cl_ents.c: players, physents)"""
import struct
from difftest import SCRATCH
from w5util import patch_printf, PRINTOUT
from w4util import jmp, sym
from test_cl_parse_w21 import _fresh, I, F
import w18util
from w18util import clear_trace, TRACEOUT
st = w18util.stub
def rnd(r, k): return bytes(r.randrange(256) for _ in range(k))
ENTS = 0x0C400000; PM = SCRATCH + 0x40000; DL = 0x780DE0; TR = SCRATCH + 0x6000
def flash_common(r, u):
    u.mem_write(0x551890, I(ENTS)); u.mem_write(0x771224, I(r.randrange(4))); u.mem_write(0x778A64, I(r.randrange(1, 6)))
    for e in range(6):
        a = ENTS + 0x74C * e; u.mem_write(a, rnd(r, 0x74C))
        u.mem_write(a + 0x6C0, F(*[r.uniform(-4000, 4000) for _ in range(3)]))
        u.mem_write(a + 0x212, bytes([r.choice([0, 2, 4, 8, 0xC, 0x20, 0x22, 0x28, r.randrange(256)])]))
    u.mem_write(0x778A68, I(r.choice([0, 0x1234, 0x1234, 0x1234])))
    u.mem_write(DL, rnd(r, 0x500))
    for k in range(32): u.mem_write(DL + 0x28 * k + 0x20, I(r.choice([0, 1, 1, 7])))
    scr = SCRATCH + 0x5000; u.mem_write(scr, rnd(r, 0x28)); u.mem_write(scr + 0x20, I(r.choice([0, 1])))
    u.mem_write(0x7791EC, I(r.choice([0, DL + 0x28 * r.randrange(32), DL + 0x28 * r.randrange(32), scr])))
    st(u, SCRATCH + 0x7100, 20, logs=('s0',), rets=(r.choice([DL + 0x28 * r.randrange(32), scr, DL - 0x28]),))
    u.mem_write(0x371548, I(SCRATCH + 0x7100))
    u.mem_write(0x552C34, I(PM)); u.mem_write(PM, rnd(r, 0x244 + 0xD4 * 4))
    for k in range(4): u.mem_write(PM + 0x244 + 0xD4 * k + 0x34, I(r.choice([0, 0x777])))
    tr = bytearray(rnd(r, 0x44)); tr[0x10:0x14] = F(r.choice([0.0, 1.0, r.random()]))
    tr[0x14:0x20] = F(*[r.uniform(-4000, 4000) for _ in range(3)]); tr[0x30:0x34] = I(r.choice([-1, 0, 1, 2, 3]))
    u.mem_write(TR, bytes(tr)); jmp(u, 0x076030, sym('w33_playertrace'))
    v = [r.uniform(-1, 1) for _ in range(3)]
    u.mem_write(0x6E8890, F(*v)); u.mem_write(0x74A238, F(*[r.uniform(-30, 30) for _ in range(3)]))
    u.mem_write(0x74A290, struct.pack('<d', r.uniform(0, 1e4)))
    u.mem_write(0x6E88BC, I(r.randrange(-1 << 31, 1 << 31))); u.mem_write(0x778C8A, bytes([r.randrange(256)]))
def flash(r, u):
    clear_trace(u); patch_printf(u); flash_common(r, u)
    return []
FOUT = PRINTOUT + TRACEOUT + [(DL - 0x28, 0x528, 'bytes'), (SCRATCH + 0x5000, 0x28, 'bytes'), (0x7791EC, 4, 'bytes'), (0x6E88BC, 4, 'bytes'),
                              (0x778C8A, 1, 'bytes'), (PM + 0xBC, 4, 'bytes')]
CASES = [
    dict(orig=0x024B10, new='CL_PlayerFlashlight', args=_fresh(flash), out=FOUT, n=400),
]
def linkpl(r, u):
    clear_trace(u); patch_printf(u); flash_common(r, u)
    u.mem_write(0x74A064, I(m := r.randrange(4))); u.mem_write(0x74A060, I(pc := r.randrange(100, 200)))
    u.mem_write(0x749D20, I(r.choice([0, 0, 0, 3, 511, 512])))
    u.mem_write(0x3718D8 + 0xC, F(r.choice([0.0, 0.0, 1.0])))
    st(u, SCRATCH + 0x7200, 21, rets=(r.choice([0, 1]),)); u.mem_write(0x7D6CDC, I(r.choice([0, SCRATCH + 0x7200])))
    u.mem_write(0x74A280, struct.pack('<d', r.uniform(0, 1e4))); u.mem_write(0x74A144, F(*[r.uniform(-4000, 4000) for _ in range(3)]))
    fr = 0x74A2A0 + 0x1B60 * m
    for i in range(17):
        s = bytearray(rnd(r, 0xFB)); s[0x1C:0x20] = I(r.choice([pc, pc, pc, pc - 1])); s[0xC:0x10] = I(r.choice([0, 5, 5, 5]))
        s[0x14] = r.choice([0, 4, 8, 0xC, 0x20, 0x80, r.randrange(256)])
        u.mem_write(fr + 0x18 + 0xFB * i, bytes(s))
    for e in range(6, 18): u.mem_write(ENTS + 0x74C * e, I(r.choice([e, e - 1])) + rnd(r, 0x74C - 4))
    st(u, 0x023200, 1, logs=('eax',), rets=(r.choice([0, 0, 1]),)); st(u, 0x026740, 2, logs=('s0',)); st(u, 0x026920, 3, logs=('eax',))
    st(u, 0x07AAF0, 4, logs=('s0', 's1'), fpu='fld1'); st(u, 0x01C910, 5, logs=('edi', 'esi'))
    return []
CASES += [
    dict(orig=0x0254B0, new='CL_LinkPlayers', args=_fresh(linkpl), out=FOUT + [(ENTS, 0x74C * 18, 'bytes')], n=300),
]
