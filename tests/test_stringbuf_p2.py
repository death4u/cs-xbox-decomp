"""test_stringbuf_p2.py (p2, round 7): basic_stringbuf<char>::seekpos (016CE0, src/xfile/stringbuf_p2.c), original
(thiscall, result through a hidden pointer) vs C: the stringbuf, its six pointer cells, the result and the return value."""
import struct
from difftest import SCRATCH
S = SCRATCH + 0x32000
SB, CELLS, RES, BUF = S, S + 0x100, S + 0x200, 0x0C340000
def _a(r, u):
    u.mem_write(SB, bytes(r.getrandbits(8) for _ in range(0x40)))
    first = BUF + r.randrange(0x100)
    g = r.choice([0, first + r.randrange(0x80)]); p = r.choice([0, first + r.randrange(0x80)])
    high = first + r.randrange(0x100)
    vals = [first, g, p, r.randrange(0x200), r.randrange(0x200)]
    for i, (o, v) in enumerate(zip((0x10, 0x20, 0x24, 0x30, 0x34), vals)):
        u.mem_write(CELLS + 4 * i, struct.pack('<I', v)); u.mem_write(SB + o, struct.pack('<I', CELLS + 4 * i))
    u.mem_write(SB + 0x3C, struct.pack('<I', high))
    u.mem_write(RES, bytes(r.getrandbits(8) for _ in range(0x18)))
    if r.random() < 0.15: u.mem_write(0x3A6368, struct.pack('<II', r.getrandbits(32), r.getrandbits(32)))
    off = r.choice([0xFFFFFFFF, 0, 1, (high - first) & 0xFFFFFFFF, (high - first + 1) & 0xFFFFFFFF, r.randrange(-8, 0x110) & 0xFFFFFFFF, r.getrandbits(32)])
    lo = r.choice([0, 0, r.randrange(-0x40, 0x40) & 0xFFFFFFFF])
    if r.random() < 0.1: off, lo = 0xFFFFFFFF, 0
    pos = [(off - lo) & 0xFFFFFFFF, r.getrandbits(32), lo, r.getrandbits(32), r.getrandbits(32), r.getrandbits(32)]
    return [SB, RES] + pos + [r.choice([0, 1, 2, 3, 3, 1, 2, 7])]
OUT = [(SB, 0x40, 'bytes'), (CELLS, 0x14, 'bytes'), (RES, 0x18, 'bytes')]
CASES = [dict(orig=0x016CE0, new='Stringbuf_Seekpos', args=_a, orig_regs={'ecx': 0}, ret='eax', out=OUT, n=2000)]
