"""tests of ggrenade.cpp (agent 3)"""
from c23lib import *
from test_combat_c23 import mon, world, tr, angv, unit, _fac
size(a15C200=9, a15C240=9, a15D370=518, a15E3B0=1335, a15E930=74)
V = 'CGrenade_'
def nade(e, rm=False, **kw):
    client(e, .1); w = world(e); angv(e); c = e.r.choice; o = mon(e, 'CBasePlayer', origin=vec(e)); g = mon(e, 'CGrenade', dmg=c([20.0, 30.0, 26.0, 100.0]), owner=c([0, e.edict(o), e.edict(o), e.edict(o)]), dmgtime=now(e) + c([-1, 0, .3, 1, 2]), flags=c([0, 0x200]), velocity=vec(e, c([5, 30, 60, 400])), model=9, **kw)
    m = e.alloc(0x300); e.wi(m, e.vtable('CBotManager', 12)); e.wi(0x552A8C, m); s = e.alloc(0x60); e.wi(s, e.vtable('CShotStats', 8)); e.wi(0x552B08, s); e.h(0x5425F4, 11); e.h(0x5425F8, 12); e.h(0x5283C8, 13); e.h(0x5283C0, 14)
    r = rules(e, m_flBombRadius=500.0, m_iC4Timer=c([35, 45, 90]), m_bTargetBombed=0, m_bBombDefused=0); e.virtual(r, RULES, 'CheckWinConditions')
    e.set(g, 'CGrenade', m_bJustBlew=0, m_SGSmoke=c([0, 19, 20, 21]), m_angle=c([0, 30, 345, 359]), m_usEvent=77, m_bLightSmoke=B(e), m_bIsC4=B(e, .85), m_fRegisteredSound=B(e, .4), m_bStartDefuse=B(e, .6))
    e.virtual(g, 'CGrenade', 'BounceSound'); e.engine('PointContents', c([-1, -1, -3])); e.f(0x552EC8, 0, 0, 0)
    for n in ('EMIT_SOUND_DYN', 'UTIL_DecalTrace', 'UTIL_ScreenShake', 'CSoundEnt_InsertSound', 'CLIENT_PlaybackEvent', 'RadiusFlash', 'CBaseMonster_RadiusDamage', 'CBaseEntity_Create', 'CBasePlayer_SetProgressBarTime', 'CBotManager_AddGrenade', 'CBotManager_RemoveGrenade', 'UTIL_EmitAmbientSound', 'Broadcast', 'CareerTasks_OnBombDefused'): e.stub(n)
    e.own = o; return g
def _expl(e):
    g = nade(e); t = e.alloc(64); tr(e, [g])(e, t); return [g, t, 0x40]
def _expl3(e): a = _expl(e); e.set(e.pev(a[0]), 'entvars_t', owner=e.edict(e.own)); return a
def _g(e): g = nade(e); tr(e, [g]); return [g]
def _kill(e): g = nade(e); tr(e, [g]); e.stub('CGrenade_Explode'); return [g, 0, 0]
def _det(e): g = nade(e); tr(e, [g]); [e.stub(V + n) for n in ('Explode', 'Explode2', 'Explode3')]; return [g]
def _sgdet(e):
    g = nade(e, classname='grenade'); tr(e, [g]); o = e.rv(e.pev(g) + 8)
    for _ in range(3): e.ent(classname=e.r.choice(['grenade', 'grenade', 'x']), origin=e.r.choice([list(o), [x + e.r.uniform(-200, 200) for x in o]]), dmgtime=now(e) + e.r.choice([-1, 0, 1]))
    if B(e, .2): e.wi(e.edict(e.ents[-1]) + 0x7C, 0)
    e.wi(0x7D6D4C, 0)   # the original leaves garbage in the upper half of the event number it gives to CLIENT_PlaybackEvent
    find(e); return [g]
def _touch(e): g = nade(e); o = e.ent(classname=e.r.choice(['func_breakable', 'func_wall', 'worldspawn']), rendermode=e.r.choice([0, 2])); return [g, e.r.choice([o, o, o, e.own])]
def _tum(e): g = nade(e); e.stub('CBaseAnimating_StudioFrameAdvance', 0.0); return [g]
def _throw(*x):
    def f(e): g = nade(e); e.stub('GetClassPtr_CGrenade', g); e.virtual(g, 'CBaseEntity', 'Spawn'); return [e.pev(e.own), *vec(e), *vec(e, 500), e.r.choice([1.5, .05, 0.1]), *x]
    return f
def _plant(e): g = nade(e); e.stub('GetClassPtr_CGrenade', g); e.set(e.own, 'CBasePlayer', m_pentCurBombTarget=77); (e.wi(e.edict(e.own) + 0x7C, 0) if B(e, .1) else 0); return [e.pev(e.own), *vec(e), *vec(e, 90)]
def ct(e): e.stub('GetClassPtr_CBasePlayer', e.own); e.set(e.pev(e.own), 'entvars_t', netname=e.string('Bob')); e.set(e.own, 'CBasePlayer', m_iTeam=e.r.choice([1, 2, 2, 2]), m_bHasDefuser=B(e), m_bIsDefusing=1); return e.own
def _can(e): g = nade(e); return [g, ct(e)]
def _use(e): g = nade(e); p = ct(e); return [g, p, p, 3, 1.0]
def _c4(e):
    c = e.r.choice; g = nade(e); p = ct(e); t = now(e); e.virtual(p, 'CBasePlayer', 'ResetMaxSpeed'); b = mon(e); e.virtual(b, 'CBaseEntity', 'Use'); e.set(e.pev(p), 'entvars_t', flags=c([0, 0x200, 0x200]), deadflag=c([0, 0, 1])); e.stub('UTIL_GetLocalPlayer', c([0, p, mon(e)]))
    e.set(g, 'CGrenade', m_flNextFreq=t + c([-1, 0, 1]), m_flNextFreqInterval=11.0, m_iCurWave=e.r.randrange(7), m_sBeepName=e.cstr('weapons/c4_beep1.wav'), m_fAttenu=1.0, m_flNextBeep=t + c([-1, 0, 1]), m_flNextBlink=t + c([-1, 0, 1]), m_flC4Blow=t + c([-1, 0, 5, 5, 5, 5, 5]), m_pentCurBombTarget=c([0, e.edict(b), e.edict(b)]),
          m_pBombDefuser=c([0] + [p] * 6), m_flDefuseCountDown=t + c([-1, 0, 1, 1]), m_fNextDefuse=t + c([-1, 0, 1, 1]))
    return [g]
def _save(e): e.stub('CSave_WriteFields', B(e)); e.stub('CBaseToggle_Save', B(e, .8)); return [e.ent('CGrenade'), e.alloc(64)]
def _rest(e): e.stub('CRestore_ReadFields', [B(e, .8), B(e, .8)]); e.stub('CBaseAnimating_Restore', B(e, .8)); return [e.ent('CGrenade'), e.alloc(64)]
CASES = [case('weapon_effectspoint', _fac(0xA8), n=20), case('GetClassPtr_CWeaponEffectsPoint', _fac(0xA8), n=20), case(V + 'Explode', _expl, n=300), case(V + 'Explode2', _expl, n=300), case(V + 'Explode3', _expl3, n=300), case(V + 'Smoke2', _g, n=5), case(V + 'Smoke', _g, n=20), case(V + 'SG_Smoke', _g, n=300), case(V + 'Killed', _kill, n=20),
    case(V + 'Detonate', _det, n=30), case(V + 'Detonate2', _det, n=30), case(V + 'Detonate3', _det, n=30), case(V + 'SG_Detonate', _sgdet), case(V + 'BounceTouch', _touch, n=600), case(V + 'BounceSound', _g, n=60), case(V + 'TumbleThink', _tum, n=300), case(V + 'SG_TumbleThink', _tum, n=300), case(V + 'Spawn', _g, n=10),
    case(V + 'ShootTimed2', _throw(2, 77), n=60), case(V + 'ShootTimed', _throw(), n=60), case(V + 'ShootSmokeGrenade', _throw(77), n=60), case(V + 'CanBeUsedBy', _can, n=40), case(V + 'Use', _use), case(V + 'ShootSatchelCharge', _plant, n=100), case(V + 'C4Think', _c4, n=2000), case(V + 'Save', _save, n=20), case(V + 'Restore', _rest, n=40)]
CASES += [case('grenade', _fac(0x1E8), n=20)]
