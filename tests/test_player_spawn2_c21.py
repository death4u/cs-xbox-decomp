from test_player_spawn_c21 import *
from test_player_use_c21 import _icon2
def _spawn(e):
    clientside(e, 0.04); world(e); p = _icon2(e); g = rules(e); e.set(e.pev(p), 'entvars_t', flags=e.r.choice([-1, 0x4008]), origin=vec(e), frags=3.0, weapons=e.r.choice([0, 4]), modelindex=44, viewmodel=e.r.choice([0, 0, 0, 9])); e.randomize(p + 0x130, 0x20); e.wi(0x552084, B(e, 0.2), 0, 0); e.wi(0x552080, B(e, 0.2)); e.wi(0x5259E0, e.r.choice([2, 2, 3])); t = item(e, p, e.r.choice([18, 24, 3, 13, 28]))
    e.set(p, 'CBasePlayer', m_bNotKilled=B(e), m_iObserverC4State=B(e), m_bObserverHasDefuser=B(e), m_pActiveItem=e.r.choice([0, t, t, t, t]), m_bHasDefuser=B(e), m_bMissionBriefing=B(e), m_iPlayerSound=e.r.choice([-1, 3]), m_iHideHUD=-1, m_rgAmmo=[4] * 32, m_rgAmmoLast=[5] * 32, m_bIsVIP=B(e, 0.3), m_bHasChangedName=B(e), m_szNewName=b'Bob\0', m_iAccount=5, m_iDeaths=2, m_iNumSpawns=6, m_flDisplayHistory=-1, m_SbarString0=b'abc\0', m_SbarString1=b'abc\0', m_iTeam=e.r.randrange(0, 4))
    e.set(p, 'CBasePlayer', m_hObserverTarget=[5, 6], m_lastx=4, m_lasty=5, m_iClientFOV=3, m_iGaitsequence=4, m_flGaitframe=2.0, m_flGaityaw=2.0, m_flGaitMovement=3.0, m_prevgaitorigin=[1.0, 2.0, 3.0], m_iKevlar=2, m_iChaseTarget=0, m_vLastOrigin=[1.0, 2.0, 3.0], m_tmHandleSignals=4.0, m_bCanShoot=5, m_flFallVelocity=44.0, m_fLongJump=1, m_iClientHideHUD=3)
    for i in range(60): e.f(p + 0x220 + 4 * i, 3.0)
    e.set(g, 'CHalfLifeMultiplay', m_flCTHealthScale=0.9, m_flTerroristHealthScale=1.1); e.virtual(g, 'CHalfLifeMultiplay', 'IsFreezePeriod', B(e)); e.virtual(p, 'CBaseEntity', 'IsNetClient', 1); e.engine('InfoKeyValue', ret=lambda a: e.late('nm', 'Bob' if e.rs.random() < 0.5 else 'Joe'))
    e.stub('LookupActivity', 7)
    for n in ('CBasePlayer_SetScoreboardAttributes', 'CBasePlayer_SyncRoundTimer', 'GameSession_SetPlayer', 'GameSession_SendPlayerState', 'GameSession_PlayerSpawned'): e.stub(n)
    return [p]
CASES = [case('CBasePlayer_Spawn', _spawn)]
