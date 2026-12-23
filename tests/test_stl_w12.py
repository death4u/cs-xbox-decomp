"""w12: vector / deque<T *> instantiations at 0x012000-0x019000"""
import struct
from difftest import SCRATCH
from w9util import heap, HEAPOUT
from w3lib import wr
from test_mstring_w12 import Ctx, mstr, A, B, LONG, STROUT, rstr
S = SCRATCH
OBJ = S + 0x31000; MAP = S + 0x32000; BLK = S + 0x33000; VAL = S + 0x31800
OUT = [(OBJ, 0x40, 'bytes'), (MAP, 0x200, 'bytes'), (BLK, 0x400, 'bytes'), (VAL, 0x20, 'bytes')] + HEAPOUT
def rnd(r, n): return bytes(r.randrange(256) for _ in range(n))
def setup(r, u):
    heap(u); u.mem_write(OBJ, rnd(r, 0x40)); u.mem_write(VAL, rnd(r, 0x20)); return Ctx(r, u)
def deque(r, u, full=False):
    m = r.choice([0, 1, 2, 4, 8, 9, r.randrange(1, 40)])
    if m == 0: wr(u, OBJ, 'IIIII', r.randrange(1 << 32), 0, 0, 0, 0); return 0
    off = r.randrange(m * 4); size = r.randrange(m * 4 - (0 if full else 0) + 1)
    if full and r.random() < 0.6: size = m * 4 - r.choice([0, 1, 2, 3, 4]); size = max(size, 0)
    blocks = [0] * m
    for i in range(off, off + size): blocks[(i // 4) % m] = 1
    for i in range(m):
        if blocks[i] or r.random() < 0.3: blocks[i] = BLK + 16 * i
        else: blocks[i] = 0
    u.mem_write(MAP, struct.pack('<%dI' % m, *blocks)); u.mem_write(BLK, rnd(r, 16 * m))
    wr(u, OBJ, 'IIIII', r.randrange(1 << 32), MAP, m, off, size); return m
def _what(r, u):
    c = setup(r, u); mstr(c, OBJ + 0xC); return [OBJ]
def _dtidy(r, u): setup(r, u); deque(r, u); return [OBJ]
def _vpair(r, u):
    setup(r, u)
    for k in (0, 0x10):
        if r.random() < 0.3: wr(u, OBJ + k + 4, 'I', 0)
    return [OBJ]
def _ccopy(r, u):
    c = setup(r, u); mstr(c, B); return [OBJ, B]
def _destroy(r, u):
    c = setup(r, u); mstr(c, OBJ); return [OBJ]
def _vtidy(r, u):
    setup(r, u)
    if r.random() < 0.3: wr(u, OBJ + 4, 'I', 0)
    return [OBJ]
def _dinit(r, u): setup(r, u); return [OBJ]
def _cstr(r, u):
    c = setup(r, u); s = mstr(c, OBJ)
    if s and r.random() < 0.3:
        res = struct.unpack('<I', u.mem_read(OBJ + 0x18, 4))[0]
        p = struct.unpack('<I', u.mem_read(OBJ + 4, 4))[0] if res >= 16 else OBJ + 4
        return [OBJ, p + r.randrange(len(s))]
    b = rstr(r, 50).replace(b'\0', b'q'); u.mem_write(VAL, b + b'\0'); return [OBJ, VAL]
def _v16(r, u): setup(r, u); return [OBJ, r.choice([0, 1, 2, 7, r.randrange(30)]), VAL]
def _vptr(r, u): setup(r, u); return [OBJ, r.choice([0, 1, 2, 7, r.randrange(30)]), VAL]
def _push(r, u): setup(r, u); deque(r, u, True); return [OBJ, VAL]
def _grow(r, u): setup(r, u); m = deque(r, u); return [OBJ, r.choice([1, 1, 2, 5, 8, 9, r.randrange(1, 40)])]
def _ufill(r, u): setup(r, u); return [BLK, r.randrange(20), VAL]
STR = [(OBJ, 0x40, 'bytes'), (LONG, 0x1000, 'bytes')] + HEAPOUT
CASES = [
    dict(orig=0x012350, new='StdExc_What', args=_what, orig_regs={'ecx': 0}, ret='eax', n=50),
    dict(orig=0x0123D0, new='Deque_Tidy_Thunk', args=_dtidy, orig_regs={'esi': 0}, out=OUT, n=100),
    dict(orig=0x012F40, new='DequePtr_Tidy', args=_dtidy, orig_regs={'esi': 0}, out=OUT, n=200),
    dict(orig=0x012460, new='VecPair_Tidy', args=_vpair, orig_regs={'esi': 0}, out=OUT, n=50),
    dict(orig=0x012B90, new='MStr_ConstructCopy', args=_ccopy, orig_regs={'ecx': 0}, ret='eax', out=STR, n=200),
    dict(orig=0x012BC0, new='MStr_Destroy', args=_destroy, orig_regs={'ecx': 0}, out=STR, n=100),
    dict(orig=0x012BF0, new='Vec_Tidy', args=_vtidy, orig_regs={'esi': 0}, out=OUT, n=50),
    dict(orig=0x012C20, new='DequePtr_Init', args=_dinit, orig_regs={'eax': 0}, out=OUT, n=20),
    dict(orig=0x012D20, new='MStr_AssignCStr', args=_cstr, orig_regs={'ecx': 0}, ret='eax', out=STR, n=300),
    dict(orig=0x012DB0, new='Vec16_ConstructN', args=_v16, out=OUT, n=100),
    dict(orig=0x012E50, new='VecPtr_ConstructN', args=_vptr, orig_regs={'esi': 0, 'eax': 1}, out=OUT, n=100),
    dict(orig=0x012EC0, new='DequePtr_PushBack', args=_push, orig_regs={'eax': 0}, out=OUT, n=400),
    dict(orig=0x0131C0, new='DequePtr_Growmap', args=_grow, orig_regs={'ebx': 0}, out=OUT, n=400),
    dict(orig=0x0134F0, new='Vec16_Ufill', args=_ufill, orig_regs={'eax': 0, 'ecx': 1, 'edx': 2}, out=OUT, n=100),
]
