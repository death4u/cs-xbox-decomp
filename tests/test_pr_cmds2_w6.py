from w6env import *
import struct
from w3lib import fake
F = f2i
V = MISC
def _ranstate(r, u):
    wr(u, 0x551EC0, 'ii', r.choice([0, -5, r.randrange(1, 2**31 - 1), -r.randrange(1, 2**31)]), r.choice([0, r.randrange(1, 2**31 - 1)]))
    for i in range(32): wr(u, 0x49EEB8 + 4 * i, 'i', r.randrange(1, 2**31 - 1))
RAN_OUT = [(0x551EC0, 8, 'bytes'), (0x49EEB8, 128, 'bytes')]
def _ran1(r, u): _ranstate(r, u); return []
def _rfloat(r, u):
    _ranstate(r, u); ftramp(u, 0x07AAF0, 'RandomFloat'); a = r.uniform(-100, 100); return [F(a), F(a + r.uniform(0, 100))]
def _rlong(r, u):
    _ranstate(r, u); a = r.randrange(-1000, 1000); return [a, r.choice([a, a + r.randrange(0, 100), a - 1, a + 0x7FFFFFFF, -0x80000000 + 5])]
CASES = [
    dict(orig=0x07AA20, new='ran1', args=_ran1, ret='eax', out=RAN_OUT, n=200),
    dict(orig=FT_O, new='w3_ftramp', name='RandomFloat', args=_rfloat, out=[(OUTF, 4, 'bytes')] + RAN_OUT, n=300),
    dict(orig=0x07AB40, new='RandomLong', args=_rlong, ret='eax', out=RAN_OUT, n=300),
]
