from hud24lib import *
gaps(a1F92D0=0x642)
SIZE, POOL, MAXSZ, MAXN, FREE, USED, FORCES = 0x5517F8, 0x5517FC, 0x552CE0, 0x551804, 0x5BD8C4, 0x5BD8D8, 0x5BD8B4
def forces(e, n=None, t=100.0):
    n = c_(e, 0, 1, 2, 3, 5) if n is None else n; l = [e.alloc(0x30) for _ in range(n)]
    for i, a in enumerate(l): e.wi(a, i + 1, l[i + 1] if i + 1 < n else 0, l[i - 1] if i else 0); e.f(a + 12, *vec(e), *vec(e, 1), e.r.uniform(1, 90), 50.0, c_(e, 0.0, t - 1, t, t + 1, t - 2))
    e.wi(FORCES, n, l[0] if n else 0, l[-1] if n else 0, l[-1] if n else 0); return l
def blocks(e, nfree, nused, sz=0x140):
    """a pool of records with both lists; returns (free, used)"""
    n = nfree + nused; a = e.alloc(16 * n + 16); l = [a + 16 * i for i in range(n)]; e.r.shuffle(l); f, u = l[:nfree], l[nfree:]
    for q, h in ((f, FREE), (u, USED)):
        for i, b in enumerate(q): e.wi(b, 0x365850, 0, q[i + 1] if i + 1 < len(q) else 0, q[i - 1] if i else 0)
        e.wi(h, q[0] if q else 0)
    e.wi(MAXN, n); e.wi(POOL, a); v = e.alloc(4 * n + 4); e.wi(v, *l); e.wi(0x5BD8CC, v if n else 0, v + 4 * n if n else 0, v + 4 * n if n else 0); mm = e.alloc(16); e.wi(mm, 0x365854, 7, 0, e.alloc(4 * n + 4)); e.wi(0x552CE4, mm); return f, u
def _add(e): libc(e); forces(e, c_(e, 0, 1, 3)); e.wi(FORCES, c_(e, 0, 5, 127, 128, 129)); return [FORCES]
def _fclear(e): libc(e); l = forces(e); return [FORCES]
def _fupd(e): e.stub('CMiniMem_ApplyForce', 1); forces(e); return [FORCES, 100.0]
def _mb(e): libc(e); b = e.alloc(16); e.wi(b, 1, c_(e, 0, 0x1234)); return [b, B(e)]
def _mreset(e): blocks(e, c_(e, 0, 1, 4), 0); return [FREE]
def _mm(e):
    libc(e); s = e.alloc(16); v = e.alloc(400); e.wi(0x5BD8CC, *c_(e, [0, 0, 0], [v, v, v + 400], [v, v, v + 8])); fn = lambda e, a: e.wi(0x5BD8D0, e.ru(0x5BD8D0) + 4); e.stub('PtrVector_InsertN', fn=lambda e, a: None); return [s, c_(e, 0x118, 0x140), c_(e, 0, 15, 16, 100, 300)]
def _mmd(e): libc(e); blocks(e, c_(e, 0, 1, 4), 0); e.wi(0x5BD8CC, 0) if B(e, .2) else 0; e.wi(POOL, 0) if B(e, .1) and not e.ru(MAXN) else 0; return [e.ru(0x552CE4)]
def _new(e): blocks(e, c_(e, 0, 1, 3), c_(e, 0, 1, 3)); return []
def _del(e): f, u = blocks(e, c_(e, 0, 1, 3), c_(e, 1, 2, 4)); return [e.r.choice(u)]
def _inst(e): libc(e); e.stub('CMiniMem_CMiniMem', lambda a: a[0]); e.wi(0x552CE4, c_(e, 0, 0, 0x1234)); e.wi(MAXSZ, 0x140); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], 0) if B(e, .2) else 0; return []
def _cmp(e): x = e.r.uniform(0, 9); p, q = e.alloc(4), e.alloc(4); a, b = e.alloc(0x20), e.alloc(0x20); e.wi(p, a); e.wi(q, b); e.f(a + 0x14, x); e.f(b + 0x14, near(e, x)); return [p, q]
def _proc(e):
    t = 100.0; cl24(e, t); n = c_(e, 0, 1, 3, 5); f, u = blocks(e, 2, n); clset(e, 'GetLocalPlayer', cent(e))
    en = e.alloc(0x74C); e.f(en + 0x6C0, *vec(e)); clset(e, 'GetLocalPlayer', en)
    for b in u: p = particle(e, t); e.wi(b + 4, p); e.f(p + 0x38, c_(e, 0.0, t - 1, t, t + 1)); e.virtual(p, 'CBaseParticle', 'CheckVisibility', B(e, .7))
    e.f(0x552CE8, c_(e, t, t - .02)); e.stub_addr(0x22D090, 'qsort', 'v', 'c', [('s', 'p'), ('s', 'i'), ('s', 'i'), ('s', 'p')]); d = e.alloc(0x1000); e.randomize(d + 0xC60, 160); e.u.mem_write(0x316FE8, struct.pack('<I', d)); e.u.mem_write(0x3170E0, bytes(16))
    e.stub('D3DXMatrixMultiply', lambda a: a[0], lambda e, a: e.log[-1][1].append(('v', e.rv(a[1], 16) + e.rv(a[2], 16)))); e.stub('D3DDevice_SetRenderState_Simple'); return [e.ru(0x552CE4)]
def _rs(e):
    s = e.rd(0x3170E0, 16); assert s == struct.pack('<4I', 0x204, 0, 0, 8), s     # the shadow render states lie outside the compared memory
def _force(e):
    f, u = blocks(e, 1, c_(e, 0, 1, 3)); o = vec(e, 100)
    for b in u: p = particle(e); e.wi(b + 4, p); e.f(p + 0x5C, *[x + e.r.uniform(-40, 40) for x in o]); e.f(p + 0x80, *vec(e, 100))
    d = c_(e, [0.0] * 3, vec(e, 5), [0.0, 0.0, 3.0], [0.0, 2.0, 0.0]); return o + d + [c_(e, 100.0, 40.0, 20.0), c_(e, 10.0, 1000.0, .5)]
def _rst(e): blocks(e, c_(e, 0, 2), c_(e, 0, 3)); return []
def _frus(e): cl24(e); clset(e, 'GetMatrix', fn=lambda e, a: e.u.mem_write(a[1], struct.pack('<16f', *[e.rs.uniform(-3, 3) for _ in range(16)]))); return [0x551798]
def planes(e, a, d=100.0):
    for i in range(6): v = vec(e, 1); k = math.sqrt(sum(x * x for x in v)); e.f(a + 16 * i, *[x / k for x in v], e.r.uniform(-d / 4, d))
def _pt(e): a = e.alloc(96); planes(e, a, 300.0); return [a] + vec(e, 60)
def _sph(e): return _pt(e) + [e.r.uniform(0, 60)]
def _init(e): cl24(e, 77.0); p = e.alloc(0x118); rbytes(e, p, 0x118); return [p] + vec(e) + vec(e, 180) + [0x1234, e.r.uniform(1, 99), 200.0]
def _vis(e): t = 100.0; cl24(e, t); clset(e, 'BoxInPVS', B(e)); p = particle(e, t); planes(e, 0x551798, 400.0); e.f(p + 0x5C, *vec(e, 60)); return [p]
def _draw(e):
    t = 100.0; cl24(e, t); xform(e); p = particle(e, t); e.set(p, 'CBaseParticle', m_flBrightness=c_(e, 255.0, 200.0, 50.0, 0.0, -1.0)); e.f(p + 0x38, t + c_(e, 5, 5, 5, 5, 0, -1)); e.f(p + 0x5C, *vec(e, 100)); e.f(p + 0x18, e.r.uniform(1, 40) if B(e, .96) else 0.0)
    e.f(0x5BD920, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, c_(e, 0, -50, -200), 1); e.f(0x5BD8E0, 1.2, 0, 0, 0, 0, 1.6, 0, 0, 0, 0, -1.01, -1, 0, 0, -4, 0); e.f(0x5BD8A8, *vec(e, 180)); e.f(0x377214, c_(e, 0.0, .1, 2.0)); e.w(0x551808, struct.pack('<d', c_(e, 0.0, 1.0, 9.0)))
    clset(e, 'LightAtPoint', fn=lambda e, a: e.u.mem_write(a[1], struct.pack('<3f', *[e.rs.choice([0.0, -3.0, 40.0, 200.0]) for _ in range(3)]))); return [p]
def _t(e): t = 100.0; cl24(e, t); return [particle(e, t), t]
def _vel(e): p, t = _t(e); pman(e, c_(e, 800.0, 0.0)); e.f(0x552CE8, t - c_(e, 0.0, .01, .1)); return [p, t]
def _col(e):
    p, t = _vel(e); n = c_(e, [0.0, 0.0, 1.0], [0.0, 0.0, 1.0], [.6, 0.0, .8], [-1.0, 0.0, 0.0]); f = c_(e, 1.0, .5, .25, 0.0); en = c_(e, 0, 0, 5); clset(e, 'PM_PointContents', c_(e, -1, -3, -3)); pt = vec(e)
    clset(e, 'EV_PlayerTrace', fn=lambda e, a: e.u.mem_write(a[4], struct.pack('<4i8fi', 0, 0, 0, 0, f, *pt, *n, 1.0, en))); e.f(p + 0x80, *c_(e, vec(e, 200), vec(e, 5), [0.0, 0.0, -20.0], [1.0, 2.0, -30.0], [0.0, 0.0, 30.0])); return [p, t]
def _obj(e): return [e.alloc(12)]
def _create(e): libc(e); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], 0) if B(e, .3) else 0; return []
def _dtor(e): libc(e); return [e.alloc(12), B(e)]
def _setup(e): cl24(e); a = e.alloc(0x200); e.w(a, e.rd(0x5430E8, 0x1E0)); e.wi(a + 0x1DC, 0x1234567); clset(e, 'RegisterVariable', 0x4444); return [e.alloc(12), a]
def _upd(e):
    cl24(e, 55.0); blocks(e, c_(e, 0, 1, 3), 1); [e.stub(n) for n in ('CForceList_Update', 'CFrustum_CalculateFrustum', 'CMiniMem_ProcessAll')]; e.wi(0x552CDC, cvarp(e, c_(e, 0.0, 1.0, 1.0, 2.0)) * B(e, .9)); e.wi(e.ru(0x552CE4) + 4, 33, 22)
    clset(e, 'Con_NPrintf', fn=lambda e, a: e.log[-1][1].append(('i', stk(e, 2)))); return [e.alloc(12)]
def _sv(e): return [e.alloc(12), 800.0] + vec(e, 180)
def _rp(e): libc(e); blocks(e, 1, 2); forces(e); return [0x1000]
def _mk(e): pman(e); p = particle(e); e.virtual(e.pm, 'IParticleMan', 'RequestNewMemBlock', p * (1 - e.nomem)); e.stub_addr(0x1CCA60, 'InitializeSprite', 'v', 'r', [('ecx', 'p')] + [('s', t) for t in 'ffffffpff']); return [e.pm] + vec(e) + vec(e, 1) + [0x1234, 5.0, 255.0, e.cstr('puff')]
def _af(e): cl24(e, 60.0); libc(e); forces(e, 2); e.wi(FORCES, c_(e, 2, 128)); return [e.alloc(12)] + vec(e) + vec(e, 1) + [40.0, 50.0, 2.0]
def _acs(e): e.wi(MAXSZ, c_(e, 0, 0x118, 0x140, -1)); return [e.alloc(12), c_(e, 0, 0x100, 0x118, 0x120, 0x150, -5)]
def _rq(e): cl24(e); blocks(e, c_(e, 0, 2), 1); return [e.alloc(12), 0x118]
def _ci(e): e.stub('CCoreTriangleEffect_InitializeSprite'); return [1, 2] + vec(e) + vec(e) + [0x1234, 5.0, 255.0]
def core(n, args='f'): 
    def f(e): e.stub('CCoreTriangleEffect_' + n, B(e)); return [1, 2] + [3.5] * len(args)
    return f
def _cx(e): p, t = _t(e); return [1, p, t]
M, T = 'CParticleMan_', 'CCoreTriangleEffect_'
CASES = [case('CForceList_AddForce', _add), case('CForceList_Clear', _fclear, n=40), case('CForceList_Update', _fupd, n=400), case('MemoryBlock_ScalarDeletingDtor', _mb, n=10), case('MemList_Reset', _mreset, n=20), case('CMiniMem_CMiniMem', _mm, n=60), case('CMiniMem_dtor', _mmd, n=40), case('CMiniMem_ScalarDeletingDtor', lambda e: _mmd(e) + [B(e)], n=20),
    case('CMiniMem_newBlock', _new, n=40), case('CMiniMem_deleteBlock', _del, n=60), case('CMiniMem_Instance', _inst, n=30), case('CompareParticleDistance', _cmp, n=30), case('CMiniMem_ProcessAll', _proc, n=300, setup_after=_rs), case('CMiniMem_ApplyForce', _force, n=500), case('CMiniMem_Reset', _rst, n=20), case('CFrustum_CalculateFrustum', _frus, atol=1e-6, note='differences of products: cancellation'),
    case('CFrustum_PointInFrustum', _pt), case('CFrustum_SphereInFrustum', _sph), case('CFrustum_CubeInFrustum', _sph, n=500), case(T + 'InitializeSprite', _init), case(T + 'CheckVisibility', _vis, n=500, atol=4e-6, note='origin - size: cancellation'), case(T + 'Draw', _draw, n=600), case(T + 'Animate', _t), case(T + 'AnimateAndDie', _t), case(T + 'Fade', _t, n=300), case(T + 'Spin', _t), case(T + 'CalculateVelocity', _vel, n=300),
    case(T + 'CheckCollision', _col, n=1500), case(T + 'Think', _t, n=60), case('IBaseInterface_dtor', _obj, n=2), case('IParticleMan_GetGravity', lambda e: [pman(e)], n=2), case('IParticleMan_IParticleMan', _obj, n=2), case('CParticleMan_CParticleMan', _obj, n=2), case('create_particleman', _create, n=9), case(M + 'ScalarDeletingDtor', _dtor, n=9), case(M + 'SetUp', _setup, n=5), case(M + 'Update', _upd, n=60),
    case(M + 'GetGravity', lambda e: [pman(e)], n=2), case(M + 'SetVariables', _sv, n=5), case(M + 'ResetParticles', _rp, n=20), case(M + 'CreateParticle', _mk, n=40), case(M + 'ApplyForce', _af, n=20), case(M + 'AddCustomParticleClassSize', _acs, n=60), case(M + 'RequestNewMemBlock', _rq, n=20), case(M + 'CoreInitializeSprite', _ci, n=5),
    case(M + 'CoreThink', core('Think'), n=3), case(M + 'CoreDraw', core('Draw', ''), n=3), case(M + 'CoreAnimate', core('Animate'), n=3), case(M + 'CoreAnimateAndDie', core('AnimateAndDie'), n=3), case(M + 'CoreExpand', _cx), case(M + 'CoreContract', _cx), case(M + 'CoreFade', core('Fade'), n=3), case(M + 'CoreSpin', core('Spin'), n=3), case(M + 'CoreCalculateVelocity', core('CalculateVelocity'), n=3), case(M + 'CoreCheckCollision', core('CheckCollision'), n=3), case(M + 'CoreCheckVisibility', core('CheckVisibility', ''), n=6)]
