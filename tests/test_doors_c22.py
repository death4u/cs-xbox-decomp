from c22lib import *
sizes(F135140=152, F135650=324, F1358C0=262, F136460=115)
def light(e, cls='CLight'):
    o = e.ent(cls, targetname=e.r.choice([0, 5, 5]), spawnflags=e.r.choice([0, 1, 2, 3, 0x81]), angles=vec(e, 90)); e.set(o, 'CLight', m_iStyle=e.r.choice([0, 31, 32, 33, 40]), m_iszPattern=e.r.choice([0, e.string('abc')]), m_iStartedOff=e.r.randrange(2)); vectors(e); return o
def _l(e): return [light(e)]
def _env(e):
    """the C library's %f needs CPU features the emulator lacks: sprintf is replaced on both sides"""
    def sp(e, a): e.u.mem_write(a[0], b'%.6f\0' % a[2])
    e.stub_addr(0x22C5B1, 'sprintf', 'i', 'c', [('s', 'o'), ('s', 's'), ('s', 'd')], 5, sp); return _l(e)
def _luse(e): return toggle(e, light(e), 'CLight')
def _lkv(e): return [light(e), keyvalue(e, ['style', 'pitch', 'pattern'])]
def _ekv(e): v = ' '.join(str(e.r.randrange(256)) for _ in range(e.r.choice([1, 2, 3, 4, 4, 4, 5]))); return [light(e), keyvalue(e, ['_light', '_light', 'style'], [v])]
def door(e, cls='CBaseDoor', rot=None):
    r = e.r; vt = e.vtable(cls); F = [0, 1, 2, 8, 16, 32, 0x100, 0x80000000]; rot = chance(e) if rot is None else rot; e.act = p = e.player(origin=vec(e, 100)); a0 = vec(e, 60)
    def mk(name, tn):
        o = e.ent(cls, 0x400, vt, classname=name, origin=a0, angles=vec(e, 90), movedir=r.choice([[0.0, 1.0, 0.0], [1.0, 0.0, 0.0], vec(e, 1)]), mins=vec(e, 60, 0), maxs=vec(e, 60, 0), velocity=r.choice([[0.0, 0.0, 0.0], [0.0, 0.0, 0.0], vec(e, 9)]), avelocity=r.choice([[0.0, 0.0, 0.0], [0.0, 0.0, 0.0], vec(e, 9)]),
            speed=r.choice([0.0, 50.0]), dmg=r.choice([0.0, 0.0, 9.0]), skin=r.choice([0, 0, -3]), spawnflags=r.choice(F) | r.choice(F), targetname=tn, netname=r.choice([0, e.string('closeme')]), model=e.string('*5'), noise1=e.string('m.wav'), noise2=e.string('s.wav'), ltime=5.0, nextthink=r.choice([0.0, 3.0, 5.0, 9.0]), target=r.choice([0, e.string('trg')]))
        e.set(e.pev(o), 'entvars_t', size=[r.uniform(1, 90) for _ in range(3)])
        e.set(o, cls, m_flLip=r.choice([0.0, 8.0]), m_flWait=r.choice([-1.0, 0.0, 4.0, 4.0]), m_flMoveDistance=90.0, m_toggle_state=r.randrange(4), m_vecPosition1=vec(e), m_vecPosition2=vec(e), m_vecAngle1=vec(e, 90), m_vecAngle2=vec(e, 90), m_sMaster=r.choice([0, 0, 9]))
        h = r.choice([0, e.edict(p), e.edict(p)]); e.wi(e.edict(p) + 4, 3); e.set(o, cls, m_hActivator=[h, r.choice([3, 3, 3, 2])]); return o
    e.mk = mk; o = mk('func_door_rotating' if rot else 'func_door', r.choice([0, e.string('d1')])); client(e, 0.15)
    if cls != 'CMomentaryDoor': e.set(o, cls, m_lastBlockedTimestamp=e.rf(e.globals) - r.choice([0.1, 0.25, 1.0]), m_bHealthValue=r.randrange(9), m_bMoveSnd=r.choice([*range(12), 200]), m_bStopSnd=r.choice([*range(10), 99]), m_bLockedSound=r.randrange(30), m_bUnlockedSound=r.randrange(30), m_bLockedSentence=r.randrange(11), m_bUnlockedSentence=r.randrange(10))
    else: e.set(o, cls, m_bMoveSnd=r.randrange(11))
    e.stub('SetMovedir'); e.stub('CBaseToggle_AxisDir'); e.stub('UTIL_IsMasterTriggered', chance(e, 0.7)); e.virtual(p, 'CBaseEntity', 'IsPlayer', chance(e, 0.8)); m = e.alloc(0x40); e.wu(0x552A8C, m); e.wu(m, e.vtable('CBotManager'))
    for n in ('CBaseToggle_LinearMove', 'CBaseToggle_AngularMove', 'CBaseToggle_KeyValue', 'FireTargets', 'CBaseDelay_SUB_UseTargets'): e.stub(n)
    return o
def _d(e): return [door(e)]
def _r(e): return [door(e, 'CRotDoor')]
def _m(e): return [door(e, 'CMomentaryDoor')]
def _state(e): return [door(e), e.r.choice([0, 1, 2])]
def _rstate(e): return [door(e, 'CRotDoor'), e.r.choice([0, 1, 2])]
def _name(e): o = door(e); return [e.edict(o), e.cstr(e.r.choice(['func_door', 'func_doo', 'func_door_rotating']))]
def _lock(e):
    o = e.ent(); l = e.alloc(0x24); t = e.rf(e.globals); n = e.r.randrange(3); w = lambda: t + e.r.choice([-1, -1, 0, 1]); e.wi(l, *[e.r.choice([0, e.string('x.wav')]) for _ in range(4)], n, n); e.f(l + 24, w(), w()); e.b(l + 32, e.r.choice([0, 0, 1]), e.r.choice([0, 0, 1])); e.stub('SENTENCEG_PlaySequentialSz', e.r.choice([n, n + 1])); return [e.pev(o), l, e.r.randrange(2), e.r.randrange(2)]
def kv(cls, keys): return lambda e: [door(e, cls), keyvalue(e, keys, ['0', '3', '7.9', '250', 'abc'])]
def _touch(e): o = door(e); e.set(e.pev(e.act), 'entvars_t', deadflag=e.r.choice([0, 0, 0, 1])); e.stub('PlayLockSounds'); e.stub('CBaseDoor_DoorActivate', chance(e)); return [o, e.act]
def _use(e): o = door(e); a = toggle(e, o, 'CBaseDoor'); a[1] = e.r.choice([0, e.act]); e.stub('CBaseDoor_DoorActivate', 1); return a
def _act(e): o = door(e); e.stub('PlayLockSounds'); return [o]
def _up(e):
    o = door(e, rot=chance(e, 0.8)); org = e.rv(e.pev(o) + 8); mn, mx = e.rv(e.pev(o) + 0xDC), e.rv(e.pev(o) + 0xE8)
    e.set(e.pev(o), 'entvars_t', mins=[-abs(x) for x in mn], maxs=[abs(x) for x in mx]); e.set(e.pev(e.act), 'entvars_t', origin=[org[i] + e.r.choice([e.r.uniform(-20, 20), e.r.uniform(60, 200), e.r.uniform(-200, -60)]) for i in range(3)]); return [o]
def _block(e):
    o = door(e); l = [o] + [e.mk(e.r.choice(['func_door', 'func_door_rotating', 'func_wall']), 1) for _ in range(3)]; e.r.shuffle(l); v = e.rv(e.pev(o) + 0x20)
    for x in l:
        if x != o and chance(e, 0.8): e.set(e.pev(x), 'entvars_t', velocity=list(v), avelocity=list(v))
    l = [e.edict(x) for x in l]; e.engine('FindEntityByString', lambda a: 0 if a[0] == l[-1] else l[l.index(a[0]) + 1] if a[0] else l[0]); return [o, e.act]
def _muse(e):
    o = door(e, 'CMomentaryDoor')
    if chance(e, 0.2): e.set(o, 'CMomentaryDoor', m_vecPosition1=[1.0, 2.0, 3.0]); e.set(e.pev(o), 'entvars_t', origin=[1.0, 2.0, 3.0]); return [o, 0, 0, 2, 0.0]
    return [o, 0, 0, e.r.choice([2, 2, 2, 3]), e.r.choice([0.0, 0.5, 1.0, 1.5])]
N = 'atol: positions in the thousands that cancel'
CASES = sum((saverest(c) for c in ('CLight', 'CBaseDoor', 'CMomentaryDoor')), []) + [
    case('CLight_KeyValue', _lkv, n=60), case('CLight_Spawn', _l), case('CLight_Restart', _l, n=100), case('CLight_Use', _luse), case('CEnvLight_KeyValue', _ekv, n=100), case('CEnvLight_Spawn', _env, n=30),
    case('FClassnameIs_edict', _name, n=40), case('CBaseDoor_ObjectCaps', _d, n=20), case('PlayLockSounds', _lock, n=400), case('CBaseDoor_KeyValue', kv('CBaseDoor', ['skin', 'movesnd', 'stopsnd', 'healthvalue', 'locked_sound', 'locked_sentence', 'unlocked_sound', 'unlocked_sentence', 'WaveHeight'])),
    case('CBaseDoor_Spawn', _d, atol=1e-4, note=N), case('CBaseDoor_Restart', _d, n=40), case('CBaseDoor_SetToggleState', _state, n=40), case('CBaseDoor_Precache', _d, n=300), case('CBaseDoor_DoorTouch', _touch), case('CBaseDoor_Use', _use, n=100), case('CBaseDoor_DoorActivate', _act), case('CBaseDoor_DoorGoUp', _up, n=800),
    case('CBaseDoor_DoorHitTop', _d), case('CBaseDoor_DoorGoDown', _d), case('CBaseDoor_DoorHitBottom', _d), case('CBaseDoor_Blocked', _block, n=300), case('CRotDoor_Restart', _r), case('CRotDoor_Spawn', _r), case('CRotDoor_SetToggleState', _rstate, n=40),
    case('CMomentaryDoor_Spawn', _m, atol=1e-4, note=N), case('CMomentaryDoor_Precache', _m, n=100), case('CMomentaryDoor_KeyValue', kv('CMomentaryDoor', ['movesnd', 'stopsnd', 'healthvalue']), n=60), case('CMomentaryDoor_Use', _muse, atol=1e-4, note=N)]
CASES += class_cases('GetClassPtr_CLight', 'light', 'GetClassPtr_CEnvLight', 'light_environment') + class_cases('GetClassPtr_CBaseDoor', 'func_door', 'GetClassPtr_CRotDoor', 'func_door_rotating', 'GetClassPtr_CMomentaryDoor', 'momentary_door')
