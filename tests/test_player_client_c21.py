from test_player_inventory_c21 import *
from test_player_use_c21 import _icon2
def _ucd(e):
    clientside(e, 0.02); world(e); t = T(e); p = _icon2(e); g = rules(e); hud = B(e, 0.4); l = [e.player(deadflag=e.r.choice([0, 0, 2]), flags=e.r.choice([8, 8, 1 << 31])) for _ in range(3)]; e.wi(e.globals + 0x90, 5); e.virtual(g, 'CHalfLifeMultiplay', 'IsMultiplayer', B(e)); inf = e.ent(); e.virtual(inf, 'CBaseEntity', 'Center', lambda a: a[1], center21)
    for x in l: e.set(x, 'CBasePlayer', m_iTeam=e.r.choice([1, 2]))
    e.set(e.pev(p), 'entvars_t', health=e.r.choice([100.0, 50.5]), armorvalue=e.r.choice([0.0, 30.0]), dmg_take=e.r.choice([0.0, 0.0, 12.0]), dmg_save=e.r.choice([0.0, 0.0, 7.0]), origin=vec(e), dmg_inflictor=e.r.choice([0, e.edict(inf), e.edict(inf)]), effects=e.r.choice([0, 8]), deadflag=e.r.choice([0, 0, 0, 1]))
    o = e.rv(e.pev(p) + 8); it = item(e, p, 28, 'CBasePlayerWeapon'); e.virtual(it, 'CBasePlayerItem', 'IsWeapon', B(e, 0.9)); e.set(it, 'CBasePlayerWeapon', m_iPrimaryAmmoType=e.r.choice([-1, 2, 2, 2]), m_iClip=e.r.choice([0, 0, 0, 5]))
    for i in range(32):
        a = 0x527D40 + 0x2C * i; e.wu(a, i & 3, i, e.cstr('9mm'), 120, 0, -1, e.r.choice([0, e.cstr('weapon_x')]), 30, e.r.choice([0, 0, i]), 0, 5)
    e.wi(0x527D40 + 0x2C * 28 + 0x24, e.r.choice([0, 0, 0, 16])); e.wi(0x5425D0, B(e, 0.2)); e.wi(0x37BAD0, B(e))
    e.set(p, 'CBasePlayer', m_fInitHUD=hud, m_fGameHUDInitialized=B(e), m_signals=[3, 0], m_iAccount=800, m_iHideHUD=e.r.choice([0, 1]), m_iClientHideHUD=0, m_iFOV=90, m_iClientFOV=e.r.choice([90, 0]), m_iClientHealth=e.r.choice([100, 50]), m_iClientBattery=e.r.choice([0, 30, -1]), m_bitsHUDDamage=e.r.choice([0, 0, -1]), m_bitsDamageType=e.r.choice([0, 0, 0x4002]), m_flFlashLightTime=e.r.choice([0.0, t, t - 1, t + 1]), m_iFlashBattery=e.r.choice([0, 1, 50, 99, 100]), m_iTrain=e.r.choice([0, 0xC2, 0x81]),
        m_fKnownItem=B(e, 0.8), m_rgAmmo=[0, 0, e.r.choice([0, 0, 3])], m_rgAmmoLast=[0, 0, 0], m_pActiveItem=e.r.choice([0, it, it, it]), m_flNextSBarUpdateTime=t + e.r.choice([-1.0, 0.0, 1.0]), m_flDisplayHistory=e.r.choice([0, 0, 0, 0x8000]), m_tmHandleSignals=t + e.r.choice([-1.0, 0.0, 1.0]), m_tmNextRadarUpdate=t + e.r.choice([-1.0, -1.0, 0.0, 1.0]), m_vLastOrigin=e.r.choice([[o[0] + 3, o[1], o[2]], [o[0], o[1] + 90, o[2]]]), m_bHasDefuser=B(e), m_bObserverAutoDirector=1)
    for i in range(6): e.wu(p + 0x5FC + 4 * i, e.r.choice([0, 0, it]))
    e.set(g, 'CHalfLifeMultiplay', m_bMapHasBombTarget=B(e), m_bMapHasBombZone=B(e), m_iNumCTWins=-3, m_iNumTerroristWins=4)
    for n in ('CBasePlayer_SendWeatherInfo', 'FireTargets', 'CBasePlayer_SetBombIcon', 'CBasePlayer_SyncRoundTimer', 'CBasePlayer_SendHostagePositions', 'CBasePlayer_UpdateStatusBar', 'CBasePlayer_HandleSignals', 'EMIT_SOUND_DYN', 'CBasePlayer_FlashlightTurnOff'): e.stub(n)
    return [p]
def center21(e, a): (e.u.mem_write if STK0 <= a[1] < STK1 else e.w)(a[1], struct.pack('<3f', 11.0, 12.0, 13.0))
def _speed(e):
    clientside(e); p = e.player(iuser1=e.r.choice([0, 0, 0, 2])); g = rules(e); e.virtual(g, 'CHalfLifeMultiplay', 'IsMultiplayer', B(e, 0.7)); e.virtual(g, 'CHalfLifeMultiplay', 'IsFreezePeriod', B(e, 0.4)); it = item(e, p); e.virtual(it, 'CBasePlayerItem', 'GetMaxSpeed', 221.0); e.set(p, 'CBasePlayer', m_bIsVIP=B(e, 0.3), m_pActiveItem=e.r.choice([0, it])); return [p]
def _ill(e): clientside(e); p = e.player(); e.engine('GetEntityIllum', e.r.choice([10, 200])); e.set(p, 'CBasePlayer', m_iWeaponFlash=e.r.choice([0, 55, 56, 200])); return [p]
CASES = [case('CBasePlayer_UpdateClientData', _ucd, n=500), case('CBasePlayer_FBecomeProne', _ill), case('CBasePlayer_Illumination', _ill), case('CBasePlayer_ResetMaxSpeed', _speed)]
