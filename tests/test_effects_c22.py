from c22lib import *
import test_effects_beam_c22 as B
sizes(F12DF80=149, F12E0C0=261, F12E4B0=236, F12E720=64, F12F040=78, F130200=144)
def pt(e, cls='CBaseEntity', **kw):
    d = dict(origin=vec(e), angles=[0.0, e.r.choice([0.0, 90.0]), e.r.choice([0.0, 45.0])], movedir=[e.r.uniform(-1, 1) for _ in range(3)], model=e.string('sprites/g.spr'), targetname=e.r.choice([0, 5]), target=e.r.choice([0, e.string('tt')]), spawnflags=e.r.randrange(16), framerate=e.r.choice([0.0, 10.0, 300.0]), frame=e.r.uniform(0, 30), effects=e.r.choice([0, 0x80, 0x81, 1]),
        solid=3, movetype=3, scale=e.r.choice([0.0, -1.0, 2.5]), impulse=e.r.choice([0, 1, 2, 3, 4, 247, 195]), dmg=e.r.uniform(0, 200), dmg_take=e.r.uniform(0, 9), dmg_save=e.r.uniform(0, 9), renderamt=e.r.uniform(0, 255), rendercolor=[e.r.uniform(0, 255) for _ in range(3)], renderfx=e.r.randrange(9), rendermode=e.r.randrange(5), skin=e.r.randrange(8), body=e.r.randrange(4), noise=e.r.choice([0, e.string('ambience/x.wav')]), message=e.string('MSG'), health=e.r.choice([0.0, 1.0, 5.0]), frags=e.r.choice([0.0, 0.0, 1.0]))
    d.update(kw); o = e.ent(cls, **d); client(e, 0.2); e.stub('SetMovedir'); e.engine('ModelFrames', e.r.choice([1, 2, 3, 12])); return o
def frames(e, o, cls): e.set(o, cls, m_lastTime=e.rf(e.globals) - e.r.uniform(0, 3), m_maxFrame=e.r.choice([0.0, 1.0, 2.0, 11.0, -1.0]))
def _o(e): return [pt(e)]
def laser(e):
    o = B.beam(e, 'CLaser', model=e.r.choice([0, 7, 7, 7]), targetname=e.r.choice([0, 5]), message=e.string('end'), effects=e.r.choice([0, 0x80, 0x81]), renderfx=3, dmg=e.r.uniform(1, 9)); s = pt(e, 'CSprite'); frames(e, s, 'CSprite')
    e.set(o, 'CLaser', m_pSprite=e.r.choice([0, s, 0]), m_iszSpriteName=e.r.choice([0, e.string('sprites/end.spr')])); e.stub('ApplyMultiDamage'); e.stub('UTIL_DecalTrace'); B.named(e); trace(e, e.net); e.stub('CSprite_SpriteCreate', s); return o
def _las(e): return [laser(e)]
def _lasuse(e): return toggle(e, laser(e), 'CLaser')
def _laskv(e): return [laser(e), keyvalue(e, ['LaserTarget', 'width', 'NoiseAmplitude', 'TextureScroll', 'texture', 'EndSprite', 'framestart', 'damage'])]
def _fire(e): return B._dmg(e)[:0] + [laser(e), tres(e)]
def tres(e): t = e.alloc(0x38); e.f(t + 16, e.r.choice([0.5, 1.0]), *vec(e)); e.wi(t + 0x30, e.edict(e.net[0])); return t
def _glow(e): o = pt(e, 'CGlow'); frames(e, o, 'CGlow'); return [o]
def _bomb(e): o = pt(e, 'CBombGlow'); e.set(o, 'CBombGlow', m_flLastBeep=e.rf(e.globals) - e.r.choice([0.05, 1.0, 3.0]), m_tmBeepPeriod=e.r.choice([2.0, 0.1, 0.104, 0.5]), m_bSetModel=e.r.randrange(2)); return [o]
def _spr(e):
    o = pt(e, 'CSprite'); frames(e, o, 'CSprite'); e.net = [e.ent() for _ in range(2)]; e.set(e.pev(o), 'entvars_t', aiment=e.r.choice([0, e.edict(e.net[0])]))
    return [o]
def _spruse(e): return toggle(e, _spr(e)[0], 'CSprite')
def _anim(e): return _spr(e) + [e.r.choice([0.1, 2.0, 40.0])]
def _create(e): o = _spr(e)[0]; e.stub('GetClassPtr_CSprite', o); a = e.alloc(12); e.f(a, *vec(e)); return [e.cstr('sprites/z.spr'), a, e.r.randrange(2)]
def gibs(e, cls='CGibShooter'):
    o = pt(e, cls); g = e.ent('CGib', nextthink=e.r.uniform(0, 3000)); e.gib = g; e.set(o, 'CGibShooter', m_flDelay=e.r.choice([0.0, 0.5]), m_iGibs=e.r.choice([0, 1, 2, 5]), m_iGibCapacity=6, m_iGibMaterial=e.r.randrange(10), m_iGibModelIndex=e.r.randrange(99), m_flGibVelocity=e.r.uniform(1, 900), m_flVariance=e.r.uniform(0, 1), m_flGibLife=e.r.choice([0.0, 4.0, 2500.0]))
    e.virtual(o, 'CGibShooter', 'CreateGib', e.r.choice([0, g, g])); e.stub('GetClassPtr_CGib', g); e.stub('CGib_Spawn'); e.stub('CBreakable_MaterialSoundPrecache'); e.cvar(violence_hgibs=e.r.choice([0.0, 1.0, 1.0])); e.wi(0x5425C8, e.r.choice([0, 1, 2])); e.stub('CBaseDelay_KeyValue'); return o
def _gib(e): return [gibs(e)]
def _gibuse(e): return toggle(e, gibs(e), 'CGibShooter')
def _gibkv(e): return [gibs(e), keyvalue(e, ['m_iGibs', 'm_flVelocity', 'm_flVariance', 'm_flGibLife'])]
def _envkv(e): return [gibs(e), keyvalue(e, ['shootmodel', 'shootsounds', 'shootsounds', 'shootsounds', 'm_iGibs'], ['0', '1', '2', '3', '4', '5', '-1'])]
def test(e):
    o = pt(e, 'CTestEffect'); t = e.rf(e.globals); n = e.r.choice([0, 1, 5, 23, 24]); e.set(o, 'CTestEffect', m_iBeam=n, m_flStartTime=t - e.r.choice([0.5, 1.5, 2.9, 4.0])); b = B.beam(e)
    e.stub('GetClassPtr_CBeam', b); trace(e, e.net); vt = e.vtable('CBeam'); e.beams = [e.ent('CBeam', 0x100, vt) for _ in range(n)]
    for i in range(n): e.wi(o + 0xA4 + 4 * i, e.beams[i]); e.f(o + 0x104 + 4 * i, t - e.r.uniform(0, 0.4))
    if n > 1 and e.rf(o + 0x164) < t - 3 and chance(e): e.wi(o + 0xA4, 0)
    return [o]
def _testuse(e): return toggle(e, pt(e, 'CTestEffect'), 'CTestEffect')
def usage(e, cls='CBaseEntity', **kw):
    o = pt(e, cls, **kw); p = e.player(view_ofs=[0.0, 0.0, 17.0], origin=vec(e)); q = e.player(view_ofs=[0.0, 0.0, 28.0], origin=vec(e)); a = e.r.choice([0, p, p]); e.virtual(p, 'CBaseEntity', 'IsPlayer', chance(e, 0.7)); e.virtual(p, 'CBaseEntity', 'IsNetClient', chance(e, 0.7))
    e.engine('PEntityOfEntIndex', e.r.choice([0, e.edict(q), e.edict(q)])); e.engine('PEntityOfEntOffset', e.r.choice([0, e.edict(q)])); trace(e, [q])
    for f in ('UTIL_ScreenShake', 'UTIL_BloodStream', 'UTIL_BloodDrips', 'UTIL_BloodDecalTrace'): e.stub(f)
    return [o, a, 0, 3, 0.0]
def _use(e): return usage(e)
def _fade(e):
    a = usage(e); 
    if not a[1]: a[1] = e.player(); e.virtual(a[1], 'CBaseEntity', 'IsNetClient', chance(e))
    return a
def _funnel(e): return usage(e, 'CEnvFunnel')
def _bev(e): a = usage(e); e.stub('CBaseEntity_Create', e.ent()); return a
def _bpos(e): a = usage(e); return a[:2] + [e.alloc(12)]
def kv(keys, vals=('0', '1', '7', '2.5', 'abc')): return lambda e: [pt(e), keyvalue(e, keys, vals)]
def _touch(e): o = pt(e); m = pt(e, frags=1.0); e.set(e.pev(o), 'entvars_t', owner=e.r.choice([0, e.edict(m), e.edict(m)])); p = e.player(); e.virtual(p, 'CBaseEntity', 'IsPlayer', chance(e, 0.8)); return [o, p]
CASES = sum((saverest(c) for c in ('CLaser', 'CGlow', 'CSprite', 'CGibShooter')), []) + [
    case('CLaser_Spawn', _las), case('CLaser_Precache', _las, n=60), case('CLaser_KeyValue', _laskv), case('CLaser_TurnOff', _las, n=40), case('CLaser_TurnOn', _las, n=40), case('CLaser_Use', _lasuse), case('CLaser_FireAtPoint', _fire, n=80), case('CLaser_StrikeThink', _las, n=80),
    case('CGlow_Spawn', _glow, n=80), case('CGlow_Think', _glow), case('CBombGlow_Spawn', _bomb, n=20), case('CBombGlow_Think', _bomb),
    case('CSprite_Spawn', _spr), case('CSprite_Restart', _spr, n=60), case('CSprite_Precache', _spr, n=40), case('CSprite_SpriteCreate', _create, n=40), case('CSprite_AnimateThink', _spr, n=60), case('CSprite_Animate', _anim), case('CSprite_TurnOn', _spr), case('CSprite_Use', _spruse),
    case('CGibShooter_Precache', _gib, n=40), case('CGibShooter_KeyValue', _gibkv, n=100), case('CGibShooter_Use', _gibuse, n=10), case('CGibShooter_Spawn', _gib, n=40), case('CGibShooter_CreateGib', _gib, n=60), case('CGibShooter_ShootThink', _gib),
    case('CEnvShooter_KeyValue', _envkv), case('CEnvShooter_Precache', _gib, n=20), case('CEnvShooter_CreateGib', _gib, n=40),
    case('CTestEffect_Spawn', _o, n=5), case('CTestEffect_Precache', _o, n=20), case('CTestEffect_TestThink', test), case('CTestEffect_Use', _testuse, n=20),
    case('CBlood_Spawn', _o, n=40), case('CBlood_KeyValue', kv(['color', 'color', 'amount']), n=80), case('CBlood_BloodPosition', _bpos, n=100), case('CBlood_Use', _use),
    case('CShake_Spawn', _o, n=20), case('CShake_KeyValue', kv(['amplitude', 'frequency', 'duration', 'radius']), n=80), case('CShake_Use', _use, n=20),
    case('CFade_Spawn', _o, n=5), case('CFade_KeyValue', kv(['duration', 'holdtime']), n=60), case('CFade_Use', _fade, n=100),
    case('CMessage_Spawn', _o, n=80), case('CMessage_Precache', _o, n=30), case('CMessage_KeyValue', kv(['messagesound', 'messagevolume', 'messageattenuation']), n=60), case('CMessage_Use', _use),
    case('CEnvFunnel_Precache', lambda e: [pt(e, 'CEnvFunnel')], n=20), case('CEnvFunnel_Use', _funnel, n=20), case('CEnvFunnel_Spawn', _o, n=5),
    case('CEnvBeverage_Precache', _o, n=20), case('CEnvBeverage_Use', _bev), case('CEnvBeverage_Spawn', _o, n=30), case('CItemSoda_Spawn', _o, n=20), case('CItemSoda_CanThink', _o, n=20), case('CItemSoda_CanTouch', _touch, n=60)]
CASES += class_cases('GetClassPtr_CBubbling', 'env_bubbles', 'GetClassPtr_CBeam', 'beam', 'GetClassPtr_CLightning', 'env_lightning', 'GetClassPtr_CLaser', 'env_laser', 'GetClassPtr_CGlow', 'env_glow', 'GetClassPtr_CBombGlow', 'env_bombglow', 'GetClassPtr_CSprite', 'env_sprite', 'GetClassPtr_CGibShooter', 'gibshooter', 'GetClassPtr_CGib', 'GetClassPtr_CEnvShooter', 'env_shooter', 'GetClassPtr_CTestEffect', 'test_effect', 'GetClassPtr_CBlood', 'env_blood', 'GetClassPtr_CShake', 'env_shake', 'GetClassPtr_CFade', 'env_fade', 'GetClassPtr_CMessage', 'env_message', 'GetClassPtr_CEnvFunnel', 'env_funnel', 'GetClassPtr_CEnvBeverage', 'env_beverage', 'GetClassPtr_CItemSoda', 'item_sodacan', 'GetClassPtr_CPointEntity')
