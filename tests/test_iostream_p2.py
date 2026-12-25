"""test_iostream_p2.py (p2, round 8): the MSVC 7.1 iostream instantiation (src/xfile/iostream_p2.c), original vs C.
A basic_stringbuf<char> in scratch memory: its six pointer cells point into a 0x200-byte buffer (or are null), the
seek high-water mark and the state are random; the vtable's virtual slots (overflow 04, underflow 10, uflow 14) are
logged stubs returning a character or EOF. malloc / free are the test heap (w9util)."""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr
from w9util import heap, HEAPOUT
S = SCRATCH + 0x32000
SB, CELLS, RES, VT, DST = S, S + 0x100, S + 0x200, S + 0x300, S + 0x400
BUF = 0x0C340000
STATE = {'k': 0}
def vstubs(u, r):
    s = Stubs(u)
    seq = [r.choice([-1, r.randrange(256)]) for _ in range(8)] + [-1]
    STATE['k'] = 0
    def nxt(uc, regs, sp):
        k = STATE['k']; STATE['k'] = min(k + 1, len(seq) - 1); return seq[k] & 0xFFFFFFFF
    for slot, a, retn in ((0x04, 0x0C3F8100, 4), (0x10, 0x0C3F8200, 0), (0x14, 0x0C3F8300, 0)):
        s.add(a, ['ecx', 's0'] if retn else ['ecx'], retn=retn, fn=nxt)
        wr(u, VT + slot, 'I', a)
def sb(r, u):
    heap(u); vstubs(u, r)
    u.mem_write(SB, bytes(r.getrandbits(8) for _ in range(0x44))); wr(u, SB, 'I', VT)
    u.mem_write(BUF, bytes(r.getrandbits(8) for _ in range(0x200)))
    u.mem_write(DST, bytes(r.getrandbits(8) for _ in range(0x100)))
    first = BUF + r.randrange(0x40)
    def ptr(): return r.choice([0, first + r.randrange(0x80), first + r.randrange(0x80)])
    g, p = ptr(), ptr()
    vals = [first, r.choice([first, first + r.randrange(0x10)]), g, p, r.choice([0, 1, r.randrange(-4, 0x80)]) & 0xFFFFFFFF, r.choice([0, 1, r.randrange(-4, 0x80)]) & 0xFFFFFFFF]
    for i, (o, v) in enumerate(zip((0x10, 0x14, 0x20, 0x24, 0x30, 0x34), vals)):
        wr(u, CELLS + 4 * i, 'I', v); wr(u, SB + o, 'I', CELLS + 4 * i)
    high = first + r.randrange(0x100)
    wr(u, SB + 0x3C, 'I', high); wr(u, SB + 0x40, 'I', r.getrandbits(4))
    u.mem_write(RES, bytes(r.getrandbits(8) for _ in range(0x18)))
    if r.random() < 0.1: wr(u, 0x3A6368, 'II', r.getrandbits(32), r.getrandbits(32))
    return first, high
def off_of(r, first, high):
    return r.choice([0xFFFFFFFF, 0, 1, (high - first) & 0xFFFFFFFF, (high - first + 1) & 0xFFFFFFFF, r.randrange(-8, 0x110) & 0xFFFFFFFF, r.getrandbits(32)])
OUT = [(SB, 0x44, 'bytes'), (CELLS, 0x18, 'bytes'), (RES, 0x18, 'bytes'), (BUF, 0x200, 'bytes'), (DST, 0x100, 'bytes'), logout(12)] + HEAPOUT
def _this(r, u): sb(r, u); return [SB]
def _meta(r, u): sb(r, u); return [SB, r.choice([0xFFFFFFFF, r.randrange(256), r.randrange(256), r.getrandbits(32)])]
def _io(r, u): sb(r, u); return [SB, r.choice([DST, BUF + r.randrange(0x100)]), r.choice([0, 1, r.randrange(-2, 0x90)]) & 0xFFFFFFFF]
def _seekoff(r, u):
    first, high = sb(r, u)
    return [SB, RES, off_of(r, first, high), r.choice([0, 1, 2, 3]), r.choice([0, 1, 2, 3, 3, 7])]
def _seekpos(r, u):
    first, high = sb(r, u)
    off = off_of(r, first, high); lo = r.choice([0, 0, r.randrange(-0x40, 0x40) & 0xFFFFFFFF])
    if r.random() < 0.1: off, lo = 0xFFFFFFFF, 0
    return [SB, RES, (off - lo) & 0xFFFFFFFF, r.getrandbits(32), lo, r.getrandbits(32), r.getrandbits(32), r.getrandbits(32), r.choice([0, 1, 2, 3, 3, 1, 2, 7])]
def _setbuf(r, u): sb(r, u); return [SB, r.getrandbits(32), r.getrandbits(32)]
C = dict(orig_regs={'ecx': 0}, ret='eax', out=OUT)
CASES = [
    dict(orig=0x016540, new='Streambuf_Uflow', args=_this, n=300, **C),
    dict(orig=0x016570, new='Streambuf_Xsgetn', args=_io, n=600, **C),
    dict(orig=0x016610, new='Streambuf_Xsputn', args=_io, n=600, **C),
    dict(orig=0x0166C0, new='Streambuf_Seekoff', args=_seekoff, n=50, **C),
    dict(orig=0x0166F0, new='Streambuf_Seekpos', args=_seekpos, n=50, **C),
    dict(orig=0x016720, new='Streambuf_Setbuf', args=_setbuf, n=20, **C),
    dict(orig=0x0168B0, new='Stringbuf_Overflow', args=_meta, n=1500, **C),
    dict(orig=0x016AA0, new='Stringbuf_Pbackfail', args=_meta, n=800, **C),
    dict(orig=0x016B00, new='Stringbuf_Underflow', args=_this, n=800, **C),
    dict(orig=0x016B70, new='Stringbuf_Seekoff', args=_seekoff, n=2000, **C),
    dict(orig=0x016CE0, new='Stringbuf_Seekpos', args=_seekpos, n=2000, **C),
]
