"""w24: client message parsing (cl_parse.c) continued"""
import struct
from difftest import SCRATCH
from w11util import *
from w5util import patch_printf, PRINTOUT, patch_reglog
from w4util import jmp, sym, patch_heap, patch_log, CALLLOG
from test_cl_parse_w21 import _fresh, I, F, HEAPOUT
SB = SCRATCH + 0x500
def sbuf(r, u, size=0x400, cur=None, flags=0):
    u.mem_write(SB, I(0, flags, SCRATCH + 0x600, size, r.choice([0, 5, 0x30]) if cur is None else cur))
    u.mem_write(SCRATCH + 0x600, bytes(r.randrange(256) for _ in range(size)))
SBOUT = [(SB, 0x14, 'bytes'), (SCRATCH + 0x600, 0x400, 'bytes')]
CNAMES = [b'models/player.mdl', b'sound/x.wav', b'quux.mdl', b'a', b'', b'x' * 300, b'w' * 259, b'v' * 258]
def consist(r, u):
    patch_printf(u, 0x040790, 0x05BD30); stub(u, 0x041C70, 'w24_md5'); stub(u, 0x092880, 'w24_bounds')
    u.mem_write(0x749E54, I(r.choice([0, 1, 1, 1])))
    n = r.randrange(0, 6); u.mem_write(0x778A2C, I(n)); u.mem_write(0x74A058, I(r.randrange(1 << 31)))
    for i in range(n):
        nm = SCRATCH + 0x2000 + 0x200 * i
        name = r.choice(CNAMES); snd = r.choice([0, 1]) if len(name) < 250 else 0   # Q_snprintf leaves a truncated name unterminated
        u.mem_write(nm, name + b'\0')
        u.mem_write(0x77322C + 0x2C * i, I(nm, snd, r.randrange(4096), r.randrange(1 << 31), r.choice([0, 1, 2, 3, 0, 1, 4])))
    sbuf(r, u, cur=r.choice([0, 5, 0x30, 0x3F8]), flags=r.choice([0, 0, 1]))
    return [SB]
CASES = [
    dict(orig=0x02CFA0, new='CL_SendConsistencyInfo', args=_fresh(consist), orig_regs={'ebx': 0}, out=PRINTOUT + SBOUT + [(0x749E54, 4, 'bytes'), (0x77322C, 0x2C * 6, 'bytes'), (0x4319C0, 12, 'bytes')], n=300),
]
