from test_player_use_c21 import *
from test_player_use_c21 import _icon2
def angvec(e):
    e.wu(0x543148, e.fn('AngleVectors', 'v', 'vooo', 'c', 0, lambda e, a: [e.f(x, *[e.rs.uniform(-1, 1) for _ in range(3)]) for x in a[1:]]))
def _pre(e):
    clientside(e, 0.02); w = world(e); angvec(e); t = T(e); g = rules(e); p = _icon2(e); e.f(0x552EC8, 1, 2, 3); e.wi(0x554E64, B(e, 0.2)); e.engine('GetPlayerUserId', e.r.choice([1, 2])); e.wi(0x563F90, B(e, 0.3)); e.wi(0x5425D4, B(e, 0.05))
    tr = e.ent('CFuncVehicle', speed=e.r.choice([0.0, 50.0]), impulse=200, spawnflags=e.r.choice([0, 0, 0, 2])); e.wu(tr + 0x160, 5); e.virtual(tr, 'CBaseEntity', 'Classify', e.r.choice([14, 0])); e.virtual(tr, 'CBaseEntity', 'ObjectCaps', e.r.choice([0, 0x40, 0x40, 0x40])); e.virtual(tr, 'CBaseEntity', 'OnControls', B(e, 0.9))
    b = e.r.choice([0, 0x8000, 2, 4, 8, 0x10, 0x200, 0x400, 0x61E, 0x801]); it = item(e, p)
    e.set(e.pev(p), 'entvars_t', button=b, origin=vec(e), velocity=vec(e), health=e.r.choice([0.0, 50.0]), flags=e.r.choice([8, 0x208, 0x208, 0x208, 0x4208]), deadflag=e.r.choice([0, 0, 0, 0, 0, 1, 2, 3]), iuser1=e.r.choice([0, 0, 0, 3]), groundentity=e.r.choice([0, e.edict(tr), e.edict(tr), e.edict(tr)]), netname=e.string('Joe'))
    gap = B(e, 0.4)
    if gap: e.set(e.pev(p), 'entvars_t', groundentity=0); e.engine('PEntityOfEntOffset', 0)
    e.engine('TraceLine', fn=lambda e, a, h=e.r.choice([e.edict(tr)] * 9 + [0]), f=e.r.choice([0.5] * 6 + [1.0]): e.u.mem_write(a[4], struct.pack('<4i8fIi', 0, 0, 0, 0, f, *[0.0] * 7, h, 0)))
    e.set(p, 'CBasePlayer', m_afButtonLast=e.r.choice([0, 0, b, 0x8000]), m_iJoiningState=e.r.choice([0, 0, 0, 5]), m_bMissionBriefing=B(e, 0.3), m_flNextAttack=e.r.choice([-1.0, 0.0, 1.0]), m_pActiveItem=e.r.choice([0, it]), m_flVelocityModifier=e.r.choice([0.5, 0.995, 1.0, 1.5]), m_flIdleCheckTime=e.r.choice([0.0, t, t - 5, t + 5]), m_fLastMovement=t - e.r.choice([5.0, 100.0, 100.0]),
        m_iHideHUD=e.r.choice([0, 3]), m_afPhysicsFlags=e.r.choice([0, 0, 2, 2, 2, 2, 4, 8, 0x20]), m_iTrain=e.r.choice([0, 0x81, 0x40]), m_hEnemy=[5, 6], m_flDisplayHistory=e.r.choice([0, 2]))
    e.set(g, 'CHalfLifeMultiplay', m_fMaxIdlePeriod=60.0); e.cvar(mp_autokick=float(B(e, 0.8))); e.virtual(p, 'CBasePlayer', 'IsBot', B(e, 0.2)); e.stub('IsIdleKickExempt', B(e, 0.2)); e.virtual(g, 'CHalfLifeMultiplay', 'FAllowFlashlight', B(e)); e.stub('CBasePlayer_CanPlayerBuy', B(e, 0.8))
    for n in ('CHintMessageQueue_Update', 'CBasePlayer_JoiningThink', 'CBasePlayer_WaterMove', 'CBasePlayer_CheckTimeBasedDamage', 'CBasePlayer_CheckSuitUpdate', 'CBasePlayer_Observer_HandleButtons', 'CBasePlayer_Observer_CheckTarget', 'CBasePlayer_Observer_CheckProperties', 'CBasePlayer_PlayerDeathThink'): e.stub(n)
    return [p]
def _tbd(e):
    clientside(e, 0.03); t = T(e); p = e.player(); e.set(p, 'CBasePlayer', m_bitsDamageType=e.r.choice([0, 0x7FC000, 0x7FC000, 0x7FC000, e.r.getrandbits(24)]), m_tbdPrev=t + e.r.choice([-1.0, -3.0, -3.0, 3.0]), m_idrowndmg=e.r.choice([0, 5, 40]), m_idrownrestored=e.r.choice([0, 5]), m_rgbTimeBasedDamage=[e.r.choice([0, 1, 2, 4, 5]) for _ in range(8)], m_rgItems=[0, 0, e.r.choice([0, 1, 5]), 0]); return [p]
def _geiger(e): clientside(e); t = T(e); p = e.player(); e.set(p, 'CBasePlayer', m_flgeigerDelay=t + e.r.choice([-1.0, 0.0, 1.0]), m_flgeigerRange=e.r.choice([1000.0, 40.0, 2000.0]), m_igeigerRangePrev=e.r.choice([10, 250])); return [p]
def _suit(e):
    clientside(e); t = T(e); g = rules(e); e.virtual(g, 'CHalfLifeMultiplay', 'IsMultiplayer', B(e, 0.1)); p = e.player(weapons=e.r.choice([0, -1 << 31, -1 << 31, -1 << 31])); e.w(0x539D20 + 48, b'HEV_A1\0'); e.stub('CBasePlayer_UpdateGeigerCounter'); e.stub('EMIT_SOUND_SUIT'); e.stub('EMIT_GROUPID_SUIT')
    e.set(p, 'CBasePlayer', m_flSuitUpdate=e.r.choice([0.0, t, t - 1, t - 1, t + 1]), m_iSuitPlayNext=e.r.randrange(0, 4), m_rgSuitPlayList=[e.r.choice([0, 0, 0, 3, -5]) for _ in range(4)]); return [p]
def _psound(e):
    clientside(e, 0.03); angvec(e); t = T(e); e.f(e.globals + 4, 0.05); e.f(e.globals + 0x30, 0.7); p = e.player(flags=e.r.choice([8, 0x208, 0x208]), velocity=vec(e, e.r.choice([50, 500])), button=e.r.choice([0, 2]), origin=vec(e)); s = e.alloc(0x40); e.wi(s + 16, e.r.choice([0, 100, 200, 600, 1000])); e.stub('CSoundEnt_SoundPointerForIndex', e.r.choice([0] + [s] * 9))
    e.set(p, 'CBasePlayer', m_iWeaponVolume=e.r.choice([0, 100, 1000]), m_fNoPlayerSound=B(e, 0.2), m_iExtraSoundTypes=8, m_flStopExtraSoundTime=t + e.r.choice([-1.0, 0.0, 1.0]), m_iWeaponFlash=e.r.choice([0, 5, 500])); return [p]
CASES = [case('CBasePlayer_PreThink', _pre, n=700), case('CBasePlayer_CheckTimeBasedDamage', _tbd, n=300), case('CBasePlayer_UpdateGeigerCounter', _geiger), case('CBasePlayer_CheckSuitUpdate', _suit), case('CBasePlayer_UpdatePlayerSound', _psound)]
