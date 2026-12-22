from c22lib import *
sizes(F130DE0=228)
def cyc(e, cls='CCycler', **kw):
    d = dict(origin=vec(e), angles=vec(e, 180), model=e.r.choice([0, e.string('models/a.mdl')]), modelindex=4, sequence=e.r.randrange(9), frame=e.r.choice([0.0, 3.0, 30.0]), framerate=e.r.choice([0.0, 1.0, 10.0]), nextthink=2.0, effects=3, absmin=vec(e), absmax=vec(e)); d.update(kw)
    if e.r.random() < 0.3: d['sequence'] = 0
    o = e.ent(cls, **d); client(e, 0.2); e.engine('ModelFrames', e.r.choice([1, 2, 3, 12])); e.engine('GetModelPtr', e.r.choice([0, 77]))
    if cls in ('CCycler', 'CWreckage'):
        e.set(o, 'CBaseMonster', m_fSequenceFinished=e.r.randrange(2), m_fSequenceLoops=e.r.randrange(2), m_flFrameRate=e.r.choice([0.0, 9.0])); e.stub('CBaseAnimating_StudioFrameAdvance', 0.1); e.stub('CBaseAnimating_ResetSequenceInfo'); e.stub('CBaseAnimating_InitBoneControllers')
    return o
def _c(e): o = cyc(e); e.set(o, 'CCycler', m_animate=e.r.randrange(2)); return [o]
def _gen(e): return _c(e) + [e.r.choice([0, e.cstr(''), e.cstr('models/b.mdl'), e.cstr('models/b.mdl')])] + [e.r.uniform(-50, 50) for _ in range(6)]
def _use(e): return toggle(e, _c(e)[0], 'CCycler')
def _dmg(e): return _c(e) + [0, 0, 5.0, 2]
def _s(e): o = cyc(e, 'CCyclerSprite', model=e.string('sprites/a.spr')); e.set(o, 'CCyclerSprite', m_animate=e.r.randrange(2), m_lastTime=e.rf(e.globals) - 0.5, m_maxFrame=e.r.choice([-1.0, 0.0, 1.0, 2.0, 11.0])); return [o]
def _sa(e): return _s(e) + [e.r.uniform(0, 30)]
def _suse(e): return toggle(e, _s(e)[0], 'CCyclerSprite')
def _sdmg(e): return _s(e) + [0, 0, 5.0, 2]
def _w(e):
    o = cyc(e, 'CWeaponCycler', model=e.string('models/w.mdl')); e.set(o, 'CWeaponCycler', m_pPlayer=e.player(), m_iszModel=55, m_iModel=66, m_iClip=9); fr = e.r.choice([0.0, 5.0])
    e.stub('GetSequenceInfo', fn=lambda e, a: (e.u.mem_write(a[2], struct.pack('<f', fr)), e.u.mem_write(a[3], struct.pack('<f', 1.0)))); return [o]
def _wh(e): return _w(e) + [0]
def _wr(e): o = cyc(e, 'CWreckage', dmgtime=e.r.choice([0.0, e.rf(e.globals) - 1, e.rf(e.globals) + 20])); e.set(o, 'CWreckage', m_flStartTime=int(e.rf(e.globals)) - 20); e.wi(0x5283C8, e.r.randrange(1 << 16)); return [o]
CASES = saverest('CCycler') + saverest('CCyclerSprite') + saverest('CWreckage') + [
    case('CCycler_Spawn', _c, n=60), case('CCyclerProbe_Spawn', _c, n=20), case('CCycler_GenericCyclerSpawn', _gen, n=80), case('CCycler_InitCycler', _c, n=60), case('CCycler_Think', _c, n=80), case('CCycler_Use', _use, n=20), case('CCycler_TakeDamage', _dmg, n=60),
    case('CCyclerSprite_ObjectCaps', _s, n=5), case('CCyclerSprite_Spawn', _s, n=40), case('CCyclerSprite_Think', _s, n=60), case('CCyclerSprite_Use', _suse, n=20), case('CCyclerSprite_TakeDamage', _sdmg, n=40), case('CCyclerSprite_Animate', _sa, n=60),
    case('CBasePlayerItem_GetMaxSpeed', _w, n=5), case('CBasePlayerWeapon_AddWeapon', _w, n=5), case('CBasePlayerWeapon_Slot100', _w, n=5), case('CWeaponCycler_Spawn', _w, n=30), case('CWeaponCycler_Deploy', _w, n=10), case('CWeaponCycler_Holster', _wh, n=5), case('CWeaponCycler_PrimaryAttack', _w, n=20), case('CWeaponCycler_SecondaryAttack', _w, n=40),
    case('CWreckage_Spawn', _wr, n=60), case('CWreckage_Precache', _wr, n=30), case('CWreckage_Think', _wr)]
CASES += class_cases('GetClassPtr_CCycler', 'cycler', 'GetClassPtr_CCyclerProbe', 'cycler_prdroid', 'GetClassPtr_CCyclerSprite', 'cycler_sprite', 'GetClassPtr_CWeaponCycler', 'cycler_weapon', 'GetClassPtr_CWreckage', 'cycler_wreckage')
