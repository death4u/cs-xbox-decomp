from meshlib_c24 import *
def insertn(size):
    def f(e):
        mal(e); v = vector(e, size); b, l = e.ru(v + 4), e.ru(v + 8); n = (l - b) // size if b else 0
        x = b + size * e.r.randrange(n) if n and e.r.random() < 0.3 else junk(e, (size + 3) // 4)       # also a value inside the vector
        return [v, b + size * e.r.randint(0, n), e.r.choice([0, 1, 1, 2, 5, 30]), x]
    return f
def count(e): return e.r.choice([0, 1, 2, 7])
def null(e, a, p=0.1): return 0 if e.r.random() < p else a
def ucopy(size):
    def f(e): n = count(e); a = junk(e, size * n // 4 + 1); return [a, a + size * n, null(e, e.alloc(size * n + 4)) if n < 2 else e.alloc(size * n + 4)]
    return f
def ufill(size):
    def f(e): n = count(e); return [null(e, e.alloc(size * n + 4)) if n < 2 else e.alloc(size * n + 4), n, junk(e, size // 4)]
    return f
def fill(size):
    def f(e): n = count(e); a = junk(e, size * n // 4 + 1); return [a, a + size * n, junk(e, size // 4)]
    return f
def back(size):
    def f(e): n = count(e); k = e.r.randint(0, 3); a = junk(e, size * (n + k) // 4 + 1); return [a, a + size * n, a + size * (n + k)]
    return f
def entry(e, key=None): k = [e.r.randint(-1, 1), e.r.randint(-1, 1), e.r.choice([0, 5, 0x80000000, 0xFFFFFFFF])] if key is None else key; return struct.pack('<iiI', *k) + bytes(e.r.randrange(256) for _ in range(56))
def key(b): return struct.unpack('<iiI', b[:12])
def entries(e, n, srt=False, distinct=False):
    l = [entry(e, [e.r.randint(-1, 1), e.r.randint(-9, 9), e.r.randrange(1 << 32)] if distinct else None) for _ in range(n)]
    if e.r.random() < 0.15: l = [entry(e, [1, 2, 3]) for _ in range(n)]                               # all equal
    if srt: l.sort(key=key)
    a = e.alloc(0x44 * n + 4); e.w(a, b''.join(l) + b'\0'); return a, l
def size(e): return e.r.choice([1, 2, 3, 5, 9, 20])
def _two(e): n = size(e); a, _ = entries(e, n); return [a, a + 0x44 * n]
def _sort(e): n = e.r.choice([0, 1, 2, 10, 32, 33, 45, 80]); a, _ = entries(e, n, e.r.random() < 0.15, e.r.random() < 0.5); return [a, a + 0x44 * n, e.r.choice([n, n, 0, 1])]
def _part(e): n = e.r.choice([2, 5, 33, 42, 80]); a, _ = entries(e, n, e.r.random() < 0.15, e.r.random() < 0.5); return [e.alloc(8), a, a + 0x44 * n]
def _med3(e): a, _ = entries(e, 3); return [a, a + 0x44, a + 0x88]
def _med(e): n = e.r.choice([3, 20, 41, 42, 60]); a, _ = entries(e, n); return [a, a + 0x44 * (n // 2), a + 0x44 * (n - 1)]
def _rot(e): n = e.r.choice([1, 2, 3, 6, 9, 12]); a, _ = entries(e, n); return [a, a + 0x44 * e.r.randint(0, n), a + 0x44 * n]
def heap(l):
    for i in range(1, len(l)):
        while i and key(l[(i - 1) // 2]) < key(l[i]): j = (i - 1) // 2; l[i], l[j] = l[j], l[i]; i = j
    return l
def _heap(e): n = size(e); a, l = entries(e, n); e.w(a, b''.join(heap(l))); return [a, a + 0x44 * n]
def _adjust(e): n = size(e); a, l = entries(e, n); return [a, e.r.randrange(n), n, *struct.unpack('<17I', entry(e))]
def _push(e): n = size(e); a, l = entries(e, n); h = e.r.randrange(n); e.w(a, b''.join(heap(l))); return [a, h, 0 if e.r.random() < 0.8 else e.r.randint(0, h), *struct.unpack('<17I', entry(e))]
def _lower(e): n = e.r.choice([0, 1, 2, 7, 15]); a, l = entries(e, n, True); x = e.alloc(0x44); e.w(x, entry(e)); return [e.alloc(4), a, a + 0x44 * n, x]
def _swap(e): a, _ = entries(e, 3); return [a, a + 0x44 * e.r.choice([0, 1, 2])]
def _blower(e):
    n = e.r.choice([0, 1, 2, 7, 15]); a = junk(e, 20 * n + 1); x = junk(e, 20); k = [e.r.randrange(1 << 32) for _ in range(n + 1)]; e.wu(x, e.r.choice(k))
    for i, v in enumerate(sorted(k[:n])): e.wu(a + 0x50 * i, v)
    return [e.alloc(4), a, a + 0x50 * n, x]
def vkey(e): return struct.pack('<5hhIi', *[e.r.choice([-1, 0, 0, 0, 0, 1]) for _ in range(5)], 0x77, e.r.choice([0, 1, 0xFFFFFFFF]), e.r.randrange(99))
def _vlower(e):
    n = e.r.choice([0, 1, 2, 7, 15, 40]); l = [vkey(e) for _ in range(n)]; K = lambda b: struct.unpack('<5hhI', b[:16])
    a = e.alloc(20 * n + 4); e.w(a, b''.join(l) + b'\0'); v = e.alloc(16); e.wu(v, 0, a, a + 20 * n, a + 20 * n); o = sorted(range(n), key=lambda i: K(l[i])); p = e.alloc(4 * n + 4); e.wu(p, *o, 0)
    x = e.alloc(20); e.w(x, e.r.choice(l) if n and e.r.random() < 0.4 else vkey(e)); return [e.alloc(4), p, p + 4 * n, v, x]
def _range(e):
    mal(e); v = vector(e, 4); b, l = e.ru(v + 4), e.ru(v + 8); n = (l - b) // 4 if b else 0; k = e.r.choice([0, 1, 2, 5, 30]); s = junk(e, k)
    return [v, b + 4 * e.r.randint(0, n), s, s + 4 * k, 0]
S = 'StudioMeshEntrySort_'
def names(N, size, *which): return [case(N + '_' + w, {'InsertN': insertn, 'Fill': fill, 'CopyBackward': back, 'UninitializedFillN': ufill}.get(w, ucopy)(size), n=400 if w == 'InsertN' else 40) for w in which]
ALL = 'UninitializedCopy', 'UninitializedFillN', 'Fill', 'CopyBackward'
CASES = names('IndexVector', 2, 'InsertN', 'UninitializedCopy') + names('StudioVertexVector', 12, *ALL, 'InsertN', 'UninitializedCopyConst') + names('BrushVertexVector', 16, 'InsertN', 'CopyBackward', 'UninitializedCopy') \
    + names('MeshPartVector', 24, *ALL, 'InsertN', 'UninitializedCopyConst') + names('StudioVertexKeyVector', 20, *ALL) + names('StudioMeshEntryVector', 0x44, *ALL) + names('BrushMeshEntryVector', 0x50, *ALL) \
    + [case('BrushVertexVector_CopyConstruct', lambda e: (mal(e), [e.alloc(16), vector(e, 16)])[1], n=60), case('MeshIntVector_Copy', ucopy(4), n=40), case('MeshIntVector_InsertRange', _range, n=300),
    case('StudioVertexKey_LowerBound', _vlower, n=400), case('StudioMeshEntry_LowerBound', _lower), case('BrushMeshEntry_LowerBound', _blower), case('StudioMeshEntry_Swap', _swap, n=30),
    case(S + 'Sort', _sort, n=120), case(S + 'Partition', _part), case(S + 'SortHeap', _heap, n=60), case(S + 'InsertionSort', _two), case(S + 'Median', _med), case(S + 'MakeHeap', _two), case(S + 'Median3', _med3),
    case(S + 'AdjustHeap', _adjust), case(S + 'PushHeap', _push), case(S + 'PopHeap', _heap), case(S + 'Rotate', _rot)]
