"""memory builders for the containers of the mesh builder (src/cl_dll/studio_mesh_stl_c2.h)"""
from c2lib import *
def mal(e):
    e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: e.alloc(a[0] + 4)); e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')])
def junk(e, dwords): a = e.alloc(4 * dwords + 4); e.w(a, bytes(e.r.randrange(256) for _ in range(4 * dwords))); return a
def vector(e, size, n=None, spare=None, at=None):
    """a std::vector of n random elements of `size` bytes, possibly unallocated"""
    v = at or e.alloc(16); n = e.r.choice([0, 1, 3, 6, 12]) if n is None else n; spare = e.r.choice([0, 1, 2, 5]) if spare is None else spare
    if n + spare == 0 and e.r.random() < 0.7: e.wu(v, 0x11, 0, 0, 0); return v
    a = junk(e, (size * (n + spare) + 3) // 4); e.wu(v, 0x11, a, a + size * n, a + size * (n + spare)); return v
LEFT, PARENT, RIGHT, VALUE = 0, 4, 8, 12
SIZES = {'IntSet': 0x14, 'SurfaceBucketMap': 0x34, 'SurfaceGroupMap': 0x20}
class Tree:
    """a random valid red-black tree of black height bh; self.nodes in key order"""
    def __init__(self, e, kind, bh=None, at=None, deep=True):
        self.e, self.kind, self.size = e, kind, SIZES[kind]; self.col, self.nil = self.size - 4, self.size - 3
        self.head = e.alloc(self.size); self.nodes = []; self.key = e.r.randint(-20, 0); self.deep = deep
        bh = e.r.choice([0, 0, 1, 1, 2, 2, 3]) if bh is None else bh
        root = self.sub(bh, self.head, False)
        e.wu(self.head, self.nodes[0] if self.nodes else self.head, root, self.nodes[-1] if self.nodes else self.head); e.b(self.head + self.col, 1, 1)
        self.at = at or e.alloc(12); e.wu(self.at, 0x22, self.head, len(self.nodes))
    def sub(self, bh, parent, red):
        e = self.e; isred = red and e.r.random() < 0.5
        if bh == 0 and not isred: return self.head
        n = e.alloc(self.size); l = self.sub(bh if isred else bh - 1, n, not isred)
        self.key += e.r.randint(1, 4); self.nodes.append(n); self.value(n + VALUE, self.key)
        r = self.sub(bh if isred else bh - 1, n, not isred); e.wu(n, l, parent, r); e.b(n + self.col, not isred, 0); return n
    def value(self, a, key):
        self.e.wi(a, key)
        if self.kind == 'SurfaceBucketMap': vector(self.e, 16, at=a + 4); vector(self.e, 2, at=a + 20)
        if self.kind == 'SurfaceGroupMap': Tree(self.e, 'SurfaceBucketMap', self.e.r.choice([0, 1]) if self.deep else 0, a + 4)
    def newkey(self): return self.e.r.randint(-24, self.key + 4)
    def newvalue(self, key=None): a = self.e.alloc(self.size); self.value(a, self.newkey() if key is None else key); return a
    def pick(self): return self.e.r.choice(self.nodes) if self.nodes else self.head
    def slots(self):
        """(node, addLeft) of every free child"""
        e = self.e; return [(n, s) for n in self.nodes for s in (1, 0) if e.ru(n + (LEFT if s else RIGHT)) == self.head] or [(self.head, e.r.randrange(2))]
