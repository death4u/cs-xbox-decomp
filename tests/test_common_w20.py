"""w20: common.c bit reader (common_w20.c)"""
from difftest import SCRATCH
from w3lib import wr
CASES = []
BUF = SCRATCH + 0x20000
SB = SCRATCH + 0x1F000
STATE = [(0x42FFF8, 0x18, 'bytes'), (0x748404, 4, 'bytes'), (0x748524, 4, 'bytes')]
def msg(r, u, start=False):
    n = r.randrange(0, 40)
    u.mem_write(BUF, bytes(r.randrange(256) for _ in range(0x60)))
    wr(u, SB, 'IHHIii', 0, 0, 0, BUF, 0x60, n)
    rc = r.randrange(0, n + 2)
    wr(u, 0x748404, 'i', rc); wr(u, 0x748524, 'i', 1 if r.random() < 0.1 else 0)
    if not start:   # a reader in progress
        b = r.randrange(0, max(1, n)); cb = r.randrange(0, 9)
        wr(u, 0x42FFF8, 'iIiiiI', b + 1, SB, 0, r.randrange(0, 8), cb, BUF + b)
    return n
def _start(r, u):
    msg(r, u, True); return [SB]
CASES.append(dict(orig=0x03E480, new='MSG_StartBitReading', args=_start, orig_regs={'eax': 0}, out=STATE, n=200))
def _one(r, u):
    msg(r, u); return []
CASES.append(dict(orig=0x03E4D0, new='MSG_ReadOneBit', args=_one, ret='eax', out=STATE, n=500))
def _bits(r, u):
    msg(r, u); return [r.choice([1, 2, 3, 5, 7, 8, 9, 11, 13, 16, 17, 24, 25, 31, 32, r.randrange(1, 33)])]
CASES.append(dict(orig=0x03E560, new='MSG_ReadBits', args=_bits, orig_regs={'eax': 0}, ret='eax', out=STATE, n=1000))
def _peek(r, u):
    return _bits(r, u)
CASES.append(dict(orig=0x03E670, new='MSG_PeekBits', args=_peek, ret='eax', out=STATE, n=500))
