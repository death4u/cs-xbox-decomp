from botlib_c24 import *
from test_nav_area_c24 import mesh, on, mal
from test_nav_analysis_c24 import vecp, enc, evec, pool, SP
FS = 0x438C28; V = 'Vector_'
def fs(e, data=b'', file=0x1234):
    """the engine's file system with one open file"""
    o = e.alloc(16); e.wu(o, e.vtable('IFileSystem', 60)); e.wu(FS, o); pos = [0]
    def read(a): return max(0, min(a[2], len(data) - pos[0]))
    n = [0]
    def rd(e, a): b = data[pos[0]:pos[0] + a[2]]; pos[0] += len(b); e.u.mem_write(a[1], b) if b else None; n[0] = len(b)
    e.virtual(o, 'IFileSystem', 'Open', file); e.virtual(o, 'IFileSystem', 'Close'); e.virtual(o, 'IFileSystem', 'Read', read, fn=rd); return o
def u32(*v): return struct.pack('<%dI' % len(v), *v)
def f32(*v): return struct.pack('<%df' % len(v), *v)
def area(e, i, n, ver, spots, bad=0.05):
    """the file's form of area i of n; bad: probability of an unknown area in an encounter (its path stays uninitialised stack then)"""
    x, y = 200.0 * (i % 3), 200.0 * (i // 3); d = u32(i + 1) + bytes([e.r.randrange(16)]) + f32(x, y, 0, x + (200 if flip(e, 0.95) else 0), y + 200, 9, 3, 4); C = [e.r.choice([[], [e.r.randrange(1, n + 1)], [e.r.randrange(1, n + 1), e.r.randrange(1, n + 1)]]) for _ in range(4)]
    if flip(e, 0.05): C[0] = [777]
    for c in C: d += u32(len(c), *c)
    k = e.r.choice([0, 1, 3]); d += bytes([k])
    for s in range(k):
        p = f32(x + 20 * s, y + 30, 0); d += p if ver == 1 else u32(spots[0]) + p + bytes([e.r.randrange(8)]); spots[0] += 1
    k = e.r.choice([0, 1, 2]); d += bytes([k])
    for a in range(k): d += u32(e.r.randrange(0, n + 1), e.r.randrange(0, n + 1)) + bytes([e.r.randrange(4)]) + u32(e.r.randrange(0, n + 1)) + bytes([e.r.randrange(4)])
    k = e.r.choice([0, 1, 3]); d += u32(k)
    for a in range(k):
        o = e.r.choice([0, 1, 4]); f, t = [e.r.randrange(1, n + 1) if not flip(e, bad) else 999 for _ in range(2)]
        d += u32(f, t) + f32(*[1.0] * 6) + bytes([o]) + f32(*[2.0] * 4) * o if ver < 3 else u32(f) + bytes([e.r.randrange(4)]) + u32(t) + bytes([e.r.randrange(4)]) + bytes([o]) + b''.join(u32(e.r.randrange(0, max(1, spots[0]))) + bytes([e.r.randrange(256)]) for _ in range(o))
    return d + (b'\1\0' if ver >= 5 else b'')
def empty(e): e.wu(0x56237C, 0, 0, 0); e.wu(0x56238C, 0, 0, 0); e.wu(0x56239C, 0, 0, 0); e.wu(0x5623AC, 0, 0, 0); e.wu(0x3A069C, 0, 0, 0)
def blank(e): a = e.alloc(0x238); e.wu(a, *[0] * 0x8E); return a
def _load(e):
    ver = e.r.choice([1, 2, 3, 4, 5]); empty(e); mal(e); a = blank(e); e.wi(0x380708, 1); e.wi(0x380710, e.r.choice([0, 9])); vecp(e, 0x562388, [1, 2, 3], e.r.choice([0, 4, 40])); data = area(e, 1, 5, ver, [3]); fs(e, data); h = e.alloc(4); e.wu(h, 0x1234); return [a, h, ver]
def post(e):
    L = mesh(e, 3, 3); [e.wi(a, i + 1) for i, a in enumerate(L)]; e.wu(0x3A0698 + 0x24, *[0] * 256); S = pool(e, L); [e.wi(s + 12, i + 1) for i, s in enumerate(S)]; mal(e); H = {}
    for a in reversed(L):
        if flip(e, 0.95): e.wu(a + 0x234, H.get(e.ri(a) & 255, 0)); H[e.ri(a) & 255] = a; e.wu(0x3A0698 + 0x24 + 4 * (e.ri(a) & 255), a)
    k = e.r.choice(L); I = lambda: e.r.choice([0] + list(range(1, 11)))
    if flip(e): j = e.r.choice(L); e.wi(j, e.ri(j) + 256)
    v = e.rv(k + 4, 6); c = e.ru(0x56238C)
    for d in range(4):
        for i in range(e.ri(k + 0x1E0 + 4 * d)): e.wu(c + 4 * (e.ri(k + 0x1D0 + 4 * d) + i), I())
    e.b(k + 0x1AC, e.r.choice([0, 1, 3, 16]))
    for i in range(16): e.wu(k + 0x6C + 20 * i, I(), I(), 1, I(), 2)
    evec(e, k, L); p = e.ru(k + 0x60)
    for q in range(p, e.ru(k + 0x64), 0x34):
        e.wu(q, *[e.r.randrange(1, 10) if flip(e, 0.9) else I() for _ in range(2)]); e.wu(q + 8, e.r.randrange(4) | e.r.randrange(4) << 16)
        for o in range(e.ru(q + 0x28), e.ru(q + 0x2C), 8): e.wu(o + 4, e.r.randrange(0, len(S) + 2))
    for a in L:
        if a != k and flip(e, 0.3): e.f(a + 4, v[0] - 5, v[1] - 5, v[2] + 90, v[3], v[4], v[5] + 90)
    return [k]
def _map(e):
    empty(e); mal(e); ver = e.r.choice([1, 2, 3, 4, 5, 5, 6]); n = e.r.choice([1, 2, 6]); m = 0xFEEDFACE if flip(e, 0.95) else 7; s = [1]; d = u32(m, ver) + (u32(123) if ver >= 4 else b'') + (struct.pack('<H', 2) + b'\3\0abc\5\0defgh' if ver >= 5 else b'') + u32(n) + b''.join(area(e, i, n, ver, s, 0) for i in range(n))
    if flip(e, 0.05): d = d[:e.r.choice([2, 6])]
    e.set(e.globals, 'globalvars_t', mapname=e.string('de_dust')); fs(e, d, 0x1234 if flip(e, 0.95) else 0); e.f(0x3A0698, 300.0); e.b(0x552B54, 0)
    # tested on its own: here it would copy uninitialised stack, which differs
    p = e.alloc(0x238 * n + 4); e.wu(p, *[0] * (0x8E * n)); e.stub('NavAreaVector_Resize', fn=lambda e, a: e.u.mem_write(0x56237C, u32(p, p + 0x238 * a[1], p + 0x238 * a[1]))); return [e.cstr('maps\\de_dust.nav')]
def _bsp(e): e.set(e.globals, 'globalvars_t', mapname=e.string(e.r.choice(['', 'de_dust', 'x']))); return []
def full(e, a, L):
    evec(e, a, L); [vecp(e, a + o, [e.r.randrange(1, 99) for _ in range(e.r.choice([0, 1, 4]))], e.r.choice([0, 0, 2])) for o in (0x4C, 0x1F0, 0x200, 0x220)]; return a
def areas(e, k=None, spare=0):
    """TheNavAreaList with own lists in each area; returns (vector, areas)"""
    L = mesh(e, 1, k or e.r.choice([1, 2, 3])); [full(e, a, L) for a in L]; mal(e); e.b(0x552B54, 1)
    if spare:
        n = len(L); p = e.alloc(0x238 * (n + spare)); e.u.mem_write(p, bytes(e.u.mem_read(L[0], 0x238 * n))); e.wu(p + 0x238 * n, *[0] * (0x8E * spare)); e.wu(0x56237C, p, p + 0x238 * n, p + 0x238 * (n + spare)); L = [p + 0x238 * i for i in range(n)]
    else: e.wu(0x562384, e.ru(0x562380))
    return 0x562378, L
def _dtor(e): v, L = areas(e, 1); e.b(0x552B54, flip(e, 0.8) * 1); e.stub('Xbox_Error'); return [L[0]]
def _copy(e): v, L = areas(e, 1); return [blank(e), L[0]]
def _assign(e): v, L = areas(e, 2); return L
def _resize(e):
    e.wi(0x380708, 7)
    if flip(e, 0.4): empty(e); mal(e); e.b(0x552B54, 1); return [0x562378, e.r.choice([0, 1, 3])]
    v, L = areas(e, spare=e.r.choice([0, 0, 1, 4])); return [v, e.r.choice([0, 1, 2, 3, 5])]
def _erase(e): v, L = areas(e); return [v, e.alloc(4), e.r.choice(L)]
def _dladder(e): e.engine; mal(e); vecp(e, 0x562398, [e.alloc(0x44) if flip(e, 0.9) else 0 for _ in range(e.r.choice([0, 1, 3]))], 2); return []
def _dmap(e): v, L = areas(e); mal(e); pool(e, []); vecp(e, 0x562388, [1, 2, 3], 1); vecp(e, 0x562398, [], 1); e.stub('CNavAreaGrid_Reset'); return []
def two(e, k=1, same=0):
    mal(e); a, b = e.alloc(16), e.alloc(16)
    for p in (a, b): n = e.r.choice([0, 1, 2, 5]); s = e.r.choice([0, 0, 1, 4]); q = e.alloc(4 * k * (n + s) + 8); e.wu(p, 0, *([q, q + 4 * k * n, q + 4 * k * (n + s)] if n + s else [0, 0, 0]))
    return [a, a if flip(e, same) else b]
def enc2(e, same=0.05): L = mesh(e, 1, 1); a, b = blank(e), blank(e); evec(e, a, L); evec(e, b, L); mal(e); return [a + 0x5C, a + 0x5C if flip(e, same) else b + 0x5C]
def tr(e, p):
    def f(e, a): x = 1.0 if e.rs.random() < p else e.rs.random(); e.u.mem_write(a[-1], struct.pack('<4i4f f3f I i', 0, e.rs.random() < 0.05, 1, 0, x, 1, 2, 3, 5.0, 0, 0, 1, 0, 0))
    e.engine('TraceLine', fn=f)
    if flip(e, 0.2): e.wi(0x7D6D4C, 1); e.stub('ClientSide_TraceLine', fn=lambda e, a: e.u.mem_write(a[2], struct.pack('<4i5f', 0, 0, 1, 0, 1.0 if e.rs.random() < p else 0.5, 0, 0, 0, 0)))
def _first(e): L = mesh(e); tr(e, 0.95); a = e.r.choice(L); p = e.r.choice([0, 0.4]); e.stub('CNavAreaGrid_GetNavArea', lambda x: a if e.rs.random() < p else 0); return [V3(e), e.r.randrange(4), e.r.choice([75.0, 150.0]), 120.0, e.r.choice([0, e.ent()]), e.alloc(12) if flip(e) else 0]
def _ladders(e):
    L = mesh(e, 2, 2); mal(e); tr(e, e.r.choice([0.2, 0.7, 1.0])); vecp(e, 0x562398, [e.alloc(0x44)] if flip(e) else [], e.r.choice([0, 2])); n = e.r.choice([0, 1, 1, 2]); E = []
    for _ in range(n): x, y, z = vec(e, 200); w = e.r.choice([(4, 40), (40, 4)]); E.append(e.edict(e.ent(classname='func_ladder', absmin=[x, y, z], absmax=[x + w[0], y + w[1], z + uni(e, 5, 200)])))
    e.engine('FindEntityByString', lambda a: E[E.index(a[0]) + 1 if a[0] in E else 0] if E and a[0] != E[-1] else 0); e.stub('CNavAreaGrid_GetNearestNavArea', lambda a: e.rs.choice(L + [0])); e.stub('FindFirstAreaInDirection', lambda a: e.rs.choice(L + [0, 0, 0])); return []
CASES = [case('SteamFile_Close', lambda e: (lambda h: (fs(e), e.wu(h, e.r.choice([0, 0x1234])), [h])[2])(e.alloc(4)), n=10), case('GetBspFilename', _bsp, n=10), case('CNavArea_Construct', lambda e: (e.wi(0x380708, 7), [e.alloc(0x238)])[1], n=5), case('CNavArea_Destruct', _dtor, n=60), case('CNavArea_Load', _load, n=200), case('CNavArea_PostLoad', post, n=300),
    case('DestroyLadders', _dladder, n=30), case('DestroyNavigationMap', _dmap, n=60), case('LoadNavigationMap', _map, n=150), case('FindFirstAreaInDirection', _first), case('BuildLadders', _ladders, n=200),
    case('LadderList_Destroy', lambda e: two(e)[:1], n=20), case('SpotVector_Reserve', lambda e: [two(e, 2)[0], e.r.choice([0, 1, 4, 9])], n=60), case('NavAreaVector_Resize', _resize, n=100), case('PtrVector_Resize', lambda e: [two(e)[0], e.r.choice([0, 1, 2, 5, 6, 9]), 77]), case('CNavArea_CopyConstruct', _copy, n=60),
    case('LadderList_CopyConstruct', two, n=20), case('PtrVector_CopyConstruct', lambda e: two(e), n=20), case('SpotVector_CopyConstruct', lambda e: two(e, 2), n=20), case('SpotEncounterVector_CopyConstruct', lambda e: enc2(e, 0), n=40), case('CNavArea_Assign', _assign), case('PtrVector_Assign', lambda e: two(e, 1, 0.05)), case('SpotVector_Assign', lambda e: two(e, 2, 0.05)), case('SpotEncounterVector_Assign', enc2, n=200), case('NavAreaVector_Erase', _erase, n=60)]
