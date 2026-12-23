"""tests of bmodels.cpp up to 15FFFF (agent 3)"""
from c23lib import *
from test_combat_c23 import mon, _fac
size(a143830=9, a1436F0=6, a15EA30=9, a15EB10=9, a15EC40=9, a15ED40=39, a15ED70=9, a15EE40=9, a15EF30=9, a15F4F0=243, a15FA50=22, a15FBE0=9, a15FED0=267, a15FFE0=77)
Z = [0.0] * 3
def dirs(e): m = [0.0] * 3; m[e.r.randrange(3)] = e.r.choice([1.0, -1.0]); return m
def bm(e, cls='CBaseEntity', **kw):
    client(e); e.f(0x552EC8, 0, 0, 0); c = e.r.choice; k = dict(model=e.string('*4'), origin=vec(e), angles=vec(e, 90), movedir=dirs(e), speed=c([0.0, 100.0, -50.0, 33.3]), frame=c([0.0, 1.0]), solid=c([0, 4]), effects=c([0, 0x80, 1]), skin=3, spawnflags=c([0, 1 << e.r.randrange(10), e.r.randrange(1024)]), ltime=5.5, dmg=7.0, absmin=vec(e), avelocity=c([Z, vec(e, 40)]))
    k.update(kw); s = e.ent(cls, **k); e.set(e.pev(s), 'entvars_t', size=vec(e, 90)); return s
def _s(e): return [bm(e)]
def _use(e): return [bm(e), e.ent(), e.ent(), e.r.randrange(4), 1.0]
def _con(e): e.stub('SetMovedir'); return [bm(e)]
def _upd(e): return [bm(e), e.r.choice([0.0, 100.0, -12.34, 3000.0])]
def kvd(e, keys, vals): k = e.alloc(16); e.wi(k, 0, e.cstr(e.r.choice(keys + ['zzz'])), e.cstr(e.r.choice(vals)), 5); return k
def _ikv(e): return [bm(e), kvd(e, ['skin', 'skin', 'delay', 'lip'], ['-3', '4.7'])]
def _clip(e): e.engine('CVarGetFloat', e.r.choice([0.0, 1.0])); return [bm(e)]
def _orig(e): return [e.pev(bm(e)), e.alloc(12)]
def _saves(e): e.stub('CSave_WriteFields', [e.r.choice([0, 1, 1, 1, 1]) for _ in range(6)]); return [bm(e), e.alloc(64)]
def _rest(e): e.stub('CRestore_ReadFields', B(e)); e.stub('CBaseEntity_Restore', B(e)); return [bm(e), e.alloc(64)]
def rot(e, **kw):
    c = e.r.choice; s = bm(e, 'CFuncRotating', message=c([0, 0, 0, e.string(''), e.string('fans/x.wav')]), noise3=e.string('fans/fan1.wav'), **kw); e.set(s, 'CFuncRotating', m_flFanFriction=c([0.0, .5, 1.0, .05]), m_flAttenuation=.8, m_flVolume=c([0.0, .7, 1.0]), m_pitch=99.0, m_sounds=e.r.randrange(7)); e.stub('EMIT_SOUND_DYN'); return s
def _rkv(e): return [rot(e), kvd(e, ['fanfriction', 'Volume', 'spawnorigin', 'sounds'], ['5', '10', '11', '-2', '10 20 30', '0 0 0', '10.0000005'])]
def _rot(e): return [rot(e)]
def _spin(e):   # near the final speed, or somewhere in between, or turning the other way
    m = dirs(e); v = e.r.choice([100.0, 33.3, -50.0]); f = e.r.choice([0.0, .5, 1.0, 1.2, -.02, .02, -.6]); return [rot(e, movedir=m, speed=v, avelocity=[x * v * f for x in m] if B(e, .8) else [e.r.choice([0.0, 5.0, -5.0]) for _ in range(3)])]
def _hurt(e): return [rot(e), mon(e)]
def _ruse(e): return [rot(e), 0, 0, 3, 1.0]
def pen(e): s = bm(e, 'CPendulum'); c = e.r.choice; e.set(s, 'CPendulum', m_distance=c([0.0, 90.0, -45.0]), m_maxSpeed=c([100.0, 33.0]), m_start=vec(e, 90), m_center=vec(e, 90)); return s
def _pen(e): return [pen(e)]
def _pkv(e): return [pen(e), kvd(e, ['distance', 'damp'], ['5', '10.5', 'x'])]
def _puse(e): return [pen(e), 0, 0, 3, 1.0]
W, T, C, I, R, P = 'CFuncWall_', 'CFuncWallToggle_', 'CFuncConveyor_', 'CFuncIllusionary_', 'CFuncRotating_', 'CPendulum_'
CASES = [case(n, _fac(z), n=20) for n, z in (('func_wall', 0x94), ('func_wall_toggle', 0x94), ('func_conveyor', 0x94), ('func_illusionary', 0x94), ('func_monsterclip', 0x94), ('func_rotating', 0xA8), ('func_pendulum', 0xC4))] + [case('VecBModelOrigin', _orig, n=30), case(W + 'Spawn', _s, n=20), case(W + 'Use', _use, n=60),
    case(T + 'Spawn', _s, n=40), case(T + 'TurnOff', _s, n=20), case(T + 'TurnOn', _s, n=20), case(T + 'Use', _use, n=80), case(C + 'Spawn', _con, n=80), case(C + 'UpdateSpeed', _upd, n=40), case(C + 'Use', _use, n=20), case(I + 'KeyValue', _ikv, n=60), case(I + 'Spawn', _s, n=20), case('CFuncMonsterClip_Spawn', _clip, n=20),
    case(R + 'Save', _saves, n=40), case(R + 'Restore', _rest, n=20), case(R + 'KeyValue', _rkv, n=300), case(R + 'Spawn', _rot, n=400), case(R + 'Precache', _rot, n=300), case(R + 'HurtTouch', _hurt, n=60), case(R + 'RampPitchVol', _spin, n=300), case(R + 'SpinUp', _spin, n=600), case(R + 'SpinDown', _spin, n=600), case(R + 'Rotate', _rot, n=5),
    case(R + 'RotatingUse', _ruse, n=100), case(R + 'Blocked', _hurt, n=10), case(P + 'Save', _saves, n=40), case(P + 'Restore', _rest, n=20), case(P + 'KeyValue', _pkv, n=40), case(P + 'Spawn', _pen, n=300), case(P + 'PendulumUse', _puse, n=300), case(P + 'Stop', _pen, n=5)]

# two small ones of mapinfo
def _desc(e): return [rules(e)]
CASES += [case('info_map_parameters', _fac(0xA8), n=20), case('CHalfLifeMultiplay_GetGameDescription', _desc, n=3)]
