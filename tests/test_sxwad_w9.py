"""w9: the SXWad archive reader (0x1FB9F0-0x1FCC40)"""
import struct
from difftest import SCRATCH
from w9util import *
from w3lib import wr, Stubs, fake
S = SCRATCH
def _fix(r, u):
    s = ''.join(r.choice('abcXYZ/\\.019_') for _ in range(r.randrange(0, 80)))
    u.mem_write(S, s.encode() + b'\0'); u.mem_write(S + 0x200, bytes(r.randrange(256) for _ in range(0x100)))
    return [S, S + 0x200]
def _construct(r, u):
    heap(u); u.mem_write(OBJ, bytes(r.randrange(256) for _ in range(0x2C4))); return [OBJ]
def _copen(r, u):
    heap(u); u.mem_write(OBJ, bytes(r.randrange(256) for _ in range(0x2C4)))
    ln = r.random() < 0.3
    data, ents = sxwad(r, longnames=ln, big=r.random() < 0.3)
    xapi(u, data, handle=r.choice([0x4400] * 5 + [0xFFFFFFFF]), fail=0 if ln else r.choice([0, 0, 0, 1, 2]), lasterr=r.choice([997, 997, 5]))
    u.mem_write(PATH, b'D:\\maps\\de_dust.sxwad\0')
    return [OBJ, PATH]
def _copen_split(r, u):
    heap(u)
    data, ents = sxwad(r, n=r.randrange(680, 760), longnames=True)
    xapi(u, data)
    u.mem_write(PATH, b'D:\\FrontEnd.sxwad\0')
    return [OBJ, PATH]
OPENOUT = OBJOUT + HEAPOUT + XOUT
CASES = [
    dict(orig=0x1FC4B0, new='SXWad_FixName', args=_fix, orig_regs={'eax': 0, 'ecx': 1}, out=[(S + 0x200, 0x100, 'bytes')], n=200),
    dict(orig=0x1FB9F0, new='SXWad_Construct', args=_construct, ret='eax', out=OBJOUT + HEAPOUT, n=20),
    dict(orig=0x1FBB10, new='SXWad_ConstructOpen', args=_copen, ret='eax', out=OPENOUT, n=60),
    dict(orig=0x1FBB10, new='SXWad_ConstructOpen', args=_copen_split, ret='eax', out=OPENOUT, n=12),
]
