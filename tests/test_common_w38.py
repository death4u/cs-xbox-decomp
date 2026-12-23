"""w38: md5.c, common.c leftovers"""
from difftest import SCRATCH
CASES = []
C = SCRATCH + 0x5000
def _init(r, u):
    u.mem_write(C, bytes(r.randrange(256) for _ in range(0x60)))
    return [C]
CASES.append(dict(orig=0x0411F0, new='MD5Init', args=_init, orig_regs={'eax': 0}, out=[(C, 0x60, 'bytes')], n=20))
from w3lib import wr
from w8util import W8Stubs
from w34util import FakeFS
B = SCRATCH + 0x6000
def _fix(r, u):
    u.mem_write(B, bytes(r.choice(b'ab/\\.') for _ in range(r.randrange(0, 40))) + b'\0')
    return [B]
CASES.append(dict(orig=0x03F430, new='COM_FixSlashes', args=_fix, orig_regs={'eax': 0}, out=[(B, 48, 'bytes')], n=200))
def _cpath(r, u):
    st = W8Stubs(u); FakeFS(st, u)
    u.mem_write(B, bytes(r.choice(b'ab/\\.') for _ in range(r.randrange(0, 40))) + b'\0')
    return [B]
CASES.append(dict(orig=0x03F450, new='COM_CreatePath', args=_cpath, orig_regs={'edi': 0}, out=[(B, 48, 'bytes'), (SCRATCH + 0xC000, 0x804, 'bytes')], n=200))
def _crcinit(r, u): wr(u, B, 'I', r.randrange(1 << 32)); return [B]
CASES.append(dict(orig=0x040EE0, new='CRC32_Init', args=_crcinit, out=[(B, 4, 'bytes')], n=10))
CASES.append(dict(orig=0x040EF0, new='CRC32_Final', args=lambda r, u: [r.randrange(1 << 32)], ret='eax', n=50))
def _crcbyte(r, u): wr(u, B, 'I', r.randrange(1 << 32)); return [B, r.randrange(1 << 32)]
CASES.append(dict(orig=0x040F00, new='CRC32_ProcessByte', args=_crcbyte, out=[(B, 4, 'bytes')], n=200))
