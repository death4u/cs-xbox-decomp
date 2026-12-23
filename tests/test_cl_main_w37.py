"""w37: client commands (cl_main.c)"""
import struct
from difftest import SCRATCH
from w5util import patch_printf, PRINTOUT
from w3lib import Stubs, logout, wr
from test_cl_parse_w21 import _fresh, I, F
from test_cl_tent_w35 import rnd
def connect(r, u):
    patch_printf(u); s = Stubs(u)
    for a in (0x020C70, 0x028F20, 0x06CFD0, 0x06D150): s.add(a)
    wr(u, 0x4253E8, 'i', r.choice([0, 1, 2, 2, 3]))
    arg = r.choice([b'local\0', b'local\0', b'localx\0', b'192.168.0.1\0', b'\0', b'LOCAL\0'])
    u.mem_write(SCRATCH + 0x100, arg); wr(u, 0x5518E0, 'I', r.choice([0, SCRATCH + 0x100, SCRATCH + 0x100, SCRATCH + 0x100]))
    u.mem_write(0x554334, r.choice([b'\0', b'10.0.0.2:27015\0', b'local\0', b'Localhost\0', b'q' * 300 + b'\0']))
    wr(u, 0x785458, 'i', r.choice([0, 1])); wr(u, 0x448ABC, 'i', r.choice([0, 1, 1, 2])); wr(u, 0x551E1C, 'i', r.choice([0, 1])); wr(u, 0x378854, 'i', r.choice([0, 1]))
    for a, n in ((0x7492E0, 0x100), (0x749B20, 0x100), (0x784804, 0x104), (0x7847C0, 0x10), (0x785788, 8)): u.mem_write(a, rnd(r, n))
    for a in (0x7812E0, 0x551F9C, 0x551E6C): u.mem_write(a, rnd(r, 4))
    return []
OUT = PRINTOUT + [logout(8), (0x7492E0, 0x100, 'bytes'), (0x749B20, 0x100, 'bytes'), (0x784804, 0x104, 'bytes'), (0x7847C0, 0x10, 'bytes'), (0x785788, 8, 'bytes'),
                  (0x7812E0, 4, 'bytes'), (0x551F9C, 4, 'bytes'), (0x551E6C, 4, 'bytes'), (0x448ABC, 4, 'bytes'), (0x378854, 4, 'bytes')]
CASES = [
    dict(orig=0x029CD0, new='CL_Connect_f', args=_fresh(connect), out=OUT, n=300),
]
ENTS = SCRATCH + 0x20000
def printents(r, u):
    patch_printf(u); wr(u, 0x551890, 'I', ENTS); n = r.choice([0, 1, 3, 6]); wr(u, 0x778A70, 'i', n)
    for k in range(n):
        e = ENTS + 0x74C * k; u.mem_write(e, rnd(r, 0x74C)); u.mem_write(SCRATCH + 0x100 + 0x40 * k, b'models/thing%d.mdl\0' % k)
        wr(u, e + 0x70C, 'I', r.choice([0, SCRATCH + 0x100 + 0x40 * k])); u.mem_write(e + 0x21E, F(r.uniform(0, 30)))
        u.mem_write(e + 0x6C0, F(*[r.uniform(-4000, 4000) for _ in range(6)]))
    return []
def snapshot(r, u):
    patch_printf(u); s = Stubs(u); s.add(0x056B30, ['edx*16'])
    wr(u, 0x551890, 'I', ENTS); wr(u, 0x778A70, 'i', r.choice([0, 1, 5])); wr(u, ENTS + 0x70C, 'I', r.choice([0, SCRATCH + 0x100]))
    u.mem_write(SCRATCH + 0x100, b'maps/de_dust.bsp\0')
    FT = SCRATCH + 0x3000; wr(u, 0x438C28, 'I', FT); wr(u, FT, 'I', FT + 0x10)
    k = r.choice([0, 1, 3, 1000]); hits = [1] * k + [0]
    def op(uc, rg, esp):
        n = struct.unpack('<I', uc.mem_read(SCRATCH + 0x3800, 4))[0]; uc.mem_write(SCRATCH + 0x3800, I(n + 1))
        return 0x55 if n < k else 0
    u.mem_write(SCRATCH + 0x3800, I(0))
    T1, T2 = SCRATCH + 0x3100, SCRATCH + 0x3200
    s.add(T1, ['s0$', 's1$', 's2'], retn=12, fn=op); s.add(T2, ['s0'], retn=4)
    wr(u, FT + 0x10 + 0x2C, 'I', T1); wr(u, FT + 0x10 + 0x30, 'I', T2)
    return []
def startmovie(r, u):
    patch_printf(u); wr(u, 0x748648, 'i', r.choice([0, 1, 1, 1])); wr(u, 0x4253E8, 'i', r.choice([2, 3, 3, 3]))
    wr(u, 0x785458, 'i', r.choice([0, 1, 1])); u.mem_write(0x7863C0, rnd(r, 4)); u.mem_write(0x377D90, rnd(r, 4))
    from w5util import set_args
    set_args(u, ['startmovie', 'film', r.choice(['30', '0', '24.5', 'abc', '-7'])]); wr(u, 0x4253E8, 'i', r.choice([2, 3, 3, 3]))
    return []
def endmovie(r, u):
    patch_printf(u); wr(u, 0x7863C0, 'i', r.choice([0, 1, 5])); u.mem_write(0x377D90, rnd(r, 4)); return []
CASES += [
    dict(orig=0x02A040, new='CL_PrintEntities_f', args=_fresh(printents), out=PRINTOUT, n=100),
    dict(orig=0x02A0D0, new='CL_TakeSnapshot_f', args=_fresh(snapshot), out=PRINTOUT + [logout(0x30)], n=40),
    dict(orig=0x02A1C0, new='CL_StartMovie_f', args=_fresh(startmovie), out=PRINTOUT + [(0x7863C0, 4, 'bytes'), (0x377D90, 4, 'bytes')], n=100),
    dict(orig=0x02A240, new='CL_EndMovie_f', args=_fresh(endmovie), out=PRINTOUT + [(0x7863C0, 4, 'bytes'), (0x377D90, 4, 'bytes')], n=30),
]
