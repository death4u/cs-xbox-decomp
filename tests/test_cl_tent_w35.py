"""w35: client temp entities (cl_tent.c)"""
import struct
from difftest import SCRATCH
from w5util import patch_printf, PRINTOUT, patch_reglog
from w4util import jmp, sym
from test_cl_parse_w21 import _fresh, I, F
from w11util import stub
def rnd(r, k): return bytes(r.randrange(256) for _ in range(k))
D = lambda v: struct.pack('<d', v)
TE, TS, N = 0x3AEF00, 0x790, 250
def lists(r, u, nfree=None):
    """random free and active lists over random temp entities"""
    idx = r.sample(range(N), 12); nf = r.randrange(0, 6) if nfree is None else nfree
    fr, ac = idx[:nf], idx[nf:nf + r.randrange(0, 7)]
    for k in idx: u.mem_write(TE + TS * k, rnd(r, TS))
    for l, head in ((fr, 0x4251A0), (ac, 0x4251A4)):
        u.mem_write(head, I(TE + TS * l[0] if l else 0))
        for j, k in enumerate(l):
            u.mem_write(TE + TS * k + 0x2C, I(TE + TS * l[j + 1] if j + 1 < len(l) else 0)); u.mem_write(TE + TS * k + 0x30, I(r.choice([0, 1])))
    u.mem_write(0x74A290, D(r.uniform(0, 1000)))
    u.mem_write(SCRATCH + 0x100, F(*[r.uniform(-4000, 4000) for _ in range(3)]))
def alloc(r, u):
    lists(r, u); return [SCRATCH + 0x100, r.choice([0, SCRATCH + 0x200, SCRATCH + 0x200])]
def alloc1(r, u):
    lists(r, u); return [SCRATCH + 0x100]
def init(r, u):
    u.mem_write(TE, rnd(r, 0x1000)); u.mem_write(0x4251A0, rnd(r, 8)); return []
TEOUT = [(TE, TS * N, 'bytes'), (0x4251A0, 8, 'bytes')]
def prep(r, u):
    lists(r, u); e = TE + TS * r.randrange(N); u.mem_write(e, rnd(r, TS)); return [e, r.randrange(1 << 31)]
SFX = SCRATCH + 0x800
def playsound(r, u):
    patch_printf(u); stub(u, 0x100F10, 'w21_dynsound')
    for k in range(49):
        u.mem_write(SFX + 0x10 * k, b'sfx%d\0' % k); u.mem_write(0x748674 + 4 * k, I(SFX + 0x10 * k))
    e = TE + TS * r.randrange(N); u.mem_write(e, rnd(r, TS))
    u.mem_write(e + 0x20, I(r.choice([0, 1, 2, 3, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x80, 0x20, 0x81, 200])))
    u.mem_write(e + 0x98, F(r.choice([0.0, 50.0, -150.0, 199.9, 200.0, -500.0, r.uniform(-1000, 1000)])))
    u.mem_write(e + 0x704, F(*[r.uniform(-4000, 4000) for _ in range(3)]))
    return [e, struct.unpack('<I', F(r.choice([0.0, -1.0, 0.5, 1.0])))[0]]
def addvis(r, u):
    patch_printf(u); stub(u, 0x0779E0, 'w35_pvsnode')
    u.mem_write(0x7D6CF0, I(r.choice([0, sym('w35_addentity')]))); u.mem_write(SCRATCH + 0x7F08, I(r.choice([0, 1]))); u.mem_write(SCRATCH + 0x7F0C, I(r.choice([0, 1])))
    w = SCRATCH + 0x300; u.mem_write(0x778A68, I(w)); u.mem_write(w + 0xA4, I(r.randrange(1 << 31)))
    m = SCRATCH + 0x400; u.mem_write(m, rnd(r, 0x80))
    e = SCRATCH + 0x1000; u.mem_write(e, rnd(r, 0x74C)); u.mem_write(e + 0x70C, I(r.choice([0, m, m])))
    u.mem_write(0x749D20, I(r.choice([0, 5, 511, 512])))
    return [e]
def update(r, u):
    patch_printf(u); u.mem_write(0x778A68, I(r.choice([0, SCRATCH]))); u.mem_write(0x7D6D2C, I(r.choice([0, sym('w35_tentupdate')])))
    u.mem_write(0x74A290, D(r.uniform(0, 1000))); u.mem_write(0x74A298, D(r.uniform(0, 1000))); u.mem_write(0x6A9500, F(r.uniform(0, 1000)))
    return []
CASES = [
    dict(orig=0x03A8A0, new='CL_TempEntInit', args=init, out=TEOUT, n=3),
    dict(orig=0x03A8F0, new='CL_PrepareTEnt', args=prep, orig_regs={'esi': 0}, out=TEOUT, n=30),
    dict(orig=0x03A950, new='CL_TempEntAlloc', args=alloc, out=TEOUT, ret='eax', n=60),
    dict(orig=0x03A9C0, new='CL_TempEntAllocNoModel', args=alloc1, out=TEOUT, ret='eax', n=40),
    dict(orig=0x03AA30, new='CL_TempEntAllocHigh', args=alloc, out=TEOUT, ret='eax', n=80),
    dict(orig=0x03AAB0, new='CL_TempEntPlaySound', args=_fresh(playsound), out=PRINTOUT, n=600),
    dict(orig=0x03AE00, new='CL_TEntAddVisible', args=_fresh(addvis), out=PRINTOUT + [(SCRATCH + 0x1000, 0x74C, 'bytes'), (0x749D20, 4, 'bytes'), (0x785BC0, 0x800, 'bytes')], ret='eax', n=200),
    dict(orig=0x03AF20, new='CL_TempEntUpdate', args=_fresh(update), out=PRINTOUT, n=50),
]
def initte(r, u):
    patch_printf(u); patch_reglog(u, 0x0422A0, 1); stub(u, 0x100CF0, 'w35_findname'); jmp(u, 0x0C40B0, sym('w5_strlog1'))
    stub(u, 0x048E40, 'w35_modfindname'); stub(u, 0x048F30, 'w35_modload')
    u.mem_write(0x5526B4, I(r.choice([0, 1, 1]))); u.mem_write(0x37B100, F(r.choice([0.0, 0.0, 1.0])))
    u.mem_write(0x748674, rnd(r, 0xC4)); u.mem_write(SCRATCH + 0x6000, rnd(r, 0x400)); u.mem_write(TE, rnd(r, 0x100))
    return []
CASES += [
    dict(orig=0x033DE0, new='CL_InitTEnts', args=_fresh(initte), out=PRINTOUT + TEOUT + [(0x748674, 0xC4, 'bytes'), (SCRATCH + 0x6000, 0x400, 'bytes')], n=10),
]
def ricsnd(r, u):
    patch_printf(u); stub(u, 0x100F10, 'w21_dynsound')
    for k in range(49):
        u.mem_write(SFX + 0x10 * k, b'sfx%d\0' % k); u.mem_write(0x748674 + 4 * k, I(SFX + 0x10 * k))
    u.mem_write(SCRATCH + 0x100, F(*[r.uniform(-4000, 4000) for _ in range(3)]))
    return [SCRATCH + 0x100]
def tracer(r, u):
    patch_printf(u); u.mem_write(0x3714FC, I(sym('w35_tracerparticles')))
    u.mem_write(0x372014, F(r.choice([0.0, -1.0, 3.0, 6000.0, r.uniform(0, 9000)]))); u.mem_write(0x372028, F(r.choice([0.0, 30.0, r.uniform(-50, 50)])))
    s = [r.uniform(-4000, 4000) for _ in range(3)]
    u.mem_write(SCRATCH + 0x100, F(*s)); u.mem_write(SCRATCH + 0x10C, F(*[x + r.choice([0.0, r.uniform(-3000, 3000)]) for x in s]))
    return [SCRATCH + 0x100, SCRATCH + 0x10C]
CASES += [
    dict(orig=0x034740, new='R_RicochetSound', args=_fresh(ricsnd), out=PRINTOUT, n=100),
    dict(orig=0x034810, new='R_TracerEffect', args=_fresh(tracer), out=PRINTOUT + [(SCRATCH + 0x100, 0x18, 'bytes'), (0x372014, 4, 'bytes')], n=500),
]
