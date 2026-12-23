from c22lib import *
from test_func_break_c22 import angle_vectors
from test_buttons_c22 import find_chain, glob, IGN
import re
E = lambda n: SIGS[n][0]
sizes(F16A560=38, F16AC60=258, F16ADE0=136, F16B8A0=90, F16B900=480, F16BB60=92, F16BD80=354, F16C340=16, F16C520=57, F16CFB0=17, F16D2E0=95, F16D860=846, F16E1E0=349, F16A4D0=48, F16A630=48, F16A810=48, F16A970=48, F16C050=48, F16C080=48, F16D560=48, F16D6B0=48, F16AB00=210, F16ABD0=139, F16CCC0=400)
def trig(e, cls='CBaseTrigger', **kw):
    """a trigger brush; e.act: the player who touches it"""
    r = e.r; client(e, 0.15); t = e.rf(e.globals); e.f(e.globals + 8, 3.0); e.f(e.globals + 0x24, 2.0); tm = lambda: t + r.choice([-1.0, 0.0, 1.0])
    p = e.act = e.player(flags=r.choice([8, 0x208, 0x20, 0x220, 0]), movetype=r.randrange(13), solid=r.randrange(5), velocity=vec(e, 300), basevelocity=vec(e, 50), team=2); e.wi(e.edict(p) + 4, 3); e.isp = chance(e, 0.7)
    e.virtual(p, 'CBaseEntity', 'IsPlayer', e.isp); e.virtual(p, 'CBaseEntity', 'IsNetClient', e.isp); e.set(p, 'CBasePlayer', m_iTeam=r.randrange(4), m_bHasC4=r.choice([0, 1, 1]), m_bIsVIP=r.choice([0, 1]), m_signals=[0x100, 0])
    if chance(e, 0.2): e.set(e.pev(p), 'entvars_t', takedamage=0.0)
    if chance(e, 0.3): e.set(e.pev(p), 'entvars_t', flags=r.choice([0x400008, 0x400208]), classname=e.string(r.choice(['hostage_entity', 'func_pushable', 'hostage_entit'])))
    d = dict(classname='func_x', origin=vec(e, 500), angles=r.choice([[0.0, 0.0, 0.0], vec(e, 90)]), movedir=vec(e, 1), absmin=vec(e, 200), absmax=vec(e, 200), view_ofs=vec(e, 9), model=e.string('*4'), solid=r.randrange(2), speed=r.choice([0.0, 80.0]), dmg=r.choice([0.0, 10.0, -5.0]), dmgtime=tm(), pain_finished=tm(), nextthink=tm(),
             impulse=r.randrange(4), spawnflags=r.choice([0, 1, 2, 4, 8, 16, 32]) | r.choice([0, 0, 1, 2, 16]), targetname=r.choice([0, e.string('tn')]), target=r.choice([0, e.string('tt'), e.string('tt')]), health=r.choice([-2.0, -1.0, 0.0, 30.0, 31.0, 12.5]), scale=r.choice([0.0, 500.0]), team=r.randrange(-1, 4), noise=r.choice([0, e.string('x.wav')]), message=r.choice([0, e.string('hello')]), gravity=0.4, effects=r.choice([0, 0x81]), frags=2.0)
    d.update(kw); o = e.ent(cls, **d); e.wi(e.edict(o) + 4, 3)
    if cls != 'CBaseEntity': e.set(o, 'CBaseTrigger', m_flWait=r.choice([-1.0, 0.0, 3.0]), m_cTriggersLeft=r.choice([0, 1, 1, 2, 3, 4, 9]), m_bitsDamageInflict=r.choice([0, 0x40000, 5]), m_sMaster=5, m_hActivator=[e.edict(p), 3], m_flHeight=150.0, m_flDelay=2.0)
    e.cvar(showtriggers=float(r.randrange(2))); e.gr = rules(e, IsMultiplayer=chance(e, 0.7), IsDeathmatch=chance(e, 0.3)); e.stub('UTIL_IsMasterTriggered', chance(e, 0.8))
    for n in ('SetMovedir', 'CBaseDelay_SUB_UseTargets', 'CBaseToggle_KeyValue', 'CBaseDelay_KeyValue', 'FireTargets', 'CBasePlayer_Disappear', 'CBasePlayer_AddAccount', 'UTIL_ShowMessage', 'CBaseEntity_UpdateOnRemove'): e.stub(n)
    e.engine('PEntityOfEntIndex', e.r.choice([0, e.edict(p), e.edict(p)])); e.stub_addr(0x22C5B1, 'sprintf', 'i', 'c', [('s', 'o'), ('s', 's'), ('s', 'i')], 5, lambda e, a: e.u.mem_write(a[0], b'cd play %3d\0' % a[2])) ; return o
def _t(e): return [trig(e)]
def _te(e): return [trig(e, 'CBaseEntity')]
def _touch(e): return [trig(e), e.act]
def _tuse(e): return [trig(e), e.r.choice([0, e.act, e.act]), 0, 3, 0.0]
def kv(cls, keys, base=trig): return lambda e: [base(e, cls), keyvalue(e, keys, ['0', '1', '2', '7.9', 'a' * 31, 'b' * 32, 'abc'])]
def simple(cls, **kw):
    def f(e): o = trig(e, 'CBaseEntity'); e.wu(o, e.vtable(cls)); e.set(o, cls, **{k: v(e) for k, v in kw.items()}); return [o]
    return f
fric = simple('CFrictionModifier', m_frictionFraction=lambda e: 0.4)
def _change(e): o, = fric(e); return [o, e.act]
auto = simple('CAutoTrigger', m_globalstate=lambda e: glob(e, 'gs1'), triggerType=lambda e: e.r.randrange(4))
relay = simple('CTriggerRelay', triggerType=lambda e: e.r.randrange(4))
def _ruse(e): return relay(e) + [0, 0, 3, 0.0]
def mm(e):
    o = trig(e, 'CBaseEntity', spawnflags=e.r.choice([0, 0, 1, 2, 0x80000000, 0x80000001])); e.wu(o, e.vtable('CMultiManager')); n = e.r.choice([0, 1, 3, 15, 16])
    e.set(o, 'CMultiManager', m_cTargets=n, m_index=e.r.choice([0, 0, 1, 2]), m_startTime=e.rf(e.globals) - 2, m_iTargetName=[e.string(e.r.choice(['aa', 'ab', 'aac', 'b', 'c'])) for _ in range(16)], m_flTargetDelay=[e.r.choice([0.5, 1.0, 2.0, 3.0, e.r.uniform(0, 4)]) for _ in range(16)], m_hActivator=[e.r.choice([0, e.edict(e.act)]), e.r.choice([3, 3, 2])]); e.wi(e.edict(o) + 4, 3); return o
def _mm(e): return [mm(e)]
def _mmkv(e): o = mm(e); e.stub('UTIL_StripToken', fn=lambda e, a: e.u.mem_write(a[1], e.cs(a[0]).split(b'#')[0] + b'\0')); return [o, keyvalue(e, ['wait', 'door1', 'door1#3', 'x'], ['1.5', '0', '3'])]
def ents(e, n=5, cls='CBaseEntity', names=None, vt=None, hole=0.2):
    vt = vt or e.vtable(cls); l = []
    for _ in range(e.r.randrange(n)):
        x = e.ent(cls, vt=vt, flags=e.r.choice([0, KILLME, 0x200]), classname=e.r.choice(names or ['a']), origin=vec(e, 500), angles=vec(e, 90)); l.append(x)
        if chance(e, hole): e.wi(e.edict(x) + 0x7C, 0)
    find_chain(e, [e.edict(x) for x in l]); return l
def _restart(e): o = mm(e); ents(e); return [o]
def _has(e): return [mm(e), e.string(e.r.choice(['aa', 'ab', 'aac', 'b', 'c', 'zz', '']))]
def newent(e, size=0x400):
    n = e.ent('CBaseEntity', size); e.wi(e.edict(n) + 0x7C, 0); e.engine('CreateEntity', e.edict(n)); e.engine('PvAllocEntPrivateData', n); e.wu(n + 4, 0); return n
def _clone(e): o = mm(e); newent(e); return [o]
def _muse(e): o = mm(e); newent(e); return [o, e.r.choice([0, e.act]), 0, 3, 0.0]
def _render(e): o = trig(e, 'CBaseEntity', spawnflags=e.r.randrange(16), renderfx=3, renderamt=77.0, rendermode=2, rendercolor=[1.0, 2.0, 3.0]); ents(e); return [o, 0, 0, 3, 0.0]
def cd(f):
    """the original's PlayCDTrack prints a %d without passing a number: log AlertMessage without its variadic arguments"""
    def g(e): r = f(e); e.mc.act[e.ru(G_ENGFUNCS + 4 * [x[0] for x in ENGFUNCS].index('AlertMessage'))] = e._mk('Alert', 'v', [('s', 'i'), ('s', 's')], 'c', None, 0); return r
    return g
def _track(e): trig(e); return [e.r.choice([-2, -1, 0, 5, 30, 31])]
def _teuse(e): return _te(e) + [0, 0, 3, 0.0]
def _radius(e): o = trig(e, 'CBaseEntity'); e.set(e.pev(e.act), 'entvars_t', origin=[x + e.r.uniform(-300, 300) for x in e.rv(e.pev(o) + 8)]); return [o]
def _rad(e): o = trig(e); e.set(e.pev(e.act), 'entvars_t', absmin=vec(e, 99), absmax=vec(e, 99)); e.set(e.act, 'CBasePlayer', m_flgeigerRange=e.r.choice([0.0, 9999.0])); e.engine('FindClientInPVS', e.r.choice([0, e.edict(e.act), e.edict(e.act)])); e.engine('EntOffsetOfPEntity', chance(e, 0.8)); return [o]
def _multi(e):
    o = trig(e, classname=e.r.choice(['trigger_multiple', 'trigger_multiple', 'trigger_secret'])); e.set(e.pev(o), 'entvars_t', enemy=e.r.choice([0, e.edict(e.act), e.edict(e.act)])); return [o, e.act]
def _count(e): o = trig(e, nextthink=0.0); e.stub('CBaseTrigger_ActivateMultiTrigger'); return [o, e.r.choice([0, e.act, e.act]), 0, 3, 0.0]
def level(e, **kw):
    o = trig(e, 'CChangeLevel', **kw); e.set(o, 'CChangeLevel', m_szMapName=e.r.choice([b'\0', b'de_dust\0', b'cs_x\0']), m_szLandmarkName=e.r.choice([b'\0', b'lm1\0', b'lm2\0']), m_changeTarget=e.r.choice([0, 0, 77]), m_changeTargetDelay=1.5); return o
def _lev(e): return [level(e)]
def _landmark(e): ents(e, names=['info_landmark', 'info_landmark', 'info_target']); return [e.cstr('lm1')]
def _now(e):
    o = level(e); newent(e, 0x100); e.stub('CChangeLevel_InTransitionVolume', chance(e, 0.8)); e.stub('CChangeLevel_FindLandmark', e.r.choice([0, e.edict(e.act)])); e.stub('DispatchSpawn', 1); e.engine('PEntityOfEntIndex', e.edict(e.act)); return [o, e.act]
def _nowuse(e): return _now(e) + [0, 3, 0.0]
def _nowtouch(e): return _now(e)
def llist(e, n, marks):
    a = e.alloc(0x50 * 17)
    for i in range(n): e.w(a + 0x50 * i, e.r.choice([b'de_dust\0', b'cs_x\0', b'de_dusty\0'])); e.wu(a + 0x50 * i + 0x40, e.r.choice(marks))
    return a
def _add(e): l = [e.edict(e.ent(origin=vec(e, 900))) for _ in range(3)]; n = e.r.randrange(5); z = lambda v: 0 if chance(e, 0.05) else v; return [z(llist(e, n, l)), n, z(e.cstr(e.r.choice(['de_dust', 'cs_x', 'other']))), z(e.cstr('lm1')), z(e.r.choice(l))]
def _vol(e):
    f = e.ent(flags=0); o = e.ent(movetype=e.r.choice([0, 12, 12])); e.virtual(o, 'CBaseEntity', 'ObjectCaps', e.r.choice([0, 0, 0, 2, 0x80])); e.set(e.pev(o), 'entvars_t', aiment=e.r.choice([0, e.edict(f)])); ents(e, names=['trigger_transition', 'trigger_transition', 'x']); e.stub('CBaseEntity_Intersects', lambda a: e.rs.randrange(3) == 0); return [o, e.cstr('lm1')]
def _changelist(e):
    r = e.r; marks = [e.ent(classname='info_landmark', origin=vec(e, 900)) for _ in range(3)]; vt = e.vtable('CChangeLevel'); lv = []
    for _ in range(r.randrange(5)): o = e.ent('CChangeLevel', vt=vt, classname='trigger_changelevel'); e.set(o, 'CChangeLevel', m_szMapName=r.choice([b'de_dust\0', b'cs_x\0', b'c\0']), m_szLandmarkName=r.choice([b'0\0', b'1\0', b'2\0', b'none\0'])); lv.append(e.edict(o))
    things = []; many = chance(e, 0.03)
    for _ in range(r.choice([0, 3, 8])):
        x = e.ent(globalname=r.choice([0, 9]), flags=r.choice([0, 0, DORMANT])); e.virtual(x, 'CBaseEntity', 'ObjectCaps', r.choice([0, 2, 2, 0x80000002])); things.append(x)
        if chance(e, 0.1): e.wi(e.edict(x) + 0x7C, 0)
    for a, b in zip(things, things[1:]): e.set(e.pev(a), 'entvars_t', chain=e.edict(b))
    e.engine('EntitiesInPVS', e.edict(things[0]) if things else 0); e.stub('CChangeLevel_InTransitionVolume', lambda a: e.rs.randrange(4) > 0); e.engine('EntOffsetOfPEntity', 16)
    def find(a):
        if e.cs(a[1]) == b'classname': return (lv + [0])[lv.index(a[0]) + 1 if a[0] else 0]
        return {b'0': e.edict(marks[0]), b'1': e.edict(marks[1]), b'2': e.edict(marks[2])}.get(e.cs(a[2]), 0)
    e.engine('FindEntityByString', find); sd = e.alloc(0x580); tb = e.alloc(0x18 * 12); l = [e.edict(x) for x in things if chance(e, 0.8)] + [0] * 4; r.shuffle(l)
    for i, x in enumerate(l[:12]): e.wi(tb + 0x18 * i + 4, x)
    e.set(sd, 'SAVERESTOREDATA', tableCount=len(l[:12]), pTable=r.choice([tb, tb, tb, 0])); e.wu(e.globals + 0x9C, r.choice([sd, sd, sd, 0])); return [e.alloc(0x500), r.choice([16, 16, 2])]
def _tele(e): o = trig(e); ents(e, 3); e.set(e.pev(e.act), 'entvars_t', flags=e.r.choice([8, 8, 0x208, 0x20, 0x220, 0]), mins=[-16.0, -16.0, -36.0]); return [o, e.act]
def _rescue(e): return _touch(e)
def _escape(e):
    o = trig(e); l = [e.act]; e.set(e.act, 'CBasePlayer', m_iTeam=e.r.choice([1, 1, 2, 0]))
    for i in range(4):
        p = e.player(); l.append(p); e.set(p, 'CBasePlayer', m_iTeam=e.r.choice([1, 2]))
        w = e.r.randrange(6)
        if w == 0: e.wi(e.edict(p) + 0x7C, 0)
        if w == 1: e.wi(e.edict(p), 1)
        if w == 2: e.wu(p + 4, 0)
    e.wi(e.globals + 0x90, e.r.choice([4, 5, 0, 6])); e.engine('PEntityOfEntIndex', lambda a: (l + [None])[_i(a[0]) - 1] and e.edict_(l[_i(a[0]) - 1]) if _i(a[0]) <= len(l) else 0); eds = {x: e.edict(x) for x in l if e.pev(x)}; e.edict_ = lambda x: eds.get(x, 0); e.engine('EntOffsetOfPEntity', chance(e, 0.85)); return [o, e.act]
_i = lambda x: x - (1 << 32) if x >> 31 else x
def _ctuse(e): o = trig(e, 'CBaseEntity'); e.set(o, 'CTriggerChangeTarget', m_iszNewTarget=55); l = ents(e, 3); m = e.ent(); e.wu(m + 8, 9); l and e.virtual(l[0], 'CBaseEntity', 'MyMonsterPointer', e.r.choice([0, m])); return [o, 0, 0, 3, 0.0]
def cam(e):
    r = e.r; o = trig(e, 'CBaseEntity', spawnflags=r.randrange(8), movedir=vec(e, 1), velocity=r.choice([vec(e, 200), vec(e, 5)]), avelocity=vec(e, 9)); e.wu(o, e.vtable('CTriggerCamera')); e.set(e.pev(o), 'entvars_t', angles=[r.uniform(-90, 90), r.uniform(-400, 800), 0.0]); t = e.rf(e.globals); vt = e.vtable('CBaseEntity')
    path = [e.ent(vt=vt, speed=r.choice([0.0, 60.0]), message=r.choice([0, e.string('pm')]), spawnflags=r.choice([0, 4]), origin=vec(e, 500)) for _ in range(2)]; e.virtual(path[0], 'CBaseEntity', 'GetNextTarget', r.choice([0, path[1]])); e.virtual(path[0], 'CBaseEntity', 'GetDelay', r.choice([0.0, 2.0])); tg = e.ent(origin=vec(e, 500)); e.wi(e.edict(tg) + 4, 6)
    e.f(e.globals + 4, 0.1); e.set(e.pev(e.act), 'entvars_t', origin=vec(e, 300), view_ofs=[0.0, 0.0, 17.0], angles=vec(e, 90), model=e.string('models/player.mdl'), flags=r.choice([0x1008, 8])); e.virtual(e.act, 'CBaseEntity', 'IsAlive', chance(e, 0.7))
    e.set(o, 'CTriggerCamera', m_hPlayer=[r.choice([0, e.edict(e.act), e.edict(e.act), e.edict(e.act)]), r.choice([3, 3, 3, 2])], m_hTarget=[r.choice([0, e.edict(tg), e.edict(tg)]), 6], m_pentPath=r.choice([0, path[0], path[0]]), m_sPath=r.choice([0, e.string('p1')]), m_flWait=2.0, m_flReturnTime=t + r.choice([-1, 0, 2, 2]), m_flStopTime=t + r.choice([-1, 0, 1]), m_moveDistance=r.choice([0.0, 5.0, 1000.0]),
          m_targetSpeed=r.choice([50.0, 300.0]), m_initialSpeed=90.0, m_acceleration=r.choice([0.0, 100.0, 5000.0]), m_deceleration=r.choice([0.0, 100.0]), m_state=r.randrange(2)); e.virtual(o, 'CBaseEntity', 'GetNextTarget', r.choice([0, tg, tg])); e.engine('FindEntityByString', r.choice([0, e.edict(path[0])])); return o
def _cam(e): return [cam(e)]
def _camuse(e): o = cam(e); e.engine('PEntityOfEntIndex', e.edict(e.act)); ut = e.r.randrange(4); s = e.get(o, 'CTriggerCamera', 'm_state'); return [o, e.act if s else e.r.choice([0, e.act, e.act]), 0, ut, 0.0]
def _weather(e):
    o = e.ent('CRandomWeather', effects=1, movetype=5, solid=3); l = {n: [e.ent(classname=n.decode(), iuser2=e.r.choice([0, 1, 7])) for _ in range(e.r.randrange(4))] for n in (b'env_snow', b'env_rain')}; end = e.r.choice([0, e.edict(e.ent())]); e.engine('EntOffsetOfPEntity', lambda a: 0 if a[0] == end else 16)
    if chance(e, 0.2) and l[b'env_snow']: e.wi(e.edict(l[b'env_snow'][-1]) + 0x7C, 0)
    e.engine('FindEntityByString', lambda a: ([e.edict(x) for x in l[e.cs(a[2])]] + [end])[[e.edict(x) for x in l[e.cs(a[2])]].index(a[0]) + 1 if a[0] else 0]); return [o]
BT = ['damage', 'count', 'damagetype', 'delay']
def spawns(*n): return [case(x + '_Spawn', _t, n=100) for x in n]
N = 'atol: sums of positions in the hundreds'
CASES = sum((saverest(c) for c in ('CFrictionModifier', 'CAutoTrigger', 'CTriggerRelay', 'CMultiManager', 'CChangeLevel', 'CTriggerChangeTarget', 'CTriggerCamera')), []) + [
    case('CFrictionModifier_Spawn', fric, n=20), case('CFrictionModifier_ChangeFriction', _change), case('CFrictionModifier_KeyValue', lambda e: [fric(e)[0], keyvalue(e, ['modifier'], ['50', '3.5'])], n=40), case('CAutoTrigger_KeyValue', lambda e: [auto(e)[0], keyvalue(e, ['globalstate', 'triggerstate', 'triggerstate', 'triggerstate'], ['0', '1', '2', '3'])]), case('CAutoTrigger_Precache', auto, n=10),
    case('CAutoTrigger_Think', auto), case('CTriggerRelay_KeyValue', lambda e: [relay(e)[0], keyvalue(e, ['triggerstate'], ['0', '1', '2', '3'])], n=60), case('CTriggerRelay_Use', _ruse, n=60), case('CMultiManager_KeyValue', _mmkv, n=100), case('CMultiManager_Spawn', _mm), case('CMultiManager_Restart', _restart), case('CMultiManager_HasTarget', _has), case('CMultiManager_ManagerThink', _mm),
    case('CMultiManager_Clone', _clone, n=20), case('CMultiManager_ManagerUse', _muse), case('CRenderFxManager_Use', _render), case('CBaseTrigger_InitTrigger', _t, n=100), case('CBaseTrigger_KeyValue', kv('CBaseTrigger', BT), n=100), case('CTriggerMonsterJump_Think', _t, n=20), case('CTriggerMonsterJump_Touch', _touch), case('PlayCDTrack', cd(_track), n=60), case('CTriggerCDAudio_Touch', cd(_touch), n=100),
    case('CTriggerCDAudio_Use', cd(_teuse), n=60), case('CTargetCDAudio_KeyValue', lambda e: [trig(e, 'CBaseEntity'), keyvalue(e, ['radius'], ['50'])], n=30), case('CTargetCDAudio_Spawn', _te, n=30), case('CTargetCDAudio_Play', cd(_te), n=30), case('CTargetCDAudio_Use', cd(_teuse), n=30), case('CTargetCDAudio_Think', cd(_radius)), case('CTriggerHurt_RadiationThink', _rad, atol=1e-4, note=N), case('CBaseTrigger_ToggleUse', _tuse, n=40),
    case('CBaseTrigger_HurtTouch', _touch, n=1500), case('CBaseTrigger_MultiTouch', lambda e: (_touch(e), e.stub('CBaseTrigger_ActivateMultiTrigger'))[0], n=300), case('CBaseTrigger_ActivateMultiTrigger', _multi, n=400), case('CBaseTrigger_MultiWaitOver', _t, n=3), case('CBaseTrigger_CounterUse', _count, n=400), case('CTriggerVolume_Spawn', _te, n=20), case('CFireAndDie_ObjectCaps', _te, n=2), case('CFireAndDie_Spawn', _te, n=4),
    case('CFireAndDie_Precache', simple('CFireAndDie', m_flDelay=lambda e: 2.5), n=5), case('CFireAndDie_Think', _te, n=5), case('CChangeLevel_KeyValue', kv('CChangeLevel', ['map', 'map', 'landmark', 'landmark', 'changetarget', 'changedelay', 'damage']), n=300), case('CChangeLevel_Spawn', _lev), case('CChangeLevel_FindLandmark', _landmark), case('CChangeLevel_UseChangeLevel', _nowuse, n=40),
    case('CChangeLevel_ChangeLevelNow', _now), case('CChangeLevel_TouchChangeLevel', _nowtouch, n=60), case('CChangeLevel_AddTransitionToList', _add), case('CChangeLevel_InTransitionVolume', _vol, n=300), case('CChangeLevel_ChangeList', _changelist, n=300), case('CLadder_KeyValue', kv('CBaseTrigger', BT), n=30), case('CLadder_Precache', _t, n=30), case('CTriggerPush_Touch', _touch, n=400, atol=1e-4, note=N),
    case('CBaseTrigger_TeleportTouch', _tele, n=400), case('CBuyZone_BuyTouch', _touch), case('CBombTarget_BombTargetTouch', _touch, n=60), case('CBombTarget_BombTargetUse', _tuse, n=5), case('CHostageRescue_HostageRescueTouch', _touch), case('CEscapeZone_EscapeTouch', _escape), case('CVIP_SafetyZone_VIP_SafetyTouch', _touch), case('CTriggerSave_SaveTouch', _touch, n=60), case('CTriggerEndSection_EndSectionUse', _tuse),
    case('CTriggerEndSection_EndSectionTouch', _touch), case('CTriggerEndSection_KeyValue', kv('CBaseTrigger', ['section', 'damage']), n=60), case('CTriggerGravity_GravityTouch', _touch, n=30), case('CTriggerChangeTarget_KeyValue', lambda e: [trig(e, 'CBaseEntity'), keyvalue(e, ['m_iszNewTarget', 'delay'])], n=30), case('CTriggerChangeTarget_Use', _ctuse), case('CTriggerCamera_Spawn', _cam, n=60),
    case('CTriggerCamera_KeyValue', lambda e: [trig(e, 'CBaseEntity'), keyvalue(e, ['wait', 'moveto', 'acceleration', 'deceleration', 'x'])], n=100), case('CTriggerCamera_Use', _camuse, n=600), case('CTriggerCamera_FollowTarget', _cam, n=600, atol=1e-4, note=N), case('CTriggerCamera_Move', _cam, n=400, atol=1e-4, note=N), case('CRandomWeather_Spawn', _weather, n=10), case('CRandomWeather_ChangeThink', _weather)]
CASES += spawns('CTriggerMonsterJump', 'CTriggerCDAudio', 'CTriggerHurt', 'CTriggerMultiple', 'CTriggerOnce', 'CTriggerCounter', 'CLadder', 'CTriggerPush', 'CTriggerTeleport', 'CBuyZone', 'CBombTarget', 'CHostageRescue', 'CEscapeZone', 'CVIP_SafetyZone', 'CTriggerSave', 'CTriggerEndSection', 'CTriggerGravity')
_src = open(ROOT + '/src/dlls/triggers_c2.c').read()
CASES += class_cases(*[n for n in SIGS if re.search(r'/\* %06X: %s\b' % (SIGS[n][0], n), _src) and (n.startswith('GetClassPtr') or re.search(r'void %s\(entvars_t \*pev\)' % n, _src))])
