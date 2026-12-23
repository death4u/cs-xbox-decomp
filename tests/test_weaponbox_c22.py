from c22lib import *
from test_weapons_c22 import ammo
sizes(F139080=111, F1390F0=168, F1392A0=9, F139340=22, F13A500=772)
def am(e): o = e.ent('CBasePlayerAmmo', origin=vec(e), effects=e.r.choice([0, 0x80, 0x82])); client(e, 0.2); g = rules(e, IsMultiplayer=chance(e), FlAmmoRespawnTime=33.0, AmmoShouldRespawn=e.r.choice([3, 4])); ret_vec(e, g, 'CHalfLifeMultiplay', 'VecAmmoRespawnSpot', vec(e)); return o
def _a(e): return [am(e)]
def _atouch(e): o = am(e); p = e.player(); e.virtual(p, 'CBaseEntity', 'IsPlayer', chance(e, 0.9)); e.virtual(o, 'CBasePlayerAmmo', 'AddAmmo', chance(e)); e.wi(0x527A90, e.r.randrange(2)); return [o, p]
def _give(e):
    o = am(e); w = weapon(e); p = e.pl; e.virtual(p, 'CBaseEntity', 'IsPlayer', chance(e, 0.9)); e.virtual(p, 'CBaseEntity', 'GiveAmmo', e.r.choice([-1, 0, 5, 5]))
    s = e.r.choice([-1, 1, 1, 2, 5, 6]); e.set(p, 'CBasePlayer', m_iWeaponSlot=s, m_rgpPlayerItems=[e.r.choice([0, w, w]) for _ in range(6)]); item_info(e, e.get(w, 'CBasePlayerItem', 'm_iId'), clip=e.r.choice([0, 7, 30, -1])); return [o, p]
def box(e, n=None):
    """a weapon box with some weapons and ammo; e.items = the weapons"""
    b = e.ent('CWeaponBox', origin=vec(e), flags=e.r.choice([0x200, 0x200, 0x208, 0]) if n is None else 0x200); e.items = []; p = None; ids = [28, 17, 1, 10, 2, 6, 29, 4, 26]; sl = []
    for i in range(6):
        c = []
        for _ in range(e.r.choice([0, 0, 1, 1, 2])):
            w = weapon(e, i=e.r.choice(ids), player=p); p = e.pl; e.set(w, 'CBasePlayerItem', m_pPlayer=0); e.set(e.pev(w), 'entvars_t', classname=e.string(e.r.choice(['weapon_ak47', 'weapon_c4', 'weapon_m3', 'weapon_glock18']) if i != 5 else 'weapon_c4')); c.append(w)
        for x, y in zip(c, c[1:] + [0]): e.set(x, 'CBasePlayerItem', m_pNext=y)
        sl.append(c[0] if c else 0); e.items += c
    if p is None: weapon(e)
    e.set(b, 'CWeaponBox', m_rgpPlayerItems=sl, m_cAmmoTypes=e.r.choice([0, 3, 31, 32, 33])); names = e.r.sample(AMMO, e.r.randrange(5))
    if chance(e, 0.1): names = AMMO + ['x%d' % i for i in range(17)]
    e.set(b, 'CWeaponBox', m_rgiszAmmo=[0] + [e.string(x) for x in names], m_rgAmmo=[0] + [e.r.choice([0, 5, 30, 120]) for _ in names]); client(e, 0.15); return b
def _box(e): return [box(e)]
def _bkv(e): return [box(e), keyvalue(e, ['9mm', 'buckshot', '57mm'])]
def pick(e, use):
    b = box(e); p = e.pl; q = e.r; e.r = random.Random(e.r.random()); held = []
    for i in range(6): w = weapon(e, i=e.r.choice([28, 17, 1, 10, 2]), player=p) if e.r.random() < 0.35 else 0; held.append(w)
    client(e, 0.15); e.wi(0x552BA8, e.r.randrange(2)); e.set(e.pev(p), 'entvars_t', weapons=e.r.choice([0, 0, 0, 4]) if held[1] else 0, deadflag=e.r.choice([0, 0, 0, 1]), netname=e.string('joe'))
    if not held[1]: e.wi(0x552BA8, 0)
    e.set(p, 'CBasePlayer', m_rgpPlayerItems=held, m_iTeam=e.r.choice([1, 1, 1, 2]), m_bShowHints=e.r.randrange(2), m_flDisplayHistory=e.r.choice([0, 0x1000]), m_iHintCount=e.r.choice([0, 7, 8]), m_iHintTail=e.r.choice([0, 7]), m_bIsVIP=e.r.choice([0, 0, 0, 0, 0, 0, 1]))
    for x in [p]: e.virtual(x, 'CBaseEntity', 'IsPlayer', chance(e, 0.95)); e.virtual(x, 'CBaseEntity', 'IsAlive', chance(e, 0.95)); e.virtual(x, 'CBaseEntity', 'AddPlayerItem', lambda a: e.rs.random() < 0.7); e.virtual(x, 'CBaseEntity', 'GiveAmmo', 3)
    pl = [p] + [e.player(deadflag=e.r.choice([0, 0, 1]), flags=e.r.choice([8, 8, 0x80000000])) for _ in range(3)]; e.r.shuffle(pl); l = [e.edict(x) for x in pl]
    for x in pl:
        if x != p: e.set(x, 'CBasePlayer', m_iTeam=e.r.choice([1, 1, 2])); e.virtual(x, 'CBaseEntity', 'IsPlayer', chance(e, 0.9))
    e.engine('FindEntityByString', lambda a: 0 if a[0] == l[-1] else l[l.index(a[0]) + 1] if a[0] else l[0])
    def drop(e, a):
        for i in range(6):
            w = e.ru(p + 0x5FC + 4 * i)
            if w and e.cs(a[1]) == e.cs(e.strs + e.ru(e.pev(w))) and e.rs.random() < 0.8: e.wi(p + 0x5FC + 4 * i, 0); break
    e.stub('CBasePlayer_DropPlayerItem', fn=drop); e.stub('CBasePlayer_SetBombIcon'); m = e.alloc(0x40); e.wu(0x552A8C, m); e.wu(m, e.vtable('CBotManager'), 5, 6, 7); e.stub('CBasePlayer_SwitchWeapon', 1)
    for i in range(1, 6): item_info(e, i, e.cstr(AMMO[i]))
    return [b, p] + use
def _touch(e): return pick(e, [])
def _use(e): return pick(e, [0, 3, 0.0])
def _pick(e): return pick(e, [chance(e)])
def _pack(e):
    b = box(e); w = e.r.choice(e.items) if e.items and chance(e, 0.3) else weapon(e, player=e.pl); p = e.pl; e.set(w, 'CBasePlayerItem', m_pPlayer=e.r.choice([0, p, p])); e.set(p, 'CBasePlayer', m_pActiveItem=e.r.choice([0, w]))
    e.virtual(p, 'CBaseEntity', 'RemovePlayerItem', chance(e, 0.8)); e.virtual(w, 'CBasePlayerItem', 'iItemSlot', e.r.randrange(6)); return [b, w]
def _has(e): return _pack(e)
def _packammo(e):
    b = box(e)
    for i in range(1, 6): item_info(e, i, e.cstr(AMMO[i]))
    return [b, e.r.choice([0] + [e.string(x) for x in AMMO[:7]]), e.r.choice([-1, 0, 5, 30])]
def _ga(e): return [box(e), e.r.choice([0, 0, 5, 30]), e.cstr(e.r.choice(AMMO + ['9MM', 'zz', 'zz'])), e.r.choice([30, 120, 0]), e.r.choice([0, e.alloc(4)])]
def arm(e):
    o = e.ent('CArmoury', origin=vec(e), effects=0x81); client(e, 0.2); e.set(o, 'CArmoury', m_iItem=e.r.randrange(-1, 21), m_iCount=e.r.choice([-1, 0, 1, 5]), m_iInitialCount=e.r.choice([1, 5, 20]), m_bAlreadyCounted=e.r.randrange(2)); g = rules(e)
    e.set(g, 'CHalfLifeMultiplay', m_iTotalGunCount=e.r.randrange(1, 9), m_iTotalGrenadeCount=e.r.randrange(1, 9), m_iTotalArmourCount=e.r.randrange(1, 9), m_iNumTerrorist=e.r.randrange(0, 9)); return o
def _arm(e): return [arm(e)]
def _armtouch(e):
    o = arm(e); weapon(e); p = e.pl; client(e, 0.1); e.set(p, 'CBasePlayer', m_bIsVIP=chance(e, 0.1), m_bHasPrimary=chance(e, 0.3), m_iKevlar=e.r.randrange(3), m_rgAmmo=[e.r.randrange(3) for _ in range(32)]); e.virtual(p, 'CBaseEntity', 'IsPlayer', chance(e, 0.95)); e.stub('CBasePlayer_GiveNamedItem'); return [o, p]
CASES = saverest('CWeaponBox') + [case('CBasePlayerAmmo_SpawnClip', _a, n=20), case('CBasePlayerAmmo_PrecacheClip', _a, n=20), case('CBuckShotAmmo_Spawn', _a, n=20), case('CBuckShotAmmo_Precache', _a, n=20)] + [case(n, _give, n=60) for n in ('C9MMAmmo_AddAmmo', 'CBuckShotAmmo_AddAmmo', 'C556NatoAmmo_AddAmmo', 'C556NatoBoxAmmo_AddAmmo', 'C762NatoAmmo_AddAmmo', 'C45ACPAmmo_AddAmmo', 'C50AEAmmo_AddAmmo', 'C338MagnumAmmo_AddAmmo', 'C57MMAmmo_AddAmmo', 'C357SIGAmmo_AddAmmo')] + [
    case('CBasePlayerAmmo_Spawn', _a, n=40), case('CBasePlayerAmmo_Respawn', _a, n=30), case('CBasePlayerAmmo_Materialize', _a, n=40), case('CBasePlayerAmmo_DefaultTouch', _atouch, n=80),
    case('CWeaponBox_ObjectCaps', _box, n=3), case('CWeaponBox_PickupDot', _box, n=3), case('CWeaponBox_PickupRadius', _box, n=3), case('CWeaponBox_Use', _use, n=100), case('CWeaponBox_Precache', _box, n=20), case('CWeaponBox_KeyValue', _bkv, n=80), case('CWeaponBox_Spawn', _box, n=20), case('CWeaponBox_Kill', _box, n=40),
    case('CWeaponBox_Touch', _touch, n=100), case('CWeaponBox_PickUp', _pick, n=600), case('CWeaponBox_PackWeapon', _pack), case('CWeaponBox_PackAmmo', _packammo, n=100), case('CWeaponBox_GiveAmmo', _ga, n=300), case('CWeaponBox_HasWeapon', _has, n=80), case('CWeaponBox_SetObjectCollisionBox', _box, n=20),
    case('CArmoury_Spawn', _arm), case('CArmoury_Restart', _arm), case('CArmoury_Precache', _arm), case('CArmoury_ArmouryTouch', _armtouch, n=500), case('weaponbox', class_ptr, n=30)]
CASES += class_cases('GetClassPtr_C9MMAmmo', 'ammo_9mm', 'GetClassPtr_CBuckShotAmmo', 'ammo_buckshot', 'GetClassPtr_C556NatoAmmo', 'ammo_556nato', 'GetClassPtr_C556NatoBoxAmmo', 'ammo_556natobox', 'GetClassPtr_C762NatoAmmo', 'ammo_762nato', 'GetClassPtr_C45ACPAmmo', 'ammo_45acp', 'GetClassPtr_C50AEAmmo', 'ammo_50ae', 'GetClassPtr_C338MagnumAmmo', 'ammo_338magnum', 'GetClassPtr_C57MMAmmo', 'ammo_57mm', 'GetClassPtr_C357SIGAmmo', 'ammo_357sig')
