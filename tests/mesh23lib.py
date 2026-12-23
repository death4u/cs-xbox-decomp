"""mesh23lib: vectors and red-black trees of the mesh builders in scratch memory"""
from c2lib import *
def libc(e):
    e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: e.alloc(max(a[0], 4)))
    e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')])
def rbytes(e, a, n): e.w(a, bytes(e.r.randrange(256) for _ in range(n)))
def keypad(e, b, n, size):
    """studiovertexkey_t has two bytes of padding at 0A, which C need not copy: keep them zero"""
    for i in range(n if size == 20 else 0): e.h(b + 20 * i + 10, 0)
def vec(e, size, a=None, n=None, spare=None):
    """std::vector of n random elements with room for spare more (n 0, spare 0: often no storage at all)"""
    a = a or e.alloc(16); n = e.r.choice([0, 0, 1, 2, 3, 5, 9]) if n is None else n; spare = e.r.choice([0, 0, 1, 2, 4, 8]) if spare is None else spare
    if n + spare == 0 and e.r.random() < .8: e.wu(a + 4, 0, 0, 0); return a
    b = e.alloc((n + spare) * size + 4); rbytes(e, b, n * size); keypad(e, b, n, size); e.wu(a + 4, b, b + n * size, b + (n + spare) * size); return a
class Tree:
    """std::map/set: keys sorted (signed or not by the caller), node of `size` bytes, isnil at `nil`, colour before it"""
    def __init__(s, e, keys, size, nil, a=None, fill=None):
        s.e, s.keys, s.size, s.nil = e, keys, size, nil; s.a = a or e.alloc(12); s.nodes = {}
        s.head = e.alloc(size); h = s.head; e.b(h + nil - 1, 1, 1)
        depth = {}
        def b(lo, hi, par, d):
            if lo >= hi: return h
            m = (lo + hi) // 2 if e.r.random() < .5 else (lo + hi - 1) // 2
            n = e.alloc(size); s.nodes[keys[m]] = n; depth[n] = d
            l = b(lo, m, n, d + 1); r = b(m + 1, hi, n, d + 1)
            e.wu(n, l, par, r, keys[m])
            if fill: fill(e, n + 16)
            return n
        root = b(0, len(keys), h, 0); mx = max(depth.values(), default=0); full = len(keys) == (1 << mx + 1) - 1
        for n, d in depth.items(): e.b(n + nil - 1, 0 if d == mx and d and (not full or s.redfull) else 1, 0)
        e.wu(h, s.nodes[keys[0]] if keys else h, root, s.nodes[keys[-1]] if keys else h); e.wu(s.a + 4, h, len(keys))
    redfull = True
    def leaf(s, key, signed=True):
        """(parent, left?) where key belongs"""
        e = s.e; w = s.head; n = e.ru(w + 4); left = 1
        while n != s.head:
            left = key < (e.ri(n + 12) if signed else e.ru(n + 12)); w = n; n = e.ru(n if left else n + 8)
        return w, int(left)
def polys(e, a): vec(e, 16, a); vec(e, 2, a + 16)
def keys(e, lo=-60, hi=60, n=None): return sorted(e.r.sample(range(lo, hi), e.r.choice([0, 1, 2, 3, 4, 5, 6, 7, 11, 15]) if n is None else n))
def lmtree(e, a=None, k=None): return Tree(e, keys(e) if k is None else k, 0x34, 0x31, a, polys)
def textree(e, a=None, k=None): return Tree(e, keys(e) if k is None else k, 0x20, 0x1D, a, lambda e, p: lmtree(e, p, keys(e, n=e.r.choice([0, 0, 1, 2, 4]))))
def surfset(e, a=None, k=None): return Tree(e, keys(e, 0x7FFFFFE0, 0x80000020) if k is None else k, 0x14, 0x11, a)
def pick(e, ks, lo=-62, hi=62): return e.r.choice(ks) if ks and e.r.random() < .3 else e.r.randrange(lo, hi)
