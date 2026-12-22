from botlib_c24 import *
from test_nav_area_c24 import mesh, on
from test_cs_bot_vision_c24 import ladder
C = 'CCSBot_'; TV, ZD, BW = 0x37BED4, 0x37BF38, 0x37BF4C
def rd3(e, a): return struct.unpack('<3f', bytes(e.u.mem_read(a, 12)))
def world(e, bad=0.1, step=6.0, solid=0.1):
    """traces: long ones down find a floor 36 below their start, now and then a step, a drop or nothing; others hit a wall with probability solid"""
    H = [e.edict(e.ent(classname=c, takedamage=1.0)) for c in ('worldspawn', 'worldspawn', 'func_door', 'func_breakable')]; none = e.r.choice([0, 0.05])
    def tr(e, a):
        r = e.rs; p, q = rd3(e, a[0]), rd3(e, a[1]); down = p[2] - q[2] > 5000; ss = 0
        if down: z = p[2] - 36 + (r.choice([-60.0, 60.0]) if r.random() < bad else r.uniform(-step, step)); f = 0.01; end = (p[0], p[1], z); ss = r.random() < none
        else: f = r.random() if r.random() < solid else 1.0; end = [x + f * (y - x) for x, y in zip(p, q)]
        e.u.mem_write(a[-1], struct.pack('<4i4f f3f I i', 0, ss, 1, 0, f, *end, 5.0, 0, 0, 1, r.choice(H) if f < 1 else 0, 0))
        if SCR <= a[-1] < SCR_END: e.w(a[-1], bytes(e.u.mem_read(a[-1], 56)))
    e.engine('TraceLine', fn=tr)
def watch(e, b):
    if flip(e): e.wi(e.globals + 0x90, 1); w = e.pev(b); e.set(w, 'entvars_t', flags=0x4000000, iuser1=1, iuser2=1); e.f(G_BOTDEBUG, 3.0)
def route(e, b, n=None, near=None, turn=50, ladders=0.12):
    """a path of connected points that starts near the bot"""
    L = mesh(e); o = e.rv(e.pev(b) + 8); n = e.r.choice([1, 2, 3, 5, 8, 12]) if n is None else n; near = e.r.choice([0, 5, 60]) if near is None else near; s = e.r.choice([10, 60, 150]); y = uni(e, 0, 6.28); p = [o[0] + uni(e, -near, near), o[1] + uni(e, -near, near), o[2] - 36 + uni(e, -5, 5)]
    for i in range(n + 1):
        if i == n and i: continue
        a = b + 0xA8C + 24 * i; l = 0
        if i and flip(e, ladders): l = ladder(e, b); q = e.r.choice(L); e.wu(l + 0x2C, *[e.r.choice(L) for _ in range(5)])
        e.wu(a, e.r.choice(L), e.r.randrange(4) if not l else e.r.choice([4, 5])); e.f(a + 8, *p); e.wu(a + 0x14, l)
        y += math.radians(e.r.choice([0, 0, uni(e, -turn, turn), uni(e, -180, 180)])); d = uni(e, 0.3, 1) * s; p = [p[0] + d * math.cos(y), p[1] + d * math.sin(y), p[2] + e.r.choice([0, 0, 0, uni(e, -10, 10), 40, 90])]
    i = e.r.choice([0, 1, 1, 2, n - 1, e.r.randrange(n)]); e.set(b, 'CCSBot', m_pathLength=n, m_pathIndex=max(0, min(i, n - 1)), m_lastKnownArea=e.r.choice(L) if flip(e, 0.95) else 0, m_isCrouching=flip(e, 0.2) * 1); return L
def walker(e, solid=None, **kw):
    b = csbot(e, **kw); L = route(e, b); world(e, e.r.choice([0, 0.02, 0.2]), solid=e.r.choice([0.02, 0.1, 0.5]) if solid is None else solid); return b, L
def _walk(e):
    H = [e.edict(e.ent(classname=c, takedamage=t)) for c, t in (('func_door', 0.0), ('func_door_rotating', 0.0), ('func_breakable', 1.0), ('func_breakable', 2.0), ('func_wall', 0.0))]; W = [e.r.choice([[0], [0, 1], [2, 1, 0], [0, 1, 2, 3, 4]]), None][0]; s = e.r.choice([0.3, 0.8])
    e.engine('TraceLine', fn=lambda e, a: e.u.mem_write(a[-1], struct.pack('<4i4f f3f I i', 0, 0, 1, 0, 0.5 if e.rs.random() < s else 1.0, *[e.rs.uniform(-99, 99) for _ in range(3)], 0, .6, .8, 0, H[e.rs.choice(W)], 0)))
    v = V3(e); return [v, v if flip(e, 0.05) else V3(e), e.alloc(12) if flip(e) else 0, flip(e) * 1]
def link(e, L, a, b, how):
    """connect area a to b in the direction how, through the ladder lists for 4 and 5"""
    if how < 4: return
    l = e.alloc(0x44); o = vec(e, 300); d = e.r.randrange(4); e.set(l, 'CNavLadder', m_top=[o[0], o[1], o[2] + 200], m_bottom=o, m_length=200.0, m_dir=d); e.wu(l + 0x2C, *[e.r.choice([0, L[0]]) for _ in range(5)])
    e.wu(l + (e.r.choice([0x2C, 0x30, 0x34]) if how == 4 else 0x3C), b); p = e.alloc(12); v = [l] if flip(e) else [ladder(e, e.ents[0]), l]; e.wu(p, *v); e.wu(a + (0x1F0 if how == 4 else 0x200) + 4, p, p + 4 * len(v), p + 12)
def _pos(e):
    b = csbot(e); watch(e, b); L = mesh(e); n = e.r.choice([0, 1, 2, 3, 6, 9]) if flip(e, 0.95) else e.r.choice([254, 255]); a = e.r.choice(L)
    for i in range(n):
        d = e.r.randrange(4); c = [e.ru(e.ru(0x56238C) + 4 * (e.ri(a + 0x1D0 + 4 * d) + k)) for k in range(e.ri(a + 0x1E0 + 4 * d))]; h = d if i == 0 or c or flip(e) else e.r.choice([4, 5]); t = e.r.choice(c) if c else e.r.choice(L)
        if i and h > 3 and flip(e, 0.9): link(e, L, a, t, h)
        if i: a = t
        e.wu(b + 0xA8C + 24 * i, a, h if flip(e, 0.99) else 6)
    e.set(b, 'CCSBot', m_pathLength=n); return [b]
def _setup(e): b, L = walker(e, 0.5); watch(e, b); i = e.ri(fld(e, b, 'm_pathIndex')); e.wu(b + 0xA8C + 24 * i + 0x14, ladder(e, b) if flip(e, 0.9) else 0); fixladder(e, b); return [b]
def fixladder(e, b):
    """the ladders need an entity"""
    w = e.ent(classname='func_ladder')
    for i in range(16):
        l = e.ru(b + 0xA8C + 24 * i + 0x14)
        if l: e.set(l, 'CNavLadder', m_entity=w)
    l = e.ru(fld(e, b, 'm_pathLadder'))
    if l: e.set(l, 'CNavLadder', m_entity=w)
def _endpoint(e): b = csbot(e); e.set(b, 'CCSBot', m_pathLadder=ladder(e, b)); fixladder(e, b); tracer(e, [0], 0.0, 0.5, 'TraceLine'); return [b, flip(e) * 1]
def climber(e, b, L, state=None):
    s = e.r.choice([0, 0, 0, 1, 1, 1, 2, 3, 4, 5, 6, 6, 7, 7, 8, 8, 9, 10, 10]) if state is None else state; l = ladder(e, b); t = now(e); o = e.rv(e.pev(b) + 8); v = e.rv(l + e.off('CNavLadder', 'm_dirVector')[0], 2); i = max(1, e.ri(fld(e, b, 'm_pathIndex'))); e.set(b, 'CCSBot', m_pathIndex=i, m_pathLength=max(i + 1, e.ri(fld(e, b, 'm_pathLength')))); a = e.ru(b + 0xA8C + 24 * i)
    if not a or not (e.ru(0x56237C) <= a < e.ru(0x562380)): a = e.r.choice(L); e.wu(b + 0xA8C + 24 * i, a)
    g = [x + uni(e, -90, 90) for x in o]
    if flip(e, 0.7): k = uni(e, 1, 40) * (1 if s == 0 else -1) * (1 if flip(e, 0.8) else -1); w = uni(e, -13, 13); g = [o[0] + v[0] * k + v[1] * w, o[1] + v[1] * k - v[0] * w, o[2]]
    e.set(b, 'CCSBot', m_pathLadder=l, m_pathLadderState=s, m_pathLadderTimestamp=t - (uni(e, 0, 9) if flip(e, 0.95) else 11), m_isStuck=flip(e, 0.05) * 1, m_goalPosition=g, m_pathLadderFaceIn=flip(e) * 1, m_pathLadderDismountDir=e.r.randrange(4), m_pathLadderDismountTimestamp=t - e.r.choice([0.1, 0.3, 0.5]), m_pathLadderEnd=o[2] + e.r.choice([-100, -60, -36, -10, 10, 100]), m_lastKnownArea=e.r.choice(L), m_isCrouching=flip(e, 0.2) * 1)
    e.wu(l + 0x2C, *[a if flip(e, 0.4) else e.r.choice(L) for _ in range(5)]); fixladder(e, b)
    if flip(e, 0.4): z = e.rv(l + e.off('CNavLadder', 'm_bottom')[0]); e.set(l, 'CNavLadder', m_bottom=[z[0], z[1], o[2] - 50])
    if flip(e, 0.05): e.set(l, 'CNavLadder', m_top=[o[0] + 150, o[1] + 150, o[2]])
    if s in (2, 3): T = e.rv(l + e.off('CNavLadder', 'm_bottom' if s == 2 else 'm_top')[0]); e.set(e.pev(b), 'entvars_t', v_angle=[0.0, math.degrees(math.atan2(T[1] - o[1], T[0] - o[0])) % 360 + e.r.choice([0, 3, -4, 7]), 0.0])
    if s == 10 and flip(e): r = e.rv(a + 4, 6); e.set(e.pev(b), 'entvars_t', origin=[(r[0] + r[3]) / 2, (r[1] + r[4]) / 2, r[2] + 36])
    x = flip(e) * 1; e.stub('CBasePlayer_IsOnLadder', x)
def moves(e):
    for n in 'MoveTowardsPosition Wiggle ResetStuckMonitor'.split(): e.stub(C + n)
def _climb(e):
    b, L = walker(e); watch(e, b); climber(e, b, L); moves(e); e.stub(C + 'SetPathIndex')
    if flip(e, 0.03): e.set(b, 'CCSBot', m_pathLadder=0)
    return [b]
def _find(e):
    b, L = walker(e)
    if flip(e, 0.1): e.set(b, 'CCSBot', m_pathLength=0)
    return [b, e.alloc(12) if flip(e, 0.9) else 0, flip(e) * 1]
def _straight(e): b = csbot(e); world(e, e.r.choice([0, 0.05])); return [b, V3(e, v=[x + uni(e, -150, 150) for x in e.rv(e.pev(b) + 8)])]
def _fpp(e):
    b = csbot(e, m_isCrouching=0); route(e, b, near=e.r.choice([0, 5, 60]), turn=e.r.choice([5, 20, 60]), ladders=e.r.choice([0, 0, 0.1])); cr = flip(e, 0.15) * 1; e.set(b, 'CCSBot', m_isCrouching=cr); n = e.ri(fld(e, b, 'm_pathLength'))
    if flip(e): [e.b(a + 0x28, 0) for a in range(e.ru(0x56237C), e.ru(0x562380), 0x238)]
    k = e.r.choice([-1, 0, 1, 1, 1, 2, e.r.randrange(max(n, 1))]); k = min(k, n - 1); e.stub(C + 'IsStraightLinePathWalkable', lambda a: int(e.rs.random() < q)); q = e.r.choice([1.0, 0.95]); p = e.r.choice([1.0, 0.95, 0.6]); e.stub('IsWalkableTraceLineClear', lambda a: int(e.rs.random() < p))
    f = e.rv(b + 0xA8C + 24 * max(k, 0) + 8); g = e.rv(b + 0xA8C + 24 * min(max(k, 0) + 1, max(n - 1, 0)) + 8); t = e.rs.random(); c = [x + t * (y - x) for x, y in zip(f, g)]
    if flip(e, 0.7): e.set(e.pev(b), 'entvars_t', origin=[c[0] + uni(e, -5, 5), c[1] + uni(e, -5, 5), c[2] + 36])
    e.stub(C + 'FindOurPositionOnPath', k, lambda e, a: e.u.mem_write(a[1], struct.pack('<3f', *c))); return [b, e.r.choice([300.0, 300.0, 60.0]), e.alloc(12)]
def _index(e): b, L = walker(e); e.stub(C + 'SetupLadderMovement'); return [b, e.r.randrange(0, e.ri(fld(e, b, 'm_pathLength')) + 2)]
def _friend(e):
    b, r = players(e); o = e.rv(e.pev(b) + 8); T = now(e); e.set(b, 'CCSBot', m_isFriendInTheWay=flip(e) * 1); e.f(fld(e, b, 'm_avoidFriendTimer'), 1.0, T + e.r.choice([-1, -1, -1, -1, 1])); g = [x + uni(e, -150, 150) for x in o]; e.f(e.pev(b) + 8, *o)
    for p in r:
        if p == b: continue
        if flip(e, 0.7): e.set(p, 'CBasePlayer', m_iTeam=e.get(b, 'CBasePlayer', 'm_iTeam'))
        t = uni(e, -0.3, 1.5); e.set(e.pev(p), 'entvars_t', origin=[x + t * (y - x) + uni(e, -20, 20) for x, y in zip(o, g)])
    return [b, V3(e, v=g)]
def _feeler(e):
    b = csbot(e, m_forwardAngle=uni(e, -100, 500), m_isRunning=flip(e) * 1); watch(e, b); a = navarea(e); e.wu(fld(e, b, 'm_lastKnownArea'), a if flip(e, 0.9) else 0); e.f(TV, e.r.choice([0.0, 1.0, 10.0, 2.0])); e.stub('UTIL_DrawBeamPoints'); e.stub('IsWalkableTraceLineClear', lambda a: int(e.rs.random() < 0.5)); return [b, V3(e)]
def _update(e):
    b, L = walker(e, m_isStuck=flip(e, 0.3) * 1, m_isWaitingBehindFriend=flip(e, 0.3) * 1, m_isJumpCrouching=flip(e, 0.2) * 1, m_forwardAngle=uni(e, 0, 360)); t = now(e); o = e.rv(e.pev(b) + 8); watch(e, b); n = e.ri(fld(e, b, 'm_pathLength')); e.f(TV, e.r.choice([0.0, 0.0, 0.0, 1.0, 10.0])); e.stub('UTIL_DrawBeamPoints'); moves(e)
    e.set(b, 'CCSBot', m_areaEnteredTimestamp=t - e.r.choice([1, 1, 1, 4, 6]), m_pathLadder=0); e.f(fld(e, b, 'm_politeTimer'), 2.0, t + e.r.choice([-1, 1]))
    if n and flip(e, 0.35): e.set(b, 'CCSBot', m_pathIndex=n - 1); d = e.r.choice([6, 25, 60, 150]); e.f(b + 0xA8C + 24 * (n - 1) + 8, o[0] + uni(e, -d, d), o[1] + uni(e, -d, d), o[2] - 36)
    if n > 1 and flip(e, 0.3): i = e.ri(fld(e, b, 'm_pathIndex')); e.wu(b + 0xA8C + 24 * i + 0x14, 0)
    for a in L:
        if flip(e, 0.3): e.f(a + 4, o[0] - uni(e, -40, 80), o[1] - 50, o[2] - 36, o[0] + 90, o[1] + 90, o[2] - 36)
    g = [o[0] + uni(e, -150, 150), o[1] + uni(e, -150, 150), o[2] + e.r.choice([-36, 0, 40, 100])] if flip(e, 0.7) else [o[0] + 20, o[1] - 30, o[2] + 60]; k = min(n - 1, max(0, e.ri(fld(e, b, 'm_pathIndex')) + e.r.choice([0, 0, 1, 2]))) if n else 0
    e.stub(C + 'FindPathPoint', k, lambda e, a: e.u.mem_write(a[2], struct.pack('<3f', *g))); e.stub(C + 'IsFriendInTheWay', flip(e, 0.4) * 1); x = flip(e, 0.1); lad = flip(e, 0.05); e.stub('CBasePlayer_IsOnLadder', x * 1); e.stub(C + 'DrawPath')
    if flip(e, 0.03): e.set(b, 'CCSBot', m_pathLength=0)
    fixladder(e, b); e.stub(C + 'UpdateLadderMovement', lad * 1, (lambda e, a: e.u.mem_write(fld(e, b, 'm_pathLength'), b'\0\0\0\0')) if flip(e, 0.03) else None)
    e.f(BW, e.r.choice([0.0, 0.0, 1.0])); return [b, flip(e) * 1]
def _trivial(e): b, L = walker(e); e.set(b, 'CCSBot', m_lastKnownArea=e.r.choice(L)); return [b, V3(e, v=on(e, e.r.choice(L)))]
def _compute(e):
    b = csbot(e); watch(e, b); route(e, b, 3); L = mesh(e); e.set(b, 'CCSBot', m_lastKnownArea=e.r.choice(L) if flip(e, 0.97) else 0); e.stub('GetGroundHeight', 1, lambda e, a: e.u.mem_write(a[1], struct.pack('<f', 9.0))); g = e.r.choice(L); w = e.ent(classname='func_ladder')
    for a in L:
        for q in (0x1F0, 0x200):
            for p in range(e.ru(a + q + 4), e.ru(a + q + 8), 4): e.set(e.ru(p), 'CNavLadder', m_entity=w, m_top=vec(e, 200), m_bottom=vec(e, 200)); e.wu(e.ru(p) + 0x2C, *[e.r.choice(L) for _ in range(5)])
    tracer(e, [0], 0.0, 0.5, 'TraceLine')
    if flip(e, 0.08):
        for i, a in enumerate(L * 1): e.wu(a + 0x1B4, 0)
    return [b, g if flip(e, 0.85) else 0, V3(e, v=on(e, g)) if flip(e) else 0, e.r.randrange(2)]
def _long(e):
    """a path longer than the array: the search is replaced by a ready chain of areas"""
    a = _compute(e); k = e.r.choice([1, 2, 5, 254, 255, 256, 300]); A = [navarea(e) for _ in range(k)]; po, ho = e.off('CNavArea', 'm_parent')[0], e.off('CNavArea', 'm_parentHow')[0]
    for i, x in enumerate(A): e.wu(x + po, A[i - 1] if i else 0); e.wi(x + ho, e.r.randrange(4) if flip(e, 0.99) else 4)
    e.set(a[0], 'CCSBot', m_lastKnownArea=A[0]); a[1] = A[-1] if flip(e) else navarea(e); e.stub('NavAreaBuildPath', (a[1] == A[-1]) * 1, lambda e, x: e.u.mem_write(x[4], struct.pack('<I', A[-1]))); return a
def _remain(e): b, L = walker(e); (e.set(b, 'CCSBot', m_pathLength=0) if flip(e, 0.1) else 0); return [b]
def _draw(e): b, L = walker(e); e.stub('UTIL_DrawBeamPoints'); e.f(ZD, uni(e, 0, 30)); (e.set(b, 'CCSBot', m_pathLength=0) if flip(e, 0.1) else 0); return [b]
def ang(e): return uni(e, -900, 900)
CASES = [case('Vector2D_IsLengthGreaterThan', lambda e: [V3(e, 50), uni(e, 0, 80)], n=30), case('AngleDifference', lambda e: [ang(e), ang(e)]), case('AnglesAreEqual', lambda e: (lambda a: [a, a + uni(e, -10, 10) + e.r.choice([0, 360, -720]), 5.0])(ang(e))), case('IsWalkableTraceLineClear', _walk, n=200),
    case(C + 'ComputePathPositions', _pos, n=300), case(C + 'SetupLadderMovement', _setup), case(C + 'ComputeLadderEndpoint', _endpoint, n=60), case(C + 'UpdateLadderMovement', _climb, n=1000), case(C + 'FindOurPositionOnPath', _find, n=200), case(C + 'IsStraightLinePathWalkable', _straight),
    case(C + 'FindPathPoint', _fpp, n=900), case(C + 'SetPathIndex', _index), case(C + 'IsNearJump', lambda e: [walker(e)[0]]), case(C + 'IsFriendInTheWay', _friend, n=300), case(C + 'FeelerReflexAdjustment', _feeler, n=200), case(C + 'UpdatePathMovement', _update, n=900),
    case(C + 'BuildTrivialPath', _trivial, n=40), case(C + 'ComputePath', _compute, n=300), case(C + 'ComputePath', _long, n=80), case(C + 'GetPathDistanceRemaining', _remain), case(C + 'DrawPath', _draw)]
