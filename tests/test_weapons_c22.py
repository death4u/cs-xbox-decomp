from c22lib import *
sizes(F137370=145)
def _bullet(e): return [e.alloc(0x50)] + vec(e) + vec(e, 1) + [e.r.uniform(0, 0.5), e.r.choice([18.0, 30.0, 33.7]), e.r.choice([1.0, 12.0])]
def _maxammo(e):
    for i in range(1, 6): item_info(e, i, 0 if chance(e, 0.3) else None)
    return [e.string(e.r.choice(AMMO))]
def multi(e): t = [e.ent(), e.ent()]; e.wi(0x5283D8, e.r.choice([0] + t)); e.f(0x5283DC, e.r.uniform(0, 90)); e.wi(0x5283E0, 2); return t
def _apply(e): multi(e); return [55, 66]
def _add(e): t = multi(e); return [55, e.r.choice([0] + t * 3), e.r.uniform(1, 50), e.r.choice([1, 2, 0x1000])]
def _brass(e): a = [e.alloc(12) for _ in range(5)]; [e.f(x, *vec(e)) for x in a]; return [a[0], a[1], 7, a[2], a[3], 45.0, 33, 1, a[4]]
def _reg(e): ammo_registry(e); e.wi(0x552A90, e.r.choice([14, 30, 31])); return [e.cstr(e.r.choice(AMMO + ['new', 'BUCKSHOT']))]
def info_ent(e, o):
    n = [e.r.choice([0, e.cstr(''), e.cstr('9mm'), e.cstr('newammo')]) for _ in range(2)]; i = e.r.randrange(1, 31)
    e.virtual(o, 'CBasePlayerItem', 'GetItemInfo', e.r.choice([0, 1, 1]), fn=lambda e, a: e.u.mem_write(a[1], struct.pack('<11I', 1, 2, n[0], 90, n[1], 40, 7, 30, i, 0, 5)))
def _precw(e):
    o = e.ent('CBasePlayerItem'); info_ent(e, o); ammo_registry(e); e.engine('CreateNamedEntity', e.r.choice([0, e.edict(o), e.edict(o), e.edict(o)])); e.engine('PEntityOfEntOffset', 0)
    if chance(e, 0.1): e.engine('EntOffsetOfPEntity', 0)
    if chance(e, 0.1): e.wi(e.edict(o) + 0x7C, 0)
    if chance(e, 0.1): e.set(e.pev(o), 'entvars_t', pContainingEntity=0)
    return [e.cstr('weapon_foo')]
def _wprec(e): client(e, 0.5); rules(e, IsDeathmatch=chance(e)); e.stub('UTIL_PrecacheOtherWeapon'); e.stub('UTIL_PrecacheOther'); e.wi(0x5282C0, 4, 5); e.wi(0x527D40, 1); return []
def _w(e, **kw): return [weapon(e, **kw)]
def _fall(e):
    o = weapon(e); e.set(e.pev(o), 'entvars_t', flags=e.r.choice([0, 0x200, 0x200]), owner=e.r.choice([0, e.edict(e.pl)])); rules(e, IsMultiplayer=chance(e)); return [o]
def _try(e): o = weapon(e); rules(e, IsMultiplayer=chance(e), FlWeaponTryRespawn=e.r.choice([0.0, 0.0, 5.5])); return [o]
def _respawn(e): o = weapon(e); g = rules(e, FlWeaponRespawnTime=77.0); ret_vec(e, g, 'CHalfLifeMultiplay', 'VecWeaponRespawnSpot', vec(e)); e.stub('CBaseEntity_Create', e.r.choice([0, e.ent(), e.ent()])); return [o]
def _touch(e):
    o = weapon(e); p = e.pl; rules(e, CanHavePlayerItem=chance(e, 0.7)); e.wi(0x527A90, e.r.randrange(2)); e.virtual(p, 'CBaseEntity', 'IsPlayer', chance(e, 0.9)); e.virtual(p, 'CBaseEntity', 'AddPlayerItem', chance(e, 0.7)); e.set(p, 'CBasePlayer', m_bIsVIP=e.r.randrange(2)); return [o, p]
def _attach(e): o = weapon(e); return [o, e.pl]
def _brasslate(e): return [weapon(e, m_vShellOffset=vec(e, 20), m_vShellOffset2=vec(e, 20), m_iShellId=e.r.randrange(99))]
def _kick(e): o = weapon(e, m_iShotsFired=e.r.choice([1, 1, 2, 5, 12]), m_iDirection=e.r.randrange(2)); return [o] + [e.r.uniform(0, 3) for _ in range(4)] + [e.r.uniform(1, 9), e.r.uniform(1, 9), e.r.choice([0, 1, 3, 7])]
def burst(e, o):
    p = e.pl; ret_vec(e, p, 'CBasePlayer', 'GetGunPosition', vec(e)); e.stub('CBasePlayer_SetAnimation'); e.stub('PLAYBACK_EVENT_FULL')
    e.stub('CBaseEntity_FireBullets3', fn=lambda e, a: e.u.mem_write(a[1] + 0x38, struct.pack('<3f', 0.01, 0.02, 0.03)))
def _burst(e):
    o = weapon(e, m_fBurstSpread=0.1, m_flBurstInterval=0.05, m_usFireGlock18=65000, m_usFireFamas=12); burst(e, o); a = e.alloc(8); e.wi(a, e.r.choice([0, 1, 2, 3])); e.f(a + 4, 5.0); return [o, a, a + 4, chance(e)]
def _hassec(e): return _w(e, i=e.r.randrange(31))
def _post(e):
    t = e.rf(e.globals); ti = lambda: e.r.choice([0.0, 0.0, 0.0, t - 1, t, t + 1]); s = lambda: e.r.choice([-1.0, -0.5, 0.0, 0.5])
    o = weapon(e, i=e.r.choice([1, 28, 17, 15, 18, 29, 8, 10, 12, 27]), m_flGlock18Shoot=ti(), m_flFamasShoot=ti(), m_fInReload=e.r.choice([0, 0, 1]), m_flNextPrimaryAttack=s(), m_flNextSecondaryAttack=s(), m_iWeaponState=e.r.choice([0, 0x20]), m_bDelayFire=e.r.randrange(3), m_iShotsFired=e.r.choice([0, 1, 9, 15, 16, 30]), m_flDecreaseShotsFired=t + e.r.choice([-1, 0, 1]), m_iClip=e.r.choice([0, 0, 5, 30]))
    p = e.pl; e.set(e.pev(p), 'entvars_t', button=e.r.choice([0, 0, 1, 0x800, 0x801, 0x2000, 0x2001, 0x2800, 4])); lz = e.r.choice([40, 90])
    e.set(p, 'CBasePlayer', m_flEjectBrass=ti(), m_flNextAttack=s(), m_bCanShoot=e.r.choice([1, 1, 0]), m_bIsDefusing=e.r.choice([0, 0, 1]), m_iLastZoom=lz, m_bResumeZoom=e.r.randrange(3), m_iFOV=e.r.choice([lz, 90]))
    rules(e, IsMultiplayer=chance(e, 0.8), IsFreezePeriod=chance(e, 0.2)); burst(e, o)
    for n in ('CBasePlayerWeapon_FireRemaining', 'CBasePlayerWeapon_EjectBrassLate', 'CBasePlayer_TabulateAmmo'): e.stub(n)
    for n in ('IsUseable', 'ShouldWeaponIdle'): e.virtual(o, 'CBasePlayerWeapon', n, chance(e))
    e.virtual(o, 'CBasePlayerItem', 'PrimaryAmmoIndex', e.r.randrange(5)); e.virtual(o, 'CBasePlayerItem', 'SecondaryAmmoIndex', e.r.randrange(5)); return [o]
def _dup(e): return [weapon(e), 77]
def _addto(e): o = weapon(e); e.virtual(o, 'CBasePlayerWeapon', 'AddWeapon', chance(e, 0.7)); e.stub('CBasePlayer_GetAmmoIndex', lambda a: len(e.cs(a[0])) if a[0] else -1); return [o, e.pl]
def _upd(e):
    o = weapon(e, m_iClip=e.r.choice([0, 1, 7])); n = e.ent('CBasePlayerItem'); e.set(o, 'CBasePlayerItem', m_pNext=e.r.choice([0, n])); l = [0, o, n]
    e.set(e.pl, 'CBasePlayer', m_pActiveItem=e.r.choice(l), m_pClientActiveItem=e.r.choice(l), m_fOnTarget=e.r.randrange(2), m_fWeapon=e.r.choice([0, 1, 1, 1])); return [o, e.pl]
def _anim(e): o = weapon(e); e.engine('CanSkipPlayer', chance(e)); return [o, e.r.randrange(20), e.r.randrange(2)]
def ammo(e, o, r=(0, -1, 3, 3)): e.virtual(e.pl, 'CBaseEntity', 'GiveAmmo', e.r.choice(r)); e.stub('CBasePlayer_HasPlayerItem', chance(e))
def _addp(e): o = weapon(e); ammo(e, o); return [o, e.r.choice([0, 10, 30, 60]), e.cstr('9mm'), e.r.choice([-1, 0, 1, 30]), 120]
def _adds(e): o = weapon(e); ammo(e, o); return [o, 10, e.cstr('9mm'), 120]
def _use(e): o = weapon(e, m_iClip=e.r.choice([-1, 0, 0, 5])); e.virtual(o, 'CBasePlayerItem', 'PrimaryAmmoIndex', e.r.randrange(4)); return [o]
def _deploy(e):
    o = weapon(e); e.stub('CBasePlayer_TabulateAmmo'); e.stub('ClientSide_DefaultDeploy', 1); e.virtual(o, 'CBasePlayerItem', 'CanDeploy', chance(e, 0.8)); return [o, e.cstr('models/v_x.mdl'), e.cstr('models/p_x.mdl'), 3, e.cstr('rifle'), e.r.randrange(2)]
def _rsound(e):
    o = weapon(e); w = e.rv(e.pev(e.pl) + 8); l = [e.pl] + [e.player(origin=[x + e.r.uniform(-300, 300) for x in w], flags=e.r.choice([8, 8, 8, 0x80000000, 0x80000008])) for _ in range(4)]; e.r.shuffle(l); l = [e.edict(x) for x in l]
    e.engine('FindEntityByString', lambda a: 0 if a[0] == l[-1] else l[l.index(a[0]) + 1] if a[0] else l[0])
    if chance(e, 0.1): e.engine('EntOffsetOfPEntity', 0)
    return [o]
def _reload(e): o = weapon(e, m_iPrimaryAmmoType=e.r.randrange(4)); e.stub('CBasePlayerWeapon_ReloadSound'); e.stub('ClientSide_DefaultReload', 1); e.virtual(o, 'CBasePlayerWeapon', 'UseDecrement', e.r.choice([0, 1, 5])); return [o, e.r.choice([7, 30]), 4, 2.5]
def _hol(e): return [weapon(e), 0]
def _ext(e): o = weapon(e, i=5); item_info(e, 5, 0 if chance(e, 0.2) else None); n = weapon(e, player=e.pl); ammo(e, n); return [o, n]
def _retire(e): o = weapon(e); rules(e); e.stub('ClientSide_RetireWeapon'); return [o]
CASES = [case('BulletInfo_BulletInfo', _bullet, n=60), case('MaxAmmoCarry', _maxammo), case('ApplyMultiDamage', _apply, n=40), case('AddMultiDamage', _add), case('EjectBrass', _brass, n=20), case('AddAmmoNameToAmmoRegistry', _reg, n=80),
    case('UTIL_PrecacheOtherWeapon', _precw), case('W_Precache', _wprec, n=10), case('CBasePlayerItem_SetObjectCollisionBox', _w, n=30), case('CBasePlayerItem_FallInit', _w, n=40), case('CBasePlayerItem_FallThink', _fall, n=100),
    case('CBasePlayerItem_Materialize', _fall, n=80), case('CBasePlayerItem_AttemptToMaterialize', _try, n=60), case('CBasePlayerItem_Respawn', _respawn, n=60), case('CBasePlayerItem_DefaultTouch', _touch), case('CBasePlayerItem_Drop', _w, n=10), case('CBasePlayerItem_AttachToPlayer', _attach, n=20),
    case('CBasePlayerWeapon_EjectBrassLate', _brasslate, atol=1e-4, note='atol: sums of coordinates in the thousands'), case('CBasePlayerWeapon_KickBack', _kick), case('CBasePlayerWeapon_FireRemaining', _burst), case('CBasePlayerWeapon_HasSecondaryAttack', _hassec), case('CBasePlayerWeapon_ItemPostFrame', _post, n=2000),
    case('CBasePlayerWeapon_AddDuplicate', _dup, n=20), case('CBasePlayerWeapon_AddToPlayer', _addto, n=80), case('CBasePlayerWeapon_UpdateClientData', _upd), case('CBasePlayerWeapon_SendWeaponAnim', _anim, n=60), case('CBasePlayerWeapon_AddPrimaryAmmo', _addp), case('CBasePlayerWeapon_AddSecondaryAmmo', _adds, n=40),
    case('CBasePlayerWeapon_IsUseable', _use, n=80), case('CBasePlayerWeapon_DefaultDeploy', _deploy, n=80), case('CBasePlayerWeapon_ReloadSound', _rsound, n=100), case('CBasePlayerWeapon_DefaultReload', _reload), case('CBasePlayerWeapon_PlayEmptySound', _w, n=100), case('CBasePlayerWeapon_ResetEmptySound', _w, n=5),
    case('CBasePlayerWeapon_PrimaryAmmoIndex', _w, n=5), case('CBasePlayerWeapon_SecondaryAmmoIndex', _w, n=5), case('CBasePlayerWeapon_Holster', _hol, n=40), case('CBasePlayerWeapon_ExtractAmmo', _ext, n=100), case('CBasePlayerWeapon_ExtractClipAmmo', _ext, n=60), case('CBasePlayerWeapon_RetireWeapon', _retire, n=40)]
CASES += saverest("CBasePlayerWeapon") + saverest("CBasePlayerItem")
