"""w50: the D3D state stack (D3DState_Push / Pop and its state blocks)"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr
from w9util import heap, HEAPOUT, HEAP
import test_water_w50 as W
S = SCRATCH
DEV = W.DEV; RES = W.RES
BLK = S + 0x40000; TS = S + 0x41000; RS = S + 0x41800; MAPA = S + 0x42000; BLKS = S + 0x43000
CASES = []
def stubs(u):
    s = W.stubs(u); s.add(0x305450, ['s0', 'eax', 'ecx'], retn=4); s.add(0x307D50, ['ecx', 'edx*0x70', 's0'], retn=4)
    return s
def rnd(r, n): return bytes(r.getrandbits(8) for _ in range(n))
def lists(r, u):
    nrs = r.randrange(6); nts = r.randrange(9)
    for i in range(nrs): wr(u, 0x370FF0 + 4 * i, 'I', r.choice([r.randrange(0x5C), r.randrange(0x5C, 0x88), 0x88, r.randrange(0x89, 0xA6), r.randrange(0xA6, 0xB0)]))
    for i in range(nts): wr(u, 0x370F70 + 4 * i, 'I', r.choice([r.randrange(0x0C), r.randrange(0x0C, 0x16), r.randrange(0x16, 0x1C), 0x1C, 0x1D, 0x1E, 0x1F]))
    wr(u, 0x370FE8, 'I', nts); wr(u, 0x371164, 'I', nrs)
    return nrs, nts
def block(r, u, a, nrs, nts):
    u.mem_write(a, rnd(r, 0x6C0))
    ts = a + 0x700; rs = a + 0x800
    wr(u, a + 4, 'III', ts, ts + 16 * nts, ts + 16 * nts); wr(u, a + 0x14, 'III', rs, rs + 4 * nrs, rs + 4 * nrs)
    for i in range(nts * 4): wr(u, ts + 4 * i, 'I', r.choice([0xFFFFFFFF, r.getrandbits(32), 1]))
    for i in range(nrs): wr(u, rs + 4 * i, 'I', r.choice([0xFFFFFFFF, r.getrandbits(32), 1]))
    for k in range(4): wr(u, a + 0x20 + 4 * k, 'I', r.choice([0, RES + 0x40 * k]))
    wr(u, a + 0x30, 'I', r.choice([0xFFFFFFFF, 0, 0x1234])); wr(u, a + 0x634, 'B', r.choice([0, 1]))
    wr(u, a + 0x638, 'I', r.choice([0xFFFFFFFF, 0, 0x5678])); wr(u, a + 0x6BC, 'B', r.choice([0, 1]))
def setup(r, u):
    heap(u); stubs(u); W.rnd_state(r, u); W.textures(r, u)
    wr(u, 0x314B48, 'I', r.choice([0, 0x10, 0x11])); u.mem_write(0x317298, rnd(r, 0xC00))
    wr(u, DEV + 0x798, 'I', r.choice([0, 0x1234])); wr(u, DEV + 0x784, 'I', r.choice([0, 0x5678]))
    wr(u, DEV, 'II', W.PB, r.choice([W.PB, W.PB + 0x800]))
    return lists(r, u)
STATE = W.STATE + [(0x317298, 0xC00, 'bytes'), (BLK, 0x900, 'bytes'), (0x552F3C, 0x14, 'bytes'), (MAPA, 0x100, 'bytes')] + HEAPOUT
def _cons(r, u): heap(u); lists(r, u); u.mem_write(BLK, rnd(r, 0x20)); return [BLK]
CASES.append(dict(orig=0x0123E0, new='D3DStateBlock_Construct', args=_cons, ret='eax', out=[(BLK, 0x20, 'bytes')] + HEAPOUT, n=100))
def _cap(r, u): nrs, nts = setup(r, u); block(r, u, BLK, nrs, nts); return [BLK]
CASES.append(dict(orig=0x0124A0, new='D3DStateBlock_Capture', args=_cap, out=STATE, n=300))
CASES.append(dict(orig=0x012630, new='D3DStateBlock_Apply', args=_cap, out=STATE, n=500))
def deque(r, u, n):
    """the state stack at 552F3C holding n blocks (at BLKS + 0x1000 * i)"""
    m = r.choice([1, 2, 4]) if n else r.choice([0, 1, 2])
    while m * 4 < n: m += 1
    off = r.randrange(m * 4) if m else 0
    maps = [MAPA + 0x40 + 0x10 * i for i in range(m)]
    wr(u, MAPA, '%dI' % max(m, 1), *(maps or [0]))
    for i in range(n):
        k = off + i; b = maps[(k // 4) % m] + 4 * (k % 4)
        wr(u, b, 'I', BLKS + 0x1000 * i if r.random() < 0.95 else 0)
    wr(u, 0x552F3C, 'IIIII', r.getrandbits(32), MAPA if m else 0, m, off, n)
def _push(r, u):
    setup(r, u); deque(r, u, r.choice([0, 0, 1, 2, 3, 5])); return []
CASES.append(dict(orig=0x012AE0, new='D3DState_Push', args=_push, out=STATE, n=300))
def _pop(r, u):
    nrs, nts = setup(r, u); n = r.choice([0, 1, 1, 2, 3, 5]); deque(r, u, n)
    for i in range(n):
        a = BLKS + 0x1000 * i; block(r, u, a, nrs, nts)
        # its vectors in the test heap so the frees are logged the same way
        wr(u, a + 4, 'I', HEAP + 0x80000 + 0x400 * i); wr(u, a + 0x14, 'I', HEAP + 0x80200 + 0x400 * i)
        ts, rs = HEAP + 0x80000 + 0x400 * i, HEAP + 0x80200 + 0x400 * i
        wr(u, a + 8, 'II', ts + 16 * nts, ts + 16 * nts); wr(u, a + 0x18, 'II', rs + 4 * nrs, rs + 4 * nrs)
        for j in range(nts * 4): wr(u, ts + 4 * j, 'I', r.choice([0xFFFFFFFF, r.getrandbits(32)]))
        for j in range(nrs): wr(u, rs + 4 * j, 'I', r.choice([0xFFFFFFFF, r.getrandbits(32)]))
    if n and struct.unpack('<I', u.mem_read(0x552F3C + 4, 4))[0]:
        # the popped entry must be a block (Apply has no NULL check)
        m, off = struct.unpack('<II', u.mem_read(0x552F3C + 8, 8)); k = off + n - 1
        mp = struct.unpack('<I', u.mem_read(MAPA + 4 * ((k // 4) % m), 4))[0]
        wr(u, mp + 4 * (k % 4), 'I', BLKS + 0x1000 * (n - 1))
    return []
CASES.append(dict(orig=0x012B20, new='D3DState_Pop', args=_pop, out=STATE + [(BLKS, 0x5000, 'bytes')], n=400))
