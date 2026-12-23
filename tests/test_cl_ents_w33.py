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
MODS = SCRATCH + 0x3000
def mkmods(r, u):
    for k in range(4):
        m = MODS + 0x300 * k; name = bytes(r.choice(b'abcdefghij*/.') for _ in range(r.choice([0, 1, 5, 31, 32, 33, 40]))) + b'\0'
        u.mem_write(m, rnd(r, 0x300)); u.mem_write(m, name)
        u.mem_write(m + 0x44, I(r.choice([0, 1, 3, 3]))); u.mem_write(m + 0x50, I(r.choice([0, 0x200, r.randrange(1 << 16)])))
        u.mem_write(m + 0x100, I(r.choice([0, 0, 7])))
    st(u, 0x02C200, 30, logs=('edi',), rets=[MODS + 0x300 * r.randrange(4) for _ in range(64)])
def mkstate(r, a):
    s = bytearray(rnd(r, 0xFB)); s[0xA:0xC] = I(r.choice([-1, 0, 1, 3, 8, 9, 40]))[:2]
    s[6] = r.choice([0, 1, 2, 3, 4, 4]); s[0x12:0x14] = I(r.choice([0, -1, -2, -16, 5]))[:2]
    s[0xC:0x10] = I(r.choice([0, 1, 2, 3])); s[9] = r.choice([0, 0, 1, 2, 3])
    if r.random() < 0.3: s[0x7B:0x7F] = F(0.0); s[0x87:0x8B] = F(r.choice([0.0, 1.0]))
    if r.random() < 0.2: s[0x73:0x7F] = s[0x7F:0x8B]
    return bytes(s)
def addstate(r, u):
    clear_trace(u); u.mem_write(0x778A5C, I(r.choice([1, 8, 16]))); mkmods(r, u)
    u.mem_write(SCRATCH + 0x100, mkstate(r, 0)); u.mem_write(SCRATCH + 0x400, rnd(r, 0xD4))
    return [SCRATCH + 0x100, SCRATCH + 0x400]
CASES += [
    dict(orig=0x0258C0, new='CL_AddStateToPhysEnt', args=_fresh(addstate), orig_regs={'esi': 1}, out=TRACEOUT + [(SCRATCH + 0x400, 0xD4, 'bytes')], n=400),
]
CLM = 0x78A6E0
def solid(r, u):
    clear_trace(u); u.mem_write(0x778A5C, I(r.choice([1, 8, 16]))); mkmods(r, u)
    u.mem_write(0x771224, I(r.randrange(4))); u.mem_write(0x778A68, I(r.choice([0, MODS + 0x300])))
    u.mem_write(0x552C34, I(0x1234)); u.mem_write(0x551DFC, F(*[r.uniform(-1, 1) for _ in range(3)]))
    u.mem_write(0x74A064, I(m := r.randrange(4)))
    n = r.choice([0, 1, 5, 20, 80]); pe = SCRATCH + 0x20000
    u.mem_write(0x74A2A0 + 0x1B60 * m + 0x1B20, I(n)); u.mem_write(0x74A2A0 + 0x1B60 * m + 0x1B20 + 0x24, I(pe))
    for i in range(n): u.mem_write(pe + 0xFB * i, mkstate(r, 0))
    u.mem_write(CLM, rnd(r, 0x400))
    u.mem_write(CLM + 0x240, I(r.choice([0, 598]))); u.mem_write(CLM + 0x1F324, I(r.choice([0, 62]))); u.mem_write(CLM + 0x22828, I(0))
    if r.random() < 0.5:   # counts left over: the function resets them
        pass
    return []
CASES += [
    dict(orig=0x025BF0, new='CL_SetSolidEntities', args=_fresh(solid), out=TRACEOUT + [(0x552C34, 4, 'bytes'), (CLM, 0x2282C + 0xD4 * 40, 'bytes')], n=200),
]
def setuppred(r, u):
    clear_trace(u); u.mem_write(0x551890, I(ENTS)); u.mem_write(0x771224, I(r.randrange(17)))
    u.mem_write(0x74A064, I(m := r.randrange(4))); u.mem_write(0x74A060, I(pc := r.randrange(100, 200)))
    fr = 0x74A2A0 + 0x1B60 * m
    for i in range(17):
        s = bytearray(rnd(r, 0xFB)); s[0x1C:0x20] = I(r.choice([pc, pc, pc, pc - 1])); s[0xC:0x10] = I(r.choice([0, 5, 5, 5]))
        s[0x14] = r.choice([0, 0x80, r.randrange(256)]); u.mem_write(fr + 0x18 + 0xFB * i, bytes(s))
    for e in range(18): u.mem_write(ENTS + 0x74C * e, rnd(r, 0x74C))
    u.mem_write(0x3AE3D0, rnd(r, 0x28 * 17)); st(u, 0x026920, 3, logs=('eax',))
    return [r.choice([0, 1])]
CASES += [
    dict(orig=0x025EC0, new='CL_SetUpPlayerPrediction', args=_fresh(setuppred), out=TRACEOUT + [(0x3AE3D0, 0x28 * 17, 'bytes'), (0x552C34, 4, 'bytes')], n=300),
]
def solidpl(r, u):
    clear_trace(u); u.mem_write(0x771224, I(r.randrange(17))); u.mem_write(0x74A064, I(m := r.randrange(4)))
    u.mem_write(0x371A78 + 0xC, F(r.choice([0.0, 1.0, 1.0])))
    fr = 0x74A2A0 + 0x1B60 * m
    for i in range(17): u.mem_write(fr + 0x18 + 0xFB * i, rnd(r, 0xFB))
    pp = bytearray(rnd(r, 0x28 * 17))
    for i in range(17):
        pp[0x28 * i + 0xC:0x28 * i + 0x10] = I(r.choice([0, 1])); pp[0x28 * i + 4:0x28 * i + 8] = I(r.choice([0, 2, 3]))
        pp[0x28 * i + 8:0x28 * i + 0xC] = I(r.randrange(4))
    u.mem_write(0x3AE3D0, bytes(pp))
    u.mem_write(0x552C34, I(CLM)); u.mem_write(CLM + 0x240, I(r.randrange(0, 20))); u.mem_write(CLM + 0x244, rnd(r, 0xD4 * 40))
    return [r.choice([-1, r.randrange(17)])]
CASES += [
    dict(orig=0x026000, new='CL_SetSolidPlayers', args=_fresh(solidpl), out=TRACEOUT + [(CLM + 0x240, 4 + 0xD4 * 40, 'bytes')], n=300),
]
def aiments(r, u):
    clear_trace(u); u.mem_write(0x551890, I(ENTS)); n = r.choice([0, 1, 3, 4, 5, 9, 17])
    u.mem_write(0x749D20, I(n))
    for e in range(18):
        a = ENTS + 0x74C * e; u.mem_write(a, rnd(r, 0x74C))
        u.mem_write(a + 0x214, I(r.choice([0, 0, r.randrange(18)]))[:2]); u.mem_write(a + 0x206, bytes([r.choice([12, 12, 0, 5])]))
    u.mem_write(0x785BC0, b''.join(I(ENTS + 0x74C * r.randrange(18)) for _ in range(20)))
    return []
CASES += [
    dict(orig=0x026290, new='CL_MoveAiments', args=_fresh(aiments), out=[(ENTS, 0x74C * 18, 'bytes')], n=200),
]
def emit(r, u):
    clear_trace(u); u.mem_write(0x7812E0, I(r.choice([5, 5, 5, 4]))); u.mem_write(0x74A05C, I(r.choice([1, 1, 1, 0])))
    u.mem_write(0x74A064, I(m := r.randrange(4))); u.mem_write(0x74A2A0 + 0x1B60 * m + 0x10, I(r.choice([0, 0, 0, 1])))
    u.mem_write(0x749D20, I(77)); u.mem_write(0x6A84C4, I(5)); u.mem_write(0x7D6D4C, I(7))
    u.mem_write(0x371CF0, I(r.choice([64, 32, 16]))); u.mem_write(0x781330, I(r.randrange(0, 100000)))
    u.mem_write(0x765890, rnd(r, 0x4C * 65)); u.mem_write(0x78578C, I(r.choice([0, 1]))); u.mem_write(0x6E7FF0, I(5))
    u.mem_write(0x778A68, I(0x4321))
    st(u, 0x026450, 1, fpu='fld1', logs=('m:0x7D6D4C',)); st(u, 0x048DB0, 2, logs=('esi', 'edi'), rets=(0x777,)); st(u, 0x03CF30, 3, logs=('eax', 'edx'), rets=(0x888,))
    st(u, 0x077AA0, 4, logs=('edi', 'ebx')); st(u, 0x0254B0, 5); st(u, 0x024FE0, 6); st(u, 0x026290, 7); st(u, SCRATCH + 0x7000, 8)
    u.mem_write(0x7D6CF4, I(r.choice([0, SCRATCH + 0x7000]))); st(u, 0x03AF20, 9); st(u, 0x052380, 10, logs=('m:0x6E7FF0',)); st(u, 0x0312D0, 11, logs=('m:0x7D6D4C',))
    return []
CASES += [
    dict(orig=0x0264E0, new='CL_EmitEntities', args=_fresh(emit), out=TRACEOUT + [(0x749D20, 4, 'bytes'), (0x6A84C4, 4, 'bytes'), (0x7D6D4C, 4, 'bytes'), (0x765890, 0x4C * 65, 'bytes'), (0x6E7FF0, 4, 'bytes')], n=200),
]
