from test_player_dmg_c21 import *
from test_player_dmg_c21 import _players, _kwn
def hints(e, p):
    e.set(p, 'CBasePlayer', m_bShowHints=B(e, 0.8), m_hintMessageQueue=struct.pack('<3i', e.r.choice([0, 3, 7, 8]), 0, e.r.randrange(0, 8)))
def _td(e):
    world(e); find_by_class(e); clientside(e, 0.03); l = _players(e, 3); p, q, z = l; t = e.rf(e.globals); g = e.gamerules()
    for x in l:
        e.virtual(x, 'CBaseEntity', 'IsPlayer', B(e, 0.95)); e.virtual(x, 'CBaseEntity', 'IsAlive', B(e, 0.95)); hints(e, x)
        e.set(e.pev(x), 'entvars_t', origin=vec(e), deadflag=0)
    e.virtual(g, 'CHalfLifeMultiplay', 'FPlayerCanTakeDamage', B(e, 0.8)); e.virtual(g, 'CHalfLifeMultiplay', 'IsMultiplayer', B(e))
    gun = e.ent(); e.wi(gun + 0xB8, e.r.randrange(1, 31)); e.wu(q + 0x614, e.r.choice([gun, gun, gun, gun, 0])); s = e.alloc(0x60); e.wu(s, e.vtable('CShotStats', 8)); e.wu(0x552B08, s)
    e.set(e.pev(p), 'entvars_t', velocity=vec(e, e.r.choice([100, 400])), armorvalue=e.r.choice([0.0, 100.0, 100.0, 5.0, 2.0, 37.5]), weapons=e.r.choice([0, 0, 4]), health=e.r.choice([100.0, 30.0, 50.0]), flags=e.r.choice([8, 8, 0x4008]))
    kind = e.r.choice([0, 0, 0, 0, 2, 2, 2, 0x20, 0x4000, 0x40, 0x1000000, 0x1000000, 0x1000000, 0x1000040, 0x1018000, 0x10002])
    e.set(p, 'CBasePlayer', m_LastHitGroup=e.r.choice([0, 1, 2, 3, 4, 5, 6, 7, 8]), m_iKevlar=e.r.choice([0, 1, 2, 2]), m_bIsVIP=B(e, 0.2), m_flDisplayHistory=e.r.choice([0, 0, 0x200]), m_bitsDamageType=1, m_rgbTimeBasedDamage=[5] * 8)
    e.set(q, 'CBasePlayer', m_flLastAttackedTeammate=t - e.r.choice([0.1, 0.5, 0.7, 5.0]))
    e.cvar(mp_friendlyfire=float(B(e)))
    for n in ('CBasePlayer_SetAnimation', 'CBasePlayer_Pain', 'LogAttack'): e.stub(n)
    e.stub('CBaseMonster_TakeDamage', B(e, 0.8), lambda e, a: e.f(e.pev(p) + 0x160, e.rs.choice([0.0, -5.0, 60.5])))
    nade = e.ent('CGrenade', classname=e.r.choice(['grenade', 'grenade', 'grenade', 'env_explosion']), origin=vec(e)); e.set(nade, 'CGrenade', m_iTeam=e.r.choice([1, 2]))
    infl = e.r.choice([q, nade, nade, nade]) if kind & 0x1000040 else e.r.choice([q, q, q, nade]); att = e.r.choice([p, q, q, q, q, q, q, nade])
    return [p, e.pev(infl), e.pev(att), e.r.choice([5.0, 12.0, 20.0, 25.0, 33.3, 60.0, 100.0, 150.0, -8.0]), kind]
def item(e, p, id=None, cls='CBasePlayerItem'):
    it = e.ent(cls, vt=e.vtable(cls, 110)); e.set(it, 'CBasePlayerItem', m_iId=e.r.randrange(1, 31) if id is None else id, m_pPlayer=p); return it
def _pack(e):
    p = e.player(origin=vec(e), angles=vec(e, 90), velocity=vec(e)); clientside(e); g = e.gamerules()
    e.virtual(g, 'CHalfLifeMultiplay', 'DeadPlayerWeapons', e.r.choice([9, 10, 10, 10, 10])); e.virtual(g, 'CHalfLifeMultiplay', 'DeadPlayerAmmo', e.r.choice([10, 10, 12]))
    for i in range(6):
        nxt = 0
        for k in range(e.r.choice([0, 1, 2])):
            it = item(e, p, e.r.choice([None, 0, 40])) if B(e, 0.1) else item(e, p); id = e.ri(it + 0xB8); e.wu(it + 0xB4, nxt); nxt = it; w = e.r.randrange(0, 40); e.wu(0x527D40 + 0x2C * id + 8, e.r.choice([e.cstr('9mm'), e.cstr('9mm'), e.strs]))
            e.virtual(it, 'CBasePlayerItem', 'iItemSlot', e.r.choice([1, 2, 2, 3])); e.virtual(it, 'CBasePlayerItem', 'PrimaryAmmoIndex', e.r.randrange(1, 9))
            e.virtual(it, 'CBasePlayerItem', 'GetItemInfo', B(e, 0.9), lambda e, a, w=w: e.u.mem_write(a[1] + 0x28, struct.pack('<i', w)))
        e.wu(p + 0x5FC + 4 * i, nxt)
    e.set(p, 'CBasePlayer', m_rgAmmo=[e.r.choice([0, 30, 60]) for _ in range(32)]); box = e.ent('CWeaponBox')
    e.stub('CBaseEntity_Create', box); e.stub('CWeaponBox_PackWeapon', 1); e.stub('MaxAmmoCarry', e.r.choice([-1, 120, 120, 120])); e.stub('CWeaponBox_GiveAmmo', 1); e.stub('CBasePlayer_RemoveAllItems'); return [p]
def _default(e):
    p = e.player(); e.set(p, 'CBasePlayer', m_iTeam=e.r.randrange(0, 4), m_bIsVIP=B(e), m_bHasPrimary=1); cvarval(e, 0x37D6B4, e.r.uniform(1, 9)); cvarval(e, 0x37D6C8, e.r.uniform(1, 9))
    e.stub('CBasePlayer_RemoveAllItems'); e.stub('CBasePlayer_GiveNamedItem'); return [p]
def _remove(e):
    world(e); find_by_class(e); clientside(e); p = e.player(weapons=-1, viewmodel=5, weaponmodel=6, body=1); l = []
    e.b(0x5523F4, 1, 1, 1); e.set(p, 'CBasePlayer', m_bHasDefuser=B(e), m_bHasC4=B(e), m_rgAmmo=[7] * 32, m_pLastItem=5)
    e.f(p + 0x88, *e.r.choice([(0.0, 0.0, 0.0), (0.0, 1.0, 0.0), (2.0, 0.0, 0.0)])); e.wi(p + 0x720, 1)
    for i in range(6):
        nxt = 0
        for k in range(e.r.choice([0, 1, 2])): it = item(e, p); e.wu(it + 0xB4, nxt); nxt = it; l.append(it)
        e.wu(p + 0x5FC + 4 * i, nxt)
    e.wu(p + 0x614, e.r.choice(l + [0])); return [p, B(e)]
def _icon(e):
    p = e.player(); clientside(e); e.set(p, 'CBasePlayer', m_bHasC4=B(e, 0.8), m_iTeam=e.r.randrange(0, 4), m_iMenu=e.r.randrange(0, 14), m_flDisplayHistory=e.r.choice([0, 0, 0xFF0000])); hints(e, p)
    e.virtual(p, 'CBaseEntity', 'IsAlive', B(e, 0.8)); e.wu(0x55209C, e.cstr(e.r.choice(['cs_training', 'de_dust']))); e.stub('ClientUI_Command'); e.stub('CBasePlayer_SetScoreboardAttributes'); return [p]
def _bar(e):
    world(e); find_by_class(e); l = [e.player(iuser1=e.r.choice([0, 4, 4]), iuser2=e.r.randrange(0, 4)) for _ in range(e.r.randrange(1, 5))]
    if B(e, 0.1): e.wu(e.pev(l[-1]) + 0x208, e.r.choice([0, e.edict(e.ents[0])]))
    if B(e, 0.1): e.engine('FindEntityByString', e.r.choice([0, e.edict(e.ents[0])]))
    return [l[0], e.r.randrange(0, 40)]
CASES = [case('CBasePlayer_TakeDamage', _td), case('CBasePlayer_PackDeadPlayerItems', _pack), case('CBasePlayer_GiveDefaultItems', _default), case('CBasePlayer_RemoveAllItems', _remove),
    case('CBasePlayer_SetBombIcon', lambda e: _icon(e) + [B(e)]), case('CBasePlayer_SetProgressBarTime', _bar), case('CBasePlayer_SendFOV', lambda e: [e.player(), e.r.randrange(10, 100)]), case('GetWeaponName', _kwn)] + [
    case(n, _icon) for n in ('BombTargetFlash_Set', 'RescueZoneIcon_Set', 'RescueZoneIcon_Clear', 'EscapeZoneIcon_Set', 'EscapeZoneIcon_Clear', 'VIP_SafetyZoneIcon_Set', 'VIP_SafetyZoneIcon_Clear')]
