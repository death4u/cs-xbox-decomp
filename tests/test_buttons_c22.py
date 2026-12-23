from c22lib import *
sizes(F167A40=121, F167AC0=105, F167EE0=18, F166BF0=175, F1670B0=312, F165270=48)
def find_chain(e, l):
    """FindEntityByString walks through the edicts l, then returns NULL or the world"""
    end = e.r.choice([0, e.edict(e.ent())]); e.engine('EntOffsetOfPEntity', lambda a: 0 if a[0] in (0, end) and a[0] == end else 16)
    e.engine('FindEntityByString', lambda a: (l + [end])[l.index(a[0]) + 1 if a[0] and a[0] != end else 0])
def glob(e, name):
    """the list of global states: none, one other, the one named `name`"""
    l = []
    for n in e.r.choice([[], ['other'], ['gs1'], ['other', 'gs1']]):
        a = e.alloc(0x68); e.w(a, n.encode() + b'\0'); e.wi(a + 0x60, e.r.choice([0, 1, 1, 2])); l.append(a)
    for a, b in zip(l, l[1:] + [0]): e.wu(a + 0x64, b)
    e.wu(0x562318, l[0] if l else 0, len(l)); e.stub('CGlobalState_EntityAdd'); return e.r.choice([0, e.string(name), e.string(name)])
def _g(e): o = e.ent('CEnvGlobal', spawnflags=e.r.randrange(2)); e.set(o, 'CEnvGlobal', m_globalstate=glob(e, 'gs1'), m_triggermode=e.r.randrange(4), m_initialstate=e.r.randrange(3)); return [o]
def _guse(e): return _g(e) + [0, 0, 3, 0.0]
def kv(mk, keys): return lambda e: [mk(e)[0], keyvalue(e, keys, ['0', '1', '7.9', '21', 'abc', '-2.5'])]
IGN = ['style', 'height', 'killtarget', 'value1', 'value2', 'value3']
def multi(e):
    r = e.r; o = e.ent('CMultiSource', targetname=e.string('ms'), target=r.choice([0, e.string('t1')]), spawnflags=r.choice([0, 0, 0, 1, 2])); n = r.choice([0, 1, 3, 32, -1]); l = [e.ent() for _ in range(3)]
    for x in l: e.wi(e.edict(x) + 4, 5)
    e.set(o, 'CMultiSource', m_iTotal=n, m_rgEntities=sum(([r.choice([0, *[e.edict(x) for x in l]]), r.choice([5, 5, 4])] for _ in range(max(n, 0))), []), m_rgTriggered=[r.choice([1, 1, 1, 0]) if chance(e) else 1 for _ in range(32)], m_globalstate=glob(e, 'gs1')); e.l = l; return [o]
def _muse(e): o, = multi(e); e.virtual(o, 'CBaseEntity', 'IsTriggered', e.r.randrange(2)); e.stub('FireTargets'); return [o, 7, e.r.choice(e.l), 3, 0.0]
def _mtrig(e): return multi(e) + [0]
def _mreg(e):
    o, = multi(e); vt = e.vtable('CBaseEntity'); l = [e.ent(vt=vt) for _ in range(e.r.choice([0, 2, 5, 40]))]; e.virtual(o if not l else l[0], 'CBaseEntity', 'HasTarget', lambda a: e.rs.randrange(2))
    for x in l:
        e.wi(e.edict(x) + 4, 9)
        if chance(e, 0.2): e.wi(e.edict(x) + 0x7C, 0)
    find_chain(e, [e.edict(x) for x in l]); return [o]
def button(e, cls='CBaseButton'):
    r = e.r; client(e, 0.15); p = e.act = e.player(classname=e.string(r.choice(['player', 'player', 'monster']))) if 0 else e.player(); e.set(e.pev(p), 'entvars_t', classname=e.string(r.choice(['player', 'player', 'player', 'monster']))); e.wi(e.edict(p) + 4, 3)
    o = e.ent(cls, classname='func_button', origin=vec(e, 500), angles=vec(e, 90), movedir=r.choice([[0.0, 1.0, 0.0], [0.0, 0.0, 0.0], vec(e, 1)]), mins=vec(e, 60), model=e.string('*5'), speed=r.choice([0.0, 50.0]), health=r.choice([0.0, 5.0, -1.0]), takedamage=r.choice([0.0, 1.0]), spawnflags=r.choice([0, 0, 1, 2, 16, 32, 64, 128, 256]) | r.choice([0, 0, 32, 64]),
              ltime=e.rf(e.globals) - r.choice([1, 0.5]), nextthink=e.rf(e.globals) - r.choice([0, 2]), noise=e.string('n.wav'), target=r.choice([0, e.string('t1')]), frame=0.5, ideal_yaw=0.25, avelocity=vec(e, 9)); e.set(e.pev(o), 'entvars_t', size=[r.uniform(1, 90) for _ in range(3)])
    e.set(o, cls, m_flLip=r.choice([0.0, 8.0]), m_flWait=r.choice([-1.0, 0.0, 4.0]), m_flMoveDistance=r.choice([90.0, -45.0, 180.0]), m_toggle_state=r.randrange(4), m_vecPosition1=vec(e), m_vecPosition2=vec(e), m_vecAngle1=vec(e, 90), m_vecAngle2=vec(e, 90), m_sMaster=r.choice([0, 5]), m_hActivator=[r.choice([0, e.edict(p), e.edict(p)]), r.choice([3, 3, 3, 2])])
    if cls != 'CMomentaryRotButton': e.set(o, cls, m_fStayPushed=r.choice([0, 0, 1]), m_fRotating=r.randrange(2), m_bLockedSound=r.randrange(30), m_bUnlockedSound=r.randrange(30), m_bLockedSentence=r.randrange(11), m_bUnlockedSentence=r.randrange(10), m_sounds=r.choice([0, 1, 14, 21, 25, 30]))
    else: e.set(o, cls, m_lastUsed=r.randrange(2), m_direction=r.choice([1, -1]), m_returnSpeed=r.choice([0.0, 50.0]), m_start=vec(e, 90), m_end=vec(e, 90), m_sounds=r.randrange(28))
    e.stub('SetMovedir'); e.stub('CBaseToggle_AxisDir'); e.stub('UTIL_IsMasterTriggered', chance(e, 0.7))
    for n in ('CBaseToggle_LinearMove', 'CBaseToggle_AngularMove', 'CBaseToggle_KeyValue', 'FireTargets', 'CBaseDelay_SUB_UseTargets', 'PlayLockSounds'): e.stub(n)
    return o
def _b(e): return [button(e)]
def _r(e): return [button(e, 'CRotButton')]
def _m(e): return [button(e, 'CMomentaryRotButton')]
def _bdmg(e):
    o = button(e); w = e.r.random(); a = e.act; pv = e.pev(a)
    if w < 0.2: e.wi(e.edict(a) + 0x7C, 0)
    elif w < 0.4: e.wi(pv + 0x208, 0); e.engine('PEntityOfEntOffset', e.r.choice([0, e.edict(a)]))
    elif w < 0.5: e.wi(e.edict(a) + 0x7C, a)
    return [o, pv, pv, 5.0, 0]
def _buse(e): o = button(e); return [o, e.r.choice([0, e.act]), 0, 3, 0.0]
def _btouch(e): return [button(e), e.act]
def chain(e, names):
    l = [e.ent(e.cl, classname=e.r.choice(names)) for _ in range(4)]
    for x in l:
        if chance(e, 0.2): e.wi(e.edict(x) + 0x7C, 0)
    find_chain(e, [e.edict(x) for x in l])
def _home(e): o = button(e); e.cl = 'CBaseEntity'; chain(e, ['multisource', 'multisource', 'func_door']); return [o]
def _moment(e, o):
    l = [button(e, 'CMomentaryRotButton') for _ in range(3)] + [o]
    for x in l:
        e.set(e.pev(x), 'entvars_t', classname=e.string(e.r.choice(['momentary_rot_button', 'momentary_rot_button', 'func_button'])))
        if chance(e, 0.2): e.wi(e.edict(x) + 0x7C, 0)
    e.r.shuffle(l); find_chain(e, [e.edict(x) for x in l])
def value(e): return e.r.choice([0.0, 1.0, 0.5, -0.3, 1.2])
def _all(e): o = button(e, 'CMomentaryRotButton'); _moment(e, o); return [o, value(e), e.r.randrange(2)]
def _muse2(e): o = button(e, 'CMomentaryRotButton'); _moment(e, o); e.stub('CMomentaryRotButton_UpdateTarget'); return [o, 0, 0, 3, 0.0]
def _ret(e): return [_muse2(e)[0]]
def _val(e): return [button(e, 'CMomentaryRotButton'), value(e)]
def _targ(e): o = button(e, 'CMomentaryRotButton'); e.cl = 'CBaseEntity'; chain(e, ['a']); return [o, value(e)]
def spark(e): client(e, 0.15); o = e.ent('CEnvSpark', origin=vec(e), spawnflags=e.r.choice([0, 32, 64, 96])); e.set(o, 'CEnvSpark', m_flDelay=e.r.choice([0.0, -1.0, 2.0])); e.engine('RandomFloat', [e.r.uniform(0, 0.8), e.r.uniform(0.25, 0.75), e.r.choice([0.0, 1.0, e.r.random(), e.r.random()])]); return [o]
def _suse(e): return spark(e) + [0, 0, 3, 0.0]
def _do(e): o = e.ent(mins=vec(e, 60)); e.set(e.pev(o), 'entvars_t', size=[e.r.uniform(1, 90) for _ in range(3)]); return [e.pev(o), e.pev(o) + e.r.choice([8, 0xDC])]
def targ(e): client(e, 0.15); e.stub('FireTargets'); return [e.ent('CBaseEntity', model=e.string('*2'), spawnflags=e.r.randrange(4), frame=e.r.choice([0.0, 1.0, 1.0]), target=e.r.choice([0, e.string('x')]))]
def _tuse(e): return targ(e) + [3, 0, e.r.randrange(4), 0.0]
N = 'atol: positions in the hundreds that cancel'
CASES = sum((saverest(c) for c in ('CEnvGlobal', 'CMultiSource', 'CBaseButton', 'CMomentaryRotButton', 'CEnvSpark')), []) + [
    case('CMultiSource_ObjectCaps', _g, n=2), case('CBaseButton_ObjectCaps', _b, n=20), case('CEnvGlobal_KeyValue', kv(_g, ['globalstate', 'triggermode', 'initialstate']), n=60), case('CEnvGlobal_Spawn', _g), case('CEnvGlobal_Use', _guse), case('CMultiSource_KeyValue', kv(multi, ['globalstate'] + IGN)), case('CMultiSource_Spawn', multi, n=20),
    case('CMultiSource_Use', _muse), case('CMultiSource_IsTriggered', _mtrig), case('CMultiSource_Register', _mreg), case('CBaseButton_Precache', _b, n=300), case('CBaseButton_KeyValue', kv(_b, ['changetarget', 'locked_sound', 'locked_sentence', 'unlocked_sound', 'unlocked_sentence', 'sounds'])),
    case('CBaseButton_ButtonResponseToTouch', _b), case('CBaseButton_TakeDamage', _bdmg, n=400), case('CBaseButton_Spawn', _b, atol=1e-4, note=N), case('ButtonSound', lambda e: [e.r.randrange(0, 29)]), case('DoSpark', _do), case('CBaseButton_ButtonSpark', _b, n=60), case('CBaseButton_ButtonUse', _buse), case('CBaseButton_ButtonTouch', _btouch, n=300),
    case('CBaseButton_ButtonActivate', _b), case('CBaseButton_TriggerAndWait', _b), case('CBaseButton_ButtonReturn', _b, n=60), case('CBaseButton_ButtonBackHome', _home), case('CRotButton_Spawn', _r, atol=1e-4, note=N), case('CMomentaryRotButton_ObjectCaps', _m, n=20), case('CMomentaryRotButton_Spawn', _m, atol=1e-4, note=N),
    case('CMomentaryRotButton_KeyValue', kv(_m, ['returnspeed', 'sounds']), n=60), case('CMomentaryRotButton_PlaySound', _m, n=20), case('CMomentaryRotButton_Use', _muse2), case('CMomentaryRotButton_UpdateAllButtons', _all), case('CMomentaryRotButton_UpdateSelf', _val), case('CMomentaryRotButton_UpdateTarget', _targ),
    case('CMomentaryRotButton_Off', _m), case('CMomentaryRotButton_Return', _ret), case('CMomentaryRotButton_UpdateSelfReturn', _val), case('CEnvSpark_Spawn', spark), case('CEnvSpark_Precache', spark, n=30), case('CEnvSpark_KeyValue', kv(spark, ['MaxDelay'] + IGN)), case('CEnvSpark_SparkThink', spark, n=100), case('CEnvSpark_SparkStart', _suse, n=20),
    case('CEnvSpark_SparkStop', _suse, n=10), case('CButtonTarget_Spawn', targ, n=40), case('CButtonTarget_Use', _tuse)]
CASES += class_cases('env_global', 'multisource', 'func_button', 'func_rot_button', 'momentary_rot_button', 'env_spark', 'button_target')
