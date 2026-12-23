"""w35: client prediction (cl_pred.c) continued"""
import struct
from difftest import SCRATCH
from w5util import patch_printf, PRINTOUT, patch_reglog
from w4util import jmp, sym
from test_cl_parse_w21 import _fresh, I, F
from w11util import stub
def rnd(r, k): return bytes(r.randrange(256) for _ in range(k))
D = lambda v: struct.pack('<d', v)
PMA = 0x78A6E0
SAMPLES = [b'player/pl_step1.wav', b'!3', b'!0', b'*weapons/ak47-1.wav', b'x' * 70, b'']
def sound(r, u, regs=False):
    patch_printf(u); stub(u, 0x100F10, 'w21_dynsound'); stub(u, 0x1011C0, 'w21_statsound'); patch_reglog(u, 0x0205F0, 5, 'esi')
    u.mem_write(0x552C34, I(PMA)); u.mem_write(PMA, I(r.randrange(-1, 32))); u.mem_write(PMA + 0x38, F(*[r.uniform(-4000, 4000) for _ in range(3)]))
    u.mem_write(PMA + 0x4BA64, I(r.choice([0, 1, 1, 1])))
    u.mem_write(0x74A290, D(r.uniform(0, 1000))); u.mem_write(0x3AEEE4, F(r.uniform(0, 1000))); u.mem_write(0x785454, I(r.choice([0, 1])))
    for k in range(8):
        u.mem_write(SCRATCH + 0x600 + 0x20 * k, b'SENT%d_%s\0' % (k, b'abc' * k)); u.mem_write(0x5DF780 + 4 * k, I(SCRATCH + 0x600 + 0x20 * k))
    s = r.choice(SAMPLES); u.mem_write(SCRATCH + 0x400, s + b'\0')
    u.mem_write(SCRATCH + 0x500, rnd(r, 0x48))
    flags = r.choice([0, 0x10, 0x10, 0x20, 0x11]) if s[:1] == b'!' else r.choice([0, 0, 2, 0x20])
    a = [r.choice([0, 1, 2, 4, 6, 6, 7]), SCRATCH + 0x400, struct.unpack('<I', F(r.uniform(0, 1)))[0], struct.unpack('<I', F(r.uniform(0, 4)))[0], flags, r.randrange(50, 200)]
    if regs: return [SCRATCH + 0x400, SCRATCH + 0x500] + [a[0]] + a[2:]
    return a
SNDOUT = PRINTOUT + [(0x3AEEE4, 4, 'bytes'), (0x5518C4, 4, 'bytes')]
CASES = [
    dict(orig=0x0321C0, new='CL_PM_PrepSound', args=_fresh(lambda r, u: sound(r, u, True)), orig_regs={'eax': 0, 'edi': 1}, out=SNDOUT + [(SCRATCH + 0x500, 0x48, 'bytes')], n=200),
    dict(orig=0x032270, new='CL_PM_PlaySound', args=_fresh(sound), out=SNDOUT, n=200),
    dict(orig=0x032310, new='CL_PM_PlaySoundNoPos', args=_fresh(sound), out=SNDOUT, n=200),
]
def runcmd(r, u):
    u.mem_write(0x552C34, I(PMA))
    u.mem_write(PMA, rnd(r, 0x240)); u.mem_write(PMA + 0x4190C, rnd(r, 0x34)); u.mem_write(PMA + 0x4B8A4, rnd(r, 0x100)); u.mem_write(PMA + 0x4BA64, rnd(r, 0x14))
    for k in range(12): u.mem_write(PMA + 0x244 + 0xD4 * k + 0x50, I(r.randrange(-5, 1000)))
    u.mem_write(0x778A5C, I(r.choice([1, 2, 16]))); u.mem_write(0x74A068, I(r.choice([-5, 0, 1, 100]))); u.mem_write(0x78578C, I(r.choice([0, 0, 3])))
    ph = r.choice([b'', b'slj\\1', b'abc' * 100]); u.mem_write(0x785650, ph[:255] + b'\0')
    u.mem_write(0x6A9508, I(r.randrange(-1 << 31, 1 << 31)))
    u.mem_write(0x7D6CB8, I(r.choice([sym('w35_clientmove')] * 4 + [0]))); u.mem_write(0x7D6D04, I(sym('w35_postruncmd')))
    u.mem_write(0x7D6D4C, I(5))
    mv = bytearray(rnd(r, 0x240 * 8))
    for k in range(8): mv[0x240 * k + 0xE0:0x240 * k + 0xE4] = I(r.choice([-1, 0, 1, 2, 5, 11]))
    u.mem_write(SCRATCH + 0x18000, bytes(mv)); u.mem_write(SCRATCH + 0x20000, bytes(0x2000)); u.mem_write(SCRATCH + 0x30000, bytes(0xB800))
    fr = bytearray(rnd(r, 0xB4C)); fr[0xA:0xC] = struct.pack('<h', r.randrange(-2, 33))
    for o in (0x14C, 0x150, 0x154): fr[o:o + 4] = I(r.randrange(-100000, 100000))
    u.mem_write(SCRATCH + 0x1000, bytes(fr)); u.mem_write(SCRATCH + 0x2000, rnd(r, 0xB4C))
    cmd = bytearray(rnd(r, 0x34)); cmd[2] = r.choice([0, 1, 10, 50, 51, 100, 101, 200, 255, r.randrange(256)])
    u.mem_write(SCRATCH + 0x3000, bytes(cmd)); u.mem_write(SCRATCH + 0x3100, D(r.uniform(0, 5000)))
    return [SCRATCH + 0x1000, SCRATCH + 0x2000, SCRATCH + 0x3000, r.choice([0, 1]), SCRATCH + 0x3100, r.randrange(1 << 32)]
RUNOUT = [(SCRATCH + 0x2000, 0xB4C, 'bytes'), (SCRATCH + 0x3100, 8, 'bytes'), (SCRATCH + 0x7F00, 8, 'bytes'), (SCRATCH + 0x20000, 0x2000, 'bytes'),
          (SCRATCH + 0x30000, 0xB800, 'bytes'), (0x371FEC, 4, 'bytes'), (0x7D6D4C, 4, 'bytes'), (PMA, 0x240, 'bytes'), (PMA + 0x4190C, 0x34, 'bytes'),
          (PMA + 0x4B8A4, 0x100, 'bytes'), (PMA + 0x4BA64, 0x14, 'bytes')]
CASES += [
    dict(orig=0x032560, new='CL_RunUsercmd', args=_fresh(runcmd), out=RUNOUT, n=300),
]
def predict(r, u):
    patch_printf(u); stub(u, 0x032560, 'w35_runusercmd'); jmp(u, 0x041F90, sym('w5_ptrstr_log'))
    patch_reglog(u, 0x025EC0, 1); patch_reglog(u, 0x026000, 1); patch_reglog(u, 0x032CA0, 0)
    u.mem_write(0x7812E0, I(r.choice([5] * 12 + [4]))); u.mem_write(0x78578C, I(r.choice([0] * 12 + [1])))
    u.mem_write(0x6CE040, D(rt := r.uniform(10, 1000))); u.mem_write(0x74A27C, I(r.choice([0] * 12 + [1]))); u.mem_write(0x74A05C, I(r.choice([1] * 12 + [0])))
    bk = r.choice([16, 16, 16, 8, 2]); u.mem_write(0x371CF0, I(bk)); u.mem_write(0x371CF4, I(r.choice([bk - 1, bk - 1, 4])))
    ack = r.randrange(0, 2000); u.mem_write(0x781324, I(ack)); u.mem_write(0x781330, I(ack + r.choice([0, 1, 2, 5, 10, 30, 70])))
    u.mem_write(0x74A120, F(*[r.uniform(-90, 90) for _ in range(3)])); u.mem_write(0x785458, I(r.choice([0] * 12 + [1])))
    pcm = r.randrange(bk); u.mem_write(0x74A064, I(pcm)); u.mem_write(0x771224, I(r.randrange(17)))
    fr = 0x74A2A0 + 0x1B60 * pcm
    u.mem_write(fr, rnd(r, 0x1B60)); u.mem_write(fr + 0x10, I(r.choice([0] * 10 + [1]))); u.mem_write(fr + 0x10C8, D(r.uniform(0, 1000)))
    base = [r.uniform(-3000, 3000) for _ in range(3)]
    for k in range(bk):
        p = 0x765D60 + 0xB4C * k
        st = rnd(r, 0x140)
        u.mem_write(p, st)
        u.mem_write(p + 0x44, F(*[b + r.choice([0, 1, 10, 100, 200]) * r.uniform(-1, 1) for b in base]))
        u.mem_write(p + 0x8F, I(r.choice([0, 1]))); u.mem_write(p + 0x124, I(r.choice([0, 0x200, 0x201])))
        for o in (0x108, 0x118, 0x130): u.mem_write(p + o, F(*[r.uniform(-300, 300) for _ in range(3)]))
    st0 = rt - r.uniform(0, 0.5)
    for k in range(16):
        c = 0x7658A0 + 0x4C * k
        u.mem_write(c + 0x34, F(r.choice([st0 + 0.01 * k, st0 + 0.01 * k, st0, rt + 1, float('nan')]))); u.mem_write(c + 0x40, I(r.choice([0, 1])))
    u.mem_write(0x371FEC, I(r.choice([-1, 0, 1, 3, 30]))); u.mem_write(0x778A70, I(r.choice([0, 5, 40])))
    u.mem_write(0x551890, I(SCRATCH + 0x40000))
    for k in range(5):
        e = SCRATCH + 0x40000 + 0x74C * k
        a = [r.uniform(-100, 100) for _ in range(2)]
        u.mem_write(e + 0x242, F(*a)); u.mem_write(e + 0x147, F(*[x + r.choice([0, 0, 1]) for x in a]))
    u.mem_write(0x5518D0, D(r.choice([0.0, 0.05, 0.3, -1.0, 0.1]))); u.mem_write(0x371FD0, F(r.choice([0.0, 0.0, 1.0])))
    u.mem_write(0x371FE4, F(r.choice([0.0, 0.1, -0.1, 0.5]))); u.mem_write(0x6CE0E0, D(r.uniform(0, 0.1)))
    u.mem_write(0x74A144, F(*[r.uniform(-3000, 3000) for _ in range(3)])); u.mem_write(0x3AEEE8, F(*[r.uniform(-3000, 3000) for _ in range(3)]))
    u.mem_write(0x5518DC, I(0))
    return [r.choice([0, 0, 1])]
PREDOUT = PRINTOUT + [(0x74A120, 0x150, 'bytes'), (0x74A070, 4, 'bytes'), (0x5518CC, 12, 'bytes'), (0x3AEEE8, 12, 'bytes'), (0x552C34, 4, 'bytes'),
                      (0x765D60, 0xB4C * 2, 'bytes'), (0x7658A0, 0x4C * 16, 'bytes'), (0x5518DC, 4, 'bytes')]
CASES += [
    dict(orig=0x032EB0, new='CL_PredictMove', args=_fresh(predict), out=PREDOUT, n=600),
]
def ovb(r, u):
    m = SCRATCH + 0x100; n = r.choice([0, 1, 3, 4, 5, 9, 40]); u.mem_write(0x778A68, I(m)); u.mem_write(m + 0x90, I(n)); u.mem_write(m + 0x94, I(SCRATCH + 0x1000))
    sx, sy = r.uniform(10, 4000), r.uniform(10, 4000)
    u.mem_write(SCRATCH + 0x1000, F(*[x for _ in range(n) for x in (r.uniform(-sx, sx), r.uniform(-sy, sy), r.uniform(-4000, 4000))]))
    u.mem_write(0x7492A0, rnd(r, 0x1C)); u.mem_write(0x78578C, I(r.choice([0, 1]))); u.mem_write(0x771224, I(r.randrange(32)))
    u.mem_write(0x748740, rnd(r, 0xB4C))
    return []
OVOUT = [(0x7492A0, 0x1C, 'bytes'), (0x748740, 0xB4C, 'bytes')]
def specmove(r, u):
    patch_printf(u); stub(u, 0x032560, 'w35_runusercmd'); patch_reglog(u, 0x025EC0, 1); patch_reglog(u, 0x026000, 1)
    u.mem_write(0x7812E0, I(r.choice([5, 5, 4]))); u.mem_write(0x78578C, I(r.choice([0, 1, 1]))); u.mem_write(0x6CE040, D(r.uniform(0, 1e5)))
    u.mem_write(0x748740, rnd(r, 0xB4C)); u.mem_write(0x771224, I(r.randrange(32)))
    return []
def refov(r, u):
    patch_printf(u); u.mem_write(SCRATCH + 0x200, rnd(r, 0x100))
    u.mem_write(0x7492A0, F(*[r.uniform(-4000, 4000) for _ in range(5)] + [r.uniform(0, 2)]) + I(r.choice([0, 1])))
    u.mem_write(0x74A0FC, F(*[r.choice([0.0, r.uniform(-400, 400)]) for _ in range(3)])); u.mem_write(0x74A10A, I(r.randrange(1 << 16)))
    u.mem_write(0x372000, F(r.choice([0.0, 1.0, 2.0, 3.0])))
    return [SCRATCH + 0x200]
def blood(r, u):
    u.mem_write(0x3796D4, F(r.choice([0.0, 1.0, -0.0]))); u.mem_write(0x3796E8, F(r.choice([0.0, 1.0, -0.0])))
    return []
CASES += [
    dict(orig=0x033620, new='CL_InitOverviewBounds', args=_fresh(ovb), out=OVOUT, n=300),
    dict(orig=0x033A50, new='CL_InitSpectator', args=_fresh(ovb), out=OVOUT, n=100),
    dict(orig=0x033B10, new='CL_PredictSpectator', args=_fresh(specmove), out=PRINTOUT + [(0x74A120, 0x150, 'bytes')], n=100),
    dict(orig=0x033C10, new='V_RefApplyOverview', args=_fresh(refov), orig_regs={'ecx': 0}, out=PRINTOUT + [(0x7492A0, 0x1C, 'bytes'), (SCRATCH + 0x200, 0x100, 'bytes')], n=300),
    dict(orig=0x033DA0, new='CL_BloodEnabled', args=_fresh(blood), ret='eax', n=50),
]
