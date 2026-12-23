from c21lib import *
from c22lib import libc
def crt(e):
    libc(e); sz = {}
    def re_(a): n = e.alloc(max(a[1], 4)); o = a[0]; e.w(n, bytes(e.u.mem_read(o, min(a[1], 0x400)))); return n
    e.stub_addr(0x22E1E7, 'realloc', 'p', 'c', [('s', 'p'), ('s', 'i')], re_)
def h(e, a, *v): e.w(a, struct.pack('<%dH' % len(v), *v))
WORDS = ['a', 'A', 'maps\\', 'e:\\game', 'E:\\Game', 'zz', 'm', 'maps', 'q', '']
def table(e, n=None, cap=16, icase=None):
    """a real CUtlSymbolTable with n strings: a valid red-black tree built by a small model"""
    t = e.alloc(0x2C); n = e.r.randrange(0, 9) if n is None else n; pool = b''; els = e.alloc(cap * 12); ic = B(e, 0.3) if icase is None else icase
    e.wu(t, 0x115C20 if ic else 0x115BA0, els, cap, e.r.choice([0, 0, 4])); key = (lambda w: w.lower()) if ic else (lambda w: w)
    ws = []
    for w in e.r.sample(WORDS, len(WORDS)):
        if key(w) not in [key(x) for x in ws]: ws.append(w)
    ws = ws[:n]; n = len(ws); offs = []
    for w in ws: offs.append(len(pool)); pool += w.encode() + b'\0\0'
    order = sorted(range(n), key=lambda i: key(ws[i])); nodes = {}
    def build(lo, hi, par, depth):
        if lo >= hi: return 0xFFFF
        m = (lo + hi) // 2; i = order[m]; l = build(lo, m, i, depth + 1); r = build(m + 1, hi, i, depth + 1); nodes[i] = [l, r, par, depth]; return i
    root = build(0, n, 0xFFFF, 0); d = max([v[3] for v in nodes.values()] or [0]); full = n == 2 ** (d + 1) - 1
    for i, v in nodes.items(): h(e, els + 12 * i, v[0], v[1], v[2], 0 if v[3] == d and d and (not full or B(e)) else 1); e.wi(els + 12 * i + 8, offs[i])
    h(e, t + 0x10, root, n, 0xFFFF, n); pm = e.alloc(0x200); e.w(pm, pool or b'\0'); ca = e.r.choice([len(pool), len(pool) + 1, 0x200]); e.wu(t + 0x18, pm if n else 0, ca if n else 0, e.r.choice([0x100, 0, 3]), len(pool)); return t, ws
def ctx(e, t, s): e.wu(0x5622B0, s); e.wu(0x5622B4, t)
def ready(e): e.wi(0x5C9630, e.r.choice([1, 1, 0]))
def tab(f):
    def g(e): crt(e); ready(e); t, ws = table(e); return f(e, t, ws)
    return g
@tab
def _add(e, t, ws): return [t, e.alloc(4), e.r.choice([0] + [e.cstr(w) for w in WORDS] * 2)]
def _links(e): ready(e); t, ws = table(e, 5); return [t, e.r.choice([0, 1, 4, 0xFFFF])]
@tab
def _find(e, t, ws):
    k = e.alloc(4); e.wi(k, -1); ctx(e, t, e.cstr(e.r.choice(WORDS + ['none']))); return [t, k]
@tab
def _new(e, t, ws):
    k = e.alloc(4); e.wi(k, -1); ctx(e, t, e.cstr(e.r.choice(WORDS + ['none']))); n = len(ws)
    if B(e, 0.4): e.wi(t + 8, n if n else 0)
    if B(e, 0.1): e.wi(t + 4, 0); e.wi(t + 8, 0); h(e, t + 0x10, 0xFFFF, 0, 0xFFFF, 0)
    elif n and B(e, 0.3): h(e, t + 0x14, n); h(e, e.ru(t + 4) + 12 * n, 9, 7, 9, 9)
    return [t, k]
def _node(e): return _new(e)[:1]
def _at(e):
    crt(e); ready(e); t, ws = table(e, e.r.randrange(1, 9)); els = e.ru(t + 4); leaf = [(i, s) for i in range(len(ws)) for s in (0, 1) if struct.unpack('<H', bytes(e.u.mem_read(els + 12 * i + (0 if s else 2), 2)))[0] == 0xFFFF]
    if B(e, 0.1): h(e, t + 0x10, 0xFFFF); return [t, 0xFFFF, B(e)]
    i, s = e.r.choice(leaf); return [t, i, s]
def _rot(side):
    def f(e):
        ready(e); t, ws = table(e, e.r.randrange(3, 9)); els = e.ru(t + 4); c = [i for i in range(len(ws)) if struct.unpack('<H', bytes(e.u.mem_read(els + 12 * i + side, 2)))[0] != 0xFFFF]; return [t, e.r.choice(c)]
    return f
def _reb(e):
    ready(e); t, ws = table(e, e.r.choice([1, 7, 8, 9, 9, 9])); els = e.ru(t + 4); n = len(ws); g = lambda i: list(struct.unpack('<4H', bytes(e.u.mem_read(els + 12 * i, 8)))); tag = lambda i, c: h(e, els + 12 * i + 6, c); l = [i for i in range(n) if g(i)[2] != 0xFFFF and g(g(i)[2])[2] != 0xFFFF]
    if not l or B(e, 0.1): return [t, e.r.randrange(n)]
    i = e.r.choice(l); p = g(i)[2]; q = g(p)[2]; u = g(q)[0] if g(q)[1] == p else g(q)[1]; tag(i, 0); tag(p, 0); tag(q, 1); (tag(u, B(e)) if u != 0xFFFF else 0); return [t, i]
def _init(e): crt(e); e.b(0x5BDA3C, B(e, 0.3)); (e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], 0) if B(e, 0.2) else 0); return []
def _less(e): t, ws = table(e, 5); ctx(e, t, e.cstr(e.r.choice(WORDS))); a = e.alloc(8); o = [struct.unpack('<i', bytes(e.u.mem_read(e.ru(t + 4) + 12 * i + 8, 4)))[0] for i in range(len(ws))] + [-1]; e.wi(a, e.r.choice(o), e.r.choice(o)); return [a, a + 4]
def _cons(e): crt(e); return [e.alloc(0x2C), e.r.choice([0, 32]), B(e), e.r.choice([0, 8])]
@tab
def _dest(e, t, ws): e.wi(t + 12, e.r.choice([0, -1, 4])); e.wi(t + 0x20, e.r.choice([0, -1, 4])); (e.wi(t + 4, 0) if B(e, 0.3) else 0); return [t]
def _vec(e):
    crt(e); v = e.alloc(16); a = e.r.randrange(0, 6); s = e.r.randrange(0, a + 1); e.wu(v, e.alloc(0x100) if a else 0, a, e.r.choice([0, 1, 5]), s); return [v, e.r.choice([0, 1, 1, 2, 7])]
def _purge(e): return _vec(e)[:1] if B(e) else [(lambda v: (e.wi(v + 8, -1), v)[1])(_vec(e)[0])]
def _sym(e):
    crt(e); ready(e); t, ws = table(e, icase=0); e.wu(0x552964, t); e.b(0x5BDA3C, 1); return [e.alloc(4), e.cstr(e.r.choice(WORDS))]
CASES = [case('SymbolTree_Links', _links), case('SymbolTree_Find', _find), case('SymbolTree_NewNode', _node), case('SymbolTree_InsertNode', _new, n=400), case('SymbolTree_InsertAt', _at, n=300), case('SymbolTree_RotateLeft', _rot(2)), case('SymbolTree_RotateRight', _rot(0)), case('SymbolTree_InsertRebalance', _reb, n=400),
    case('CUtlSymbolTable_SymLess', _less), case('CUtlSymbolTable_SymLessi', _less), case('CUtlSymbolTable_AddString', _add, n=400), case('CUtlSymbolTable_Construct', _cons), case('CUtlSymbolTable_Destruct', _dest), case('CUtlSymbol_Initialize', _init), case('CUtlSymbol_Construct', _sym), case('StringPool_GrowVector', _vec), case('StringPool_InsertMultiple', _vec, mincov=60, note='the memmove is dead code: nothing lies behind the new end'), case('CUtlVector_PurgeBytes', _purge)]
