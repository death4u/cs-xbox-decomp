from test_utlsymbol_c21 import *
def itree(e, n, stride, less, flag, cap=16):
    """a valid red-black tree with int links; symbols 0, 10, 20... in random storage order"""
    t = e.alloc(0x20); els = e.alloc(cap * stride); order = list(range(n)); e.r.shuffle(order); nodes = {}; e.wi(flag, e.r.choice([1, 1, 0]))
    def build(lo, hi, par, depth):
        if lo >= hi: return -1
        m = (lo + hi) // 2; i = order[m]; l = build(lo, m, i, depth + 1); r = build(m + 1, hi, i, depth + 1); nodes[i] = [l, r, par, depth, m * 10]; return i
    root = build(0, n, -1, 0); d = max([v[3] for v in nodes.values()] or [0]); full = n == 2 ** (d + 1) - 1
    for i, v in nodes.items():
        e.wi(els + stride * i, v[0], v[1], v[2], 0 if v[3] == d and d and (not full or B(e)) else 1); h(e, els + stride * i + 0x10, v[4]); e.wi(els + stride * i + 0x14, 100 + i, 200 + i)
    e.wu(t, less, els, cap, e.r.choice([0, 0, 4])); e.wi(t + 0x10, root, n, -1, n); return t
def pk(e, n=None): crt(e); return itree(e, e.r.randrange(0, 9) if n is None else n, 0x1C, 0x114880, 0x5C9638)
def ent(e): k = e.alloc(12); h(e, k, e.r.choice([0, 10, 20, 30, 40, 5, 35, 99])); e.wi(k + 4, 7, 8); return k
def gi(e, a): return struct.unpack('<i', bytes(e.u.mem_read(a, 4)))[0]
def grow(e, t, stride):
    n = gi(e, t + 0x1C); k = e.r.random()
    if k < 0.4: e.wi(t + 8, n)
    if n == 0 and B(e): e.wi(t + 4, 0); e.wi(t + 8, 0)
    elif n and k > 0.7: e.wi(t + 0x18, n); e.wi(gi(e, t + 4) + stride * n, n, e.r.choice([-1, 5]), 3, 4)
    return t
def _links(e): return [pk(e, 5), e.r.choice([0, 1, 4, -1])]
def _nn(e): return [grow(e, pk(e), 0x1C)]
def leafs(stride, mk):
    def f(e):
        t = mk(e); els = gi(e, t + 4); l = [(i, s) for i in range(gi(e, t + 0x1C)) for s in (0, 1) if gi(e, els + stride * i + (0 if s else 4)) == -1]
        if B(e, 0.1): e.wi(t + 0x10, -1); return [t, -1, B(e)]
        i, s = e.r.choice(l); return [t, i, s]
    return f
def rots(stride, side, mk):
    def f(e): t = mk(e); els = gi(e, t + 4); return [t, e.r.choice([i for i in range(gi(e, t + 0x1C)) if gi(e, els + stride * i + side) != -1])]
    return f
def rebs(stride, mk):
    def f(e):
        t = mk(e); els = gi(e, t + 4); n = gi(e, t + 0x1C); g = lambda i: [gi(e, els + stride * i + 4 * k) for k in range(4)]; tag = lambda i, c: e.wi(els + stride * i + 12, c); l = [i for i in range(n) if g(i)[2] != -1 and g(g(i)[2])[2] != -1]
        if not l or B(e, 0.1): return [t, e.r.randrange(n)]
        i = e.r.choice(l); p = g(i)[2]; q = g(p)[2]; u = g(q)[0] if g(q)[1] == p else g(q)[1]; tag(i, 0); tag(p, 0); tag(q, 1); (tag(u, B(e)) if u != -1 else 0); return [t, i]
    return f
def pk7(e): return pk(e, e.r.choice([3, 7, 9]))
def pk9(e): return pk(e, e.r.choice([3, 7, 8, 9, 9]))
def _of(e, name=None): o = e.alloc(8); e.wu(o, e.r.choice([5, 6, 7]), e.r.choice([0, e.cstr('e:\\pak0.pak')]) if name is None else name); return o
def gv(size, elem, extra=1):
    """a CUtlVector whose elements elem(e, address, i) fills"""
    def f(e, n=None, full=None):
        v = e.alloc(0x14); n = e.r.randrange(0, 5) if n is None else n; cap = n + e.r.choice([0, 0, 2]); mem = e.alloc(max(cap, 1) * size) if cap else 0; e.wi(v, mem, cap, e.r.choice([0, 0, 2]), n)
        for i in range(n): elem(e, mem + size * i, i)
        return v
    return f
nam = lambda e, a, i: e.wu(a, i + 4, e.r.choice([0, e.cstr('n%d' % i)])); files = gv(8, nam); ptrs = gv(4, lambda e, a, i: e.wi(a, i + 4))
def path(e, a, i):
    e.w(a, bytes(0x38)); h(e, a, 1, 2); pk_ = B(e); fh = e.alloc(0x24); e.wi(fh + 12, e.r.choice([4, 5, 9])); e.b(a + 5, pk_); e.wu(a + 12, e.r.choice([0, fh, fh]) if pk_ else 0); e.wu(a + 0x1C, e.r.choice([0, e.alloc(0x40)]), 4, e.r.choice([0, 0, -1]))
paths = gv(0x38, path)
def find(e, a, i): e.w(a, bytes([i + 1] * 0x15C)); e.wu(a + 0x144, e.r.choice([0, e.alloc(8)]), 5); e.wi(a + 0x14C, e.r.choice([0, 0, -1]), 3)
finds = gv(0x15C, find)
def fsys(e): f = e.alloc(0x60); e.wu(f, e.vtable('IFileSystem', 70)); e.wu(0x55295C, f); return f
def fs(e): f = fsys(e); v = ptrs(e); e.w(f + 0x18, bytes(e.u.mem_read(v, 16))); return f
def sym(e): t, ws = table(e, icase=0); e.wu(0x552964, t); e.b(0x5BDA3C, 1); ready(e)
def withcrt(f): return lambda e: (crt(e), f(e))[1]
def _num(v): return lambda e: (crt(e), [v(e), e.r.choice([0, 1, 1, 2, 7])])[1]
CASES = [case('CPackFileEntry_Construct', lambda e: [e.r.choice([0, e.alloc(12)])]), case('PackFileTree_Links', _links), case('PackFileTree_NewNode', _nn), case('PackFileTree_RotateLeft', rots(0x1C, 4, pk7)), case('PackFileTree_RotateRight', rots(0x1C, 0, pk7)), case('PackFileTree_InsertRebalance', rebs(0x1C, pk9), n=400), case('PackFileTree_InsertAt', leafs(0x1C, pk9), n=300),
    case('PackFileTree_InsertNode', lambda e: [grow(e, pk(e), 0x1C), ent(e)], n=300), case('PackFileTree_Find', lambda e: [pk(e), ent(e)]), case('CPackFileEntry_CopyConstruct', lambda e: [e.r.choice([0, e.alloc(12)]), ent(e)]), case('PackFileTree_Insert', lambda e: [grow(e, pk(e), 0x1C), ent(e)], n=300), case('CPackFileEntry_Less', lambda e: [ent(e), ent(e)]),
    case('CUtlMemory_PurgeFn', withcrt(lambda e: [e.r.choice([files, _vecneg])(e)])), case('COpenedFile_CopyConstruct', withcrt(lambda e: [e.alloc(8), _of(e)])), case('COpenedFile_SetName', withcrt(lambda e: [_of(e), e.cstr('abc')])), case('COpenedFile_CopyConstructAt', withcrt(lambda e: [e.r.choice([0, e.alloc(8)]), _of(e)])),
    case('OpenedFileVector_GrowVector', _num(files)), case('OpenedFileVector_AddToTail', withcrt(lambda e: [files(e), _of(e)])), case('OpenedFileVector_FindAndRemove', withcrt(lambda e: [files(e), _of(e)])), case('OpenedFileVector_Destruct', withcrt(lambda e: [neg(e, files(e))])), case('FileVector_Find', lambda e: [ptrs(e), _of(e)]), case('FileVector_FindAndRemove', lambda e: [ptrs(e), _of(e)]),
    case('CSearchPath_Construct', lambda e: (crt(e), sym(e), [e.alloc(0x38)])[2]), case('CSearchPath_ConstructAt', lambda e: (crt(e), sym(e), [e.alloc(0x38)])[2]), case('CSearchPath_Destruct', lambda e: (crt(e), fs(e), [e.ru(paths(e, 1))])[2]), case('SearchPathVector_GrowVector', _num(paths)), case('SearchPathVector_AddToTail', lambda e: (crt(e), sym(e), [paths(e)])[2], mincov=65, note='the memmove is dead code: the new element is always the last one'), case('SearchPathVector_RemoveAll', lambda e: (crt(e), fs(e), [neg(e, paths(e))])[2]), case('SearchPathVector_Destruct', lambda e: (crt(e), fs(e), [neg(e, paths(e))])[2]),
    case('FindData_Construct', lambda e: [e.r.choice([0, e.alloc(0x15C)])]), case('FindData_Destruct', withcrt(lambda e: [e.ru(finds(e, 1))])), case('FindDataVector_GrowVector', _num(finds)), case('FindDataVector_InsertBefore', withcrt(lambda e: (lambda v: [v, e.r.choice([gi(e, v + 12), 0])])(finds(e)))), case('FindDataVector_FastRemove', withcrt(lambda e: (lambda v: [v, e.r.randrange(gi(e, v + 12))])(finds(e, e.r.randrange(1, 5))))), case('FindDataVector_Destruct', withcrt(lambda e: [neg(e, finds(e))]))]
import c2lib; c2lib._fsize.update({0x113540: 0x2D, 0x1136B0: 0x2D})
CASES += [case('OpenedFileVector_DestructFull', withcrt(lambda e: [neg(e, files(e))])), case('FindDataVector_DestructFull', withcrt(lambda e: [neg(e, finds(e))]))]
def neg(e, v): (e.wi(v + 8, -1) if B(e, 0.2) else 0); return v
def _vecneg(e): return neg(e, neg(e, files(e)))
