"""the book-keeping of the GPU memory and its std::map<void *, unsigned>"""
from eng23lib import *
from mesh23lib import Tree, pick, vec
NIL = 0x15
def keys(e, n=None): return sorted(e.r.sample(range(0x7FFFFFE0, 0x80000020), e.r.choice([0, 1, 2, 3, 4, 5, 6, 7, 11, 15]) if n is None else n))
def tree(e, a=None, k=None): return Tree(e, keys(e) if k is None else k, 0x18, NIL, a, lambda e, p: e.wu(p, e.r.randrange(1, 9999)))
def key(e, k): return pick(e, k, 0x7FFFFFDE, 0x80000022)
def pkey(e, k, *more): a = e.alloc(8); e.wu(a, key(e, k), *more); return a
def _at(e): libc(e); k = keys(e); return [tree(e, k=k).a, pkey(e, k)]
def _find(e): k = keys(e); t = tree(e, k=k); return [t.a, e.alloc(4), pkey(e, k)]
def _hint(e):
    libc(e); k = keys(e); t = tree(e, k=k); v = pkey(e, k, 55); x = e.ru(v); c = [t.head] + [t.nodes[y] for y in [y for y in k if y >= x][:1] + [y for y in k if y < x][-1:]]
    return [t.a, e.alloc(4), e.r.choice(c) if flip(e, .75) or not k else t.nodes[e.r.choice(k)], v]
def _ins(e): libc(e); k = keys(e); t = tree(e, k=k); return [t.a, e.alloc(8), pkey(e, k, 66)]
def _range(e):
    libc(e); k = keys(e); t = tree(e, k=k); i = e.r.randint(0, len(k)); j = e.r.randint(i, len(k))
    if flip(e, .3): i, j = 0, len(k)
    n = [t.nodes[x] for x in k] + [t.head]; return [t.a, e.alloc(4), n[i], n[j]]
def _sub(e): libc(e); t = tree(e); return [t.a, e.ru(t.head + 4)]
def _rot(e):
    k = keys(e, e.r.choice([3, 4, 7, 11])); t = tree(e, k=k); return [t.a, e.r.choice([n for n in t.nodes.values() if e.ru(n + 8) != t.head])]
def _node(e): e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], 0 if flip(e, .2) else e.alloc(32)); return [1, 2, 3, pkey(e, [], 5), 1]
def _head(e): libc(e); return []
def _dec(e): k = keys(e); t = tree(e, k=k); a = e.alloc(4); e.wu(a, e.r.choice([t.head] + list(t.nodes.values()))); return [a]
FILES = ['a.cpp', 'b.cpp', 'c.cpp']
def tracker(e, full=False):
    L = [e.cstr(s) for s in FILES]
    for c in range(3):
        b = 0x3820D0 + 0xE28 * c; e.wu(b, c, e.cstr(['ContiguousMemory', 'CreateTexture', 'CreateCompressedTexture'][c]), e.r.randrange(1 << 31, 1 << 32) if flip(e) else 30000, e.r.randrange(0, 30000), e.r.randrange(2, 90), 2)
        n = 100 if full else e.r.randrange(0, 6)
        for i in range(100):
            s = b + 0x18 + 0x24 * i; k = keys(e, e.r.choice([0, 1, 2, 5]) if not full else 0) if i < n else []; t = tree(e, s + 0x18, k)
            if i < n: e.wu(s, e.r.choice(L), e.r.randrange(1, 4), e.r.randrange(9999), e.r.randrange(9999), len(k), e.r.choice([1, 5, 30]))
    return L
def memory(e, c):
    b = 0x3820D0 + 0xE28 * c; h = [e.ru(b + 0x18 + 0x24 * i + 0x1C) for i in range(6)]; L = [e.ru(e.ru(x + 4) + 12) for x in h if e.ru(x + 4) != x]; return e.r.choice(L) if L and flip(e, .8) else e.r.randrange(0x7FFFFFE0, 0x80000020)
def _alloc(e): libc(e); printf(e, 'Con_Printf'); L = tracker(e, flip(e, .15)); c = e.r.randrange(0, 4); return [e.r.randrange(0x7FFFFFE0, 0x80000020), e.r.choice(L), e.r.randrange(1, 5), c, e.r.choice([0, 5, 4096, 40000])]
def _free(e): libc(e); tracker(e); c = e.r.randrange(0, 4); return [memory(e, min(c, 2)), e.r.randrange(0, 9999), c]
def _cmp(e): L = [e.r.choice([0, 1, 5, 0x80000000, 0xFFFFFFFF]) for _ in range(2)]; return [vec23(e, 0, 0, x) for x in L]
def usage(e):
    L = tracker(e)
    for c in range(3):
        for i in range(e.r.choice([0, 3, 9, 12, 100])):
            s = 0x3820D0 + 0xE28 * c + 0x18 + 0x24 * i; e.wu(s, e.r.choice(L), i + 1, (0xFFFFFF00 if flip(e, .1) else 4 << 20) - 7 * i * c - i, e.r.getrandbits(32), 3, 5)
        e.wu(0x3820D0 + 0xE28 * c + 8, e.r.getrandbits(32), e.r.getrandbits(32))
def _rep(e): usage(e); printf(e, 'Con_Printf'); return [e.r.randrange(3)]
def _repf(e): return _rep(e)[:0]
def texture(e):
    t = e.alloc(0x18); e.wu(t + 12, e.r.choice([0, 1, 3, 9, 15]) << 16 | 0xF0F0FFFF & e.r.getrandbits(32)); f = e.r.choice([0xC, 0xE, 0xF, 6, 0x12])
    e.stub('D3DTexture_GetLevelDesc', fn=lambda e, a: e.u.mem_write(a[2], struct.pack('<7I', f if a[1] == 0 else 6, 1, 0, 4096 >> a[1], 0, 8, 8))); return t
def _tall(e): e.stub('X_GpuMemAlloc'); return [texture(e), e.cstr('x.cpp'), 55]
def _tlev(e): e.stub('X_GpuMemAlloc'); return [texture(e), e.r.randrange(2), e.cstr('x.cpp'), 55]
def _tfree(e): e.stub('X_GpuMemFree'); return [texture(e)]
def _cslot(e): libc(e); o = e.alloc(0x24); e.randomize(o, 9); return [o]
def _dslot(e): libc(e); o = e.alloc(0x24); tree(e, o + 0x18); return [o]
def _dcat(e): libc(e); tracker(e); return [0x3820D0 + 0xE28 * e.r.randrange(3)]
c2lib.fsize(0); c2lib._fsize[0x0B1330] = 0x0B1366 - 0x0B1330
CASES = [case('GpuMemMap_At', _at), case('GpuMemMap_Find', _find), case('GpuMemMap_InsertHint', _hint, n=400), case('GpuMemMap_Insert', _ins), case('GpuMemMap_EraseRange', _range), case('GpuMemMap_EraseSubtree', _sub, n=60), case('GpuMemMap_RotateLeft', _rot), case('GpuMemMap_BuyNode', _node, n=30), case('GpuMemMap_BuyHead', _head, n=3), case('GpuMemMap_Decrement', _dec),
    case('GpuMemSlot_Construct', _cslot, n=5), case('GpuMemSlot_Destruct', _dslot, n=40), case('GpuMemCategory_Destruct', _dcat, n=10), case('X_GpuMemAlloc', _alloc), case('X_GpuMemFree', _free), case('X_GpuMemSlotCompare', _cmp, n=60), case('X_GpuMemReportCategory', _rep, n=100), case('X_GpuMemReport_f', _repf, n=100),
    case('X_GpuMemTextureAlloc', _tall, n=60), case('X_GpuMemTextureLevelAlloc', _tlev, n=60), case('X_GpuMemTextureFree', _tfree, n=60)]
