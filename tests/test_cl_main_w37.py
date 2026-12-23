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
