from hud23lib import *
from meshlib_c24 import Tree, mal, LEFT, PARENT, RIGHT, VALUE
import meshlib_c24 as ML
size(a1B6620=71)
ML.SIZES['StringMap'] = 0x48
def mstr(e, a, s):
    b = s.encode() if isinstance(s, str) else s
    if len(b) < 16: e.w(a, b'\0\0\0\0' + b + b'\0'); e.wi(a + 20, len(b), 15)
    else: p = e.alloc(len(b) + 1); e.w(p, b + b'\0'); e.wu(a + 4, p); e.wi(a + 20, len(b), len(b))
    return a
class T(Tree):
    def value(self, a, key): mstr(self.e, a, KEY(key)); mstr(self.e, a + 28, 'v' * abs(key % 30))
    def newkey(self): return self.e.r.randint(-24, self.key + 4)
def KEY(k): return 'k%03d' % (k + 100) + ('_long_long_name' if k % 3 == 0 else '')
def tree(e, bh=None, at=None): mal(e); return T(e, 'StringMap', bh, at)
def full(e): return tree(e, e.r.choice([1, 2, 2, 3]))
def key(e, t): return mstr(e, e.alloc(28), KEY(t.newkey()))
M = 'StringMap_'
def _step(e): t = tree(e); it = e.alloc(4); e.wu(it, t.head if e.r.random() < .1 else t.pick()); return [it]
def _rot(side):
    def f(e):
        t = full(e); l = [n for n in t.nodes if e.ru(n + side) != t.head]
        while not l: t = full(e); l = [n for n in t.nodes if e.ru(n + side) != t.head]
        return [t.at, e.r.choice(l + [e.ru(t.head + PARENT)] * (e.ru(t.head + PARENT) in l))]
    return f
def _erase(e): t = full(e); return [t.at, e.alloc(4), t.pick()]
def _range(e):
    t = tree(e); l = t.nodes + [t.head]; i = e.r.randrange(len(l)); j = e.r.randint(i, len(l) - 1)
    if B(e, .3): i, j = 0, len(l) - 1
    return [t.at, e.alloc(4), l[i], l[j]]
def _buy(e): t = tree(e); return [t.head, t.pick(), t.head, t.newvalue(), B(e)]
def _insertat(e): t = tree(e); n, left = e.r.choice(t.slots()); return [t.at, e.alloc(4), left, n, t.newvalue()]
def _insert(e): t = tree(e); return [t.at, e.alloc(8), t.newvalue()]
def _hint(e): t = tree(e); return [t.at, e.alloc(4), e.r.choice(t.nodes[:1] + t.nodes[-1:] + [t.head, t.head, t.pick(), t.pick()]), t.newvalue()]
def _hint2(e):
    t = tree(e, e.r.choice([0, 1, 2])); i = e.r.randrange(len(t.nodes) + 1); keys = [int(e.cs(n + 16)[1:4]) - 100 if e.ri(n + 36) < 16 else int(e.cs(e.ru(n + 16))[1:4]) - 100 for n in t.nodes]
    lo = keys[i - 1] if i else keys[0] - 3 if keys else 0; hi = keys[i] if i < len(keys) else lo + 3; k = (lo + hi) // 2
    return [t.at, e.alloc(4), (t.nodes + [t.head])[max(0, i - B(e))], t.newvalue(k)]
def _find(e): t = tree(e); return [t.at, e.alloc(4), key(e, t)]
def _low(e): r = _find(e); return [r[0], r[2]]
def _node(e): return [full(e).pick()]
def _pair(e): return [full(e).pick() + 12]
def _sub(e): t = tree(e); return [t.at, t.pick()]
def _tree(e): return [tree(e).at]
def _ctor(e): mal(e); return [e.alloc(12)]
CFG = 0x56D6DC
def cfgs(e):
    mal(e); names = sorted(['RStickRBut_custom.cfg', 'LStickRBut_custom.cfg', 'RStickLBut_custom.cfg', 'LStickLBut_custom.cfg', 'RMixStickRBut_custom.cfg', 'x.cfg']); t = T(e, 'StringMap', e.r.choice([0, 1]), CFG)
    for n, s in zip(t.nodes, e.r.choice([names, names[2:], names[1:]])): mstr(e, n + 12, s)
def _exec(e): cfgs(e); e.stub('Cbuf_AddText'); e.stub('Cbuf_Execute'); return [e.cstr(e.r.choice(['RStickRBut', 'LStickLBut', 'other', 'RMixStickRBut']))]
def argv(e, *l):
    e.wi(0x4253E8, len(l)); [e.wu(0x4251A8 + 4 * i, e.cstr(x)) for i, x in enumerate(l)]; e.wu(0x378558, e.fn('argc', 'v')); e.wu(0x37855C, e.fn('argv', 'v', 'o'))
def _cmd(e): argv(e, *['loadconfig', 'RStickRBut', 'x'][:e.r.choice([1, 2, 2, 3])]); e.stub('JoystickConfig_ExecLayout'); return []
def _read(e):
    cfgs(e); a = e.alloc(0x250); data = b'x' * e.r.choice([3, 15, 16, 200]); e.wi(a + 0x238, len(data)); p = e.alloc(4); e.wu(p, a); e.wu(0x552744, p * B(e, .9)); e.stub('CLangArchive_OpenFile', B(e, .8)); e.stub('CLangArchive_Read', len(data), lambda e, a: e.w(a[1], data)); e.stub('CLangFile_Close'); return [e.cstr(e.r.choice(['RStickRBut_custom.cfg', 'LStickRBut_custom.cfg', 'zz.cfg', 'a']))]
J = 'JoystickConfig_'
def cfg(e, vt=1):
    mal(e); c = e.alloc(32); e.wu(c, e.vtable('JoystickConfig', 1)); l = [e.alloc(0x148) for _ in range(e.r.randrange(4))] + [0]; [e.wu(a + 0x144, b) for a, b in zip(l, l[1:])]; e.wu(c + 12, l[0]); e.wi(c + 16, *[e.r.randrange(5) for _ in range(4)]); return c
def _load(e): c = cfg(e); e.wu(0x552C9C, c); e.stub(J + 'ReadCustomLayout'); e.stub(J + 'ExecLayout'); return [e.r.choice([0, 1, 2, 3, 0, 1, 2, 3, 4, 255]), B(e)]
def _init(e): e.wu(0x552C9C, cfg(e) * B(e)); mal(e); e.stub_addr(0x3C760, 'Cmd_AddCommand', 'v', 'c', [('s', 's'), ('s', 'o')]); return []
def _self(e): return [cfg(e)]
def _dtor(e): return [cfg(e), B(e)]
def _set(e): return [cfg(e), e.cstr(e.r.choice(['JOY1X', 'joy1y', 'JOY2X', 'JOY2Y', 'x']))]
def _get(e): p = e.alloc(0xE0); e.f(p + 0x14, 1.0, 2.0, 3.0, 4.0); return [cfg(e), p]
CASES = [case(M + 'Min', _node, n=40), case(M + 'Max', _node, n=40), case(M + 'Increment', _step), case(M + 'Decrement', _step), case(M + 'RotateLeft', _rot(RIGHT)), case(M + 'RotateRight', _rot(LEFT)), case(M + 'BuyHead', lambda e: (mal(e), [])[1], n=3), case(M + 'Erase', _erase, n=600), case(M + 'EraseRange', _range, n=100), case(M + 'BuyNode', _buy, n=30),
         case(M + 'InsertAt', _insertat, n=300), case(M + 'Insert', _insert, n=200), case(M + 'InsertHint', _hint, n=300), case(M + 'InsertHint', _hint2, n=300), case(M + 'Find', _find, n=100), case(M + 'LowerBound', _low, n=100), case(M + 'Index', _low, n=200), case('StringPair_Destruct', _pair, n=30), case(M + 'DestroyValue', _node, n=30), case(M + 'EraseSubtree', _sub, n=40),
         case(M + 'Construct', _ctor, n=3), case(M + 'Destruct', _tree, n=30), case('LoadConfig_f', _cmd, n=12), case(J + 'ReadCustomLayout', _read, n=60), case(J + 'ExecLayout', _exec, n=40), case(J + 'Load', _load, n=60), case(J + 'Init', _init, n=10), case(J + 'FreeList', _self, n=10), case(J + 'ScalarDeletingDtor', _dtor, n=10)] + \
        [case(J + 'Set%sAxis' % x, _set, n=30) for x in ('Forward', 'Look', 'Side', 'Turn')] + [case(J + 'Get' + x, _get, n=80) for x in ('Forward', 'Look', 'Side', 'Turn')]
