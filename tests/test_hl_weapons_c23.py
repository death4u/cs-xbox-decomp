from clc23 import *
W = 'CBasePlayerWeapon'; G_PLAYER = 0x3A0AC0; WPNS = 0x543360
def _self(e): o = e.ent(W); e.set(o, W, m_fMaxSpeed=e.r.uniform(100, 260)); e.set(o, 'CShieldGun', m_fShieldSpeed=e.r.uniform(100, 260)); return [o]
def cglob(e): g = e.alloc(0x100); e.wu(0x552B94, g); e.f(g, e.r.uniform(1, 2000)); e.f(g + 0x28, *vec(e, 1), *vec(e, 1), *vec(e, 1)); e.wi(0x7D6D4C, B(e, .8)); return g
def ammo(e): [e.wi(G_PLAYER + 0x620 + 4 * i, e.r.choice([0, 0, 5, 30, 90])) for i in range(16)]
def weap(e, id=None, **kw):
    """a weapon with random plausible contents, registered under its id"""
    c = e.r.choice; w = e.ent(W); id = id or e.r.randrange(1, 31); p = e.player()
    d = dict(m_iId=id, m_pPlayer=p, m_iClip=c([0, 0, 1, 12, 30]), m_iPrimaryAmmoType=e.r.randrange(1, 8), m_iSecondaryAmmoType=e.r.randrange(1, 8), m_fInReload=B(e, .3), m_flNextPrimaryAttack=c([-.1, 0.0, .2, -.1]), m_flNextSecondaryAttack=c([-.1, 0.0, .2]), m_flGlock18Shoot=c([0.0, 0.0, 0.0, 1.0]), m_flFamasShoot=c([0.0, 0.0, 0.0, e.rf(e.ru(0x552B94)) + c([-1, 0, 1])]),
             m_iWeaponState=c([0, 0, 0x20, 3]), m_bDelayFire=B(e), m_iShotsFired=c([0, 3, 12, 15, 16, 20]), m_iGlock18ShotsFired=c([0, 1, 2, 3]), m_iFamasShotsFired=c([0, 1, 2]), m_fBurstSpread=e.r.uniform(0, .1), m_usFireGlock18=77, m_usFireFamas=78, m_flTimeWeaponIdle=1.0)
    d.update(kw); e.set(w, W, **d); e.set(p, 'CBasePlayer', m_flNextAttack=c([-1.0, 0.0, .5]), m_bResumeZoom=B(e, .3), m_iLastZoom=c([90, 40]), m_iFOV=c([90, 40]), random_seed=e.r.randrange(256), m_bCanShoot=B(e, .8)); e.set(e.pev(p), 'entvars_t', button=c([0, 1, 0x800, 0x2000, 0x2001, 0x801, 0x2800, 4]), punchangle=vec(e, 5), v_angle=vec(e, 180)); e.wi(WPNS + 4 * id, w); return w
def items(e):
    for i in range(32): a = 0x527D40 + 44 * i; e.wi(a + 8, e.cstr('am') * B(e, .8)); e.wi(a + 16, e.cstr('am') * B(e, .5)); e.wi(a + 0x1C, e.r.choice([-1, 10, 30, 30])); e.wi(a + 0x24, e.r.choice([0, 0, 2, 26]))
def _alert(e): cl(e); return []
def _prep(e):
    n = e.r.randrange(30); e.wi(0x552B98, n); o = e.ent(W); id = e.r.randrange(32)
    def gi(e, a): e.u.mem_write(a[1], struct.pack('<11i', *[e.rs.randrange(9) for _ in range(8)], id, 1, 2))
    e.virtual(o, 'CBasePlayerItem', 'GetItemInfo', B(e, .8), gi); return [o, e.player() * B(e, .8)]
def _killed(e): return [e.ent(effects=e.r.randrange(256)), 0, 0]
def _dreload(e): cglob(e); a = weap(e); ammo(e); e.wi(G_PLAYER + 0x614, a * B(e, .9)); w = weap(e, m_iId=0); e.virtual(w, 'CBasePlayerItem', 'UseDecrement', e.r.choice([0, 1, 7])); return [w, e.r.choice([10, 30, 1]), 4, e.r.uniform(1, 3)]
def _ddeploy(e): cl(e); cglob(e); w = weap(e); e.virtual(w, 'CBasePlayerItem', 'CanDeployClient', B(e, .7)); return [w, e.cstr('models/v_x.mdl'), 3, B(e)]
def _holster(e): cglob(e); return [weap(e), 0]
def _fb(e):
    if B(e): e.engine('RandomFloat', lambda a: e.rs.choice([-.5, .5, .4, .1, -.2, 0.0]))
    return [e.alloc(12), e.pev(e.player()) * B(e), e.r.randrange(1 << 20), *vec(e), *vec(e, 1), e.r.uniform(0, .2)]
def _swa(e): cl(e); cglob(e); e.wi(0x552C68, B(e)); return [weap(e), e.r.randrange(20), B(e, .8)]
def _fire(e): cl(e); cglob(e); w = weap(e); e.virtual(e.ru(w + 0xB0), 'CBasePlayer', 'GetGunPosition', lambda a: a[1], fn=lambda e, a: e.u.mem_write(a[1], struct.pack('<3f', 1, 2, 3))); e.stub('PLAYBACK_EVENT_FULL'); e.stub('CBasePlayer_SetAnimation'); s = e.alloc(8); e.wi(s, e.r.choice([0, 1, 2, 3])); return [w, s, s + 4, B(e)]
def _post(e):
    cl(e); cglob(e); items(e); w = weap(e, e.r.choice([1, 2, 3, 10, 11, 16, 17, 26, 28, 29])); ammo(e); a = weap(e, 30, m_iPrimaryAmmoType=9); e.wi(G_PLAYER + 0x614, a); e.stub('CBasePlayerWeapon_FireRemainingClient'); clset(e, 'GetViewModel', cent(e)); e.virtual(w, W, 'ShouldWeaponIdle', B(e)); return [w]
def _last(e): cglob(e); p = e.player(); a, b = weap(e), weap(e); e.virtual(a, 'CBasePlayerItem', 'CanHolster', B(e, .7)); e.set(p, 'CBasePlayer', m_pActiveItem=a * B(e, .8), m_pLastItem=b * B(e, .8)); return [p]
def _ck(*x): return lambda e: _last(e) + list(x)
def _mv(e): cl(e); cglob(e); return [pvec(e, 180)]
def _gun(e): cl(e); clset(e, 'EV_LocalPlayerViewheight', fn=lambda e, a: e.rs.random() < .7 and e.u.mem_write(a[0], struct.pack('<3f', *[e.rs.uniform(-30, 30) for i in range(3)]))); return [e.alloc(12), *vec(e)]
def _tl(e): cl(e); e.wi(0x552C68, B(e)); e.f(0x3A4CAC, .25); clset(e, 'EV_PlayerTrace', fn=lambda e, a: e.u.mem_write(a[4], struct.pack('<4i4f', 0, 0, 0, 0, *[e.rs.random() for i in range(4)]))); return [pvec(e), pvec(e), e.alloc(56)]
def _sm(e): cglob(e); return [e.edict(e.ent()), e.cstr('models/x.mdl')]
def _pbe(e): cglob(e); e.stub('CLIENT_PlaybackEvent'); return [1, e.edict(e.ent()), 7, 0.5, pvec(e), pvec(e), .1, .2, 3, 4, 1, 0]
OBJ = {1: 0x3A32E0, 2: 0x3A3CD8, 3: 0x3A35B8, 4: 0x3A2A18, 5: 0x3A3890, 6: 0x3A2048, 7: 0x3A3170, 8: 0x3A1D70, 9: 0x3A2478, 10: 0x3A14E0, 11: 0x3A17B8, 12: 0x3A1648, 13: 0x3A2748, 14: 0x3A3A00, 15: 0x3A3B70, 16: 0x3A1378, 17: 0x3A28B0, 18: 0x3A1EE0, 19: 0x3A1920, 20: 0x3A2D20, 21: 0x3A2E90, 22: 0x3A3000, 23: 0x3A3720, 24: 0x3A25E0, 25: 0x3A2318, 26: 0x3A21B0, 27: 0x3A1A90, 28: 0x3A1C00, 29: 0x3A2B80, 30: 0x3A3448}
def _init(e):
    cl(e); e.wi(0x5BDA60, B(e, .15)); vt = e.vtable(W); e.wi(G_PLAYER, vt); [e.wi(a, vt) for a in OBJ.values()]; e.virtual(G_PLAYER, 'CBasePlayerItem', 'GetItemInfo', 1, lambda e, a: e.u.mem_write(a[1] + 32, struct.pack('<i', [k for k, v in OBJ.items() if v == a[0]][0])))
    e.wi(G_GLOBALS, e.ru(G_GLOBALS) * B(e)); e.wi(G_ENGFUNCS + 4 * 122, 0x1234 * B(e)); return []
def _think(e):
    c = e.r.choice; cl(e); g = cglob(e); e.stub('HUD_InitClientWeapons'); items(e); e.nfake = 0x200; pv = e.alloc(0x2A4); e.wi(G_PLAYER + 4, pv); f, t, m = e.alloc(0xB4C), e.alloc(0xB4C), e.alloc(0x34); e.randomize(f, 0xB4C // 4, -100, 100); rbytes(e, m, 0x34); vt = e.vtable(W)
    ids = {1: 0x3A32E0, 2: 0x3A3CD8, 3: 0x3A35B8, 4: 0x3A2A18, 5: 0x3A3890, 6: 0x3A2048, 7: 0x3A3170, 8: 0x3A1D70, 9: 0x3A2478, 10: 0x3A14E0, 11: 0x3A17B8, 12: 0x3A1648, 13: 0x3A2748, 14: 0x3A3A00, 15: 0x3A3B70, 16: 0x3A1378, 17: 0x3A28B0, 18: 0x3A1EE0, 19: 0x3A1920, 20: 0x3A2D20, 21: 0x3A2E90, 22: 0x3A3000, 23: 0x3A3720, 24: 0x3A25E0, 25: 0x3A2318, 26: 0x3A21B0, 27: 0x3A1A90, 28: 0x3A1C00, 29: 0x3A2B80, 30: 0x3A3448}
    for i, a in ids.items():
        e.wi(a, vt); e.wi(a + 0xB8, i)
        if B(e, .9): e.wi(WPNS + 4 * i, a)
    ms = e.r.randrange(1, 101); e.b(m + 2, ms); C = f + 0xFC; id = c([0, 31, *range(1, 31), *range(1, 31), 2, 2, 2]); e.wi(C + 0x68, id); e.f(C + 0x40, c([-1.0, 0.0, 100.0])); e.f(t + 0xFC + 0x40, c([-1.0, 0.0, 100.0])); e.wi(0x5D34E4, c([0, 100])); e.wi(C + 0x88, c([0, 0, 0, 5])); e.wi(C + 0x18, c([0, 7, 7])); e.wi(C + 0x194, e.r.randrange(16)); e.f(C + 0x7C, c([-1.0, 0.0, .001, .5]))
    e.f(C + 0x1C4, float(e.r.randrange(1, 32)), float(e.r.randrange(200)), 0.0); [e.f(C + 0x1AC + 4 * i, e.r.uniform(-9, 99)) for i in range(6)]; [e.wi(C + 0x6C + 4 * i, e.r.randrange(99)) for i in range(4)]
    s = e.r.randrange(32); e.b(m + 0x21, c([0, s, s])); T = ms * .001
    for i in range(32):
        w = f + 0x2CC + 0x44 * i; e.wi(w, i if B(e, .8) else 0); e.f(w + 8, c([T - .001, T - 1, 5.0, 0.0, -1.0]), c([T - .001, .5, 0.0]), c([T - .001, .5, 0.0])); e.f(w + 0x1C, c([.5, 0.0, T - .001])); x = t + 0x2CC + 0x44 * i; e.randomize(x, 17); e.f(x + 0x20, c([-9999.0, .5, 0.0, T - .001])); e.f(x + 0x2C, c([0.0, T - 1, 5.0, -3.0]))
    e.wi(0x552C68, B(e)); e.wi(0x545A68, c([0, 3])); e.wi(C + 0x64, c([0, 3])); e.wi(0x562544, c([0, 100, 100, -1])); e.wi(0x548748, c([0, 0, 0, 1])); L = cent(e); clset(e, 'GetLocalPlayer', L * B(e, .9)); e.f(0x56D690, *vec(e, 180)); clset(e, 'EV_PlayerTrace', fn=lambda e, a: e.u.mem_write(a[4], struct.pack('<5f', 1, 2, 3, 4, 5)))
    clset(e, 'AngleVectors', fn=lambda e, a: [e.u.mem_write(x, struct.pack('<3f', *[e.rs.uniform(-1, 1) for _ in range(3)])) for x in a[1:]]); e.stub('CBasePlayer_Killed'); e.stub('CBasePlayer_Spawn'); old = e.ent(W); e.wi(G_PLAYER + 0x614, old); return [f, t, m, e.r.uniform(1, 1000), e.r.randrange(1 << 31)]
def _run(e): f, t, m = e.alloc(0xB4C), e.alloc(0xB4C), e.alloc(0x34); [rbytes(e, x, 0x34) for x in (t, t + 0x40, m)]; e.f(m + 4, *vec(e, 180)); e.f(t + 0x44, *vec(e)); rbytes(e, t + 0x98, 4); e.f(0x552C64, 40.0); e.stub('HUD_WeaponsPostThink', fn=lambda e, a: e.u.mem_write(0x552C68, struct.pack('<i', a[5]) if 0 else bytes(e.u.mem_read(0x552C68, 4)))); return [f, t, m, B(e), e.r.uniform(1, 1000), 55]
def _retire(e):
    cur = e.ent(W); e.set(cur, W, m_iId=5); e.virtual(cur, 'CBasePlayerItem', 'CanHolster', B(e, .9)); L = []
    for i in range(e.r.randrange(7)):
        k = e.r.choice([5, 6, 7, 8, 9]) if B(e, .3) else 10 + i; x = e.alloc(0xA8); s, p = e.r.randrange(5), e.r.choice([0, 1, 2, 19, 20, 20]); e.wi(x + 0x90, s, p, 0, 0, k); e.wi(0x548488 + 88 * s + 4 * p, x); L.append((s, p, x))
        if B(e, .9): w = e.ent(W); e.wi(WPNS + 4 * k, w); wt = e.r.randrange(30); e.virtual(w, 'CBasePlayerItem', 'GetItemInfo', 1, lambda e, a, wt=wt: e.u.mem_write(a[1] + 40, struct.pack('<i', wt))); e.virtual(w, 'CBasePlayerItem', 'CanDeployClient', B(e, .8))
    if B(e, .1): x = e.alloc(0xA8); e.wi(x + 0x90, 2, 21, 0, 0, 31); e.wi(0x548488 + 88 * 2, x)
    def nx(a):
        q = [(p, x) for s, p, x in L if s == a[0] and p > a[1] and e.ru(0x548488 + 88 * s + 4 * p) == x]; return min(q)[1] if q else 0
    e.stub('WeaponsResource_GetNextActivePos', nx); p = e.player(); e.set(p, 'CBasePlayer', m_pActiveItem=cur * B(e, .8)); return [p * B(e, .9), cur]
P = 'CBasePlayerWeapon_'
CASES = [case(n, _self, n=4) for n in 'CBaseEntity_Return2 CBaseEntity_ReturnTRUE CSMG_GetMaxSpeed CAK47_GetMaxSpeed CAUG_GetMaxSpeed CC4_iItemSlot CHEGrenade_iItemSlot CKnife_iItemSlot CM249_GetMaxSpeed CM3_GetMaxSpeed CP90_GetMaxSpeed CWeapon_GetMaxSpeed CShield_GetMaxSpeed'.split()] + [
    case('HUD_PrepEntity', _prep), case('ClientAlertMessage', lambda e: _alert(e) + [1, e.cstr('some text 100%%\n')], n=2), case('CBaseEntity_KilledClient', _killed, n=5), case('ClientSide_DefaultReload', _dreload), case('ClientSide_DefaultDeploy', _ddeploy, n=40), case(P + 'HolsterClient', _holster, n=5), case('ClientSide_FireBullets3', _fb), case(P + 'SendWeaponAnimClient', _swa, n=40), case(P + 'FireRemainingClient', _fire), case(P + 'ItemPostFrameClient', _post, n=1500),
    case('ClientSide_SelectLastItem', _last, n=60), case('CBasePlayer_ClientKilled', _ck(0, 0), n=20), case('CBasePlayer_ClientSpawn', _ck(), n=20), case('UTIL_MakeVectors', _mv, n=20), case('ClientSide_GetGunPosition', _gun, n=40), case('ClientSide_TraceLine', _tl, n=40), case('SET_MODEL_', _sm, n=20), case('PLAYBACK_EVENT_FULL', _pbe, n=20), case('HUD_InitClientWeapons', _init, n=60),
    case('HUD_WeaponsPostThink', _think, n=400), case('HUD_PostRunCmd', _run, n=40), case('ClientSide_RetireWeapon', _retire, n=400)]
size(a18D520=46, a18F330=0xDD, a18F410=0x154)
