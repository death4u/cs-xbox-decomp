from meshlib_c24 import *
def cases(K):
    def full(e): mal(e); return Tree(e, K, e.r.choice([1, 2, 2, 3]))
    def tree(e): mal(e); return Tree(e, K)
    def _end(e): t = full(e); return [t.pick()]
    def _step(e): t = tree(e); it = e.alloc(4); e.wu(it, t.head if e.r.random() < 0.1 else t.pick()); return [it]
    def _rot(side):
        def f(e):
            t = full(e); l = [n for n in t.nodes if e.ru(n + side) != t.head]
            while not l: t = full(e); l = [n for n in t.nodes if e.ru(n + side) != t.head]
            return [t.at, e.ru(t.head + PARENT) if e.ru(t.head + PARENT) in l and e.r.random() < 0.2 else e.r.choice(l)]
        return f
    def _erase(e): t = full(e); return [t.at, e.alloc(4), t.pick()]
    def _range(e):
        t = tree(e); l = t.nodes + [t.head]; i = e.r.randrange(len(l)); j = e.r.randint(i, len(l) - 1)
        if e.r.random() < 0.3: i, j = 0, len(l) - 1
        return [t.at, e.alloc(4), l[i], l[j]]
    L = [case(K + '_Min', _end, n=60), case(K + '_Max', _end, n=60), case(K + '_Increment', _step), case(K + '_Decrement', _step), case(K + '_RotateLeft', _rot(RIGHT)), case(K + '_RotateRight', _rot(LEFT)),
        case(K + '_BuyHead', lambda e: (mal(e), [])[1], n=5), case(K + '_Erase', _erase, n=600), case(K + '_EraseRange', _range, n=150)]
    def _buy(e):
        t = tree(e); a = [e.r.choice([t.head, 0x1234]), t.pick(), t.head, t.newvalue(), e.r.randrange(2)]
        if e.r.random() < 0.1: e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], 0)
        return a
    def _insertat(e): t = tree(e); n, left = e.r.choice(t.slots()); return [t.at, e.alloc(4), left, n, t.newvalue()]
    def _insert(e): t = tree(e); return [t.at, e.alloc(8), t.newvalue()]
    L.append(case(K + '_BuyNode', _buy, n=80))
    if K != 'IntSet': L += [case(K + '_InsertAt', _insertat, n=300), case(K + '_Insert', _insert, n=300)]
    return L
B = 'SurfaceBucketMap'
def btree(e): mal(e); return Tree(e, B)
def _node(e): mal(e); return [Tree(e, B, 1).pick()]
def _subtree(e): t = btree(e); return [t.at, t.pick()]
def _copysub(e): t = btree(e); u = Tree(e, B, 0); return [u.at, t.pick(), e.r.choice([u.head, 0x1234])]
def _copy(e): t = btree(e); u = Tree(e, B, 0); return [u.at, t.at]
CASES = cases('IntSet') + cases(B) + cases('SurfaceGroupMap') + [case(B + '_DestroyNode', _node, n=60), case(B + '_EraseSubtree', _subtree, n=60), case(B + '_Destroy', lambda e: [btree(e).at], n=60),
    case(B + '_CopySubtree', _copysub, n=80), case(B + '_Copy', _copy, n=80), case(B + '_CopyConstruct', lambda e: [e.alloc(12), btree(e).at], n=80), case('SurfaceGroupMap_DestroyNode', lambda e: (mal(e), [Tree(e, 'SurfaceGroupMap', 1).pick()])[1], n=60)]
