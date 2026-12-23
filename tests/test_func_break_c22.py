from c22lib import *
MATS = range(9)     # 9 leaves the number of sounds uninitialized
_pe = c2lib.ptr_equiv
def ptr_equiv(mc, x, y):
    """also equal: two tables of sound names (at least three strings each)"""
    return _pe(mc, x, y) or (0x380000 <= x < 0x381000 and x != y and all(_pe(mc, *[struct.unpack('<I', mc.u.mem_read(a + 4 * i, 4))[0] for a in (x, y)]) for i in range(3)))
c2lib.ptr_equiv = ptr_equiv
def angle_vectors(e, a):
    """AngleVectors(angles, forward, right, up) of the engine"""
    p, y, r = [math.radians(x) for x in e.rv(a[0])]; sp, cp, sy, cy, sr, cr = math.sin(p), math.cos(p), math.sin(y), math.cos(y), math.sin(r), math.cos(r)
    for d, v in zip(a[1:], ([cp * cy, cp * sy, -sp], [-sr * sp * cy + cr * sy, -sr * sp * sy - cr * cy, -sr * cp], [cr * sp * cy + sr * sy, cr * sp * sy - sr * cy, cr * cp])):
        if d: e.u.mem_write(d, struct.pack('<3f', *v))
def brk(e, cls='CBreakable', mat=None, flags=None):
    r = e.r; t = e.rf(e.globals); vectors(e); client(e, 0.15); e.engine('AngleVectors', fn=angle_vectors)
    mn = [r.uniform(-80, -1) for _ in range(3)]; mx = [r.uniform(1, 80) for _ in range(3)]; org = vec(e, 500)
    if chance(e): k = r.randrange(3); mn[k], mx[k] = -4.0, 4.0                       # a thin pane
    o = e.ent(cls, classname='func_breakable', origin=org, angles=vec(e, 90), mins=mn, maxs=mx, absmin=[a + b for a, b in zip(mn, org)], absmax=[a + b for a, b in zip(mx, org)], model=e.string('*3'), health=r.choice([0.0, 5.0, 40.0, -30.0]),
              spawnflags=r.choice([0, 0, 1, 2, 4, 6, 8, 128, 256]) | r.choice([0, 0, 1, 8, 2, 128]) if flags is None else flags, rendermode=r.choice([0, 0, 2]), ltime=t - 1, flags=r.choice([0, 0x200]), friction=r.choice([0.0, 50.0, 399.0, 500.0]), skin=r.choice([0, 20, 60]), waterlevel=r.choice([0, 0, 1, 3]), velocity=vec(e, 300), impulse=r.choice([0, 0, -1, 100]), deadflag=1, takedamage=1.0, effects=r.choice([0, 0x81]))
    e.set(e.pev(o), "entvars_t", size=[b - a for a, b in zip(mn, mx)])
    n = vec(e, 1); n = r.choice([[0.0, 0.0, 0.0], [1.0, 0.0, 0.0], [0.0, -1.0, 0.0], n if any(n) else [0.0, 1.0, 0.0]])
    e.set(o, cls, m_Material=r.choice(MATS) if mat is None else mat, m_Explosion=r.randrange(3), m_idShard=r.choice([0, 7, 7]), m_angle=r.uniform(0, 360), m_iszGibModel=r.choice([0, e.string('models/x.mdl')]), m_iszSpawnObject=r.choice([0, 0, e.string('item_battery')]), m_flHealth=33.0, m_flDelay=r.choice([0.0, 2.0]),
          m_vecHitNormal=n, m_vecHitPos=[a + r.uniform(-9, 9) for a in org], m_vecHitDir=vec(e, 1), m_iGlassId=r.randrange(40), m_usCreateGlass=r.randrange(60000), m_bAllowed=r.choice([1, 1, 1, 0]), m_bBroken=chance(e, 0.1), m_x11C=9)
    e.f(0x562304, *vec(e, 1)); e.wi(0x542B54, r.choice([0, 5, 39, 40, 41])); m = e.alloc(0x40); e.wu(0x552A8C, m); e.wu(m, e.vtable('CBotManager')); ret_vec(e, o, 'CBaseEntity', 'Center', vec(e))
    e.stub('CBaseDelay_SUB_UseTargets'); e.stub('ExplosionCreate'); e.stub('CBaseEntity_Create'); e.stub('CLIENT_PlaybackEvent'); e.stub('CLIENT_PrecacheEvent', 0x12345); e.stub('UTIL_PrecacheOther'); e.stub('CBaseEntity_TraceAttack')
    l = [e.ent(flags=0x208, groundentity=e.edict(o)) for _ in range(r.choice([0, 1, 3]))]
    e.stub('UTIL_EntitiesInBox', len(l), fn=lambda e, a: e.u.mem_write(a[0], struct.pack('<%dI' % len(l), *l)) if l else None); return o
def _b(e): return [brk(e)]
def _p(e): return [push(e)]
def push(e): o = brk(e, 'CPushable', flags=e.r.choice([0, 128, 128, 1, 0x88])); e.set(o, 'CPushable', m_lastSound=e.r.randrange(3), m_maxSpeed=e.r.choice([50.0, 300.0, 400.0]), m_soundTime=e.rf(e.globals) - e.r.choice([0.1, 0.7, 2.0])); return o
def kv(mk, keys): return lambda e: [mk(e), keyvalue(e, keys, ['0', '1', '2', '3', '9', '10', '-1', '31', '32', 'directed', 'random', '20.7'])]
def _matn(e): return [e.r.randrange(-1, 11)]
def _list(e): return [e.r.randrange(-1, 11), e.alloc(4)]
def _rand(e): return [e.edict(e.ent()), e.r.randrange(-1, 11), e.r.random()]
def toucher(e, o):
    p = e.player(velocity=vec(e, 900), button=e.r.choice([0, 8, 0x20, 2]), flags=e.r.choice([8, 0x208, 0x208]), absmin=[0.0, 0.0, e.r.choice([-2000.0, 2000.0])]); pv = e.pev(p)
    e.set(pv, 'entvars_t', classname=e.string(e.r.choice(['player', 'grenade', 'grenade', 'worldspawn'])), groundentity=e.r.choice([0, e.edict(o), e.edict(e.ent())]))
    if chance(e, 0.2): e.set(pv, 'entvars_t', velocity=[0.0, 0.0, 0.0])
    if chance(e, 0.2): e.set(pv, 'entvars_t', absmin=[0.0, 0.0, i2f(f2i(e.rf(e.pev(o) + 0xF0) - 2))])
    e.virtual(p, 'CBaseEntity', 'IsPlayer', chance(e, 0.65)); return p
def _touch(e): o = brk(e); return [o, toucher(e, o)]
def _ptouch(e): o = push(e); return [o, toucher(e, o)]
def _move(e): o = push(e); return [o, toucher(e, o), e.r.randrange(2)]
def _use(e): o = brk(e); return [o, 0, 0, 3, 0.0]
def _puse(e): o = push(e); return [o, e.r.choice([0, toucher(e, o), toucher(e, o)]), 0, 3, 0.0]
def dmg(mk):
    def f(e):
        o = mk(e); a = e.player(origin=vec(e, 600), flags=e.r.choice([0, 8, 8])); b = e.r.choice([a, a, e.ent(origin=vec(e, 600))]); return [o, e.pev(b), e.pev(a), e.r.choice([1.0, 5.0, 40.0, 100.0]), e.r.choice([0, 1, 0x80, 0x80, 0x20000, 0x20080])]
    return f
def _trace(e):
    o = brk(e, mat=e.r.choice([6, 6, 7, 0])); t = e.alloc(0x40); e.f(t + 0x14, *vec(e)); e.f(t + 0x24, *vec(e, 1)); return [o, e.pev(e.ent()), 12.0, *vec(e, 1), t, 2]
def glass(e):
    """a pane for ShatterGlass: normal, corners as CreateGlass leaves them, the hit near the pane"""
    o = brk(e, mat=0); k = e.r.randrange(2); s = e.r.choice([-1.0, 1.0]); n = [0.0, 0.0, 0.0]; n[k] = s; n = e.r.choice([n, [0.6 * s, -0.8, 0.0]]); c = e.rv(e.pev(o) + 0xDC)
    e.set(o, 'CBreakable', m_vecGlassNormal=n, m_vecGlassCorner1=list(c), m_vecHitPos=[x + e.r.uniform(3, 60) for x in c], m_vecShatterOffset=e.r.choice([[0.0, 0.0, 0.0], [0.0, 0.0, 0.0], [0.0, 2.0, 0.0], [0.0, 0.0, 1.0], [3.0, 1.0, 0.0]])); return o
def _shatter(e): return [glass(e)]
def _create(e): d = vec(e, 1, 0.3); return [brk(e), *e.r.choice([[1.0, 0.0, 0.0], [0.0, 1.0, 0.0], [0.0, -1.0, 0.0], d if any(d) else [0.0, 0.0, 1.0]])]
def _die(e):
    o = brk(e); return [o]
def _con(e): return [e.ent()]
class_cases('func_breakable', 'func_pushable')
N = 'atol: the pane is computed from positions in the hundreds that cancel'
CASES = saverest('CBreakable') + saverest('CPushable') + [
    case('CBreakable_KeyValue', kv(brk, ['explosion', 'explosion', 'material', 'material', 'deadmodel', 'shards', 'gibmodel', 'spawnobject', 'spawnobject', 'explodemagnitude', 'lip', 'delay'])),
    case('CBreakable_CBreakable', _con, n=3), case('CPushable_CPushable', _con, n=3), case('CBreakable_Spawn', _b), case('CBreakable_Restart', _b), case('CBreakable_MaterialSoundList', _list, n=60), case('CBreakable_MaterialSoundPrecache', _matn, n=60),
    case('CBreakable_MaterialSoundRandom', _rand, n=60), case('CBreakable_Precache', lambda e: [brk(e, mat=e.r.randrange(9))]), case('CBreakable_DamageSound', _b, n=300), case('CBreakable_BreakTouch', _touch, n=400, atol=1e-4, note=N), case('CBreakable_Use', _use, atol=1e-4, note=N),
    case('CBreakable_TraceAttack', _trace), case('CBreakable_TakeDamage', dmg(brk), n=300, atol=1e-4, note=N), case('CBreakable_ShatterGlass', _shatter, atol=1e-4, note=N), case('CBreakable_CreateGlass', _create, n=1000, atol=1e-4, note=N), case('CBreakable_Die', _die, n=400, atol=1e-4, note=N),
    case('ObjectCaps_ContinuousUse', _con, n=2), case('CPushable_Spawn', _p), case('CPushable_Precache', _p, n=60), case('CPushable_KeyValue', kv(push, ['size', 'size', 'size', 'buoyancy', 'material'])), case('CPushable_Use', _puse), case('CPushable_Touch', _ptouch), case('CPushable_Move', _move, n=500),
    case('CPushable_TakeDamage', dmg(push), n=60, atol=1e-4, note=N)] + class_cases('GetClassPtr_CBreakable', 'func_breakable', 'GetClassPtr_CPushable', 'func_pushable')
