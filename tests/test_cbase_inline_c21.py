from c21lib import *
V3 = lambda e: e.r.choice([[0.0, 0.0, 0.0], [0.0, 0.0, 2.0], [0.0, 5.0, 0.0], vec(e), vec(e), vec(e)])
def V(e): a = e.alloc(12); e.f(a, *V3(e)); return a
def ents(e):
    clientside(e, 0); return e.ent(origin=vec(e), velocity=V3(e), solid=e.r.randrange(0, 5), movetype=e.r.choice([0, 5, 13]), takedamage=float(B(e)),
        targetname=e.string(e.r.choice(['', 'abc', 'abd'])), absmin=vec(e), absmax=vec(e), deadflag=e.r.randrange(0, 4), health=e.r.choice([0.0, -1.0, 5.0]), flags=e.r.choice([8, 8 | 1 << 26]), view_ofs=vec(e, 60))
def self1(e): return [ents(e)]
def _cb(slot, args, k):
    def f(e):
        o = ents(e)
        if B(e, 0.8): e.wu(o + slot, e.fn('cb', 'v', args, 't'))
        return [o] + k(e)
    return f
def _pent(e): return [e.r.choice([0, 0, e.edict(e.ent())])]
def _eoff(e): a = ents(e); ents(e); return [e.r.choice([0, 16, 32, 48])]
def _nullent(e): world(e); o = e.ent(); return [e.r.choice([0, e.edict(e.ents[0]), e.edict(o)])]
def _streq(e): S = ['', 'a', 'ab', 'abc', 'abd', 'b']; return [e.cstr(e.r.choice(S)), e.cstr(e.r.choice(S))]
def _class(e): S = ['', 'player', 'playex', 'b']; o = e.ent(classname=e.r.choice(S)); return [e.pev(o), e.cstr(e.r.choice(S))]
def _emit(e): e.stub('EMIT_SOUND_DYN'); return [e.edict(e.ent()), e.r.randrange(0, 5), e.cstr('a.wav'), e.r.random(), 0.8]
def _refl(e): o = ents(e); e.virtual(o, 'CBaseEntity', 'IsBSPModel', B(e)); return [o]
def _inst(e):
    world(e); o = e.r.choice([0, 0, ents(e)])
    if B(e, 0.3): e.engine('PEntityOfEntOffset', 0)
    return [o and e.edict(o)]
def _instv(e): o = _inst(e)[0]; q = e.ents[-1]; e.wu(e.pev(q) + 0x208, o); return [e.pev(q)]
def center(e, a): e.w(a[1], struct.pack('<3f', *[e.rs.uniform(-100, 100) for _ in range(3)])) if not STK0 <= a[1] < STK1 else e.u.mem_write(a[1], struct.pack('<3f', *[e.rs.uniform(-100, 100) for _ in range(3)]))
def _body(e): o = ents(e); e.virtual(o, 'CBaseEntity', 'Center', lambda a: a[1], center); return [o, e.alloc(12), V(e)]
def _toggle(e): o = ents(e); e.set(o, 'CBaseMonster', m_toggle_state=e.r.randrange(0, 4), m_bloodColor=e.r.randrange(0, 256)); return [o]
def _c4(e): o = e.ent('CGrenade'); e.set(o, 'CGrenade', m_bIsC4=B(e), m_bStartDefuse=B(e)); return [o]
def _round(e):
    g = e.gamerules(); t = e.rf(e.globals); e.set(g, 'CHalfLifeMultiplay', m_iRoundTimeSecs=e.r.randrange(0, 300), m_fRoundStartTime=t - e.r.uniform(0, 300), m_bRoundTimerStopped=B(e, 0.3)); return [g]
def _botpend(e): o = e.player('CCSBot'); e.set(o, 'CCSBot', m_blindUntilTime=e.rf(e.globals) + e.r.choice([-1.0, 0.0, 1.0])); return [o]
CASES = [case('Vector_Divide', lambda e: [V(e), e.alloc(12), e.r.uniform(0.1, 9)]), case('Vector_Length', lambda e: [V(e)]),
    case('Vector_Normalize', lambda e: [V(e), e.alloc(12)]), case('VARS_EntOffset', _eoff), case('FNullEnt', _nullent), case('FStrEq_', _streq),
    case('FClassnameIs', _class), case('EMIT_SOUND', _emit), case('CBaseEntity_KeyValue', lambda e: [ents(e), (lambda a: (e.wi(a + 12, 7), a)[1])(e.alloc(16))]),
    case('CBaseEntity_GiveAmmo', lambda e: [ents(e), 5, e.cstr('x'), 90]), case('CBaseEntity_IsMoving', self1), case('CBaseEntity_IsBSPModel', self1),
    case('CBaseEntity_ReflectGauss', _refl), case('CBaseEntity_HasTarget', lambda e: [ents(e), e.string(e.r.choice(['', 'abc', 'abd']))]),
    case('CBaseEntity_TeamID', self1), case('CBaseEntity_GetUseMinDot', self1), case('CBaseEntity_GetDelay', self1),
    case('CBaseEntity_Think', _cb(0x10, '', lambda e: [])), case('CBaseEntity_Touch', _cb(0x14, 'p', lambda e: [ents(e)])),
    case('CBaseEntity_Use', _cb(0x18, 'ppif', lambda e: [ents(e), ents(e), e.r.randrange(4), e.r.random()])),
    case('CBaseEntity_Blocked', _cb(0x1C, 'p', lambda e: [ents(e)])), case('SetKillMe', lambda e: [e.pev(ents(e))]),
    case('CBaseEntity_InstanceEdict', _inst), case('CBaseEntity_InstanceVars', _instv), case('CBaseEntity_Center', lambda e: [ents(e), e.alloc(12)]),
    case('CBaseEntity_BodyTarget', _body), case('CBaseEntity_Illumination', self1), case('CBaseToggle_GetToggleState', _toggle),
    case('CBaseMonster_IsAlive', self1), case('CBaseMonster_BloodColor', _toggle), case('CGrenade_ObjectCaps', _c4),
    case('CBasePlayer_BodyTarget', _body), case('CBasePlayer_StartSneaking', self1), case('CBasePlayer_StopSneaking', self1),
    case('CBaseEntity_IsAlive', self1), case('CBasePlayer_IsPlayer', self1), case('CHalfLifeMultiplay_GetRoundRemainingTime', _round),
    case('CCSBot_IsBlind', _botpend)]
