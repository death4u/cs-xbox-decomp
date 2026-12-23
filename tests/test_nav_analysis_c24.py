from botlib_c24 import *
from test_nav_area_c24 import mesh, on, mal
A = 'CNavArea_'
def vecp(e, a, items, spare=0):
    """a std::vector<T *> at a"""
    p = e.alloc(4 * (len(items) + spare) + 4); e.wu(p, *items) if items else 0; e.wu(a, 0, p if items or spare else 0, p + 4 * len(items) if items or spare else 0, p + 4 * (len(items) + spare) if items or spare else 0)
def pool(e, L, ideal=None):
    """TheHidingSpotList: the spots of all areas"""
    S = [e.ru(q) for a in L for q in range(e.ru(a + 0x50), e.ru(a + 0x54), 4)]; vecp(e, 0x5623A8, S, e.r.choice([0, 3])); return S
def big(e, L, k=None):
    k = k or e.r.choice([1, 2, 4])
    for a in L: v = e.rv(a + 4, 6); e.f(a + 4, k * v[0], k * v[1], v[2], k * v[3], k * v[4], v[5], k * (v[0] + v[3]) / 2, k * (v[1] + v[4]) / 2, v[2])
def good(e, L): vecp(e, 0x56235C, [a for a in L if flip(e)], e.r.choice([0, 1, 5]))
def _prep(e): L = mesh(e); big(e, L); good(e, L[:1]); mal(e); return []
def _destroy(e): L = mesh(e); pool(e, L); mal(e); return []
def _new(e, k=0): L = mesh(e, 1, 1); pool(e, L); e.wi(0x380710, 5); mal(e); s = e.alloc(0x18); return [s, V3(e), e.r.randrange(4)][:k or 1]
def _hiding(e):
    L = mesh(e, 3, 3); [e.b(a + 0x28, 0) for a in L if flip(e, 0.8)]; pool(e, L); e.wi(0x380710, 50); mal(e); e.wi(0x5C9220, 1); e.stub('IsHidingSpotInCover', flip(e) * 1); return [e.r.choice(L)]
def tr(e, p):
    H = [0]
    def f(e, a): x = 1.0 if e.rs.random() < p else e.rs.random(); e.u.mem_write(a[-1], struct.pack('<4i4f f3f I i', 0, e.rs.random() < 0.05, 1, 0, x, 1, 2, 3, 5.0, 0, 0, 1, 0, 0))
    e.engine('TraceLine', fn=f)
def _sniper(e): L = mesh(e, e.r.choice([1, 2]), e.r.choice([1, 2])); big(e, L, e.r.choice([1, 3])); tr(e, e.r.choice([0.02, 0.3, 0.9])); w = e.r.choice([100, 1100, 1700]); s = e.alloc(0x18); a = e.r.uniform(0, 6.28); e.f(s, w * math.cos(a), w * math.sin(a), 0.0); e.b(s + 0x14, e.r.randrange(2)); return [s]
def spots(e, S, a):
    v = e.rv(a + 4, 6)
    for s in S:
        e.b(s + 0x14, e.r.choice([1, 1, 1, 0, 3])); e.wi(s + 0x10, e.r.choice([0, 4, 5, 6]))
        if flip(e, 0.8): e.f(s, *[x + uni(e, -300, 300) for x in v[:3]])
        elif flip(e): e.f(s, *vec(e, 3000))
def _add(e):
    L = mesh(e, 3, 3); S = pool(e, L); a = L[4]; spots(e, S, a); e.wi(0x552B58, 5); tr(e, e.r.choice([0.5, 0.95])); evec(e, a, L); mal(e); return [a, L[e.r.choice([1, 3, 5, 7])], e.r.randrange(4), L[e.r.choice([1, 3, 5, 7])], e.r.randrange(4)]
def enc(e, p, L):
    e.wu(p, e.r.choice(L), e.r.choice(L), 0x10002, *[0] * 6, 0); e.f(p + 12, *vec(e), *vec(e)); n = e.r.choice([0, 1, 3]); q = e.alloc(8 * n + 8); [e.wu(q + 8 * i, 0x3F000000, 7 + i) for i in range(n)]; e.wu(p + 0x28, *([q, q + 8 * n, q + 8 * n] if n else [0, 0, 0]))
def evec(e, a, L, n=None):
    n = e.r.choice([0, 0, 1, 3, 4]) if n is None else n; c = n + e.r.choice([0, 0, 1, 5]); p = e.alloc(0x34 * c + 4); [enc(e, p + 0x34 * i, L) for i in range(n)]; e.wu(a + 0x5C, 0, *([p, p + 0x34 * n, p + 0x34 * c] if c else [0, 0, 0]))
def _enc(e):
    L = mesh(e, 3, e.r.choice([1, 3])); a = e.r.choice(L); evec(e, a, L); mal(e); e.stub(A + 'AddSpotEncounters'); e.f(0x37BF88, 0.0 if flip(e, 0.9) else 1.0); return [a]
def _appr(e):
    L = mesh(e, 3, 3, ladders=flip(e, 0.6)); [e.wi(a, i + 1) for i, a in enumerate(L)]; good(e, L); e.f(0x37BF88, 0.0 if flip(e, 0.95) else 1.0); p = e.r.choice([0.3, 0.6]); V = {a: flip(e, p) * 1 for a in L}; e.stub('IsAreaVisibleFrom', lambda a: V[a[1]]); e.stub('GetGroundHeight', flip(e, 0.95) * 1, lambda e, a: e.u.mem_write(a[1], struct.pack('<f', 12.0)))
    for a in L: e.wu(a + 0x1B4, 0)
    a = e.r.choice(L); V[a] = 1; return [a]          # (it would loop forever if the area did not see itself)
def _draw(e): a = navarea(e); e.b(a + 0x28, e.r.randrange(16)); e.f(a + 0x2C, 7.0, 9.0); e.f(0x37BF38, 4.0); e.stub('UTIL_DrawBeamPoints'); return [a, e.r.randrange(256), e.r.randrange(256), e.r.randrange(256), 3]
def _drawc(e):
    L = mesh(e, 3, 3); e.stub('UTIL_DrawBeamPoints'); e.f(0x37BF38, 4.0); e.wi(e.globals + 0x90, e.r.choice([0, 1, 1, 1, 1, 8]))
    if flip(e, 0.9): player(e)
    return [e.r.choice(L)]
def _evec(e): L = mesh(e, 1, 1); a = L[0]; evec(e, a, L); mal(e); return a, L
def _push(e): a, L = _evec(e); p = e.alloc(0x34); enc(e, p, L); return [a + 0x5C, p]
CASES = [case('ApproachAreaAnalysisPrep', _prep), case('DestroyHidingSpots', _destroy), case('HidingSpot_Construct', _new, n=30), case('HidingSpot_ConstructAt', lambda e: _new(e, 3), n=30), case(A + 'ComputeHidingSpots', _hiding, n=300), case('HidingSpot_ClassifySniperSpot', _sniper, n=80),
    case(A + 'AddSpotEncounters', _add, n=250), case(A + 'ComputeSpotEncounters', _enc), case(A + 'ComputeApproachAreas', _appr, n=300), case(A + 'Draw', _draw), case(A + 'DrawConnectedAreas', _drawc, n=60),
    case('SpotEncounter_Destroy', lambda e: (lambda t: [(e.ru(t[0] + 0x60) or (enc(e, SP(e), t[1]), e.last)[1])])(_evec(e)), n=30), case('SpotEncounterVector_Clear', lambda e: [_evec(e)[0] + 0x5C], n=40), case('SpotEncounterVector_Reserve', lambda e: [_evec(e)[0] + 0x5C, e.r.choice([1, 2, 4, 9])], n=40), case('SpotEncounterVector_PushBack', _push)]
def SP(e): e.last = e.alloc(0x34); return e.last
