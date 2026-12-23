from hud23lib import *
import test_hud_c23 as H
W, SEL, AM = 0x545B08, 0x548730, HUD + 0x104
size(a1AB0E0=19, a1AB100=13, a1AB110=15, a1AB120=15, a1AB130=15, a1AB140=24, a1AB160=68, a1AB1B0=21, a1AB1D0=7, a1AB1E0=10, a1AB1F0=10, a1AB200=10, a1AB210=10, a1AB220=10, a1AB230=60, a1AB270=60, a1AB2B0=60, a1AB2F0=60, a1AB330=57, a1AB370=12, a1AB380=12, a1AB390=10, a1AB3A0=12, a1AB3B0=12)
A = 'CHudAmmo_'
def ammo(e, sel=1):
    cl(e); weapons(e); hudsprites(e); c = e.r.choice; e.wu(AM, e.vtable('CHudBase', 6)); e.wu(SEL, c([0, 1] + [W + 0x14C * i for i in range(32) if e.ri(W + 0x14C * i + 0xA0)]) if sel else 0)
    e.set(AM, 'CHudAmmo', m_iFlags=c([0, 1, 1, 1]), m_fFade=c([0.0, 50.0, 100.0, 180.0]), m_pWeapon=W + 0x14C * e.r.randrange(32) if B(e, .9) else 0, m_HUD_bucket0=3, m_HUD_selection=c([9, -1]), m_hObserverCrosshair=55, m_rcObserverCrosshair=[1, 2, 3, 4], m_bObserverCrosshair=B(e, .3), m_iAmmoLastCheck=c([0, 5, 6]), m_flCrosshairDistance=c([2.0, 9.0, 14.0, 40.0]), m_iAlpha=c([100, 130, 254, 200]), m_R=1, m_G=2, m_B=3)
    hud(e, m_iWeaponBits=c([-1, 1 << 31, 1 << 31 | 0x5555, 5, -1]), m_iFOV=c([90, 90, 90, 40, 45, 60, 100]), m_iIntermission=B(e, .1), m_iHideHUDDisplay=c([0, 0, 0, 0x40, 1, 4]), m_fPlayerDead=B(e, .1), m_iKeyBits=B(e), m_fMenuDisplayed=B(e), m_flTimeDelta=0, m_flTime=5.0); e.w(HUD + 0x70, struct.pack('<d', .016)); clset(e, 'IsSpectateOnly', B(e, .3)); e.wi(G['g_iUser1'], c([0, 0, 0, 4, 3]))
    e.wi(G['giBucketHeight'], 20, 77, 30); e.wi(G['gHR'] + 0xC0, c([0, 20, 90]), c([0, 1, 5, 12])); e.b(G['g_bClientHasShield'], B(e, .3)); clset(e, 'GetCvarFloat', lambda a: e.rs.choice([0.0, 1.0, 3.0, 2.0])); return AM
def _clr(e): e.wi(G['nullrc'], 0, 0, 0, 0)
def _w(e): ammo(e); return [W]
def _all(e): ammo(e); e.stub('WeaponsResource_LoadWeaponSprites'); return [W]
def _has(e): ammo(e); return [W, W + 0x14C * e.r.randrange(32) * 1 if B(e, .95) else 0]
def names(): return ['crosshair', 'autoaim', 'zoom', 'zoom_autoaim', 'weapon', 'weapon_s', 'ammo', 'ammo2']
def slist(e, l):
    a = e.alloc(0x98 * (len(l) + 1))
    for i, n in enumerate(l): p = a + 0x98 * i; e.w(p, n.encode()); e.w(p + 64, b'spr%d' % i); e.wi(p + 0x80, 0, e.r.choice([640, 640, 640, 320]), *[e.r.randrange(200) for _ in range(4)])
    return a, len(l)
def getlist(e, p=.9):
    a, n = slist(e, [x for x in names() * 2 if B(e, .7)]); clset(e, 'SPR_GetList', a * B(e, p), lambda e, x: e.u.mem_write(x[1], struct.pack('<i', n))); clset(e, 'SPR_Load', lambda a: e.rs.randrange(1, 99)); e.wi(G['g_iScreenWidth'], 640)
def _load(e): ammo(e); getlist(e); return [W + 0x14C * e.r.randrange(32) if B(e, .95) else 0]
def _first(e): ammo(e); return [W, e.r.randrange(5)]
def _next(e): ammo(e); return [e.r.choice([0, 1, 2, 3, 4, 4, 5]), e.r.randrange(-1, 23)]
MSG = {n: s[0] for n, s in c2lib.SIGS.items() if n.startswith('MsgFunc_') and 0x1AB000 <= s[0] < 0x1AC000}
def _msg(e): ammo(e); [e.stub(n, 5) for n in c2lib.SIGS if n.startswith(A + 'MsgFunc_') or n.startswith('HistoryResource_')]; return msg(e, 9, b'item\0abcd')
def _slot(e):
    ammo(e); e.stub(A + 'SlotInput'); e.stub('CHudMenu_SelectMenuItem'); v = viewport(e, .8)
    for n in ('NextWeapon', 'NextGrenade', 'UserCmd_NextWeapon', 'UserCmd_PrevWeapon'): e.stub(A + n)
    e.stub('CHudCrosshair_NextColor')
    if v and B(e, .8): m = obj(e, 'CMenuPanel', 0xBC, 140); e.virtual(m, 'CMenuPanel', 'SlotInput', B(e)); e.set(v, 'CounterStrikeViewport', m_pCurrentMenu=m)
    return []
def _init(e): ammo(e); heap(e); H.hlist(e, HUD); clset(e, 'RegisterVariable', lambda a: e.alloc(20)); return [AM]
def _self(e): return [ammo(e)]
def _vid(e):
    ammo(e); getlist(e); e.stub('WeaponsResource_LoadAllWeaponSprites'); a = e.alloc(24 * 20); hud(e, m_iSpriteCount=12, m_rgszSpriteNames=a); e.w(a + 24 * 3, b'bucket1')
    if B(e): e.w(a + 24 * 9, b'selection')
    return [AM]
def _think(e): ammo(e); hud(e, m_iWeaponBits=e.r.getrandbits(32)); e.wi(G['iOldWeaponBits'], 0); [e.wi(G['iOldWeaponBits'], e.ri(HUD + 0x1BB8)) for _ in range(B(e, .1))]; return [AM]
def _pic(e): ammo(e); return [W, e.r.choice([1, 2, 3, 4, 5, 77]), e.alloc(16)]
def _mi(e): ammo(e); e.stub('HistoryResource_AddToHistory'); return msgr(e, 2, bytes([e.r.randrange(32), e.r.randrange(256)]))
def _mw(e): ammo(e); return msgr(e, 1)
def _mh(e): return [ammo(e)] + msgr(e, 1, bytes([e.r.choice([0, 1, 4, 0x40, 0x41, 8, 0x20])]))
def _mc(e): return [ammo(e)] + msgr(e, 1, bytes([B(e)]))
def _cur(e): return [ammo(e)] + msgr(e, 3, bytes([e.r.choice([0, 1, 1, 2]), e.r.choice([0, 1, 5, 17, 255, 255, 30]), e.r.choice([5, 0, 255, 255, 200, 254])]))
def _grenade(e):
    ammo(e); e.stub(A + 'SlotInputPos'); e.f(e.globals, 10.0); e.f(G['g_flLastGrenadeTime'], e.r.choice([9.0, 9.5, 5.0]))
    if B(e, .3): e.wu(SEL, W + 0x14C * 6)
    if B(e, .2): e.set(AM, 'CHudAmmo', m_pWeapon=W + 0x14C * 6)
    if B(e, .3): [e.wu(0x548488 + 4 * i, 0) for i in range(110)]; e.wu(0x548488 + 4 * 80, W + 0x14C * e.r.choice([4, 9, 25]))
    return [AM]
def _nextw(e): r = _grenade(e); e.stub(A + 'SlotInput'); [e.wu(0x548488 + 4 * i, 0) for i in range(110) if B(e, .8)]; return r
def _c4(e): ammo(e); e.wu(0x548488 + 4 * 90, B(e) * (W + 0x14C * 6)); [e.set(AM, 'CHudAmmo', m_pWeapon=W + 0x14C * 6) for _ in range(B(e))]; return [AM, B(e)]
GLF = (0x6A86D8, 'qglBlendFunc', 'ii'), (0x6A8AA0, 'qglBindTexture', 'ii'), (0x6A8DE0, 'qglColor4f', 'ffff')
def _gl(e):
    for a, n, t in GLF: f = c2lib.FAKE + 16 * e.nfake; e.nfake += 1; e.mc.act[f] = e._mk(n, 'v', [('s', x) for x in t], 'r', None, 0); e.wu(a, f)
def _scope(e): ammo(e); _gl(e); e.stub('GL_LoadPicture', 77); e.stub('Draw_TexturedQuad'); e.wi(G['g_iScopeTexture'], e.r.choice([-1, 5])); e.wi(G['g_iZoomTexture'], e.r.choice([-1, 6])); return []
def _draw(e):
    ammo(e); [e.stub(n, 7) for n in ('HistoryResource_DrawAmmoHistory', A + 'DrawWList', A + 'DrawCrosshair', 'SPR_SetRGBA')]; e.f(G['g_flLastDrawTime'], 4.9); e.f(0x552C7C, e.r.choice([0.0, .05, .5])); e.wi(G['g_weaponselect'], 5)
    [e.wi(W + 0x14C * i + 0x80, 3, 4, 90, 4, 1, 1, 0, 0, e.r.choice([i, 18, 24, 3, 13]), 8) for i in range(32) if B(e, .3)]; return [AM, 5.0]
def _flags(e): e.b(G['g_iWeaponFlags'], e.r.choice([0, 1, 2, 4, 16, 255])); return [e.r.randrange(-1, 33)]
def _bar(e): e.stub('Draw_FillImage'); return [77, 100, 200, e.r.choice([1, 5]), e.r.choice([1, 5]), 1, 2, 3, 4]
def _cross(e):
    ammo(e); e.stub('Draw_FillImage'); setcvar(e, 'cl_dynamiccrosshair', 0.0, 1.0, 1.0); e.wi(G['g_iPlayerFlags'], e.r.choice([0, 0x200, 0x4200, 0x4000])); e.f(G['g_flPlayerSpeed'], e.r.choice([0.0, 141.0, 170.5, 171.0, 250.0])); e.b(G['g_iWeaponFlags'], e.r.getrandbits(5)); e.wi(G['g_iShotsFired'], e.r.choice([0, 5, 6, 7, 601])); e.wi(G['g_iWhiteTexture'], 9); return [AM, e.r.randrange(0, 32)]
CASES = [case('WeaponsResource_LoadAllWeaponSprites', _all, n=3), case('WeaponsResource_HasAmmo', _has), case('WeaponsResource_LoadWeaponSprites', _load, n=60), case('WeaponsResource_GetFirstPos', _first, n=40), case('WeaponsResource_GetNextActivePos', _next, n=60)] + [case(n, _msg, n=6) for n in sorted(MSG)] + \
        [case(n, _slot, n=12) for n in 'Slot1_f Slot2_f Slot3_f Slot4_f Slot5_f Slot6_f NextWeapon_f PrevWeapon_f AdjustCrosshair_f CycleWeapon_f CycleGrenade_f CancelSelect_f'.split()] + [case(n, _slot, n=30) for n in 'Slot7_f Slot8_f Slot9_f Slot10_f'.split()] + \
        [case(A + 'Init', _init, n=10), case(A + 'Reset', _self, n=5), case(A + 'VidInit', _vid, n=30), case(A + 'Think', _think, n=20), case('WeaponsResource_GetAmmoPicFromWeapon', _pic, n=40), case(A + 'MsgFunc_AmmoX', _mi, n=80), case(A + 'MsgFunc_AmmoPickup', _mi, n=80), case(A + 'MsgFunc_WeapPickup', _mw, n=40),
         case(A + 'MsgFunc_HideWeapon', _mh, n=80), case(A + 'MsgFunc_Crosshair', _mc, n=40), case(A + 'MsgFunc_CurWeapon', _cur, n=150), case(A + 'NextGrenade', _grenade, n=300), case(A + 'UserCmd_NextWeapon', _nextw, n=100), case(A + 'UserCmd_PrevWeapon', _nextw, n=100), case(A + 'HasC4', _c4, n=40),
         case('DrawSniperScope', _scope, n=20), case(A + 'Draw', _draw, n=400), case('GetWeaponAccuracyFlags', _flags, n=300), case('GetWeaponAccuracySpeed', _flags, n=100), case('DrawShadowedBar', _bar, n=12), case(A + 'DrawCrosshair', _cross, n=600), case(A + 'DrawWList', _self, n=100)]
