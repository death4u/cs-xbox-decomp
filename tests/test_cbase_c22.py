from c2lib import *
import c2lib
KILLME, DORMANT = 0x40000000, 0x80000000
def vec(e, s=4000, z=0.2): return [0.0 if e.r.random() < z else e.r.uniform(-s, s) for _ in range(3)]
def chance(e, p=0.5): return e.r.random() < p
def ent(e, **kw):
    o = e.ent(classname=e.r.choice(['func_wall', 'info_target']), origin=vec(e), mins=vec(e, 50), maxs=vec(e, 50), **kw); return o
def flags(e, o):
    e.set(e.pev(o), 'entvars_t', flags=e.r.choice([0, 0, 8, KILLME, DORMANT, KILLME | 0x200]))
def client(e, p=0.3): e.wi(0x7D6D4C, chance(e, p))
def maybe_ed(e, o, p=0.85): return e.edict(o) if chance(e, p) else 0
def noobj(e, o):
    if chance(e, 0.15): e.wi(e.edict(o) + 0x7C, 0)
def globs(e, o, dead=True):
    """a global table with zero to two entries; the entity may be in it"""
    e.stub('CGlobalState_EntityAdd'); names = ['gdoor', 'gtrain', 'glift']; e.set(e.globals, 'globalvars_t', mapname=e.string('de_dust')); prev = 0
    for n in e.r.sample(names, e.r.randrange(0, 4)):
        g = e.alloc(0x68); e.w(g, n.encode()); e.w(g + 0x40, e.r.choice([b'de_dust', b'de_dus', b'cs_office'])); e.wi(g + 0x60, e.r.randrange(0, 3) if dead else 1, prev); prev = g
    e.wi(0x562318, prev, 0); e.set(e.pev(o), 'entvars_t', globalname=e.string(e.r.choice(['', 'gdoor', 'gdoor', 'gtrain', 'glift'])))
def _fnull(e): o = e.ent(); w = chance(e); e.engine('EntOffsetOfPEntity', 0 if w else 5); return [e.pev(o) if chance(e, 0.8) else 0]
def _ctor(e): return [e.alloc(12), e.r.randrange(1 << 31)]
def _api(e): return [e.alloc(200) if chance(e, 0.8) else 0, e.r.choice([140, 140, 139, 141])]
def _spawn(e):
    o = ent(e); flags(e, o); globs(e, o); client(e)
    if chance(e, 0.8): g = e.gamerules(); e.virtual(g, 'CHalfLifeMultiplay', 'IsAllowedToSpawn', chance(e, 0.8))
    noobj(e, o)
    if chance(e, 0.1): e.virtual(o, 'CBaseEntity', 'Spawn', fn=lambda e, a: e.wi(e.edict(o) + 0x7C, 0))
    return [maybe_ed(e, o, 0.95)]
def _kv(e):
    o = ent(e); noobj(e, o); k = e.alloc(16); e.wi(k, e.cstr('func_wall') if chance(e, 0.8) else 0, e.cstr('zhlt'), e.cstr('5'), chance(e, 0.3)); e.stub('EntvarsKeyvalue')
    return [maybe_ed(e, o, 0.9), k if chance(e, 0.9) else 0]
def two(e):
    a, b = ent(e), ent(e); flags(e, a); flags(e, b); noobj(e, a); noobj(e, b); return [maybe_ed(e, a), maybe_ed(e, b)]
def _touch(e): e.wi(0x552A88, chance(e, 0.1)); return two(e)
def _think(e): return two(e)[:1]
def savedata(e):
    s = e.alloc(0x700); t = e.alloc(24 * 8); buf = e.alloc(0x100); i = e.r.randrange(8)
    e.set(s, 'SAVERESTOREDATA', pBaseData=buf, size=e.r.randrange(1000), currentIndex=i, pTable=t, vecLandmarkOffset=vec(e), szCurrentMapName=e.r.choice([b'de_dust\0', b'cs_office\0']))
    return s, t + 24 * i
def _save(e):
    o = ent(e, movetype=e.r.choice([7, 3]), ltime=e.r.uniform(0, 100), nextthink=e.r.uniform(0, 200)); noobj(e, o); s, t = savedata(e)
    e.wi(t + 4, e.edict(o) if chance(e, 0.8) else 77)
    e.virtual(o, 'CBaseEntity', 'ObjectCaps', e.r.choice([0, 1, 0x80000000, 0x80000001])); e.virtual(o, 'CBaseEntity', 'Save', 1, fn=lambda e, a: e.wi(s + 8, e.ri(s + 8) + 33))
    return [maybe_ed(e, o, 0.9), s if chance(e, 0.9) else 0]
def _findglobal(e):
    o = ent(e); w = e.r.randrange(4); e.engine('FindEntityByString', 0 if w < 2 else e.edict(o)); e.engine('PEntityOfEntOffset', 0 if w < 1 else e.edict(o)); noobj(e, o)
    return [e.string(e.r.choice(['func_wall', 'info_target', 'func_wal'])), e.string('gdoor')]
def _restore(e):
    o, n = ent(e), ent(e); globs(e, o); globs(e, n); client(e); s, t = savedata(e); e.wi(t + 8, 50); g = chance(e)
    if g:
        name = 'gdoor'; x = e.alloc(0x68); e.w(x, b'gdoor'); e.w(x + 0x40, e.r.choice([b'de_dust', b'cs_office'])); e.wi(x + 0x60, 1, 0); e.wi(0x562318, x)
        cn, gn, mn = e.string(e.r.choice(['func_wall', 'info_target'])), e.string(name), vec(e, 50)
        def rd(e, a):
            v = bytearray(0x2A4); struct.pack_into('<II', v, 0, cn, gn); struct.pack_into('<3f', v, 0xDC, *mn); e.u.mem_write(a[2], bytes(v[:0x210]))
        e.stub('CRestore_ReadFields', 1, rd); e.engine('FindEntityByString', e.edict(n) if chance(e, 0.9) else 0)
        e.set(e.pev(n), 'entvars_t', globalname=e.string('gdoor'))
    for x in (o, n):
        e.virtual(x, 'CBaseEntity', 'ObjectCaps', e.r.choice([0, 4, 0xFB, 0x84]))
        if chance(e, 0.15): e.virtual(x, 'CBaseEntity', 'Restore', 1, fn=lambda e, a, x=x: e.wi(e.edict(x) + 0x7C, 0))
    noobj(e, o); return [maybe_ed(e, o, 0.95), s if chance(e, 0.95) else 0, g]
def box(e, o):
    e.set(e.pev(o), 'entvars_t', solid=e.r.choice([4, 4, 2]), angles=[0.0 if chance(e, 0.6) else 5.0 for _ in range(3)])
def _ocb(e): o = ent(e); box(e, o); noobj(e, o); return [e.edict(o)]
def _ocb2(e): o = ent(e); box(e, o); return [e.pev(o)]
def _ocb3(e): o = ent(e); box(e, o); return [o]
def _wf(e): e.stub('CSave_WriteFields', 1); e.stub('CRestore_ReadFields', 1); return [e.alloc(16), e.cstr('X'), e.alloc(16), e.alloc(16), 3]
def ehandle(e):
    o = e.ent(); h = e.alloc(8); e.wi(e.edict(o) + 4, 7); e.wi(h, e.edict(o) if chance(e, 0.8) else 0, 7 if chance(e, 0.7) else 6); return h, o
def _eh(e): return [ehandle(e)[0]]
def _ehs(e):
    h, o = ehandle(e)
    if chance(e, 0.3): e.set(e.pev(o), 'entvars_t', pContainingEntity=0)
    return [h, o if chance(e, 0.8) else 0]
def _heal(e): return [e.ent(health=e.r.choice([50.0, 99.0, 100.0, 120.0]), max_health=100.0, takedamage=e.r.choice([0.0, 1.0, 2.0])), e.r.choice([1.0, 25.0, 60.0]), 0]
def _damage(e):
    v = ent(e, health=e.r.choice([20.0, 50.0, 100.0]), takedamage=e.r.choice([0.0, 1.0, 2.0, 2.0]), movetype=e.r.choice([3, 4, 5]), absmin=vec(e), velocity=vec(e, 300)); e.set(e.pev(v), 'entvars_t', size=[e.r.uniform(10, 40) for _ in range(3)])
    i = ent(e, absmin=vec(e), absmax=vec(e)); a = ent(e, solid=e.r.choice([1, 2]))
    if chance(e, 0.2): e.engine('EntOffsetOfPEntity', 0)
    return [v, e.pev(i), e.pev(a), e.r.choice([20.0, 50.0, 5.0, 500.0]), 1]
def _killed(e): o = ent(e); globs(e, o); return [o, 0, 0]
def _next(e):
    o, t = ent(e), ent(e); e.set(e.pev(o), 'entvars_t', target=e.string(e.r.choice(['', 'tt', 'tt'])))
    e.engine('FindEntityByString', e.r.choice([0, e.edict(t), e.edict(t)]))
    if chance(e, 0.2): e.engine('EntOffsetOfPEntity', 0)
    return [o]
def _bsave(e): e.stub('CSave_WriteFields', [e.r.randrange(2), e.r.randrange(2)]); return [ent(e), e.alloc(4)]
def _brest(e): e.stub('CRestore_ReadFields', [e.r.randrange(2), e.r.randrange(2)]); client(e); return [ent(e, modelindex=e.r.randrange(2), model=e.string(e.r.choice(['', '*12']))), e.alloc(4)]
def _inter(e): return [e.ent(absmin=vec(e, 50, 0), absmax=[x + 60 for x in vec(e, 50, 0)]) if not i else e.ent(absmin=[e.r.choice([-60.0, -10.0, 110.0]) if chance(e, .3) else -20.0 for _ in range(3)], absmax=[e.r.choice([-60.0, 5.0]) if chance(e, .2) else 60.0 for _ in range(3)]) for i in range(2)]
def _dormant(e): client(e); return [ent(e, flags=8, effects=1, solid=3, movetype=5, nextthink=3.0)]
def _world(e):
    p = [100.0] * 6
    if chance(e, 0.9): i = e.r.randrange(6); s = 4096.0 if i < 3 else 2000.0; p[i] = e.r.choice([s, -s, s - 1, 1 - s, s + 1])
    return [e.ent(origin=p[:3], velocity=p[3:])]
def _decal(e): return [e.ent(rendermode=e.r.randrange(6)), 0]
def _create(e):
    o = ent(e); e.engine('CreateNamedEntity', e.edict(o) if chance(e, 0.8) else 0)
    if chance(e, 0.2): e.engine('EntOffsetOfPEntity', 0)
    e.stub('DispatchSpawn'); a = e.alloc(24); e.f(a, *vec(e), *vec(e)); return [e.cstr('weapon_ak47'), a, a + 12, e.r.randrange(5)]
def _give(e): t = e.alloc(146 * 4); e.wi(t, *[e.r.randrange(1 << 31) for _ in range(146)]); return [t, 0x1234]
def mklist(e, h, n):
    hd = e.alloc(12); p = hd; nodes = [hd] + [e.alloc(12) for _ in range(n)]
    for i, x in enumerate(nodes): e.wi(x, nodes[(i + 1) % len(nodes)], nodes[i - 1], i)
    e.wi(h + 4, hd, n)
def _bots(e):
    e.stub_addr(SIGS['free'][0] if 'free' in SIGS else 0x22C609, 'free', 'v', 'c', [('s', 'p')]); m = e.alloc(0x2D0) if chance(e, 0.8) else 0
    e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], m)
    e.stub('CCSBotManager_CCSBotManager', m)
    if chance(e, 0.8): b = e.alloc(0x2D0); mklist(e, b + 0x10, e.r.randrange(4)); e.wi(0x552A8C, b)
    return []
def _lclear(e): e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')]); l = e.alloc(12); mklist(e, l, e.r.randrange(4)); return [l]
c2lib.fsize(0); c2lib._fsize[0x12A640] = 26 + 194      # Ghidra split the function in two
CASES = [
    case('FNullEnt_pev', _fnull), case('CSaveRestoreBuffer_CSaveRestoreBuffer', _ctor, n=20), case('CRestore_CRestore', _ctor, n=20), case('GetEntityAPI', _api, n=40),
    case('DispatchSpawn', _spawn), case('DispatchKeyValue', _kv), case('DispatchTouch', _touch), case('DispatchUse', two), case('DispatchThink', _think),
    case('DispatchBlocked', two), case('DispatchSave', _save), case('FindGlobalEntity', _findglobal), case('DispatchRestore', _restore),
    case('DispatchObjectCollsionBox', _ocb), case('SaveWriteFields', _wf, n=10), case('SaveReadFields', _wf, n=10), case('EHANDLE_Get', _eh, n=60),
    case('EHANDLE_Set', _ehs, n=60), case('EHANDLE_IsValid', _eh, n=60), case('CBaseEntity_TakeHealth', _heal), case('CBaseEntity_TakeDamage', _damage),
    case('CBaseEntity_Killed', _killed), case('CBaseEntity_GetNextTarget', _next), case('CBaseEntity_Save', _bsave, n=40), case('CBaseEntity_Restore', _brest),
    case('SetObjectCollisionBox', _ocb2), case('CBaseEntity_SetObjectCollisionBox', _ocb3), case('CBaseEntity_Intersects', _inter), case('CBaseEntity_MakeDormant', _dormant, n=40),
    case('CBaseEntity_IsInWorld', _world), case('CBaseEntity_DamageDecal', _decal), case('CBaseEntity_Create', _create), case('GiveFnptrsToDll', _give, n=10),
    case('InstallBotControl', _bots, n=60), case('Bot_RegisterCvars', lambda e: [], n=2), case('StdList_Clear', _lclear, n=60),
]
