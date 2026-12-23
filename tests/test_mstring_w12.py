"""w12: std::string (MSVC 7.1 basic_string<char>) members at 0x012000-0x019000 and the vector<string> insert helpers"""
import struct
from difftest import SCRATCH
from w9util import heap, HEAPOUT
from w3lib import wr
S = SCRATCH
A = S + 0x30000; B = S + 0x30100; C = S + 0x30200
LONG = S + 0x40000           # long strings' buffers (bump, per case)
BUF = S + 0x38000            # raw character buffer
VEC = S + 0x30400            # vector object
ARR = S + 0x50000            # string arrays
ALPHA = 'aab\0xyz~\xff'
class Ctx:
    def __init__(self, r, u): self.r = r; self.u = u; self.lp = LONG
def rstr(r, maxlen=40):
    k = r.choice([0, 1, 3, 15, 16, 17, r.randrange(maxlen + 1), r.randrange(maxlen + 1)])
    return bytes(ord(r.choice(ALPHA)) for _ in range(k))
def mstr(c, a, b=None, long=None):
    """a basic_string at a holding b (bytes); long forces the heap form"""
    r = c.r
    if b is None: b = rstr(r)
    if long is None: long = len(b) >= 16 or r.random() < 0.2
    if not long:
        c.u.mem_write(a, struct.pack('<I', r.randrange(1 << 32)) + (b + b'\0' + bytes(r.randrange(256) for _ in range(15 - len(b)))) + struct.pack('<II', len(b), 15))
    else:
        res = r.choice([len(b) | 15, (len(b) | 15) + r.randrange(40), len(b) + r.randrange(3)])
        res = max(res, 16, len(b))
        c.u.mem_write(c.lp, b + b'\0' + bytes(r.randrange(256) for _ in range(res - len(b))))
        c.u.mem_write(a, struct.pack('<II', r.randrange(1 << 32), c.lp) + bytes(r.randrange(256) for _ in range(12)) + struct.pack('<II', len(b), res))
        c.lp = (c.lp + res + 16) & ~3
    return b
def setup(r, u):
    heap(u); return Ctx(r, u)
STROUT = [(A, 0x1C * 3, 'bytes'), (LONG, 0x4000, 'bytes')] + HEAPOUT
OUT = STROUT + [(BUF, 0x100, 'bytes')]
NPOS = 0xFFFFFFFF
def rn(r, hi): return r.choice([0, 1, NPOS, r.randrange(hi + 2), r.randrange(hi + 2), 0x7FFFFFFF])
def _assignsub(r, u):
    c = setup(r, u); mstr(c, A); src = A if r.random() < 0.3 else B
    b = mstr(c, B) if src == B else None
    size = struct.unpack('<I', u.mem_read(src + 0x14, 4))[0]
    return [A, src, r.randrange(size + 1), rn(r, size)]
def _assignptr(r, u):
    c = setup(r, u); s = mstr(c, A)
    if s and r.random() < 0.4:
        ptr = struct.unpack('<I', u.mem_read(A + 0x18, 4))[0] >= 16 and struct.unpack('<I', u.mem_read(A + 4, 4))[0] or A + 4
        return [A, ptr + r.randrange(len(s)), r.randrange(len(s) + 1)]
    b = rstr(r, 60); u.mem_write(BUF, b + b'\0')
    return [A, BUF, len(b)]
def _tidy(r, u):
    c = setup(r, u); s = mstr(c, A)
    return [A, r.choice([0, 1]), r.randrange(min(len(s), 15) + 1)]
def _erase(r, u):
    c = setup(r, u); s = mstr(c, A); return [A, r.randrange(len(s) + 1), rn(r, len(s))]
def _grow(r, u):
    c = setup(r, u); s = mstr(c, A); return [A, r.choice([0, 1, 5, 15, 16, 17, 31, 32, 100, r.randrange(300)]), r.choice([0, 1])]
def _copy(r, u):
    c = setup(r, u); s = mstr(c, A)
    res = struct.unpack('<I', u.mem_read(A + 0x18, 4))[0]
    ns = r.choice([res + 1, res + r.randrange(1, 100), r.randrange(1, 200), 0xFFFFFFF5])
    if ns == 0xFFFFFFF5: ns = res + 1   # avoids a 4 GB allocation
    return [A, ns, r.randrange(min(len(s), ns) + 1)]
def _less(r, u):
    c = setup(r, u); a = mstr(c, A)
    b = a[:r.randrange(len(a) + 1)] + rstr(r, 5) if r.random() < 0.5 else rstr(r)
    mstr(c, B, b); return [A, B]
def _compare(r, u):
    c = setup(r, u); a = mstr(c, A)
    pos = r.randrange(len(a) + 1); n = rn(r, len(a))
    b = a[pos:pos + r.randrange(len(a) + 2)] + (rstr(r, 4) if r.random() < 0.5 else b'')
    u.mem_write(BUF, b + b'\0')
    return [A, pos, n, BUF, r.choice([len(b), len(b), r.randrange(len(b) + 1)])]
def _append(r, u):
    c = setup(r, u); mstr(c, A); return [A, r.choice([0, 1, 2, 15, r.randrange(60)]), r.randrange(256) | r.choice([0, 0xABCD00])]
def _crange(r, u):
    c = setup(r, u)
    if r.random() < 0.7: mstr(c, A, b'', long=False)
    else: mstr(c, A)
    b = rstr(r, 70); u.mem_write(BUF, b + b'\0'); return [BUF, A, BUF + len(b)]
CASES = [
    dict(orig=0x012C30, new='MStr_AssignSub', args=_assignsub, orig_regs={'ecx': 0}, ret='eax', out=STROUT, n=400),
    dict(orig=0x012FB0, new='MStr_AssignPtr', args=_assignptr, orig_regs={'ecx': 0}, ret='eax', out=OUT, n=400),
    dict(orig=0x012D50, new='MStr_TidyN', args=_tidy, orig_regs={'ecx': 0}, out=STROUT, n=200),
    dict(orig=0x0130A0, new='MStr_Erase', args=_erase, orig_regs={'ecx': 0}, ret='eax', out=STROUT, n=300),
    dict(orig=0x013120, new='MStr_Grow', args=_grow, orig_regs={'ecx': 0}, ret='eax_lo8', out=STROUT, n=300),
    dict(orig=0x013310, new='MStr_Copy', args=_copy, orig_regs={'ecx': 0}, out=STROUT, n=300),
    dict(orig=0x014900, new='MStr_Less', args=_less, orig_regs={'ecx': 0, 'eax': 1}, ret='eax_lo8', n=300),
    dict(orig=0x014E20, new='MStr_Compare', args=_compare, orig_regs={'ecx': 0}, ret='eax', n=400),
    dict(orig=0x018660, new='MStr_AppendCh', args=_append, orig_regs={'esi': 0, 'eax': 1}, out=STROUT, n=300),
    dict(orig=0x1B7BA0, new='MStr_ConstructRange', args=_crange, orig_regs={'ecx': 0}, out=STROUT, n=300),
]
SZ = 0x1C
def arr(c, a, k):
    for i in range(k): mstr(c, a + SZ * i)
def junk(c, a, k): c.u.mem_write(a, bytes(c.r.randrange(256) for _ in range(SZ * k)))
VOUT = [(ARR, SZ * 40, 'bytes'), (VEC, 16, 'bytes'), (A, SZ, 'bytes'), (LONG, 0x8000, 'bytes')] + HEAPOUT
def _vsize(r, u):
    k = r.randrange(30); f = r.choice([0, ARR, ARR + 4])
    wr(u, VEC, 'IIII', r.randrange(1 << 32), f, f + SZ * k if f else r.randrange(1 << 32), r.randrange(1 << 32)); return [VEC]
def _ucopy(r, u):
    c = setup(r, u); k = r.randrange(8); arr(c, ARR, k); junk(c, ARR + SZ * 10, 10)
    return [ARR, ARR + SZ * k, ARR + SZ * 10, VEC, 0]
def _ufill(r, u):
    c = setup(r, u); mstr(c, A); junk(c, ARR, 10); return [ARR, r.randrange(8), A, VEC, 0]
def _cback(r, u):
    c = setup(r, u); arr(c, ARR, 20); i = r.randrange(10); j = r.randrange(i, 11); d = r.randrange(j, 20)
    if r.random() < 0.3: d = r.randrange(j - i, 11)   # overlapping, towards the end
    if d < j - i: d = j - i
    return [ARR + SZ * i, ARR + SZ * j, ARR + SZ * d]
def _fill(r, u):
    c = setup(r, u); arr(c, ARR, 10); mstr(c, A); i = r.randrange(10); j = r.randrange(i, 11)
    return [ARR + SZ * i, ARR + SZ * j, A]
def _insertn(r, u):
    c = setup(r, u); k = r.choice([0, 0, 1, 2, 5, r.randrange(20)]); cap = k + r.choice([0, 0, 1, 3, r.randrange(10)])
    if cap == 0 and r.random() < 0.7: f = 0
    else: f = ARR
    if f: arr(c, ARR, k); junk(c, ARR + SZ * k, cap - k)
    wr(u, VEC, 'IIII', r.randrange(1 << 32), f, f + SZ * k if f else 0, f + SZ * cap if f else 0)
    val = A
    if k and r.random() < 0.2: val = ARR + SZ * r.randrange(k)   # an element of the vector itself
    else: mstr(c, A)
    return [VEC, f + SZ * r.randrange(k + 1) if f else 0, r.choice([0, 1, 2, 3, r.randrange(12)]), val]
CASES += [
    dict(orig=0x0D9760, new='VecStr_Size', args=_vsize, orig_regs={'ecx': 0}, ret='eax', n=100),
    dict(orig=0x0DE940, new='VecStr_Ucopy', args=_ucopy, orig_regs={'ecx': 0}, ret='eax', out=VOUT, n=200),
    dict(orig=0x0DE4E0, new='VecStr_Ufill', args=_ufill, orig_regs={'ecx': 1}, out=VOUT, n=200),
    dict(orig=0x0DDFE0, new='VecStr_CopyBackward', args=_cback, orig_regs={'ebx': 0, 'eax': 1, 'ecx': 2}, ret='eax', out=VOUT, n=200),
    dict(orig=0x0DDFC0, new='VecStr_FillAssign', args=_fill, orig_regs={'eax': 0, 'edi': 1, 'ebx': 2}, out=VOUT, n=200),
    dict(orig=0x0DD570, new='VecStr_InsertN', args=_insertn, out=VOUT, n=400),
]
