from test_player_spawn_c21 import *
from test_player_spawn_c21 import _trace, _ammo, _aidx
from test_player_use_c21 import _icon2
def _give(e): n = e.ent(spawnflags=3); e.engine('CreateNamedEntity', e.r.choice([0, e.edict(n), e.edict(n)])); w = 0; e.stub('DispatchSpawn'); e.stub('DispatchTouch'); return [e.player(origin=vec(e)), e.cstr('weapon_usp')]
def _imp(e):
    clientside(e, 0.03); angvec(e); p = e.player(origin=vec(e), view_ofs=vec(e, 40), v_angle=vec(e), impulse=e.r.choice([0, 19, 20, 35, 52, 53, 54, 99, 99, 100, 100, 201, 201, 201, 201, 101]), effects=e.r.choice([0, 8])); e.set(p, 'CBasePlayer', m_flNextDecalTime=T(e) + e.r.choice([-1.0, 0.0, 1.0])); e.wi(0x5529AC, e.r.choice([0, 70])); _trace(e, 0); e.cvar(decalfrequency=30.0); s = e.ent(); e.stub('GetClassPtr_CSprayCan', s)
    for n in ('CBasePlayer_PlayerUse', 'XboxUIServer_BuyItemCode', 'CBasePlayer_AutoShowBuyMenu', 'CBasePlayer_FlashlightTurnOn', 'CBasePlayer_FlashlightTurnOff', 'CSprayCan_Spawn', 'CBasePlayer_CheatImpulseCommands'): e.stub(n)
    return [p]
def _cheat(e):
    clientside(e, 0.02); angvec(e); w = world(e); p = e.player(origin=vec(e), view_ofs=vec(e, 40), v_angle=vec(e), netname=e.string('Joe'), angles=vec(e)); e.f(0x5425DC, float(B(e, 0.95))); e.wi(0x552974, B(e)); e.set(p, 'CBasePlayer', m_fNoPlayerSound=B(e), m_iAccount=3)
    o = e.ent(classname='func_x', targetname=e.r.choice([0, e.string('tn')]), globalname=e.r.choice([0, e.string('gn')]), model=e.string('m.mdl'), takedamage=e.r.choice([0.0, 2.0])); m = e.ent('CBaseMonster'); e.virtual(o, 'CBaseEntity', 'MyMonsterPointer', e.r.choice([0, m])); _trace(e, e.r.choice([0, e.edict(o)])); e.engine('TraceTexture', e.r.choice([0, e.cstr('WALL1')])); s = e.ent(); e.stub('GetClassPtr_CBaseEntity', s)
    e.stub('FindEntityForward', e.r.choice([0, o, o])); 
    for n in ('CBaseEntity_Create', 'CGib_SpawnRandomGibs', 'CGlobalState_DumpGlobals', 'CBloodSplat_Spawn'): e.stub(n)
    return [p, e.r.choice([76, 76, 101, 102, 103, 103, 104, 105, 106, 106, 107, 107, 195, 196, 197, 199, 202, 202, 203, 203, 0, 255, 98, 200])]
def _zone(e):
    world(e); find_by_class(e); p = e.player(origin=vec(e, 100)); e.set(p, 'CBasePlayer', m_iTeam=e.r.choice([0, 1, 2, 1, 2])); o = e.rv(e.pev(p) + 8)
    for k in range(e.r.randrange(0, 9)): e.ent(classname=e.r.choice(['info_player_start', 'info_player_deathmatch', 'info_bomb_target', 'info_hostage_rescue']), origin=[o[0] + e.r.choice([0.0, 150.0, 200.0, 256.0, 300.0]), o[1] + e.r.choice([0.0, 0.0, 100.0]), o[2]])
    return [p]
def _sig(e):
    p = _icon2(e); g = rules(e); e.virtual(g, 'CHalfLifeMultiplay', 'IsMultiplayer', B(e, 0.8)); e.set(g, 'CHalfLifeMultiplay', m_bMapHasBuyZone=B(e), m_bMapHasBombZone=B(e), m_bMapHasRescueZone=B(e)); e.set(p, 'CBasePlayer', m_signals=[e.r.randrange(0, 32), e.r.randrange(0, 32)], m_bShowBuyMenu=5)
    for n in ('OLD_CheckBuyZone', 'OLD_CheckBombTarget', 'OLD_CheckRescueZone', 'CBasePlayer_SetScoreboardAttributes'): e.stub(n)
    for n in ('BuyZoneIcon', 'RescueZoneIcon', 'EscapeZoneIcon', 'VIP_SafetyZoneIcon'): e.stub(n + '_Set'); e.stub(n + '_Clear')
    return [p]
def _add(e):
    clientside(e, 0.03); p = e.player(weapons=e.r.choice([0, 4]), gamestate=1); g = rules(e); e.f(0x37A5D4, float(B(e, 0.2))); inv(e, p); it = item(e, p); e.set(e.pev(it), 'entvars_t', classname=e.string('weapon_' + e.r.choice('abcde'))); sl = e.r.randrange(0, 6); e.virtual(it, 'CBasePlayerItem', 'iItemSlot', sl)
    e.virtual(it, 'CBasePlayerItem', 'AddDuplicate', B(e)); e.virtual(it, 'CBasePlayerItem', 'AddToPlayer', B(e, 0.8)); e.wi(0x527A90, B(e)); e.virtual(g, 'CHalfLifeMultiplay', 'FShouldSwitchWeapon', B(e)); e.stub('CBasePlayer_SwitchWeapon', 1); e.stub('ExportPrecacheList_Add'); return [p, it]
def _rem(e):
    clientside(e, 0.03); p = e.player(viewmodel=3, weaponmodel=4); l = inv(e, p); it = e.r.choice(l + [item(e, p)]); e.set(e.pev(it), 'entvars_t', nextthink=4.0); e.wu(it + 0x10, 5); sl = [i for i in range(6) if e.ru(p + 0x5FC + 4 * i)]
    for i in range(6):
        q = e.ru(p + 0x5FC + 4 * i)
        while q:
            if q == it: e.virtual(it, 'CBasePlayerItem', 'iItemSlot', i)
            q = e.ru(q + 0xB4)
    if B(e): e.wu(p + 0x614, e.r.choice([it, 0])); e.wu(p + 0x61C, it)
    return [p, it]
def _gammo(e):
    p = _ammo(e)[0]; _aidx(e); g = rules(e); e.set(e.pev(p), 'entvars_t', flags=e.r.choice([8] * 9 + [1 << 26])); e.virtual(g, 'CHalfLifeMultiplay', 'CanHaveAmmo', B(e, 0.7)); e.wi(0x5529DC, e.r.choice([0, 90, 90])); n = e.r.choice([0, 1, 2, 2, 2, 2]); return [p, e.r.choice([5, 30, 0]), [0, e.cstr('zz'), e.cstr('9mm')][n], e.r.choice([120, 60, 30, 20])]
def _host(e):
    world(e); find_by_class(e); p = e.player()
    for k in range(e.r.randrange(0, 4)): h = e.ent('CHostage', classname='hostage_entity', origin=vec(e)); e.set(h, 'CHostage', m_iHostageIndex=k + 1)
    if B(e, 0.1): e.engine('FindEntityByString', e.edict(e.ents[0]))
    return [p]
def _hs(e): clientside(e, 0.3); e.b(0x552BA8, B(e)); p = e.player(weapons=e.r.choice([0, 4, -1])); e.wu(p + 4, e.r.choice([0] + [e.ru(p + 4)] * 5)); return [p]
def _switch(e): clientside(e); p = e.player(); l = inv(e, p); it = item(e, e.r.choice([p, p, 0])); e.virtual(it, 'CBasePlayerItem', 'CanDeploy', B(e, 0.8)); return [p, it]
def _tab(e): p = _ammo(e)[0]; [e.wu(0x5282C0 + 8 * i, 0) for i in range(32)]; [e.wu(0x5282C0 + 8 * (i + 1), e.r.choice([e.cstr(n), e.cstr(n), 0])) for i, n in enumerate(['buckshot', '9mm', '556Nato', '556NatoBox', '762Nato', '45acp', '50AE', '338Magnum', '57mm', '357SIG'])]; return [p]
CASES = [case('CBasePlayer_GiveNamedItem', _give), case('CBasePlayer_ImpulseCommands', _imp, n=300), case('CBasePlayer_CheatImpulseCommands', _cheat, n=400), case('OLD_CheckBuyZone', _zone), case('OLD_CheckBombTarget', _zone), case('OLD_CheckRescueZone', _zone), case('CBasePlayer_HandleSignals', _sig), case('CBasePlayer_AddPlayerItem', _add, n=300), case('CBasePlayer_RemovePlayerItem', _rem, n=300),
    case('CBasePlayer_GiveAmmo', _gammo, n=300), case('CBasePlayer_SendHostagePositions', _host), case('CBasePlayer_HasShieldFn', _hs), case('CBasePlayer_SwitchWeapon', _switch), case('CBasePlayer_TabulateAmmo', _tab)]
