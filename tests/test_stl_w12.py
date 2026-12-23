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
NODES = S + 0x34000; TREE = S + 0x31400; IT = S + 0x31600
def rtree(r, u, c, nsz=0x30, nil=0x2D, strkey=True, k=None):
    """a random binary tree (heads nil); returns (head, [nodes in order])"""
    k = r.choice([0, 1, 2, 3, 6, r.randrange(25)]) if k is None else k
    head = NODES; nodes = [NODES + nsz * (i + 1) for i in range(k)]
    for a in [head] + nodes:
        u.mem_write(a, rnd(r, nsz)); u.mem_write(a + nil, bytes([0]))
    u.mem_write(head + nil, b'\1')
    def build(lst, parent):
        if not lst: return head
        i = r.randrange(len(lst)); n = lst[i]
        wr(u, n + 4, 'I', parent)
        wr(u, n, 'I', build(lst[:i], n)); wr(u, n + 8, 'I', build(lst[i + 1:], n))
        if strkey: mstr(c, n + 0xC)
        return n
    root = build(nodes, head)
    wr(u, head, 'III', nodes[0] if nodes else head, root, nodes[-1] if nodes else head)
    wr(u, TREE, 'III', r.randrange(1 << 32), head, k)
    return head, nodes
TOUT = [(NODES, 0x30 * 30, 'bytes'), (TREE, 0x10, 'bytes'), (IT, 4, 'bytes'), (LONG, 0x2000, 'bytes'), (OBJ, 0x80, 'bytes')] + HEAPOUT
def _cstr2(r, u):
    c = setup(r, u); b = rstr(r, 50).replace(b'\0', b'q'); u.mem_write(VAL, b + b'\0'); return [OBJ, VAL]
def _sp4(r, u):
    c = setup(r, u); mstr(c, A); mstr(c, B); return [OBJ, A, r.choice([A, B])] + [r.randrange(1 << 32) for _ in range(4)]
def _ccopy2(r, u):
    c = setup(r, u); mstr(c, A); mstr(c, A + 0x1C); return [OBJ, A]
def _pairc(r, u):
    c = setup(r, u); mstr(c, A); return [OBJ, A, VAL]
def _erasei(r, u):
    c = setup(r, u); head, ns = rtree(r, u, c, 0x18, 0x15, False)
    return [TREE, r.choice(ns + [head])]
def _erases(r, u):
    c = setup(r, u); head, ns = rtree(r, u, c)
    return [TREE, r.choice(ns + [head])]
def _appsub(r, u):
    c = setup(r, u); a = mstr(c, OBJ); src = OBJ if r.random() < 0.2 else A
    s = mstr(c, A) if src == A else a
    return [OBJ, src, r.randrange(len(s) + 1), r.choice([0, 1, 0xFFFFFFFF, r.randrange(len(s) + 2)])]
def _rrot(r, u):
    c = setup(r, u)
    while True:
        head, ns = rtree(r, u, c, k=r.randrange(2, 25))
        ns = [n for n in ns if struct.unpack('<I', u.mem_read(n, 4))[0] != head]
        if ns: return [r.choice(ns), TREE]
def _buynode(r, u):
    c = setup(r, u); mstr(c, A); wr(u, A + 0x1C, 'I', r.randrange(1 << 32))
    return [r.randrange(1 << 32), r.randrange(1 << 32), r.randrange(1 << 32), A, r.choice([0, 1])]
def _buyhead(r, u): setup(r, u); return []
def _dec(r, u):
    c = setup(r, u); head, ns = rtree(r, u, c, k=r.randrange(1, 25)); wr(u, IT, 'I', r.choice(ns + [head])); return [IT]
def _concat(r, u):
    c = setup(r, u); mstr(c, A); mstr(c, B); return [OBJ, A, r.choice([A, B])]
def _pcopy(r, u):
    c = setup(r, u); mstr(c, A); wr(u, A + 0x1C, 'I', r.randrange(1 << 32)); return [OBJ, A]
def _vcopy(r, u):
    setup(r, u); u.mem_write(BLK, rnd(r, 0x100)); i = r.randrange(20); j = r.randrange(i, 21)
    return [BLK + 4 * i, BLK + 4 * j, BLK + 4 * r.randrange(0, 40)]
def _dval(r, u): c = setup(r, u); mstr(c, OBJ + 0xC); return [OBJ]
CASES += [
    dict(orig=0x0134B0, new='MStr_ConstructCStr', args=_cstr2, orig_regs={'ecx': 0}, ret='eax', out=TOUT, n=100),
    dict(orig=0x013530, new='StrPair4_Construct', args=_sp4, ret='eax', out=TOUT, n=100),
    dict(orig=0x0135C0, new='MStr_ConstructCopyEsi', args=_ccopy2, orig_regs={'esi': 0}, ret='eax', out=TOUT, n=100),
    dict(orig=0x0135F0, new='MStr_ConstructSecond', args=_ccopy2, orig_regs={'esi': 0}, ret='eax', out=TOUT, n=100),
    dict(orig=0x014850, new='MapSI_PairConstruct', args=_pairc, orig_regs={'esi': 0}, ret='eax', out=TOUT, n=100),
    dict(orig=0x014880, new='TreeI_EraseSub', args=_erasei, orig_regs={'ecx': 0}, out=TOUT, n=100),
    dict(orig=0x0148C0, new='MapSI_EraseSub', args=_erases, orig_regs={'ecx': 0}, out=TOUT, n=100),
    dict(orig=0x014930, new='MStr_AppendSub', args=_appsub, orig_regs={'ebx': 0, 'ecx': 1, 'eax': 3}, ret='eax', out=TOUT, n=300),
    dict(orig=0x014B20, new='MapSI_Rrotate', args=_rrot, orig_regs={'ecx': 0}, out=TOUT, n=150),
    dict(orig=0x014B80, new='MapSI_BuyNode', args=_buynode, ret='eax', out=TOUT, n=100),
    dict(orig=0x014C30, new='MapSI_BuyHead', args=_buyhead, ret='eax', out=TOUT, n=10),
    dict(orig=0x014C70, new='MapSI_Dec', args=_dec, orig_regs={'edx': 0}, out=TOUT, n=200),
    dict(orig=0x014CF0, new='MStr_Concat', args=_concat, orig_regs={'esi': 0}, ret='eax', out=TOUT, n=200),
    dict(orig=0x014D90, new='MapSI_PairCopy', args=_pcopy, orig_regs={'esi': 0, 'edi': 1}, ret='eax', out=TOUT, n=100),
    dict(orig=0x014DC0, new='VecPtr_Copy', args=_vcopy, orig_regs={'ecx': 0, 'eax': 1}, ret='eax', out=OUT, n=100),
    dict(orig=0x014DF0, new='MapSI_DestroyVal', args=_dval, orig_regs={'esi': 0}, out=TOUT, n=50),
]
def _sptr(c, a, s):
    res = struct.unpack('<I', c.u.mem_read(a + 0x18, 4))[0]
    return struct.unpack('<I', c.u.mem_read(a + 4, 4))[0] if res >= 16 else a + 4
def _appptr(r, u):
    c = setup(r, u); s = mstr(c, OBJ)
    if s and r.random() < 0.3:
        p = _sptr(c, OBJ, s) + r.randrange(len(s)); return [OBJ, p, r.randrange(len(s) + 3)]
    b = rstr(r, 50); u.mem_write(VAL, b + b'\0'); return [OBJ, VAL, len(b)]
def _insch(r, u):
    c = setup(r, u); s = mstr(c, OBJ); return [OBJ, r.randrange(len(s) + 1), r.choice([0, 1, 3, 16, r.randrange(40)]), r.randrange(1 << 32)]
def _isnode(r, u):
    c = setup(r, u); wr(u, A, 'I', r.randrange(1 << 32)); mstr(c, A + 4)
    return [A, r.randrange(1 << 32), r.randrange(1 << 32), r.randrange(1 << 32), r.choice([0, 1])]
def _inc(r, u):
    c = setup(r, u); head, ns = rtree(r, u, c, k=r.randrange(1, 25)); wr(u, IT, 'I', r.choice(ns + [head])); return [IT]
def _max(r, u):
    c = setup(r, u); head, ns = rtree(r, u, c, k=r.randrange(1, 25)); return [r.choice(ns)]
def _ccs(r, u):
    c = setup(r, u); mstr(c, A); b = rstr(r, 40).replace(b'\0', b'q'); u.mem_write(VAL, b + b'\0'); return [OBJ, VAL, A]
def _csc(r, u):
    c = setup(r, u); mstr(c, A); b = rstr(r, 40).replace(b'\0', b'q'); u.mem_write(VAL, b + b'\0'); return [OBJ, A, VAL]
def _csub(r, u):
    c = setup(r, u); s = mstr(c, A); return [OBJ, A, r.randrange(len(s) + 1), r.choice([0, 1, 0xFFFFFFFF, r.randrange(len(s) + 2)])]
def _pcv(r, u): c = setup(r, u); mstr(c, A); return [OBJ, A, r.randrange(1 << 32)]
ARR2 = S + 0x50000
def _ucopy2(r, u):
    c = setup(r, u); k = r.randrange(8)
    for i in range(k): mstr(c, ARR2 + 0x1C * i)
    u.mem_write(ARR2 + 0x1C * 10, rnd(r, 0x1C * 10)); return [ARR2, ARR2 + 0x1C * k, ARR2 + 0x1C * 10]
def _spc(r, u): c = setup(r, u); mstr(c, A); mstr(c, B); return [OBJ, A, r.choice([A, B])]
def _spcopy(r, u): c = setup(r, u); mstr(c, A); mstr(c, A + 0x1C); return [OBJ, A]
UOUT = TOUT + [(ARR2, 0x1C * 20, 'bytes')]
CASES += [
    dict(orig=0x018560, new='MStr_AppendPtr', args=_appptr, orig_regs={'edx': 0, 'ecx': 1, 'eax': 2}, ret='eax', out=TOUT, n=300),
    dict(orig=0x018730, new='MStr_InsertCh', args=_insch, orig_regs={'esi': 0, 'eax': 1}, ret='eax', out=TOUT, n=300),
    dict(orig=0x0AEAA0, new='MapIS_BuyNode', args=_isnode, orig_regs={'ecx': 0}, ret='eax', out=TOUT, n=100),
    dict(orig=0x0AEB50, new='MapSI_Inc', args=_inc, orig_regs={'edx': 0}, out=TOUT, n=200),
    dict(orig=0x0AEBB0, new='MapSI_Max', args=_max, orig_regs={'eax': 0}, ret='eax', n=100),
    dict(orig=0x0AEBD0, new='MStr_ConcatCS', args=_ccs, orig_regs={'esi': 0, 'ecx': 1}, ret='eax', out=TOUT, n=200),
    dict(orig=0x0AF920, new='MStr_ConcatSC', args=_csc, orig_regs={'esi': 0, 'edi': 2}, ret='eax', out=TOUT, n=200),
    dict(orig=0x0BB7C0, new='MStr_ConstructSub', args=_csub, orig_regs={'esi': 0, 'edx': 1, 'ecx': 2}, ret='eax', out=TOUT, n=200),
    dict(orig=0x0C92C0, new='MapSI_PairConstructV', args=_pcv, orig_regs={'esi': 0}, ret='eax', out=TOUT, n=100),
    dict(orig=0x0DE810, new='VecStr_Ucopy2', args=_ucopy2, ret='eax', out=UOUT, n=100),
    dict(orig=0x1B7140, new='StrPair_Construct', args=_spc, ret='eax', out=TOUT, n=100),
    dict(orig=0x1B7B20, new='StrPair_Copy', args=_spcopy, orig_regs={'ecx': 1}, ret='eax', out=TOUT, n=100),
]
def wstr(c, a, k=None, long=None):
    r = c.r; k = r.choice([0, 1, 3, 7, 8, 9, r.randrange(30)]) if k is None else k
    w = [r.choice([0x61, 0x62, 0x4141, 0xFFFF, 0]) for _ in range(k)]
    b = struct.pack('<%dH' % k, *w)
    if long is None: long = k >= 8 or r.random() < 0.2
    if not long: c.u.mem_write(a, rnd(r, 4) + b + b'\0\0' + rnd(r, 14 - 2 * k) + struct.pack('<II', k, 7))
    else:
        res = max(k | 7, 8) + r.randrange(5)
        c.u.mem_write(c.lp, b + b'\0\0' + rnd(r, 2 * (res - k))); c.u.mem_write(a, rnd(r, 4) + struct.pack('<I', c.lp) + rnd(r, 12) + struct.pack('<II', k, res))
        c.lp = (c.lp + 2 * res + 16) & ~3
    return w
def _werase(r, u):
    c = setup(r, u); w = wstr(c, OBJ); return [OBJ, r.randrange(len(w) + 1), r.choice([0, 1, 0xFFFFFFFF, r.randrange(len(w) + 2)])]
def _wcmp(r, u):
    c = setup(r, u); w = wstr(c, OBJ); pos = r.randrange(len(w) + 1); n = r.choice([0, 1, 0xFFFFFFFF, r.randrange(len(w) + 2)])
    q = w[pos:pos + r.randrange(len(w) + 2)] + [r.choice([0x61, 0x4141, 0xFFFF]) for _ in range(r.choice([0, 0, 1, 2]))]
    if q and r.random() < 0.3: q[r.randrange(len(q))] = r.choice([0x60, 0x62, 0x4142])
    u.mem_write(VAL, struct.pack('<%dH' % len(q), *q) + b'\0\0')
    return [OBJ, pos, n, VAL, r.choice([len(q), len(q), r.randrange(len(q) + 1)])]
def _vcc(r, u):
    c = setup(r, u); k = r.choice([0, 1, 2, 5, r.randrange(12)])
    for i in range(k): mstr(c, ARR2 + 0x1C * i)
    f = ARR2 if k or r.random() < 0.5 else 0
    wr(u, A, 'IIII', r.randrange(1 << 32), f, f + 0x1C * k if f else 0, f + 0x1C * (k + 2) if f else 0); return [OBJ, A]
def _vbuy(r, u): setup(r, u); return [OBJ, r.choice([0, 1, 2, r.randrange(100)])]
CASES += [
    dict(orig=0x0BC370, new='WStr_Erase', args=_werase, orig_regs={'esi': 0, 'eax': 2}, ret='eax', out=TOUT, n=300),
    dict(orig=0x0D9C10, new='WStr_Compare', args=_wcmp, orig_regs={'ecx': 0, 'edi': 1, 'eax': 2}, ret='eax', n=400),
    dict(orig=0x0DCF70, new='VecStr_CopyConstruct', args=_vcc, orig_regs={'ecx': 1}, ret='eax', out=UOUT, n=200),
    dict(orig=0x0DD3C0, new='VecStr_Buy', args=_vbuy, orig_regs={'esi': 0, 'eax': 1}, ret='eax_lo8', out=TOUT, n=50),
    dict(orig=0x0DD470, new='Vec120_Buy', args=_vbuy, orig_regs={'esi': 0, 'eax': 1}, ret='eax_lo8', out=TOUT, n=50),
]
