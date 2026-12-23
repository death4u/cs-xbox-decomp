"""w19: client main (cl_main.c) continued"""
import struct
from difftest import SCRATCH
from w11util import *
from w5util import patch_printf, PRINTOUT
from w4util import jmp, sym, patch_log, CALLLOG
I = lambda *v: struct.pack('<%di' % len(v), *v)
F = lambda *v: struct.pack('<%df' % len(v), *v)
D = lambda v: struct.pack('<d', v)
DL, EL = 0x780DE0, 0x7874E0
def lights(r, u, base, n, t):
    for i in range(n):
        rad = r.choice([0.0, 0.0, r.uniform(0, 300), r.uniform(0, 5)])
        die = r.choice([t - 1, t + r.uniform(0, 2), t, float('nan')]) if r.random() < 0.97 else t + 1
        u.mem_write(base + 40 * i, F(*[r.uniform(-500, 500) for _ in range(3)], rad) + bytes(r.randrange(256) for _ in range(4))
                    + F(die, r.choice([0.0, r.uniform(0, 500)]), r.uniform(0, 10)) + I(r.choice([0, 1, 5, 7, 100 + i]), r.randrange(2)))
def alloc(base, n, all_alive=False):
    def f(r, u):
        t = r.uniform(0, 1000); u.mem_write(0x74A290, D(t))
        lights(r, u, base, n, t)
        if r.random() < 0.2:   # none dead
            for i in range(n): u.mem_write(base + 40 * i + 0x14, F(t + 5))
        u.mem_write(0x6E88BC, I(r.randrange(1 << 31), r.randrange(1 << 31)))
        return [r.choice([0, 1, 5, 7, 100 + r.randrange(n), 12345])]
    return f
LOUT = [(DL, 0x500, 'bytes'), (EL, 0xA00, 'bytes'), (0x6E88BC, 8, 'bytes')]
def decay(r, u):
    t = r.uniform(0, 1000); u.mem_write(0x74A290, D(t) + D(t - r.choice([0.0, 0.01, 0.1, r.uniform(0, 2)])))
    lights(r, u, DL, 32, t); lights(r, u, EL, 64, t)
    u.mem_write(0x784800, I(r.choice([2, 2, 2, 1, 0])))
    u.mem_write(0x6E88BC, I(r.randrange(1 << 31), r.randrange(1 << 31)))
    return []
CASES = [
    dict(orig=0x02A510, new='CL_AllocDlight', args=alloc(DL, 32), out=LOUT, ret='eax', n=300),
    dict(orig=0x02A6B0, new='CL_AllocElight', args=alloc(EL, 64), out=LOUT, ret='eax', n=300),
    dict(orig=0x02A7F0, new='CL_DecayLights', args=decay, out=LOUT, n=300),
]
def ploss(r, u):
    rt = r.uniform(0, 1000); u.mem_write(0x6CE040, D(rt)); u.mem_write(0x785620, D(rt + r.choice([-1, 0, 0.5, -0.001])))
    bk = r.choice([64, 64, 16, 1, 0x40]); u.mem_write(0x371CF0, I(bk, bk - 1))
    u.mem_write(0x781320, I(r.choice([r.randrange(64, 100000), r.randrange(0, 64), 0, -1])))
    for i in range(64): u.mem_write(0x74A2A0 + 0x1B60 * i, D(r.choice([-1.0, rt, 0.0, -1.0])))
    u.mem_write(0x785618, F(-7.0))
    return []
def drift(r, u):
    u.mem_write(0x371CEC, F(r.choice([r.uniform(-0.05, 0.15), 0.1, 0.05, float('nan')])))
    u.mem_write(0x6CE0E0, D(r.choice([0.016, 0.1, 1.0, r.uniform(0, 3)])))
    g = r.choice([r.randrange(0, 120), 100, 50, 0])
    if r.random() < 0.2: u.mem_write(0x371CEC, F(g * 0.001))
    return [g]
def interp(r, u):
    drift(r, u)
    u.mem_write(0x371C3C, F(r.choice([20.0, 10.0, 9.9, 0.0, -1.0, 100.0, 2000.0, r.uniform(0, 120)])))
    u.mem_write(0x371944, F(r.choice([0.1, 0.0, 0.05, 0.2, 0.001, r.uniform(-0.1, 0.3)])))
    patch_printf(u); jmp(u, 0x041F20, sym('w5_strlog1_ret')); jmp(u, 0x041F90, sym('w5_ptrstr_log')); jmp(u, 0x03F300, sym('w19_va_log'))
    u.mem_write(0x0C005FF8, I(r.choice([0, SCRATCH + 0x3800])))
    u.mem_write(SCRATCH + 0x100, I(0x77777777))
    return [SCRATCH + 0x100]
CASES += [
    dict(orig=0x02A920, new='CL_ComputePacketLoss', args=ploss, out=[(0x785618, 4, 'bytes'), (0x785620, 8, 'bytes')], n=300),
    dict(orig=0x02AAB0, new='CL_DriftInterpAmount', args=drift, out=[(0x371CEC, 4, 'bytes')], ret='eax', n=300),
    dict(orig=0x02AB50, new='CL_ComputeClientInterpAmount', args=interp, out=PRINTOUT + [(0x371CEC, 4, 'bytes'), (SCRATCH + 0x100, 4, 'bytes')], n=300),
]
# w15's isolation: restore code patched by an earlier case and flush unicorn's translations
import w5util
_snap = {}
def _fresh(f):
    def g(r, u):
        if id(u) not in _snap:
            _snap[id(u)] = (bytes(u.mem_read(0x10000, 0x36C000 - 0x10000)), bytes(u.mem_read(0x10000000, __import__("w3lib").sym("_end") - 0x10000000)))  # the whole C image (code, rodata, data): it outgrew 2 MB
        a, b = _snap[id(u)]
        u.mem_write(0x10000, a); u.mem_write(0x10000000, b)
        w5util._tramp.clear()
        res = f(r, u)
        u.ctl_flush_tb()
        return res
    return g
for _c in CASES: _c['args'] = _fresh(_c['args'])
def hudmsg(r, u):
    patch_printf(u); jmp(u, 0x02C5E0, sym('w19_usermsg_log')); u.mem_write(SCRATCH + 0x200, bytes(r.choice(b'abc xyz') for _ in range(r.randrange(0, 60))) + b'\0')
    return [SCRATCH + 0x200]
def shutdown(r, u):
    patch_printf(u)
    for a in (0x031DD0, 0x067C40, 0x067C70, 0x22C609): patch_log(u, a, 1 if a == 0x22C609 else 0)
    u.mem_write(0x551FF8, I(r.choice([0, 0x1234]))); u.mem_write(0x785470, I(r.choice([0, 0x5678])))
    u.mem_write(0x438C28, I(sym('w19_test_fs'))); u.mem_write(0x0C006F00, I(r.choice([0, 1, 0x100, 0x101])))
    return []
def hulls(r, u):
    patch_printf(u); u.mem_write(0x7D6D20, I(r.choice([0, sym('w19_hull'), sym('w19_hull')])))
    u.mem_write(0x0C006F00, I(r.randrange(6))); u.mem_write(0x378890, bytes(r.randrange(256) for _ in range(0x60)))
    return []
CASES += [
    dict(orig=0x02B710, new='CL_HudMessage', args=hudmsg, orig_regs={'ecx': 0}, out=PRINTOUT, n=50),
    dict(orig=0x02B7D0, new='CL_Shutdown', args=shutdown, out=PRINTOUT + CALLLOG + [(0x551FF8, 4, 'bytes'), (0x785470, 4, 'bytes')], n=50),
    dict(orig=0x02B910, new='CL_InitPlayerHulls', args=hulls, out=PRINTOUT + [(0x378890, 0x60, 'bytes')], n=50),
]
for _c in CASES[-3:]: _c['args'] = _fresh(_c['args'])
from w5util import patch_reglog
def verify(r, u):
    patch_printf(u); u.mem_write(0x5518A8, bytes([r.choice([0, 1, 1])])); u.mem_write(0x4E50B8, I(r.choice([7, 8, 0, 3])))
    patch_reglog(u, 0x0B24E0, 0, 'ecx'); patch_reglog(u, 0x028F20, 0)
    return []
CASES += [dict(orig=0x0297D0, new='CL_CheckServerVerification', args=_fresh(verify), out=PRINTOUT + [(0x5518A8, 1, 'bytes')], n=60)]
