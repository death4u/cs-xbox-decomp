from hud24lib import *
from test_materials_c24 import mats
import c2lib as _c
_c.fsize(0); ENV = 0x57EEF0; P = 'CBaseParticle'; T0 = 100.0
def env(e, t=T0):
    """g_Environment with plausible contents, the client engine, the particle manager"""
    cl24(e, t); pman(e); blkv(e); f = e.f; e.wi(ENV, e.r.randrange(3)); e.b(ENV + 4, B(e), B(e)); f(ENV + 8, *vec(e)); f(ENV + 0x14, t + c_(e, -1, 0, 1)); f(ENV + 0x18, *vec(e)); f(ENV + 0x24, t + c_(e, -1, 0, 1)); f(ENV + 0x28, *vec(e, 1))
    sp = []
    for i in range(6): s = e.alloc(0x60); e.wi(s + 0x48, c_(e, 1, 5, 20)); sp.append(s)
    e.wi(ENV + 0x34, *[s if B(e, .9) else 0 for s in sp]); e.sp = sp[0]; clset(e, 'GetSpritePointer', lambda a: sp[0] + 0 if B2(e, .95) else 0); clset(e, 'SPR_Load', 7)
    f(ENV + 0x4C, *c_(e, vec(e, 80), [0.0, 0.0, 0.0], [30.0, -20.0, 0.0])); f(ENV + 0x58, t + c_(e, -1, 0, 1)); f(ENV + 0x5C, *vec(e, 80), 50.0, float(e.r.randrange(360)), t - c_(e, .01, .1, 9.0)); f(ENV + 0x74, -80.0, 80.0, -80.0, 80.0, 15.0, 30.0); f(ENV + 0x18C, c_(e, 300.0, 500.0), 10.0, 20.0); e.wi(ENV + 0x198, c_(e, 0, 1, 7)); return ENV
B2 = lambda e, p: e.rs.random() < p
def blkv(e):
    """RequestNewMemBlock gives a clean block; the vtable the code stores is the real one: log its InitializeSprite and let it set the usual values"""
    def fill(e, a): e.w(a[0], bytes(0x118)); e.set(a[0], P, m_vOrigin=[i2f(x) for x in a[1:4]], m_iRenderFlags=0x40, m_iCollisionFlags=0, m_flBrightness=i2f(a[9]))
    if hasattr(e, 'blkok'): return
    e.blkok = 1; e.stub('CBaseParticle_InitializeSprite', fn=fill)
def fwd1(e): pman(e); return [particle(e), 3.5]
def fwd0(e): pman(e); e.virtual(e.pm, 'IParticleMan', 'CoreCheckVisibility', B(e)); return [particle(e)]
def _touch(e): pman(e); return [particle(e)] + vec(e) + vec(e, 1) + [5]
def _isp(e): pman(e); return [particle(e)] + vec(e) + vec(e, 1) + [0x1234, 4.0, 255.0]
def _yaw(e): return [c_(e, 0.0, e.r.uniform(-9, 9)), c_(e, 0.0, e.r.uniform(-9, 9)), 1.0]
def _am(e): return [c_(e, 0.0, 360.0, -360.0, e.r.uniform(-1000, 1000), e.r.uniform(0, 360))]
def _reset(e): env(e); e.w(ENV, bytes([0xCC] * 0x1A0)); mats(e, 0x57F090); grass(e); return [ENV]
def grass(e):
    l = mats(e, 0x57F090)
    for m in l:
        if e.ru(m + 0x48): e.b(e.ru(m + 0x48), ord(c_(e, 'A', 'A', 'C')))
    return l
def trace(e, solid=.1):
    """traces that end below; the material of what they hit"""
    l = grass(e); e.stub('Material_FromTrace', lambda a: e.rs.choice([-1, 1, 2, 3]))
    clset(e, 'EV_PlayerTrace', fn=lambda e, a: e.u.mem_write(a[4], struct.pack('<4i8fi', B2(e, solid), B2(e, solid), 0, 0, .5, *[e.rs.uniform(-99, 99) for _ in range(3)], 0, 0, 1.0, 1.0, 3)))
def _chk(e): env(e); grass(e); return [ENV]
def _field(e): env(e); trace(e); e.stub('CEnvironment_CreateGrass'); return [ENV, c_(e, 0, 1, 4, -1), 350.0]
def _ring(e): env(e); trace(e); e.stub('CEnvironment_CreateGrass'); o = e.rv(ENV + 0x18); return [ENV, c_(e, 0, 1, 5, 9), 500.0, 550.0, pvec(e, v=[x + e.r.uniform(-300, 300) for x in o])]
def _ug(e): env(e); en = e.alloc(0x74C); o = e.rv(ENV + 0x18); d = c_(e, 0, 20, 100, 400); e.f(en + 0x6C0, o[0] + d, o[1] - d / 2, o[2]); clset(e, 'GetLocalPlayer', en); e.stub('CEnvironment_CreateGrassField'); e.stub('CEnvironment_CreateGrassRing', fn=lambda e, a: None); return [ENV]
def _gt(e): env(e); p = particle(e, T0); o = vec(e); e.f(0x56D69C, *o); f = vec(e, 1); k = math.sqrt(sum(x * x for x in f)); f = [x / k for x in f]; e.f(ENV + 0x28, *f); d = e.r.uniform(0, 600); g = f if B(e, .8) else vec(e, .7); e.f(p + 0x5C, *[a + b * d for a, b in zip(o, g)]); e.f(p + 0x38, T0 + c_(e, 5, 5, 0)); return [p, T0]
def _cg(e): env(e); e.wi(0x552B8C, 0) if B(e, .05) else 0; e.wi(ENV + 0x44, *[c_(e, 0, 0x1234) for _ in range(2)]); return [ENV, pvec(e), 0.0, e.r.uniform(0, 359), 0.0, 15.0]
def _wind(e): env(e); y = e.r.uniform(-math.pi, math.pi); e.f(ENV + 0x4C, 50 * math.cos(y), 50 * math.sin(y), 0.0); e.f(ENV + 0x6C, (math.degrees(y) + c_(e, 0, 1, -1, 20, -20, 170, -170, 190, 300, -300)) % 360) ; return [ENV]
def _upd(e): env(e); e.f(0x562448, *vec(e)); e.f(0x56D690, *vec(e, 180)); e.b(ENV + 4, c_(e, 0, 1)); [e.stub('CEnvironment_Update' + n) for n in ('Wind', 'Grass', 'Snow', 'Rain')]; return [ENV]
def sky(e):
    e.f(0x56938C, *c_(e, vec(e, 200), [0.0] * 3)); e.f(0x562448, *vec(e)); n = [e.cstr(x) for x in ('sky', 'sky2', 'wall', 'sand', 'sku')] + [0]; clset(e, 'EV_TraceTexture', lambda a: n[0] if B2(e, .5) else e.rs.choice(n))
    clset(e, 'EV_PlayerTrace', fn=lambda e, a: e.u.mem_write(a[4], struct.pack('<4i8fi', 0, 0, 0, 0, .5, *[e.rs.uniform(-99, 99) for _ in range(3)], 0, 0, 1.0, 1.0, 3))); clset(e, 'BoxInPVS', lambda a: B2(e, .7))
def _snow(e): env(e); sky(e); e.stub('CEnvironment_CreateSnowFlake'); return [ENV]
def _rain(e): env(e); sky(e); e.stub('CEnvironment_CreateRainDrop'); e.stub('CEnvironment_CreateWindPuff'); return [ENV]
def water(e):
    z = e.r.uniform(-60, 60); w = B(e, .8)
    clset(e, 'PM_PointContents', lambda a: -3 if w and e.rv(a[0])[2] < z else -1)
def _surf(e): cl24(e); water(e); t = e.alloc(0x44); e.f(t + 0x14, *vec(e, 100)); s = vec(e, 100); return [pvec(e, v=s), t, e.alloc(12)]
def _rt(e): env(e); p = particle(e); e.b(p + 0x118, c_(e, 0, 0, 0, 1)); e.stub('FindWaterSurface', B(e, .6), lambda e, a: e.u.mem_write(a[2], struct.pack('<3f', 5, 6, 7))); clset(e, 'EV_PlayerTrace', fn=lambda e, a: e.u.mem_write(a[4], struct.pack('<17i', *range(17)))); return [p] + vec(e) + vec(e, 1) + [0]
def _view(e): v = vec(e, 180); clset(e, 'GetViewAngles', fn=lambda e, a: e.u.mem_write(a[0], struct.pack('<3f', *v)))
def _rth(e): env(e); _view(e); p = particle(e); e.f(p + 0x80, *vec(e, 80)[:2], -600.0); e.f(p + 0x2C, c_(e, 150.0, 155.0, 200.0)); return [p, 5.0]
def _crd(e): env(e); return [pvec(e), ENV]
def _sth(e): env(e); p = particle(e); e.b(p + 0x118, B(e), B(e, .3)); e.f(p + 0x11C, T0 + c_(e, -1, 0, 1)); e.f(p + 0x2C, c_(e, 100.0, 130.0, 140.0)); return [p, T0]
def _wt(e): p, t = particle(e), 0; cl24(e); e.f(p + 0x80, *c_(e, vec(e, 100), vec(e, 400), [0.0] * 3)); return [p] + vec(e) + vec(e, 1) + [0]
def _wth(e): env(e); p = particle(e, T0); e.f(p + 0x38, T0 + c_(e, 5, 3, 2, 1)); e.f(p + 0x2C, c_(e, 50.0, 100.0, 0.0, 1.0, .01, -1.0)); return [p, T0]
names1 = 'Think Animate AnimateAndDie Expand Contract Fade Spin CalculateVelocity CheckCollision'.split()
C, N = 'CEnvironment_', 'CBaseParticle_'
CASES = [case(N + n, fwd1, n=3) for n in names1] + [case(N + n, fwd0, n=4) for n in ('Draw', 'Die', 'Force', 'CheckVisibility')] + [case(N + 'Touch', _touch, n=3), case(N + 'InitializeSprite', _isp, n=3), case('VecToYaw_cl', _yaw), case('AngleMod_cl', _am), case(C + 'Reset', _reset, n=30), case(C + 'CheckGrass', _chk, n=60), case(C + 'CreateGrassField', _field), case(C + 'CreateGrassRing', _ring, n=300), case(C + 'UpdateGrass', _ug),
    case('CPartGrass_Think', _gt, n=500), case(C + 'CreateGrass', _cg, n=100), case(C + 'UpdateWind', _wind, n=500), case(C + 'Update', _upd, n=60), case(C + 'UpdateSnow', _snow, n=30), case(C + 'UpdateRain', _rain, n=30), case('FindWaterSurface', _surf), case('CPartRainDrop_Touch', _rt), case('CPartRainDrop_Think', _rth), case(C + 'CreateRainDrop', _crd, n=60), case('CPartSnowFlake_Think', _sth), case('CPartSnowFlake_Touch', _rt), case(C + 'CreateSnowFlake', _crd), case('CPartWindPuff_Touch', _wt), case('CPartWindPuff_Think', _wth), case(C + 'CreateWindPuff', _crd)]
