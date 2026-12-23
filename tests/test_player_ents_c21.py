from test_player_aim_c21 import *
from c22lib import *
def _gait(e):
    p = e.player(origin=vec(e, 50), angles=vec(e, e.r.choice([180, 400])), framerate=1.0, gaitsequence=e.r.randrange(0, 3), velocity=vec(e)); dt = e.r.choice([0.0, 0.01, 0.1, 0.25, 0.5, 1.5, -1.0]); e.f(e.globals + 4, dt); o = [e.rf(e.pev(p) + 8 + 4 * i) for i in range(3)]; k = e.r.choice([[0, 0, 0], [0, 0, 40], [1, 0, 0], [0, 1, 0], None, None, None])
    if k is None: k = vec(e, 30)
    e.set(p, 'CBasePlayer', m_prevgaitorigin=[a - b for a, b in zip(o, k)], m_flGaityaw=e.r.uniform(-300, 300), m_flGaitMovement=5.0, m_flGaitframe=e.r.uniform(-60, 60))
    m = e.alloc(0x1000); e.wi(m + 0xA8, 0x200)
    for i in range(3): d = m + 0x200 + 0xB0 * i; e.f(d + 0x20, 30.0); e.wi(d + 0x38, e.r.choice([1, 20, 31])); e.f(d + 0x4C, e.r.choice([0.0, 100.0, -1.0]))
    e.engine('GetModelPtr', e.r.choice([0] + [m] * 6)); return [p]
def _blend(e): b = e.alloc(4); f = e.alloc(4); e.f(f, e.r.choice([15.0, -15.0, 14.9, 5.0, -5.0, e.r.uniform(-90, 90)])); return [b, f]
def _copy(e): p = e.player(origin=vec(e), angles=vec(e, 90), sequence=e.r.randrange(200), body=2); e.set(e.pev(p), 'entvars_t', animtime=T(e) + 0.33); e.engine('InfoKeyValue', ret=lambda a: e.late('m', 'gign')); return [p]
def _prefs(e): p = e.player(); e.engine('InfoKeyValue', ret=lambda a: e.cstr(e.rs.choice(['', '0', '1', '2']))); return [p, e.cstr('x')]
def _arm(e): p = e.player(); e.set(p, 'CBasePlayer', m_iKevlar=e.r.randrange(0, 3)); return [p, e.r.randrange(-1, 9)]
def _flinch(e): return [e.player(flags=e.r.choice([8, 8, 8, 8, 0x4008])), e.r.randrange(0, 8), e.r.randrange(0, 34)]
def _kv(e, cls, keys):
    o = e.ent(cls); k = e.alloc(16); key = e.r.choice(keys + ['nokey']); v = e.r.choice(['1.5', '3', '-2']); e.wu(k, 0, e.cstr(key), e.cstr(v), 5); e.stub('CBaseToggle_KeyValue'); return [o, k]
def _hev(e): clientside(e); m = e.alloc(16); e.engine('GetModelPtr', m); e.stub('LookupSequence', e.r.choice([-1, 5, 5])); o = e.ent('CDeadHEV', vt=e.vtable('CDeadHEV', 90)); e.set(o, 'CDeadHEV', m_iPose=e.r.randrange(0, 4)); e.virtual(o, 'CBaseMonster', 'MonsterInitDead'); return [o]
def _strip(e): w = world(e); g = rules(e); e.virtual(g, 'CHalfLifeMultiplay', 'IsDeathmatch', B(e, 0.4)); o = e.ent(); p = e.player(); e.virtual(p, 'CBaseEntity', 'IsPlayer', B(e)); e.engine('PEntityOfEntIndex', e.r.choice([0, e.edict(p), e.edict(p)])); e.stub('CBasePlayer_RemoveAllItems'); return [o, e.r.choice([0, p, p]), 0, 3, 1.0]
def _sr(name):
    def f(e): o = e.ent('CRevertSaved'); s = e.alloc(0x100); e.stub('CSave_WriteFields', [B(e, 0.8), B(e, 0.8), 1]); e.stub('CRestore_ReadFields', 1); e.stub('CBaseEntity_Restore', B(e)); return [o, s]
    return f
def _rev(e, use=False):
    o = e.ent('CRevertSaved', message=e.string('hi'), renderamt=e.r.uniform(0, 255), rendercolor=vec(e, 200), dmg_take=2.0, dmg_save=3.0); e.set(o, 'CRevertSaved', m_messageTime=e.r.choice([1.0, 2.0]), m_loadTime=e.r.choice([1.0, 2.0, 3.0])); e.f(e.globals + 0x14, float(B(e))); e.stub('UTIL_ScreenFadeAll'); e.stub('UTIL_ShowMessageAll'); return [o, 0, 0, 3, 1.0] if use else [o]
def _int(e): clientside(e); w = world(e); e.f(0x552EC8, 1, 2, 3); find_by_class(e); o = e.ent(origin=vec(e), target=e.string('tg'));  t = e.ent(origin=vec(e), targetname=e.string(e.r.choice(['tg', 'tg', 'no']))); return [o]
CASES = [case('CBasePlayer_StudioEstimateGait', _gait, n=600), case('CBasePlayer_StudioPlayerBlend', _blend), case('CBasePlayer_CalculateYawBlend', _gait, n=600), case('CBasePlayer_StudioProcessGait', _gait, n=600), case('SendClientCorpse', _copy), case('CBasePlayer_SetPrefsFromUserinfo', _prefs), case('CBasePlayer_IsArmored', _arm), case('CBasePlayer_ShouldDoLargeFlinch', _flinch, n=300),
    case('CDeadHEV_KeyValue', lambda e: _kv(e, 'CDeadHEV', ['pose'])), case('CDeadHEV_Spawn', _hev), case('CStripWeapons_Use', _strip), case('CRevertSaved_Save', _sr(0)), case('CRevertSaved_Restore', _sr(1)), case('CRevertSaved_KeyValue', lambda e: _kv(e, 'CRevertSaved', ['duration', 'holdtime', 'messagetime', 'loadtime'])),
    case('CRevertSaved_Use', lambda e: _rev(e, True)), case('CRevertSaved_MessageThink', _rev), case('CRevertSaved_LoadThink', _rev), case('CInfoIntermission_Spawn', _int), case('CInfoIntermission_Think', _int)]
CASES += class_cases('GetClassPtr_CBasePlayer', 'player', 'GetClassPtr_CDeadHEV', 'monster_hevsuit_dead', 'GetClassPtr_CStripWeapons', 'player_weaponstrip', 'GetClassPtr_CRevertSaved', 'player_loadsaved', 'GetClassPtr_CInfoIntermission', 'info_intermission', 'GetClassPtr_CBaseEntity', 'GetClassPtr_CGrenade', 'GetClassPtr_CSprayCan')
