from test_player_client_c21 import *
from test_player_use_c21 import _icon2
from test_player_dmg_c21 import _players
from test_player_spawn_c21 import _trace, angvec
from test_player_inventory_c21 import *
def gunpos(e, p, cls='CBasePlayer', name='GetGunPosition', v=(1.0, 2.0, 3.0)):
    e.virtual(p, cls, name, lambda a: a[1], lambda e, a: (e.u.mem_write if STK0 <= a[1] < STK1 else e.w)(a[1], struct.pack('<3f', *v)))
def _aimvec(e):
    clientside(e, 0.05); angvec(e); p = e.player(flags=e.r.choice([8, 8, 8, 0x2008]), v_angle=vec(e, 60), punchangle=vec(e, 4)); it = item(e, p, e.r.choice([18, 3, 24, 13, 28, 28, 28, 28, 1, 5]), 'CBasePlayerWeapon'); g = rules(e); gunpos(e, p)
    e.virtual(it, 'CBasePlayerItem', 'IsWeapon', B(e, 0.8)); e.virtual(it, 'CBasePlayerItem', 'UpdateItemInfo'); e.virtual(g, 'CHalfLifeMultiplay', 'AllowAutoTargetCrosshair', B(e)); on = B(e)
    r = lambda a: e.rs.choice([e.rs.uniform(-a, a), e.rs.uniform(-a, a), e.rs.uniform(-400, 400)])
    def f(e, a): e.f(a[2], *v) if not STK0 <= a[2] < STK1 else e.u.mem_write(a[2], struct.pack('<3f', *v)); e.wi(p + 0x720, on)
    v = [e.r.choice([1, 0, 400 / 30]) * e.r.uniform(-30, 30), e.r.choice([1, 0, 400 / 14]) * e.r.uniform(-14, 14), e.r.uniform(-2, 2)]
    e.stub('CBasePlayer_AutoaimDeflection', lambda a: a[2], f); e.set(it, 'CBasePlayerWeapon', m_iShotsFired=e.r.randrange(0, 5)); e.engine('CVarGetFloat', e.r.choice([0.25, 0.3]))
    e.set(p, 'CBasePlayer', m_pActiveItem=it, m_fOnTarget=B(e), m_iAutoaimShotsFired=e.r.randrange(0, 4), m_flAutoaimScale=e.r.choice([1.0, 0.7, 0.1])); return [p, e.alloc(12), 0.1]
def _deflect(e):
    clientside(e, 0.03); fw = [e.r.uniform(-1, 1) for _ in range(3)]; n = math.sqrt(sum(c * c for c in fw)); fw = [c / n for c in fw]; g2 = e.alloc(0x100); e.wu(0x552B94, g2)
    av = e.fn('AngleVectors', 'v', 'pooo', 'c', 0, lambda e, a: [e.f(a[1], *fw), e.f(a[2], 0, 1, 0), e.f(a[3], 0, 0, 1)]); e.wu(0x543148, av); src = vec(e, 30)
    p = e.player(v_angle=vec(e, 60), punchangle=vec(e, 4), waterlevel=e.r.choice([0, 0, 1, 3])); g = rules(e); n = e.r.randrange(0, 5); arr = e.alloc(0x318 * 8); objs = []; e.wi(e.globals + 0x94, n + 1); e.set(p, 'CBasePlayer', m_iTeam=1, m_fOnTarget=1, m_pAutoaimTarget=5); e.f(0x37C6FC, 50.0); e.f(0x37C710, e.r.choice([1000.0, 3000.0]))
    e.virtual(g, 'CHalfLifeMultiplay', 'ShouldAutoAim', lambda a: e.rs.random() < 0.9)
    for i in range(n):
        o = e.player(waterlevel=e.r.choice([0, 0, 1, 3])); d = arr + 0x318 * i; objs.append(o); d0 = e.r.choice([20.0, 200.0, 700.0, 900.0, 1600.0]); sg = e.r.choice([1, 1, 1, 1, -1]); w = e.r.choice([0.01, 0.05, 0.3])
        ctr = [s + sg * d0 * c + d0 * e.r.uniform(-w, w) for s, c in zip(src, fw)]
        e.virtual(o, 'CBaseEntity', 'BodyTarget', lambda a: a[1], lambda e, a, ctr=ctr: (e.u.mem_write if STK0 <= a[1] < STK1 else e.w)(a[1], struct.pack('<3f', *ctr))); e.virtual(o, 'CBaseEntity', 'IsAlive', B(e, 0.9)); e.virtual(o, 'CBaseEntity', 'IsPlayer', B(e, 0.7)); e.set(o, 'CBasePlayer', m_iTeam=e.r.choice([1, 2, 2]))
        e.wi(d, B(e, 0.05)); e.wu(d + 0x7C, e.r.choice([0] + [o] * 9)); e.f(d + 0x1EC, e.r.choice([2.0, 2.0, 2.0, 2.0, 1.0]))
    if n and B(e, 0.1): pv = e.pev(p); e.wu(pv + 0x208, arr)
    e.engine('PEntityOfEntIndex', arr); _trace(e, e.r.choice([0, arr, arr + 0x318])); sv = e.alloc(12); e.f(sv, *src); return [sv, p, e.alloc(12), e.r.choice([0.1, 0.5, 1.0])]
def _reset(e): clientside(e); p = e.player(); e.set(p, 'CBasePlayer', m_vecAutoAim=[e.r.choice([0.0, 1.0]), e.r.choice([0.0, 1.0]), 2.0], m_fOnTarget=1); return [p]
def _frames(e): clientside(e); return [e.player(), e.r.choice([-1, 0, 1, 7, 8])]
def _sbar(e):
    clientside(e, 0.02); e.wu(0x552B94, e.alloc(0x100)); w = world(e); angvec(e); p = _icon2(e); t = T(e); q = e.player(health=e.r.uniform(1, 100), max_health=100.0); e.wi(e.globals + 0x90, 5); mode = e.r.choice([0, 0, 0, 0, 1, 2, 3, 4, 5, 6])
    e.set(e.pev(p), 'entvars_t', iuser1=mode, v_angle=vec(e, 60), punchangle=vec(e, 4), flags=e.r.choice([8, 8, 8, 0x4000008])); e.set(q, 'CBasePlayer', m_iTeam=e.r.choice([1, 2])); e.wi(e.edict(q) + 4, 9); gunpos(e, p, 'CBaseEntity', 'EyePosition', vec(e))
    e.virtual(q, 'CBaseEntity', 'Classify', e.r.choice([2, 2, 3, 3, 0])); e.cvar; e.f(0x37D724, e.r.choice([0.0, 1.0, 2.0])); fr = e.r.choice([1.0, 0.05, 0.05, 0.1, 0.5]); hit = e.r.choice([0, e.edict(w), e.edict(q), e.edict(q), e.edict(q), e.edict(q), e.edict(q)])
    e.engine('TraceLine', fn=lambda e, a: e.u.mem_write(a[4], struct.pack('<4i8fIi', 0, 0, 0, 0, fr, *[1.0] * 7, hit, 0))); ot = e.r.choice([0, e.edict(q), e.edict(q), e.edict(w) if B(e, 0.2) else e.edict(q)]); e.stub('Tutorial_FoundHostage'); full = '1 %c1: %p2\n2  %h: %i3%%'
    e.set(p, 'CBasePlayer', m_hObserverTarget=[ot, 9 if B(e, 0.9) else 8], m_iTeam=e.r.choice([1, 2, 2, 3]), m_flDisplayHistory=e.r.choice([0, 0, 0x184, 4, 8]), m_izSBarState=[0, e.r.randrange(0, 4), 1, 50], m_flStatusBarDisappearDelay=t + e.r.choice([-1.0, 0.0, 1.0]))
    if e.r.random() < 0.05: e.wi(e.edict(q), 1)
    e.w(p + 0x748, e.r.choice([b'\0', b'a\0', b'ab\0', b'abc\0'])); e.w(p + 0x7C8, e.r.choice([b'\0', b' \0', full.encode() + b'\0', b'1 %c1: %p2\0'])); return [p]
def _drop(e):
    clientside(e, 0.02); world(e); find_by_class(e); angvec(e); l = _players(e, 3); p = l[0]; g = rules(e); e.set(e.pev(p), 'entvars_t', origin=vec(e), angles=vec(e, 90), weapons=-1, body=3); e.set(g, 'CHalfLifeMultiplay', m_flRestartRoundTime=e.r.choice([0.0, 0.0, 5.0])); act = 0
    names = ['weapon_c4', 'weapon_c4', 'weapon_shieldgun', 'weapon_ak47', 'weapon_hegrenade']; e.virtual(g, 'CHalfLifeMultiplay', 'GetNextBestWeapon', 1); bm = e.alloc(0x100); e.wu(bm, e.vtable('CBotManager', 30)); e.wu(0x552A8C, bm)
    for i in range(6):
        nxt = 0
        for k in range(e.r.choice([0, 1, 1])):
            id = e.r.randrange(1, 31); it = item(e, p, id, 'CBasePlayerWeapon'); e.set(e.pev(it), 'entvars_t', classname=e.string(e.r.choice(names))); e.wu(it + 0xB4, nxt); nxt = it; act = it if B(e) else act; e.virtual(it, 'CBasePlayerItem', 'CanDrop', B(e, 0.9)); e.virtual(it, 'CBasePlayerItem', 'iItemSlot', e.r.choice([1, 2, 5]))
            e.wu(0x527D40 + 0x2C * id + 8, e.cstr('9mm')); e.wi(0x527D40 + 0x2C * id + 0x24, e.r.choice([0, 16, 16]))
        e.wu(p + 0x5FC + 4 * i, nxt)
    box = e.ent('CWeaponBox', 0x1000); e.stub('CBaseEntity_Create', box); e.stub('CWeaponBox_PackWeapon', 1); e.stub('CBasePlayer_GetAmmoIndex', e.r.choice([-1, 2, 2])); e.stub('CWeaponBox_PackAmmo', 1); e.set(p, 'CBasePlayer', m_bIsVIP=B(e, 0.05), m_iHideHUD=-1, m_bShieldDrawn=1, m_bHasPrimary=1, m_bHasC4=1, m_pActiveItem=act, m_rgAmmo=[1, 1, e.r.choice([0, 3])])
    for n in ('CBasePlayer_SetBombIcon', 'CBasePlayer_SetProgressBarTime', 'CCSBotManager_SetLooseBomb', 'EMIT_SOUND_DYN'): e.stub(n)
    e.virtual(bm, 'CBotManager', 'OnEvent'); return [p, e.cstr(e.r.choice([''] * 2 + names)), B(e)]
def _has(e):
    clientside(e); p = e.player(); names = ['weapon_c4', 'weapon_c', 'weapon_ak47', 'weapon_ak4']; inv = item(e, p); e.set(e.pev(inv), 'entvars_t', classname=e.string(e.r.choice(names))); e.virtual(inv, 'CBasePlayerItem', 'iItemSlot', e.r.randrange(0, 6))
    for i in range(6):
        nxt = 0
        for k in range(e.r.choice([0, 0, 1, 2])): it = item(e, p); e.set(e.pev(it), 'entvars_t', classname=e.string(e.r.choice(names))); e.wu(it + 0xB4, nxt); nxt = it
        e.wu(p + 0x5FC + 4 * i, nxt)
    return [p, inv]
def _hasn(e): p, i = _has(e); return [p, e.cstr(e.r.choice(['weapon_c4', 'weapon_ak47', 'x']))]
def _swteam(e):
    clientside(e); world(e); p = e.player(netname=e.r.choice([0, e.string(''), e.string('Joe')]), body=3); g = rules(e); e.set(g, 'CHalfLifeMultiplay', m_flTerroristHealthScale=1.0, m_flCTHealthScale=1.5); e.engine('GetPlayerAuthId', ret=lambda a: e.late('id', 'STEAM_1'))
    e.set(p, 'CBasePlayer', m_iTeam=e.r.choice([0, 1, 1, 1, 1, 2, 2, 2, 2, 3]), m_iModelName=e.r.randrange(0, 10), m_bHasDefuser=B(e))
    for i in range(6):
        it = item(e, p); e.set(e.pev(it), 'entvars_t', classname=e.string(e.r.choice(['item_thighpack', 'weapon_x']))); e.virtual(it, 'CBasePlayerItem', 'Drop'); e.wu(p + 0x5FC + 4 * i, e.r.choice([0, it]))
    for n in ('CBasePlayer_SetScoreboardAttributes', 'CBasePlayer_SetProgressBarTime', 'GameSession_SetPlayer', 'GameSession_SendPlayerState', 'GameSession_PlayerSpawned'): e.stub(n)
    return [p]
CASES = [case('CBasePlayer_GetAutoaimVector', _aimvec, n=400), case('CBasePlayer_AutoaimDeflection', _deflect, n=500), case('CBasePlayer_ResetAutoaim', _reset), case('CBasePlayer_SetCustomDecalFrames', _frames), case('CBasePlayer_UpdateStatusBar', _sbar, n=500),
    case('CBasePlayer_DropPlayerItem', _drop, n=500), case('CBasePlayer_HasPlayerItem', _has), case('CBasePlayer_HasNamedPlayerItem', _hasn), case('CBasePlayer_SwitchTeam', _swteam, n=300)]
