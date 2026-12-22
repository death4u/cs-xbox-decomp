from test_player_think_c21 import *
def vt(e, p): return e.edict(p)
def _post(e):
    clientside(e, 0.02); world(e); t = T(e); g = rules(e); bots(e); e.wi(0x5425D4, B(e, 0.05)); e.f(e.globals + 4, 0.01); s = e.alloc(0x40); sp = e.r.choice([[0.0, 0.0, 5.0], [10.0, 0.0, 0.0], [0.0, 10.0, 0.0]])
    p = e.player(flags=e.r.choice([8, 0x208, 0x208]), health=e.r.choice([0.0, 5.0, 100.0]), velocity=sp, waterlevel=e.r.choice([0, 1, 2]), watertype=e.r.choice([-1, -1, -3]), gaitsequence=e.r.choice([5, 3]), weaponmodel=e.r.choice([0, 0, 7]), button=0x15, modelindex=3)
    e.virtual(p, 'CBaseEntity', 'IsAlive', lambda a: e.rs.random() < 0.95); tank(e, p); e.virtual(e.ents[-1], 'CBaseEntity', 'OnControls', B(e, 0.7)); e.virtual(g, 'CHalfLifeMultiplay', 'FlPlayerFallDamage', e.r.choice([0.0, 3.0, 50.0])); e.virtual(g, 'CHalfLifeMultiplay', 'IsMultiplayer', B(e)); e.wi(0x5425CC, 44)
    e.set(p, 'CBasePlayer', m_flFallVelocity=e.r.choice([0.0, 64.0, 65.0, 249.0, 250.0, 500.0, 600.0]), m_flNextAttack=e.r.choice([0.5, 0.0, 0.005]))
    for i in range(6):
        nxt = 0
        for k in range(e.r.choice([0, 1, 1, 2])):
            it = item(e, p, cls='CBasePlayerWeapon'); e.virtual(it, 'CBasePlayerItem', 'GetWeaponPtr', e.r.choice([it, it, it, 0])); e.virtual(it, 'CBasePlayerWeapon', 'UseDecrement', B(e, 0.9)); f = lambda: e.r.choice([1.0, 0.005, -0.5, -0.995, -2.0])
            e.set(it, 'CBasePlayerWeapon', m_flNextPrimaryAttack=f(), m_flNextSecondaryAttack=f(), m_flTimeWeaponIdle=e.r.choice([1000.0, f()])); e.wu(it + 0xB4, nxt); nxt = it
        e.wu(p + 0x5FC + 4 * i, nxt)
    for n in ('CBasePlayer_ItemPostFrame', 'EMIT_SOUND_DYN', 'CBasePlayer_SetAnimation', 'CSoundEnt_InsertSound', 'CBaseAnimating_StudioFrameAdvance', 'CBasePlayer_UpdatePlayerSound', 'CBasePlayer_StudioProcessGait'): e.stub(n)
    return [p]
def _valid(e):
    w = world(e); p = e.player(); q = e.player(); o = e.ent(); s = e.ent(origin=vec(e)); e.virtual(s, 'CBaseEntity', 'IsTriggered', B(e, 0.9)); e.virtual(p, 'CBaseEntity', 'IsPlayer', 1); e.virtual(q, 'CBaseEntity', 'IsPlayer', 1)
    l = e.r.sample([p, q, o], e.r.randrange(0, 4)); e.stub('UTIL_FindEntityInSphere', lambda a: (lambda k: l[k] if k < len(l) else 0)(l.index(a[0]) + 1 if a[0] in l else 0), lambda e, a: e.f(a[3], 12.5)); return [e.alloc(4), p, s]
def _nullent2(e): w = world(e); o = e.ent(); q = e.ent(); e.wu(e.pev(q) + 0x208, 0); return [e.r.choice([0, w, o, q])]
def _spot(e):
    w = world(e); find_by_class(e); p = e.player(); g = rules(e); coop = B(e, 0.2); e.virtual(g, 'CHalfLifeMultiplay', 'IsCoOp', coop); e.virtual(g, 'CHalfLifeMultiplay', 'IsDeathmatch', B(e, 0.9)); e.set(p, 'CBasePlayer', m_iTeam=e.r.choice([0, 1, 1, 1, 2, 2, 2]), m_bIsVIP=B(e, 0.2))
    zero = B(e, 0.15); free = e.r.choice([0.0, 0.5, 0.5]); S = {'info_player_start': [], 'info_player_deathmatch': [], 'info_player_coop': [], 'info_vip_start': []}; d = {}
    for n in S:
        for k in range(e.r.choice([0, 1, 2, 4, 5])):
            o = e.ent(classname=n, origin=[0.0, 0.0, 0.0] if zero else e.r.choice([[1.0, 2.0, 3.0], [0.0, 0.0, 3.0], [0.0, 4.0, 0.0]]), targetname=e.string(e.r.choice(['spotx', 'other']))); S[n].append(o); d[o] = (int(zero or e.r.random() < free), e.r.choice([5.0, 9.0, 9.0, 100.0, 1.0, 400.0]))
    e.wu(0x527888, 0); e.wu(0x52788C, e.r.choice([0] + S['info_player_start'])); e.wu(0x527A98, e.r.choice([0] + S['info_player_deathmatch'])); e.wi(e.globals + 0x10, e.r.choice([0, 0, e.string('spotx'), e.string('none')]))
    e.stub('IsSpawnPointValid', lambda a: d[a[2]][0], lambda e, a: e.u.mem_write(a[0], struct.pack('<f', d[a[2]][1])))
    # the original's std::vector: a plain bump heap that the C does not use
    heap = e.alloc(0x2000); e.ignore(heap, 0x2000); st = [heap]
    def malloc(u):
        sp = u.reg_read(UC_X86_REG_ESP); r, n = struct.unpack('<2I', u.mem_read(sp, 8)); u.reg_write(UC_X86_REG_EAX, st[0]); st[0] += n + 15 & -16; u.reg_write(UC_X86_REG_ESP, sp + 4); u.reg_write(UC_X86_REG_EIP, r)
    def free_(u):
        sp = u.reg_read(UC_X86_REG_ESP); r = struct.unpack('<I', u.mem_read(sp, 4))[0]; u.reg_write(UC_X86_REG_ESP, sp + 4); u.reg_write(UC_X86_REG_EIP, r)
    if e.side == 'orig': e.mc.hook(0x22D86A, malloc); e.mc.hook(0x22C609, free_)
    return [p]
def _attr(e):
    world(e); l = [e.player(deadflag=e.r.choice([0, 1])) for _ in range(4)]; e.wi(0x5529C0, e.r.choice([0, 80, 80, 80]))
    for x in l: e.set(x, 'CBasePlayer', m_iTeam=e.r.choice([1, 2, 3]), m_bHasC4=B(e), m_bIsVIP=B(e))
    e.wi(e.globals + 0x90, e.r.choice([0, 3, 4, 6])); return [l[0], l[1]]
def _score(e):
    a = _attr(e); 
    if B(e, 0.3): e.wi(e.edict(e.ents[3]), 1)
    if B(e, 0.2): e.wu(e.pev(e.ents[2]) + 0x208, e.r.choice([0, e.edict(e.ents[0])]))
    return [a[0], e.r.choice([0, 0, a[1]])]
def _prec(e): clientside(e); e.wi(0x5425E4, B(e), B(e)); e.wi(0x37BAD0, B(e)); e.wi(0x552998, 9); return [e.player()]
def _save(e): clientside(e); e.stub('CBaseMonster_Save', B(e)); e.stub('CSave_WriteFields', 1); return [e.player(), e.alloc(16)]
def _rest(e):
    clientside(e); e.stub('CBaseAnimating_Restore', B(e, 0.8)); e.stub('CRestore_ReadFields', [1 if B(e, 0.8) else 0, 7]); sd = e.alloc(0x600); e.wu(e.globals + 0x9C, sd); e.wi(sd + 0x52C, B(e)); e.w(sd + 0x530, b'lmark\0'); sp = e.ent(origin=vec(e), angles=vec(e)); e.stub('EntSelectSpawnPoint', e.edict(sp)); e.stub('CBasePlayer_SetScoreboardAttributes')
    p = e.player(v_angle=vec(e), flags=e.r.choice([8, 0x4008]), modelindex=6); e.set(p, 'CBasePlayer', m_flDisplayHistory=-1); return [p, e.alloc(16)]
def _reset(e):
    world(e); find_by_class(e); p = e.player(frags=5.0); e.set(p, 'CBasePlayer', m_iTeam=e.r.choice([1, 2, 2]), m_iAccount=500, m_iDeaths=3, m_bNotKilled=1); e.f(0x37D65C, e.r.choice([800.0, 100.0, 20000.0, 799.0, 16000.0]))
    if B(e): z = e.ent(classname='func_escapezone')
    if B(e, 0.2): e.engine('FindEntityByString', e.r.choice([0, e.edict(e.ents[0])]))
    return [p]
def inv(e, p):
    l = []
    for i in range(6):
        nxt = 0
        for k in range(e.r.choice([0, 1, 2])): it = item(e, p); e.set(e.pev(it), 'entvars_t', classname=e.string(e.r.choice(['weapon_a', 'weapon_b', 'weapon_c']))); e.wu(it + 0xB4, nxt); nxt = it; l.append(it); e.virtual(it, 'CBasePlayerItem', 'CanHolster', B(e, 0.8))
        e.wu(p + 0x5FC + 4 * i, nxt)
    e.wu(p + 0x614, e.r.choice(l + [0])); e.wu(p + 0x61C, e.r.choice(l + [0])); return l
def _sel(e): clientside(e); p = e.player(); inv(e, p); return [p, e.r.choice([0] + [e.cstr('weapon_' + c) for c in 'abcdabc'])]
def _last(e): clientside(e); p = e.player(); inv(e, p); e.stub('ClientSide_SelectLastItem'); return [p]
def _hasw(e): clientside(e); p = e.player(); e.wu(p + 0x5FC + 4 * e.r.randrange(0, 6), e.r.choice([0, 5])); return [p]
def _team(e): clientside(e); p = e.player(); e.w(p + 0x858, b'CT\0'); 
def _teamid(e):
    clientside(e); p = e.player(); e.w(p + 0x858, b'CT\0')
    if B(e, 0.2): e.wu(p + 4, 0)
    return [p]
def _spray(e): e.stub('EMIT_SOUND_DYN'); return [e.ent(frame=5.0), e.pev(e.player(origin=vec(e), v_angle=vec(e)))]
def _trace(e, h):
    e.engine('TraceLine', fn=lambda e, a, f=e.r.choice([0.5, 0.5, 1.0]): e.u.mem_write(a[4], struct.pack('<4i8fIi', 0, 0, 0, 0, f, *[1.0] * 7, h, 0)))
def _sthink(e):
    angvec(e); world(e); o = e.player(); n = e.r.choice([-1, 1, 3, 6]); e.wi(o + 0x850, n); s = e.ent(owner=e.r.choice([0, e.edict(o), e.edict(o), e.edict(o)]), origin=vec(e), angles=vec(e), frame=e.r.choice([0.0, 2.0, 5.0]), targetname=5); _trace(e, 0)
    for f in ('UTIL_DecalTrace', 'UTIL_PlayerDecalTrace', 'CBaseEntity_UpdateOnRemove'): e.stub(f)
    return [s]
def _bspray(e): angvec(e); world(e); o = e.player(); s = e.ent(owner=e.edict(o), origin=vec(e), angles=vec(e)); _trace(e, 0); e.wi(0x5425C8, B(e, 0.3)); e.cvar(violence_hblood=float(B(e))); e.stub('UTIL_DecalTrace'); return [s]
def _fwd(e): angvec(e); w = world(e); o = e.ent(); p = e.player(origin=vec(e), v_angle=vec(e), view_ofs=vec(e, 50)); _trace(e, e.r.choice([0, e.edict(w), e.edict(o), e.edict(o)])); return [p]
def _flash(e): clientside(e); g = rules(e); e.virtual(g, 'CHalfLifeMultiplay', 'FAllowFlashlight', B(e, 0.8)); p = e.player(weapons=e.r.choice([0, -1 << 31, -1 << 31]), effects=e.r.choice([0, 8, 0xFF])); e.wi(p + 0x400, 77); e.stub('EMIT_SOUND_DYN'); return [p]
def _ipf(e): clientside(e); p = e.player(); tank(e, p); e.set(p, 'CBasePlayer', m_flNextAttack=e.r.choice([-1.0, 0.0, 1.0]), m_pActiveItem=e.r.choice([0, item(e, p)])); return [p]
def _ammo(e): clientside(e); p = e.player(); e.set(p, 'CBasePlayer', m_rgAmmo=[e.r.choice([0, 30, 253, 254, 300, -2]) for _ in range(32)], m_rgAmmoLast=[e.r.choice([0, 30]) for _ in range(32)]); return [p]
def _aidx(e):
    clientside(e)
    for i in range(1, 32): e.wu(0x5282C0 + 8 * i, e.r.choice([0, 0, e.cstr('9mm'), e.cstr('45ACP'), e.cstr('x%d' % i)]))
    return [e.r.choice([0, e.cstr('9MM'), e.cstr('45acp'), e.cstr('50AE'), e.cstr('x31')])]
CASES = [case('CBasePlayer_PostThink', _post, n=300), case('IsSpawnPointValid', _valid), case('FNullEnt_Entity', _nullent2), case('EntSelectSpawnPoint', _spot, n=500), case('CBasePlayer_SendScoreAttrib', _attr), case('CBasePlayer_SetScoreboardAttributes', _score), case('CBasePlayer_Precache', _prec), case('CBasePlayer_Save', _save),
    case('CBasePlayer_Restore', _rest), case('CBasePlayer_Reset', _reset), case('CBasePlayer_SelectItem', _sel, n=300), case('CBasePlayer_SelectLastItem', _last), case('CBasePlayer_HasWeapons', _hasw), case('CBasePlayer_TeamID', _teamid), case('CSprayCan_Spawn', _spray), case('CSprayCan_Think', _sthink), case('CBloodSplat_Spawn', _spray), case('CBloodSplat_Spray', _bspray),
    case('FindEntityForward', _fwd), case('CBasePlayer_FlashlightIsOn', _flash), case('CBasePlayer_FlashlightTurnOn', _flash), case('CBasePlayer_FlashlightTurnOff', _flash), case('CBasePlayer_ForceClientDllUpdate', _flash), case('CBasePlayer_ItemPostFrame', _ipf), case('CBasePlayer_AmmoInventory', lambda e: _ammo(e) + [e.r.randrange(-1, 5)]), case('CBasePlayer_GetAmmoIndex', _aidx), case('CBasePlayer_SendAmmoUpdate', _ammo)]
