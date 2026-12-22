from c22lib import *
sizes(F12BBF0=268, F12C960=258, F12CA70=107, F12CB30=937, F12CFF0=218)
def beam(e, cls='CBeam', **kw):
    e.net = [e.ent(classname=e.r.choice(['info_target', 'info_landmark', 'path_corner', 'func_wall', 'func_wall']), origin=vec(e), modelindex=e.r.choice([0, 5, 6]), targetname=1) for _ in range(3)]
    d = dict(origin=vec(e), angles=vec(e), rendermode=e.r.choice([0, 1, 2, 3, 0x41, 0x82]), sequence=e.r.randrange(1, 4) | e.r.choice([0, 0x3000]), skin=e.r.randrange(0, 4) | e.r.choice([0, 0x1000]), spawnflags=e.r.randrange(0x200), renderamt=e.r.uniform(0, 255), rendercolor=[e.r.uniform(0, 255) for _ in range(3)], framerate=e.r.uniform(0, 20))
    d.update(kw); o = e.ent(cls, **d); e.stub('UTIL_Sparks'); client(e, 0.2); return o
def twovec(e): a = e.alloc(24); e.f(a, *vec(e), *vec(e)); return [a, a + 12]
def _plain(e): return [beam(e)]
def _caps(e): return [beam(e, spawnflags=e.r.choice([0, 0x8000, 0x7FFF, 0xFFFF]))]
def _center(e): return [beam(e), e.alloc(12)]
def _trans(e): return [beam(e)] + [e.r.randrange(256) for _ in range(6)]
def _dmg(e):
    o = beam(e, dmg=e.r.uniform(1, 90), dmgtime=e.r.uniform(0, 100)); e.stub('ApplyMultiDamage'); e.stub('UTIL_DecalTrace')
    if chance(e): e.stub('CBeam_RelinkBeam')
    for h in e.net: e.virtual(h, 'CBaseEntity', 'IsBSPModel', chance(e, 0.7))
    if chance(e, 0.1): e.wi(e.edict(e.net[0]) + 0x7C, 0)
    t = e.alloc(0x38); e.f(t + 16, e.r.choice([0.0, 0.5, 1.0, 0.9]), *vec(e)); e.wi(t + 0x30, e.r.choice([0] + [e.edict(h) for h in e.net] * 2)); return [o, t]
def _dmgi(e): return _dmg(e) + [e.r.uniform(1, 50)]
def _prec(e): o = beam(e); e.set(e.pev(o), 'entvars_t', owner=e.r.choice([0, e.edict(e.net[1])]), aiment=e.r.choice([0, e.edict(e.net[2])])); return [o]
def _setent(e): return [beam(e), e.r.choice([0, 1, 2, 3, 0x1002])]
def _init(e): return [beam(e), e.cstr('sprites/laser.spr'), e.r.randrange(200)]
def _points(e): return [beam(e)] + twovec(e)
def named(e, p=0.8):
    """FindEntityByString: the entities with a name, in turn"""
    l = [e.edict(x) for x in e.net if chance(e, p)]
    def f(a):
        i = l.index(a[0]) + 1 if a[0] in l else 0
        return l[i] if i < len(l) else 0
    e.engine('FindEntityByString', f)
def _rand(e): beam(e); named(e); return [e.cstr('foo')]
def light(e, **kw):
    o = beam(e, 'CLightning', dmg=e.r.choice([0.0, -1.0, 10.0]), dmgtime=3.0, targetname=e.r.randrange(2), **kw)
    e.set(o, 'CLightning', m_active=e.r.randrange(2), m_iszStartEntity=e.r.choice([0, e.string('a'), e.string('a')]), m_iszEndEntity=e.r.choice([0, e.string('b'), e.string('b')]), m_life=e.r.choice([0.0, 0.5, 2.0]), m_boltWidth=e.r.randrange(99), m_noiseAmplitude=e.r.randrange(99), m_speed=e.r.randrange(99), m_restrike=e.r.uniform(0, 3), m_spriteTexture=e.r.randrange(99), m_iszSpriteName=e.r.choice([0, e.string('sprites/x.spr')]), m_frameStart=e.r.randrange(5), m_radius=e.r.uniform(100, 900))
    named(e); e.stub('ApplyMultiDamage'); e.stub('UTIL_DecalTrace'); return o
def _l(e): return [light(e)]
def _luse(e): return toggle(e, light(e), 'CLightning')
def _lkv(e): return [light(e), keyvalue(e, ['LightningStart', 'LightningEnd', 'life', 'BoltWidth', 'NoiseAmplitude', 'TextureScroll', 'StrikeTime', 'texture', 'framestart', 'Radius', 'damage'])]
def _ispoint(e): beam(e); return [e.net[0]]
def _strike(e):
    o = light(e); trace(e, e.net); e.stub('CLightning_RandomArea'); e.stub('CLightning_RandomPoint')
    if chance(e, 0.8): e.set(o, 'CLightning', m_iszEndEntity=e.string('b'))
    if chance(e, 0.85):
        l = [e.edict(x) for x in e.net]; k = e.r.randrange(3)
        e.engine('FindEntityByString', lambda a: 0 if a[0] else l[0] if e.cs(a[2]) == b'a' else l[k])
    return [o]
def _dthink(e): o = light(e); trace(e, e.net); return [o]
def _zap(e): return [light(e)] + twovec(e)
def _area(e): o = light(e); trace(e, frac=(0.5, 0.9, 1.0), s=e.r.choice([1000, 1000, 40])); return [o]
def _point(e): a = e.alloc(12); e.f(a, *vec(e, 500)); return _area(e) + [a]
def _vars(e):
    o = light(e); l = [e.edict(x) for x in e.net] + [0]; i, j = e.r.randrange(4), e.r.randrange(4)
    e.engine('FindEntityByString', lambda a: l[i] if e.cs(a[2]) == b'a' else l[j]); e.engine('PEntityOfEntOffset', l[0]); return [o]
def _varsok(e):
    a = _vars(e); l = [e.edict(x) for x in e.net]; i, j = e.r.randrange(3), e.r.randrange(3)
    e.engine('FindEntityByString', lambda a: l[i] if e.cs(a[2]) == b'a' else l[j]); return a
def bub(e):
    o = e.ent('CBubbling', model=e.string('*3'), speed=e.r.choice([0.0, 5.0, 300.0, -700.0, -3.0]), spawnflags=e.r.randrange(2), absmin=vec(e))
    e.set(e.pev(o), 'entvars_t', size=[e.r.uniform(1, 90) for _ in range(3)]); e.set(o, 'CBubbling', m_state=e.r.randrange(2), m_density=e.r.randrange(99), m_frequency=e.r.choice([1, 7, 19, 20, 30]), m_bubbleModel=e.r.randrange(100000)); client(e); return o
def _b(e): return [bub(e)]
def _buse(e): return toggle(e, bub(e), 'CBubbling')
def _bkv(e): return [bub(e), keyvalue(e, ['density', 'frequency', 'current'])]
CASES = saverest('CBubbling') + saverest('CLightning') + [
    case('CBubbling_Spawn', _b), case('CBubbling_Precache', _b, n=20), case('CBubbling_Use', _buse, n=60), case('CBubbling_KeyValue', _bkv, n=60), case('CBubbling_FizzThink', _b, n=60),
    case('CBeam_ObjectCaps', _caps, n=20), case('CBeam_Center', _center), case('CBaseEntity_SetTransparency', _trans, n=20), case('CBeam_BeamDamageInstant', _dmgi, n=60), case('CBeam_BeamDamage', _dmg),
    case('CBeam_Spawn', _plain, n=10), case('CBeam_Precache', _prec, n=60), case('CBeam_SetStartEntity', _setent, n=40), case('CBeam_SetEndEntity', _setent, n=40), case('CBeam_GetEndPos', _plain, n=60),
    case('CBeam_BeamInit', _init, n=20), case('CBeam_PointsInit', _points, n=60), case('CBeam_RelinkBeam', _plain), case('RandomTargetname', _rand, n=80), case('CBeam_DoSparks', _points, n=40),
    case('CLightning_Spawn', _l), case('CLightning_Precache', _l, n=30), case('CLightning_Activate', _varsok, n=60), case('CLightning_KeyValue', _lkv), case('CLightning_ToggleUse', _luse), case('CLightning_StrikeUse', _luse),
    case('IsPointEntity', _ispoint, n=60), case('CLightning_StrikeThink', _strike), case('CLightning_DamageThink', _dthink), case('CLightning_Zap', _zap, n=40), case('CLightning_RandomArea', _area, n=100), case('CLightning_RandomPoint', _point, n=100),
    case('CLightning_BeamUpdateVars', _varsok)]
