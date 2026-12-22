from botlib_c24 import *
from test_cs_bot_vision_c24 import crowd
def mesh(e, nx=None, ny=None, ladders=True, base=None):
    """a random mesh: a grid of rectangles with gaps, connections (some one-way), ladders, hiding spots; the areas are one array as in the game"""
    nx = nx or e.r.randint(1, 4); ny = ny or e.r.randint(1, 4); n = nx * ny; A = e.alloc(0x238 * n); L = [A + 0x238 * i for i in range(n)]
    X = [uni(e, -500, 0)]; Y = [uni(e, -500, 0)]
    for i in range(nx): X.append(X[-1] + uni(e, 30, 160))
    for i in range(ny): Y.append(Y[-1] + uni(e, 30, 160))
    conn = []
    for k, a in enumerate(L):
        i, j = k % nx, k // nx; z = e.r.choice([0.0, 0.0, 30.0, -60.0, -250.0]); s = e.r.choice([0, 0, 8.0]); lo = [X[i], Y[j], z]; hi = [X[i + 1], Y[j + 1], z + s]
        if flip(e, 0.03): hi[0] = lo[0]
        e.wi(a, 256 * e.r.randrange(3) + k + 1); e.f(a + 4, *lo, *hi, *[(p + q) / 2 for p, q in zip(lo, hi)]); e.b(a + 0x28, e.r.choice([0, 0, 0, 0, 1, 2, 2, 4])); e.f(a + 0x2C, z + e.r.choice([0, 4.0]), z)
        t = now(e); e.f(a + 0x34, 0, 0, e.r.choice([0.0, 0.05, 1.0, 5.0]), e.r.choice([0.0, 0.5]), t - e.r.choice([0, 30, 300]), t - e.r.choice([0, 30]))
        for d, (di, dj) in enumerate(((0, -1), (1, 0), (0, 1), (-1, 0))):
            c = []
            if 0 <= i + di < nx and 0 <= j + dj < ny and flip(e, 0.85): c.append(L[k + di + dj * nx])
            if flip(e, 0.12): c.append(e.r.choice(L))
            if flip(e, 0.04): c.append(a)
            e.wi(a + 0x1D0 + 4 * d, len(conn)); e.wi(a + 0x1E0 + 4 * d, len(c)); conn += c
    cp = e.alloc(4 * len(conn) + 4); e.wu(cp, *conn) if conn else 0; e.wu(0x56238C, cp); e.wu(0x56237C, A, A + 0x238 * n)
    for a in L:
        for q in (0x1F0, 0x200):
            v = []
            for _ in range(e.r.choice([0, 0, 1, 2]) if ladders else 0):
                l = e.alloc(0x44); e.f(l + 0x18, uni(e, 60, 300)); e.wi(l + 0x1C, e.r.randrange(4)); e.wu(l + 0x2C, *[e.r.choice(L + [0, 0]) for _ in range(5)]); e.b(l + 0x40, flip(e, 0.2) * 1); v.append(l)
            p = e.alloc(16); e.wu(p, *v) if v else 0; e.wu(a + q + 4, p, p + 4 * len(v), p + 16)
        h = []
        for _ in range(e.r.choice([0, 1, 3])):
            s = e.alloc(0x18); lo = e.rv(a + 4, 6); e.f(s, uni(e, lo[0], lo[3]), uni(e, lo[1], lo[4]), lo[2]); e.wi(s + 12, len(h) + 1); e.b(s + 0x14, e.r.randrange(8)); h.append(s)
        p = e.alloc(16); e.wu(p, *h) if h else 0; e.wu(a + 0x50, p, p + 4 * len(h), p + 16)
        o = e.r.sample(L, min(len(L), 3)) + [a]; p = e.alloc(20); e.wu(p, *o); e.wu(a + 0x224, p, p + 4 * len(o), p + 20)
    m = e.r.choice([5, 0xFFFFFFFE, 0xFFFFFFFF, 100]); e.wu(0x38070C, m)
    for a in L: e.wu(a + 0x1B0, e.r.choice([0, m])); e.wu(a + 0x1CC, 0)
    return L
def on(e, a, d=0.0): v = e.rv(a + 4, 6); return [uni(e, v[0] - d, v[3] + d), uni(e, v[1] - d, v[4] + d), v[2] + e.r.choice([0, 5, -3, 40])]
def edge(e, a):
    v = e.rv(a + 4, 6); z = v[2] + e.r.choice([0, 1, 30, 200, -9]); return [e.r.choice([v[0], v[3], v[0] - 5, v[3] + 5, (v[0] + v[3]) / 2]), e.r.choice([v[1], v[4], v[1] - 5, v[4] + 5, (v[1] + v[4]) / 2]), z]
def one(e): return e.r.choice(mesh(e))
def pt(e, a): return V3(e, v=edge(e, a))
def cost(e):
    b = csbot(e, m_aggression=e.r.choice([0.0, 0.5, 1.0]), m_hostageEscortCount=e.r.choice([0, 0, 0, 2])); e.set(e.pev(b), 'entvars_t', health=e.r.choice([100.0, 20.0])); c = e.alloc(8); e.wu(c, b, e.r.randrange(2)); return c
def _vec2(e): return [V3(e, 9), V3(e, 9), e.alloc(12)]
def _conn(e):
    L = mesh(e); a = e.r.choice(L); b = e.r.choice(L)
    if flip(e, 0.4): x = [e.ru(e.ru(0x56238C) + 4 * (e.ri(a + 0x1D0 + 4 * d) + i)) for d in range(4) for i in range(e.ri(a + 0x1E0 + 4 * d))]; b = e.r.choice(x) if x else b
    return [a, b, e.r.choice([0, 1, 2, 3, 4, 4])]
def _pos(e): a = one(e); return [a, pt(e, a)]
def _cont(e):
    L = mesh(e, 1, e.r.choice([2, 3])); v = e.rv(L[0] + 4, 6)
    for a in L[1:]: e.f(a + 4, v[0] - 5, v[1] - 5, v[2] + e.r.choice([-30, 0, 30]), v[3] + 5, v[4] + 5, v[2] + 30)
    return [L[0], pt(e, L[0])]
def _close(e): a = one(e); return [a, V3(e, v=on(e, a, 60)), e.alloc(12)]
def _portal(e): L = mesh(e); a, b = e.r.choice(L), e.r.choice(L); return [a, b, e.r.randrange(4), e.alloc(12), e.alloc(4)]
def _cportal(e): L = mesh(e); a, b = e.r.choice(L), e.r.choice(L); return [a, b, e.r.randrange(4), V3(e, v=on(e, a, 60)), e.alloc(12)]
def opened(e, L):
    k = e.r.sample(L, e.r.randrange(0, len(L) + 1)); T = sorted(e.r.choice([1.0, 2.0, 2.0, 5.0, 7.0]) for _ in k); e.wu(0x552B50, k[0] if k else 0)
    for i, a in enumerate(k): e.f(a + 0x1BC, T[i]); e.wu(a + 0x1C4, k[i + 1] if i + 1 < len(k) else 0, k[i - 1] if i else 0); e.wu(a + 0x1CC, e.ru(0x38070C))
    return k
def _open(e): L = mesh(e, None, None, False); k = opened(e, L); r = [a for a in L if a not in k]; a = r[0] if r else L[0]; opened(e, L[1:]) if not r else 0; e.f(a + 0x1BC, e.r.choice([0.0, 2.0, 4.0, 9.0])); return [a]
def _update(e): L = mesh(e, 3, 2, False); k = opened(e, L) or [L[0]]; a = e.r.choice(k); e.f(a + 0x1BC, e.r.choice([0.0, 1.0, 1.5, 3.0])); return [a]
def _remove(e): L = mesh(e, 3, 2, False); k = opened(e, L) or [L[0]]; return [e.r.choice(k)]
def _corner(e): e.wi(0x5C9220, flip(e) * 1); return [one(e), e.r.randrange(5)]
def _hsc(e): a = one(e); s = e.ru(a + 0x50); return [a, V3(e, v=[x + uni(e, -20, 20) for x in e.rv(e.ru(s))]) if e.ru(a + 0x54) != s and flip(e, 0.8) else pt(e, a)]
def tr(e, solid, free):
    tracer(e, [0], solid, free, 'TraceLine')
    if flip(e, 0.4): e.wi(0x7D6D4C, 1); e.stub('ClientSide_TraceLine', fn=lambda e, a: e.u.mem_write(a[2], struct.pack('<4i5f', 0, 0, 1, 0, e.rs.choice([1.0, 1.0, 0.7]), 0, 0, 0, 0)))
def _cover(e): tr(e, 0, e.r.choice([0.3, 0.5, 0.95])); return [V3(e)]
def _enc(e):
    L = mesh(e); a = L[0]; n = e.r.randrange(0, 5); p = e.alloc(0x34 * 5)
    for i in range(n): e.wu(p + 0x34 * i, e.r.choice(L[:3]), e.r.choice(L[:3]))
    e.wu(a + 0x60, p, p + 0x34 * n); return [a, e.r.choice(L[:3] + [0]), e.r.choice(L[:3] + [0])]
def _incr(e): L = mesh(e); a = e.r.choice(L); return [e.r.randrange(2), 1.0, a if flip(e, 0.95) else 0, V3(e, v=on(e, a)), e.r.choice([100.0, 200.0, 500.0])]
def _draw(e): mesh(e); e.stub('UTIL_DrawBeamPoints'); return []
def _collect(e):
    b, r = crowd(e, 3); a = one(e); f = e.alloc(0x414); p = e.ru(a + 0x50)
    if e.ru(a + 0x54) != p and flip(e): e.set(e.pev(e.r.choice(r + [b])), 'entvars_t', origin=[x + uni(e, -20, 20) for x in e.rv(e.ru(p))])
    e.wu(f, b, V3(e, v=on(e, a, 100))); e.f(f + 8, e.r.choice([-1.0, 50.0, 1000.0])); e.wi(f + 0x40C, e.r.choice([0, 0, 0, 5, 254, 255, 256])); e.b(f + 0x410, e.r.choice([1, 2, 4])); return [f, a]
def _search(name):
    def g(e):
        L = mesh(e); a = e.r.choice(L); p = e.r.choice([1.0, 0.9]); e.stub(name, lambda a: int(e.rs.random() < p)); return [a if flip(e, 0.97) else 0, V3(e, v=on(e, a)) if flip(e, 0.97) else 0, e.alloc(0x414), e.r.choice([-1.0, 80.0, 150.0, 400.0])]
    return g
def _hide(e):
    b = csbot(e); a = navarea(e); n = [e.r.choice([0, 0, 1, 5]) for _ in range(3)]; k = [0]; S = [V3(e, v=[x + uni(e, -200, 200) for x in e.rv(a + 0x1C)]) for _ in range(5)]
    def fill(e, x):
        c = n[k[0]]; k[0] += 1; f = x[2]; e.log.append(('functor', [('p', e.ru(f)), ('p', e.ru(f + 4)), ('f', e.rf(f + 8)), ('i', e.ru(f + 0x40C)), ('i', e.rd(f + 0x410, 1)[0])]))
        for i in range(c): e.u.mem_write(f + 12 + 4 * i, struct.pack('<I', S[i]))
        e.u.mem_write(f + 0x40C, struct.pack('<I', c))
    e.stub('SearchSurroundingAreas_HidingSpots', 0, fill); return [b, V3(e, v=on(e, a)), a if flip(e, 0.95) else 0, 750.0, flip(e) * 1, flip(e) * 1]
def _ground(e):
    H = [0] + [e.edict(e.ent(classname=c, takedamage=t)) for c, t in (('worldspawn', 0.0), ('func_door', 0.0), ('func_door_rotating', 0.0), ('func_breakable', 1.0), ('func_breakable', 2.0), ('func_wall', 0.0))]
    z0 = uni(e, -500, 0); W = e.r.choice([[0], [0, 1], [2, 1, 0], range(7)]); zs = e.r.choice([5, 25, 60]); s = e.r.choice([0.1, 0.7]) if flip(e, 0.7) else 1.0; k = [0]
    def t(e, a):
        k[0] += 1; z = z0 + k[0] * zs * e.rs.random(); e.u.mem_write(a[-1], struct.pack('<4i4f f3f I i', 0, e.rs.random() < s and s > 0.2, 1, 0, 0.5, 1, 2, z, 5.0, 0, 0.6, 0.8, H[e.rs.choice(list(W))], 0))
    e.engine('TraceLine', fn=t); return [V3(e), e.alloc(4), e.alloc(12) if flip(e) else 0]
def _appr(e):
    L = mesh(e, 2, 2); n = e.r.randrange(4)
    for i in range(n): e.wi(0x542CD8 + 4 * i, e.ru(e.r.choice(L)) if flip(e, 0.4) else 9999)
    e.wi(0x552B6C, n); f = e.r.choice(L); e.f(f + 0x1C0, 33.0); l = e.alloc(0x44); e.f(l + 0x18, 88.0); return [e.r.choice(L), f if flip(e, 0.8) else 0, l if flip(e, 0.3) else 0]
def _vis(e): tr(e, 0, e.r.choice([0.1, 0.5])); a = one(e); return [V3(e), a]
def _pc(e):
    c = cost(e); L = mesh(e); a, f = e.r.choice(L), e.r.choice(L); e.f(f + 0x1C0, uni(e, 0, 900)); z = uni(e, 100, 300)
    if flip(e): [e.f(f + o, z) for o in (0xC, 0x18, 0x24, 0x2C, 0x30)]
    l = e.alloc(0x44); e.f(l + 0x18, 120.0); return [c, a, f if flip(e, 0.9) else 0, l if flip(e, 0.3) else 0]
def _build(e): c = cost(e); L = mesh(e); g = e.r.choice(L); return [e.r.choice(L) if flip(e, 0.97) else 0, g if flip(e, 0.85) else 0, V3(e, v=on(e, g)) if flip(e) else 0, c, e.alloc(4) if flip(e) else 0]
def _travel(e): c = cost(e); L = mesh(e); return [e.r.choice(L) if flip(e, 0.97) else 0, e.r.choice(L) if flip(e, 0.97) else 0, c]
def grid(e, full=True):
    L = mesh(e, ladders=False); g = 0x3A0698; cs = e.r.choice([100.0, 300.0]); e.f(g, cs); R = [e.rv(a + 4, 6) for a in L]; x0, y0 = min(r[0] for r in R), min(r[1] for r in R); sx, sy = int((max(r[3] for r in R) - x0) / cs + 1), int((max(r[4] for r in R) - y0) / cs + 1)
    if not full: sx = max(1, sx - 1)
    e.wi(g + 0x10, sx, sy); e.f(g + 0x18, x0, y0); cells = [[] for _ in range(sx * sy)]
    for a, r in zip(L, R):
        for y in range(int((r[1] - y0) / cs), min(sy - 1, int((r[4] - y0) / cs)) + 1):
            for x in range(min(sx - 1, int((r[0] - x0) / cs)), min(sx - 1, int((r[3] - x0) / cs)) + 1): cells[x + y * sx].append(a)
    M = e.alloc(4 * sum(map(len, cells)) + 4); F = e.alloc(4 * sx * sy); C = e.alloc(4 * sx * sy); k = 0
    for i, c in enumerate(cells):
        e.wi(F + 4 * i, k); e.wi(C + 4 * i, len(c)); e.wu(M + 4 * k, *c) if c else 0; k += len(c)
    e.wu(g + 4, M, F, C); return L, g, M, F, C, sx * sy
def mal(e):
    def m(a): return e.alloc(a[0] + 4)
    e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], m); e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')])
def _reset(e): L, g, *_ = grid(e); mal(e); e.wu(g + 4 + 4 * e.r.randrange(3), 0) if flip(e) else 0; e.wu(g + 0x24, *L[:1] * 256); return [g]
def _init(e): L, g, *_ = grid(e); mal(e); return [g, uni(e, -900, 0), uni(e, 1, 900), uni(e, -900, 0), uni(e, 1, 900)]
def _count(e): L, g, M, F, C, n = grid(e, flip(e)); a = e.r.choice(L); return [g, a]
def _alloc(e): L, g, M, F, C, n = grid(e); mal(e); return [g, sum(e.ru(C + 4 * i) for i in range(n))]
def _addg(e):
    L, g, M, F, C, n = grid(e, flip(e)); a = e.r.choice(L); e.wu(g + 4, e.alloc(0x1000))
    if flip(e): e.wu(g + 0x24 + 4 * (e.ru(a) & 255), e.r.choice(L))
    return [g, a]
def _getn(e):
    L, g, *_ = grid(e); a = e.r.choice(L); v = on(e, a, 30)
    for b in L[1:]:
        if flip(e, 0.3): r = e.rv(a + 4, 6); 
    if flip(e, 0.05): e.wu(g + 4, 0)
    return [g, V3(e, v=[v[0], v[1], v[2] + e.r.choice([0, 0, -6, 60, 130])]), 120.0]
def _nearest(e): a = _getn(e); e.stub('GetGroundHeight', flip(e, 0.9) * 1, lambda e, x: e.u.mem_write(x[1], struct.pack('<f', 5.0))); tracer(e, [0], 0, 0.5, 'TraceLine'); return [a[0], V3(e, v=[x + uni(e, -300, 300) for x in e.rv(a[1])]) if flip(e, 0.7) else a[1], flip(e, 0.3) * 1]
N = 'CNavArea_'; G = 'CNavAreaGrid_'
CASES = [case('CrossProduct', _vec2, n=50, atol=1e-5, note='cancellation'), case('AddDirectionVector', lambda e: [V3(e), e.r.randrange(5), 7.0], n=40), case('DirectionToVector2D', lambda e: [e.r.randrange(5), V3(e)], n=40), case(N + 'IsConnected', _conn), case(N + 'IsOverlapping', _pos), case(N + 'Contains', _cont), case(N + 'GetZ', _pos),
    case(N + 'GetClosestPointOnArea', _close), case(N + 'ComputePortal', _portal), case(N + 'ComputeClosestPointInPortal', _cportal, n=300), case(N + 'IsEdge', lambda e: [one(e), e.r.randrange(4)]), case(N + 'AddToOpenList', _open), case(N + 'UpdateOnOpenList', _update), case(N + 'RemoveFromOpenList', _remove),
    case(N + 'GetCorner', _corner, n=50), case(N + 'IsHidingSpotCollision', _hsc), case('IsHidingSpotInCover', _cover), case(N + 'GetSpotEncounter', _enc), case(N + 'DecayDanger', lambda e: [one(e)], n=60), case('IncreaseDangerNearby', _incr), case('DrawDanger', _draw, n=60), case('CollectHidingSpotsFunctor_Call', _collect),
    case('SearchSurroundingAreas_HidingSpots', _search('CollectHidingSpotsFunctor_Call')), case('SearchSurroundingAreas_Retreat', _search('RetreatSpotFunctor_Call')), case('FindNearbyHidingSpot', _hide), case(N + 'DrawHidingSpots', lambda e: (e.stub('UTIL_DrawBeamPoints'), [one(e)])[1], n=60), case('GetGroundHeight', _ground),
    case('GetSimpleGroundHeight', lambda e: (tracer(e, [0], 0.3, 0.3, 'TraceLine'), [V3(e), e.alloc(4), e.alloc(12) if flip(e) else 0])[1], n=60), case('ApproachAreaCost', _appr), case('IsAreaVisibleFrom', _vis), case('PathCost_Call', _pc, n=400), case('NavAreaBuildPath', _build, n=300), case('NavAreaTravelDistance', _travel, n=300),
    case(G + 'Reset', _reset, n=30), case(G + 'Initialize', _init, n=40), case(G + 'CountNavArea', _count), case(G + 'AllocateCells', _alloc, n=40), case(G + 'AddNavArea', _addg), case(G + 'GetNavArea', _getn), case(G + 'GetNearestNavArea', _nearest)]
