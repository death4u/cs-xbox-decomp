from botlib_c24 import *
MH, MQ = 0x542B58, 0x542BF8
def tracer(e, targets=(), solid=0.04, free=0.65, name='TraceMonsterHull'):
    """a random but repeatable world: mostly level floor, sometimes walls, steps, slopes"""
    def tr(e, a):
        r = e.rs; v1 = struct.unpack('<3f', bytes(e.u.mem_read(a[0], 12))); v2 = struct.unpack('<3f', bytes(e.u.mem_read(a[1], 12)))
        down = v2[2] < v1[2] - 1 and abs(v2[0] - v1[0]) + abs(v2[1] - v1[1]) < 0.01
        f = 1.0 if r.random() < (0.04 if down and v1[2] - v2[2] > 200 else 0.5 if down else free) else r.choice([0.0, 0.01, 0.3, r.random()]); ss = r.random() < solid
        if down and f < 1: f = r.uniform(0, 0.05)
        n = r.choice([(0., 0., 1.), (0.6, 0., 0.8), (1., 0., 0.), (0., 0.8, 0.6), (0., 0.7, 0.7), (0.3, 0.1, 0.94)])
        h = 0 if f == 1 else r.choice(list(targets) or [0])
        e.u.mem_write(a[-1], struct.pack('<4i4f f3f I i', 0, ss, 1, 0, f, *[p + f * (q - p) for p, q in zip(v1, v2)], 5.0, *n, h, 0))
        if SCR <= a[-1] < SCR_END: e.w(a[-1], bytes(e.u.mem_read(a[-1], 56)))
    e.engine(name, fn=tr)
def nav(e, nodes=None):
    o = e.ent('CHostage', classname='hostage_entity'); t = e.ent('CBaseEntity', classname='player'); w = e.ent('CBaseEntity', classname='worldspawn'); h2 = e.ent('CHostage', classname='hostage_entity')
    s = e.alloc(0x40); arr = e.alloc(100 * 32); n = e.r.choice([0, 1, 5, 30, 99, 100]) if nodes is None else nodes
    e.set(s, 'CLocalNav', m_pOwner=o, m_nodeArr=arr, m_nindexAvailableNode=n, m_vecStartingLoc=vec(e, 300)); e.wu(s + 8, e.edict(t) if flip(e, 0.7) else 0)
    for i in range(100):
        a = arr + 32 * i; e.f(a, *vec(e, 200)); e.wi(a + 12, e.r.randrange(-5, 6), e.r.randrange(-5, 6)); e.wi(a + 20, 0xABCD00 + e.r.randrange(0, 12), flip(e) * 1, e.r.randrange(-1, i) if i else -1)
    e.f(0x552B30, e.r.choice([18.0, 18.0, 12.0, 36.0])); e.f(0x552B3C, uni(e, 0, 20))
    tracer(e, [0, e.edict(t), e.edict(w), e.edict(h2)]); return s
def V(e, r=200): a = e.alloc(12); e.f(a, *vec(e, r)); return a
def near(e, a, r=60): b = e.alloc(12); v = e.rv(a); e.f(b, v[0] + uni(e, -r, r), v[1] + uni(e, -r, r), v[2] + uni(e, -20, 20)); return b
def _ctor(e):
    n = e.r.choice([0, 3, 19, 20, 22]); e.wi(0x552B48, n); o = e.ent('CHostage') if flip(e, 0.8) else 0
    if o: e.wi(e.edict(o) + 4, 7)
    e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], e.alloc(3200)); return [e.alloc(0x40), o]
def _dtor(e):
    s = e.alloc(0x40); e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')]); e.wu(s + 16, e.alloc(64) if flip(e) else 0); return [s, e.r.choice([0, 1])]
def _add(e): s = nav(e); return [s, e.r.randrange(-1, 5), V(e), 3, -2, 200]
def _nodes(e): s = nav(e, e.r.choice([0, 1, 5, 20, 99])); e.stub('CLocalNav_AddPathNode'); return [s, 2, 1]
def _node(e):
    n = e.r.choice([1, 5, 12, 30, 100]); s = nav(e, n); return [s, e.r.choice([-1, e.r.randrange(n), e.r.randrange(n)]), e.r.randrange(-1, 2), e.r.randrange(-1, 2), flip(e) * 1]
def _best(e): return [nav(e), V(e)]
def _setupn(e): s = nav(e); return [s, e.r.randrange(-1, 100), e.alloc(1200)]
def _far(e):
    s = nav(e); n = e.r.randrange(0, 6); a = e.alloc(12 * 8)
    for i in range(8): e.f(a + 12 * i, *vec(e, 200))
    return [s, V(e), a, n, flip(e) * 1]
def _path(e): s = nav(e); a = V(e); return [s, a, near(e, a, e.r.choice([20, 100, 300])), e.r.choice([0.0, 30.0, 80.0]), flip(e) * 1]
def _pathsim(e):
    """FindPath with a predictable walker"""
    s = nav(e); a = V(e); d = near(e, a, e.r.choice([20, 100, 300, 600, 900])); e.wi(s + 20, e.r.randrange(0, 100))
    e.stub('CLocalNav_FindDirectPath', -1 if flip(e, 0.85) else 5); p = e.r.choice([0.15, 0.5, 0.9, 1.0]); lim = [0]
    e.stub('CLocalNav_PathTraversable', lambda x: int(e.rs.random() < p)); return [s, a, d, e.r.choice([0.0, 30.0, 80.0]), flip(e) * 1]
def _clear(e): s = nav(e); a = V(e); return [s, a, near(e, a), flip(e) * 1, e.alloc(56)]
def _trav(e):
    s = nav(e); a = V(e); d = near(e, a, e.r.choice([40, 200]))
    if flip(e, 0.05): e.f(d, e.rv(a)[0] + 1.5, *e.rv(a)[1:])
    tracer(e, [0] + [e.edict(o) for o in e.ents[1:]], 0.01, e.r.choice([0.8, 0.5])); return [s, a, d, flip(e) * 1]
def _slope(e):
    s = nav(e); a = V(e); t = e.alloc(56); e.f(t + 0x24, *e.r.choice([(0., 0., 1.), (0.6, 0., 0.8), (0.3, 0.1, 0.94)])); return [s, a, near(e, a), flip(e) * 1, t]
def _jumpy(e): a = _slope(e); tracer(e, (), 0.1, 0.2); return a
def queue(e, valid=None):
    H = []
    for i in range(20):
        o = e.ent('CHostage', size=0x40); H.append(o); e.wi(e.edict(o) + 4, i + 3); ok = valid if valid is not None else flip(e, 0.5)
        for q in (MH, MQ): e.wu(q + 8 * i, *((e.edict(o), i + 3) if ok else e.r.choice([(0, 0), (e.edict(o), 99)])))
    n = e.r.choice([0, 1, 2, 5, 19, 20]); e.wi(0x552B34, e.r.randrange(20)); e.wi(0x552B38, n); e.wi(0x552B48, e.r.choice([0, 3, 20]))
    e.f(0x552B3C, e.r.choice([0.0, 5.0, 17.0, 17.5, 30.0])); e.stub('CHostage_NavReady'); e.stub('CHostage_PreThink'); return H
def _think(e): queue(e); t = now(e); e.f(0x552B40, t + e.r.choice([-1, 0, 1])); e.f(0x552B44, t - uni(e, 0, 0.1)); e.cvar(sv_stepsize=20.0); return []
def _req(e): return [e.r.choice(queue(e, True) + [e.ent('CHostage')] * 9)]
def _pre(e): queue(e); return []
def _cls(e):
    o = e.ent('CHostage', classname='x'); v = e.pev(o); new = e.alloc(0x7C0)
    k = e.r.randrange(4)
    if k: e.wu(e.edict(o) + 0x7C, 0)
    e.engine('CreateEntity', e.edict(o)); e.engine('PvAllocEntPrivateData', new); return [0 if k == 2 else v]
N = 'CLocalNav_'
CASES = [case(N + 'CLocalNav', _ctor), case(N + 'dtor', _dtor, n=20), case(N + 'AddNode', _add, n=50), case(N + 'AddPathNodes', _nodes, n=5), case(N + 'AddPathNode', _node), case(N + 'GetBestNode', _best), case(N + 'SetupPathNodes', _setupn, n=60),
    case(N + 'GetFurthestTraversableNode', _far), case(N + 'FindPath', _pathsim), case(N + 'FindDirectPath', _path), case(N + 'PathClear', _clear), case(N + 'PathTraversable', _trav), case(N + 'SlopeTraversable', _slope), case(N + 'StepTraversable', _slope),
    case(N + 'StepJumpable', _jumpy), case(N + 'Think', _think), case(N + 'RequestNav', _req), case(N + 'HostagePrethink', _pre, n=30), case('CHostage_GetClassPtr', _cls, n=40), case('CONSOLE_ECHO', lambda e: [e.cstr('hello 100%% sure\n')], n=2)]
