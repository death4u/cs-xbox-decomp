"""w41: CL_ProcessFile (cl_main.c)"""
import struct, hashlib
from difftest import SCRATCH
from w3lib import Stubs, logout, wr
from w5util import patch_printf, PRINTOUT
from test_cl_parse_w21 import _fresh
def rnd(r, k): return bytes(r.randrange(256) for _ in range(k))
HEAD, ONHAND = 0x749DCC, 0x749D44
RES = SCRATCH + 0x1000           # resources, 0x100 apart
NAME, TBUF, ZBUF, MD5S = SCRATCH + 0x800, SCRATCH + 0x10000, SCRATCH + 0x40000, SCRATCH + 0x900
NAMES = [b'sound/ambience/wind.wav', b'ambience/wind.wav', b'models/player.mdl', b'decals.wad', b'!', b'!MD5', b'gfx/env/sky.tga']
def procfile(r, u):
    u.mem_write(0x0E000000 - 0x10000, bytes(0x10000))
    patch_printf(u)
    s = Stubs(u)
    s.add(0x0C9170, ['eax'], eax=ZBUF); s.add(0x22C609, ['s0']); s.add(0x028F20)
    s.add(0x041E30, ['ebx*16'], eax=MD5S); u.mem_write(MD5S, b'0123abcd\0')
    s.add(0x059500, ['eax$', 'esi', 's0', 's1', 's2'])
    s.add(0x028570, ['esi']); s.add(0x02D500, ['esi']); s.add(0x02D490, ['eax', 'ecx'])
    s.add(0x0282E0, [], eax=r.choice([0, 1]))
    def reg(uc, regs, esp): uc.mem_write(regs['eax'] + 0x10, struct.pack('<i', r.choice([0, 0, 7])))
    s.add(0x02D350, ['eax+0xC*8'], fn=reg); s.add(0x06A910, ['s0', 's1+0xC*8']); s.add(0x06A880, ['eax'])
    wr(u, 0x7812E0, 'i', r.choice([0, 1, 2, 3])); wr(u, 0x781354, 'i', r.choice([0, 0, 12]))
    u.mem_write(0x5518A8, b'\x01'); wr(u, 0x785BA0, 'II', r.choice([0, 0x4242]), 77)
    size = r.choice([0, 0x3FF, 0x400, 0x800, 0x20001, 0x1000])
    data = rnd(r, min(size, 0x2000)); u.mem_write(TBUF, data)
    wr(u, 0x7833D0, 'Ii', r.choice([0, TBUF, TBUF, TBUF]), size + r.choice([0, 0, 0, 1]))
    md5 = hashlib.md5(data).digest()
    n = r.choice([0, 1, 2, 3, 4]); prev = HEAD; addrs = []
    for k in range(n):
        a = RES + 0x100 * k; addrs.append(a)
        nm = r.choice(NAMES); h = r.choice([md5, md5, rnd(r, 16)])
        u.mem_write(a, nm.ljust(64, b'\0'))
        wr(u, a + 0x40, 'iii', r.choice([0, 3, 4, 4, 2]), k, r.choice([size, size, 100]))
        u.mem_write(a + 0x4C, bytes([r.choice([0, 2, 4, 6, 0xFF])]) + h + rnd(r, 0x33 - 16))
    for k, a in enumerate(addrs):
        wr(u, a + 0x80, 'II', addrs[k + 1] if k + 1 < n else HEAD, addrs[k - 1] if k else HEAD)
    wr(u, HEAD + 0x80, 'II', addrs[0] if n else HEAD, addrs[-1] if n else HEAD)
    fn = r.choice(NAMES + [b'!MD5' + (md5.hex().encode() if r.random() < 0.5 else rnd(r, 16).hex().encode()), b'!MD5' + md5.hex().upper().encode(), b'sound/x.wav', b'!x'])
    u.mem_write(NAME, fn + b'\0')
    return [r.choice([0, 1, 1]), NAME]
OUT = [logout(0x18), (RES, 0x400, 'bytes'), (HEAD, 0x88, 'bytes'), (0x7833D0, 8, 'bytes'), (0x785BA0, 8, 'bytes'), (0x5518A8, 1, 'bytes'),
       (0x781354, 4, 'bytes'), (ZBUF, 0x40, 'bytes')] + PRINTOUT
CASES = [dict(orig=0x0285F0, new='CL_ProcessFile', args=_fresh(procfile), out=OUT, n=1500)]
