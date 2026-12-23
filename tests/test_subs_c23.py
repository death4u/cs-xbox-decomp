"""tests of game.cpp, career_tasks.cpp, hint messages and subs.cpp (agent 3)"""
from c23lib import *
import c2lib
def _s0(e, cls='CBaseToggle', **kw): return e.ent(cls, targetname=e.string('me'), **kw)
def _pk(e, keys):
    k = e.alloc(16); e.wi(k, e.cstr('class'), e.cstr(e.r.choice(keys + ['other'])), e.cstr(e.r.choice(['12.5', '-3', 'abc', '0'])), e.r.choice([0, 7])); return k
def conp(e):   # also compares the %s argument
    m = e.alloc(64)
    def f(e, a):
        if b'%s' in e.cs(a[0]): e.u.mem_write(m, e.cs(e.ru(e.u.reg_read(UC_X86_REG_ESP) + 8))[:63] + b'\0')
    e.stub('Con_Printf', fn=f); e.w(m, b'?')
def _dll(e): e.stub('Bot_RegisterCvars'); e.engine('CVarGetPointer', lambda a: 0x1000 + sum(e.cs(a[0]))); return []
def _mgr(e, p=.9): m = e.alloc(64); e.wi(0x552A78, m if B(e, p) else 0); return m
def _info(e):
    names = [e.r.choice(['de_dust', 'tour1', 'cs_italy']) for _ in range(2)]; i = [e.alloc(64), e.alloc(64)]
    for a, n in zip(i, names): e.w(a + 0xC, n.encode() + b'\0')
    r = [e.r.choice([0, i[0], i[0]]), e.r.choice([0, i[1], i[1]])]
    if B(e, .1): e.wi(G_GLOBALS, 0)
    else: e.wi(e.globals + 4 * 17, 0); e.set(e.globals, 'globalvars_t', mapname=e.string('cs_italy'))
    e.stub('CCareerTaskManager_FindMap', r)
def _tsk(e, **kw):
    t = e.alloc(0x24); e.randomize(t, 0x24); e.wi(t, 0x3510D4); e.wi(t + 4, 0); e.w(t + 0xC, e.r.choice([b'de_dust\0', b'any\0', b'tour1\0', b'cs_italy\0'])); e.set(t, 'CCareerTask', **kw); return t
M = ['de_dust', 'cs_italy', 'de_aztec']
def _isfor(e): _mgr(e); _info(e); return [e.cstr(e.r.choice(M)), _tsk(e)]
def _reset(e): return [_tsk(e, m_bComplete=B(e), m_bJustCompleted=B(e))]
def _ctor(e): t = e.alloc(0x24); e.randomize(t, 0x24); return [t, e.cstr('defuse'), e.cstr('de_dust'), e.r.randrange(9)]
def _onev(e): _mgr(e); e.stub('CCareerTask_IsForMap', B(e, .85)); return [_tsk(e, m_event=e.r.randrange(3), m_bComplete=B(e, .2)), e.cstr('de_dust'), e.r.randrange(3)]
def _onrnd(e): _mgr(e); e.stub('CCareerTask_IsForMap', B(e, .9)); return [_tsk(e, m_iKills=e.r.randrange(4), m_iKillsNeeded=e.r.randrange(4), m_bDied=B(e, .3), m_bComplete=B(e, .2)), e.cstr('de_dust'), e.r.randrange(17)]
TN = ['defuse', 'rescue', 'killall', 'killandlive', 'kill3andlive', 'killknife', 'killgrenade', 'killpistol', 'killsubmachinegun', 'killrifle', 'killsniper', 'killblind']
def _args(e, *a): e.wi(0x4253E8, len(a)); e.wi(0x4251A8, *[e.cstr(x) for x in a])
def _addt(e):
    _mgr(e); conp(e); e.stub('CCareerTaskManager_AddTask'); m = e.alloc(0x24); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], a_or0(e, m)); a = ['addtask', 'de_dust', e.r.choice(TN + ['none', 'KillAll'])]
    _args(e, *(a if B(e, .95) else a[:2])); return []
def a_or0(e, a): return a if e.rs.random() < .9 else 0
def _sett(e): _mgr(e); conp(e); e.stub('CCareerTaskManager_SetTaskCompleteness'); e.stub('Q_atoi', e.r.choice([0, 1, 5, -1])); a = ['settask', 'de_dust', 'defuse', '1']; _args(e, *(a if B(e, .9) else a[:3])); return []
def _fire(e): _mgr(e, .8); e.stub('CCareerTaskManager_HandleEvent'); return []
W = 'knife grenade hegrenade usp glock18 deagle p228 elite fiveseven mp5navy tmp p90 mac10 ump45 galil famas ak47 m4a1 sg552 aug awp g3sg1 sg550 scout m3 m249'.split()
def _kill(e): _fire(e); return [B(e, .95), B(e), e.cstr(e.r.choice(W))]
def _hint(e):
    q = e.alloc(0x40); h = e.r.randrange(8); e.wi(q, e.r.randrange(4), h, 0); e.f(q + 0xC, now(e) + e.r.choice([-1, -1, -1, 0, 1])); e.wi(q + 0x10, *[e.r.choice([0, e.cstr('#Hint'), e.cstr('x' * e.r.choice([498, 499, 500, 501, 700]))]) for _ in range(8)]); return [q, e.player()]
def _self(e): return [_s0(e, solid=3, health=e.r.choice([0.0, 5.0, -5.0]))]
def _dmkv(e): return [_s0(e), _pk(e, ['master', 'master'])]
def _trig(e): e.stub('UTIL_IsMasterTriggered', B(e)); return [_s0(e, netname=e.r.choice([0, e.string('ms')])), e.ent()]
def _glob(e):
    s = _s0(e, flags=e.r.choice([0, 0x10000, 0x10000, 8]), globalname=e.r.choice([0, e.string('g')]), health=e.r.choice([0.0, 5.0, -5.0])); n = e.r.randrange(5); a = e.alloc(16 + 4 * n); e.wi(0x5425EC, n); e.wi(0x5425F0, a)
    e.wi(a, *[e.r.choice([0, e.pev(s), e.pev(s), 77]) for _ in range(n)]) if n else 0
    g = e.alloc(0x80); e.stub('CGlobalState_Find', e.r.choice([0, g, g])); return [s]
def _saves(e): e.stub('CSave_WriteFields', [e.r.choice([0, 1, 1, 1, 1]) for _ in range(6)]); return [_s0(e), e.alloc(64)]
def _rest(e): e.stub('CRestore_ReadFields', B(e)); e.stub('CBaseEntity_Restore', B(e)); e.stub('CBaseAnimating_Restore', B(e)); return [_s0(e), e.alloc(64)]
def _dkv(e): return [_s0(e), _pk(e, ['delay', 'killtarget'])]
def _tkv(e): return [_s0(e), _pk(e, ['lip', 'wait', 'master', 'distance', 'delay'])]
def _tg(e, n=4):
    for i in range(n):
        o = e.ent(targetname=e.string(e.r.choice(['a', 'b'])), flags=e.r.choice([0, 0, 8, 0x40000000]), classname='thing'); e.virtual(o, 'CBaseEntity', 'IsPlayer', B(e))
        if B(e, .15): e.wi(e.edict(o) + 0x7C, 0)
    find(e)
def _ut(e): e.stub('FireTargets'); return [_s0(e, target=e.r.choice([0, e.string('a')])), e.ent(), e.r.randrange(4), 1.5]
def _ft(e): _tg(e); return [e.r.choice([0] + [e.cstr('a')] * 9), e.ent(), e.ent(), e.r.randrange(4), 2.5]
def _dut(e):
    _tg(e); s = _s0(e, target=e.r.choice([0, e.string('a')])); e.set(s, 'CBaseDelay', m_flDelay=e.r.choice([0.0, 0.0, 2.5]), m_iszKillTarget=e.r.choice([0, e.string('b')])); a = e.ent(); e.virtual(a, 'CBaseEntity', 'IsPlayer', B(e))
    t = e.ent('CBaseDelay'); e.stub('GetClassPtr_CBaseDelay', t); e.stub('FireTargets'); return [s, e.r.choice([0, a, a]), e.r.randrange(4), 1.5]
def _ang(e, a, f):
    for i, k in enumerate((1, 2, 3)):
        if a[k]: e.f(a[k], *[e.rs.uniform(-1, 1) for _ in range(3)])
def _movedir(e):
    client(e); e.wi(0x552B94, e.alloc(0x100)); e.wi(0x543148, e.fn('AngleVectors', 'v', 'pppp', cb=lambda e, a: _ang(e, a, 0))); s = _s0(e, angles=e.r.choice([[0.0, -1.0, 0.0], [0.0, -2.0, 0.0], [0.0, 90.0, 0.0], [0.0, -1.0, 5.0], [3.0, -2.0, 0.0]])); return [e.pev(s)]
def _dt(e): e.stub('CBaseDelay_SUB_UseTargets'); p = e.ent(); return [_s0(e, owner=e.r.choice([0, e.edict(p)]), button=2)]
def _mv(fld):
    def f(e):
        o = vec(e); s = _s0(e, ltime=e.r.uniform(0, 90), **{fld: o}); d = list(o)
        for i in range(3):
            if B(e): d[i] = o[i] + e.r.uniform(-99, 99)
        e.stub('CBaseToggle_LinearMoveDone'); e.stub('CBaseToggle_AngularMoveDone'); return [s, *d, e.r.choice([100.0, 7.3, 320.0])]
    return f
def _done(e): s = _s0(e); e.set(s, 'CBaseToggle', m_vecFinalDest=vec(e), m_vecFinalAngle=vec(e), m_pfnCallWhenMoveDone=e.r.choice([0, e.fn('done', conv='t')])); return [s]
def _axis(e): return [e.pev(_s0(e, spawnflags=e.r.choice([0, 0x40, 0x80, 0xC0, 1])))]
def _gcp(e):
    s = _s0(e); m = e.alloc(0x100); e.engine('PvAllocEntPrivateData', m); e.engine('CreateEntity', e.edict(s))
    if B(e): e.wi(e.edict(s) + 0x7C, 0)
    return [e.r.choice([0, e.pev(s)])]
T = 'CBaseToggle_'; D = 'CBaseDelay_'
CASES = [case('GameDLLInit', _dll, n=3), case('CCareerTask_Reset', _reset, n=8), case('CCareerTask_IsForMap', _isfor), case('CEventTask_CEventTask', _ctor, n=20), case('CEventTask_OnEvent', _onev), case('CRoundTask_CRoundTask', _ctor, n=20), case('CRoundTask_OnEvent', _onrnd),
    case('AddTask_f', _addt), case('SetTask_f', _sett, n=50), case('CareerTasks_OnBombDefused', _fire, n=12), case('CareerTasks_OnHostageRescued', _fire, n=12), case('GameEvents_OnCTsWin', _fire, n=12), case('CareerTasks_HandleEnemyKill', _kill, n=300),
    case('CHintMessageQueue_Update', _hint), case('CPointEntity_Spawn', _self, n=5), case('CNullEntity_Spawn', _self, n=5), case('CBaseDMStart_KeyValue', _dmkv, n=30), case('CBaseDMStart_IsTriggered', _trig, n=20),
    case('CBaseEntity_UpdateOnRemove', _glob), case('CBaseEntity_SUB_Remove', _glob), case(D + 'Save', _saves, n=60), case(D + 'Restore', _rest, n=30), case(D + 'KeyValue', _dkv, n=60), case('CBaseEntity_SUB_UseTargets', _ut, n=20),
    case('FireTargets', _ft), case(D + 'SUB_UseTargets', _dut, n=400), case('SetMovedir', _movedir), case(D + 'DelayThink', _dt, n=20), case(T + 'Save', _saves, n=60), case(T + 'Restore', _rest, n=30), case(T + 'KeyValue', _tkv, n=100),
    case(T + 'LinearMove', _mv('origin')), case(T + 'LinearMoveDone', _done, n=30), case(T + 'AngularMove', _mv('angles')), case(T + 'AngularMoveDone', _done, n=30), case(T + 'AxisDir', _axis, n=30),
    case('GetClassPtr_CNullEntity', _gcp, n=30), case('GetClassPtr_CBaseDMStart', _gcp, n=30), case('GetClassPtr_CBaseDelay', _gcp, n=30), case('ObjectCaps_DontSave', _self, n=3)]
