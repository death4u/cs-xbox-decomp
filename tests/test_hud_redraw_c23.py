from hud23lib import *
import test_ammo_c23 as AMMO, test_hud_c23 as H
from test_ammo_c23 import W, ammo, slist
size(a1ADC40=23, a1ADC60=21, a1ADC80=49)
D, AC = 'CHud_', HUD + 0x183C
def _list(e): a, n = slist(e, [e.r.choice(['ammo', 'weapon', 'weapon_s', 'zoom']) for _ in range(6)]); return [a * B(e, .95), e.cstr(e.r.choice(['ammo', 'weapon', 'x'])), e.r.randrange(n + 1), 640]
def _am(e): ammo(e); i = e.r.randrange(32); a = W + 0x14C * i; return [e.ri(a + 0x90) + 1, e.ri(a + 0x94), e.r.choice([0, 1, 30, 31])]
def _gun(e): ammo(e); return [e.r.randrange(32)]
def _slot(e): ammo(e); return [e.r.randrange(1, 6)]
def _think(e):
    cl(e); c = e.r.choice; h = e.alloc(0x1C00); l = [e.alloc(8) for _ in range(3)] + [0]; e.wu(h, l[0]); e.wu(0x5431B4 + 4 * 0, e.ru(0x5431B4))
    for i in range(3): o = obj(e, 'CHudBase', 32, 6); e.wi(o + 16, e.r.randrange(4)); e.wu(l[i], o, l[i + 1])
    e.set(h, 'CHud', m_pCvarDefaultFOV=cvarp(e, c([90.0, 80.0, 105.0, 0.0])), m_flNextLevelCheck=c([0.0, 5.0, 6.0]), m_flTime=5.0, m_iObserverFOV=[40 + i for i in range(17)]); e.w(h + 0x24, c([b'maps/a.bsp', b'maps/b.bsp']))
    e.stub('HUD_GetFOV', c([0.0, 40.0, 90.0])); clset(e, 'GetCvarFloat', 1.2); setcvar(e, 'sensitivity', 3.0); clset(e, 'IsSpectateOnly', B(e)); e.wi(G['g_iUser1'], c([4, 4, 3])); e.wi(G['g_iUser2'], c([0, 1, 9])); clset(e, 'GetMaxClients', c([1, 8, 16]))
    clset(e, 'GetLevelName', e.cstr(c(['', 'maps/a.bsp', 'maps/a.bsp']))); e.stub('Materials_LoadMap'); e.stub('CEnvironment_CheckGrass'); e.stub('TimedList_RemoveOld'); return [h]
def _redraw(e):
    cl(e); c = e.r.choice; h = e.alloc(0x1C00); l = [e.alloc(8) for _ in range(4)] + [0]; e.wu(h, l[0]); v = viewport(e, .9)
    for i in range(4): o = obj(e, 'CHudBase', 32, 6); e.wi(o + 16, e.r.randrange(4)); e.wu(l[i], o, l[i + 1])
    e.set(h, 'CHud', m_iIntermission=B(e), m_pCvarDraw=cvarp(e, c([0.0, 1.0, 1.0])), m_iHideHUDDisplay=c([0, 0, 4]), m_iLogo=B(e), m_hsprLogo=c([0, 7]), m_flNextCvarCheck=c([-1.0, 4.0, 5.0, 6.0]), m_flTime=c([4.9, 5.5])); hud(e, m_iWeaponBits=c([5, -5]))
    if v and B(e, .8): e.set(v, 'CounterStrikeViewport', m_pScoreBoard=0x5000)
    e.wi(0x551D90, B(e)); clset(e, 'GetMaxClients', c([1, 4])); e.wi(G['g_flShotTime'], c([0, 0, 4, 5])); clset(e, 'SPR_Width', 77); clset(e, 'SPR_Height', 33)
    for n in 'ScorePanel_Open CounterStrikeViewport_HideCommandMenu CounterStrikeViewport_HideScoreBoard CounterStrikeViewport_ShowScoreBoard CounterStrikeViewport_UpdateSpectatorPanel DrawSniperScope LoadSprite'.split(): e.stub(n, 55)
    good = B(e, .3)
    def cv(a): n = e.cs(a[0]).decode(); return e.rs.choice({'cl_pitchup': [89.0, 90.0], 'cl_pitchdown': [89.0, 10.0], 'sensitivity': [1.0, .5, 3.0], 'lightgamma': [2.5, 2.0], 'direct': [.7, .9], 'm_pitch': [.022, .01, 0.0, -.01, -.03]}.get(n, [0.0, 1.0, 120.0])[:1 if good else 9])
    clset(e, 'GetCvarFloat', cv); return [h, 5.0, B(e)]
def _scale(e): l = [e.alloc(4) for _ in range(3)]; [e.wi(a, e.r.randrange(256)) for a in l]; return l + [e.r.randrange(256)]
def _str(e):
    t = e.cstr('text'); e.stub('UI_Localize', t); e.b(G['g_bFontsLoaded'], B(e)); e.stub('LoadFonts'); f = e.alloc(4); e.wu(f, 0x5000); e.stub('FontMap_Index', f); w = e.r.uniform(0, 100)
    e.stub('Font_GetTextExtent', 0, lambda e, a: (e.u.mem_write(a[2], struct.pack('<f', w)), e.u.mem_write(a[3], struct.pack('<f', 12.5)))); e.stub('XFont_DrawText', 5.0); return [t] + [e.r.randrange(400) for _ in range(5)]
def scr(e): cl(e); e.h(HUD + 0x19B8, *[e.r.randrange(3, 14) for _ in range(256)]); hudsprites(e); return HUD
def _ns(e): return [scr(e), 300, 40, e.r.choice([0, 270, 290]), e.r.choice([0, -5, 77, 12345]), 1, 2, 3]
def _rev(e): scr(e); return [e.cstr(e.r.choice(['', 'hello', 'two\nlines'])), 300, 40, e.r.choice([0, 270, 290]), 1, 2, 3]
def _n2(e): return [scr(e), 100, 40, e.r.choice([0, 5, -5, 800, 16000, 123456, -1234]), 1, 2, 3]
def _num(e): return [scr(e), 100, 40, e.r.randrange(16), e.r.choice([0, -5, 5, 9, 10, 55, 99, 100, 105, 250, 999]), 1, 2, 3]
def acc(e, d=1):
    cl(e); hudsprites(e); c = e.r.choice; f = c([0.0, 5.0, 2.3, .01]); dl = c([0, 300, -300]); s = B(e, .6)
    e.wu(AC, e.vtable('CHudBase', 6)); e.set(AC, 'CHudAccountBalance', m_iAccount=e.r.randrange(16000), m_HUD_dollar=c([-1, 7]), m_HUD_minus=c([-1, 8]), m_HUD_plus=9, m_iDelta=dl, m_flFadeTime=f, m_flDeltaTime=c([2.5, .01, 1.3]), m_bShowDelta=s, m_iBlinkAmt=c([0, 0, 1, 4]), m_flLastBlink=c([4.0, 6.0])); e.w(HUD + 0x70, struct.pack('<d', .016))
    if B(e): e.f(HUD + 0x70, *struct.unpack('<2f', struct.pack('<d', .1)))
    hud(e, m_iHideHUDDisplay=c([0, 0, 0, 0x20]), m_iWeaponBits=c([-1, 5])); e.wi(G['g_iUser1'], B(e, .1)); clset(e, 'IsSpectateOnly', B(e, .1)); return AC
def _draw(e): return [acc(e), 5.0]
def _self(e): return [acc(e)]
def _init(e): acc(e); heap(e); H.hlist(e, HUD); return [AC]
def _vid(e): acc(e); a = e.alloc(24 * 20); hud(e, m_iSpriteCount=12, m_rgszSpriteNames=a); [e.w(a + 24 * i, n) for i, n in ((3, b'dollar'), (5, b'minus'), (7, b'plus'))]; return [AC]
def _money(e): o = acc(e); return [o] + msgr(e, 5, struct.pack('<iB', e.ri(o + 0x14) + e.r.choice([0, 300, -500]), B(e)))
def _blink(e): return [acc(e)] + msgr(e, 1)
def _msg(e): acc(e); [e.stub('CHudAccountBalance_MsgFunc_' + n, 3) for n in ('Money', 'BlinkAcct')]; e.stub('Cbuf_AddText'); return msg(e, 5)
CASES = [case('GetSpriteList', _list, n=60), case('HUD_HasAmmoInSlot', _am, n=200), case('HUD_HasGun', _gun, n=60), case('HUD_GetWeaponInSlot', _slot, n=30), case('HUD_NeedsAmmo', _slot, n=60), case(D + 'Think', _think, n=200), case(D + 'Redraw', _redraw, n=300), case('ScaleColors', _scale, n=60), case(D + 'DrawHudString', _str, n=20),
         case(D + 'DrawHudNumberString', _ns, n=30), case(D + 'DrawHudStringReverse', _rev, n=30), case(D + 'DrawHudNumber2', _n2, n=30), case(D + 'DrawHudNumber', _num, n=200), case('MsgFunc_Money', _msg, n=4), case('MsgFunc_BlinkAcct', _msg, n=4), case('MsgFunc_SrtBuyMenu', _msg, n=4),
         case('CHudAccountBalance_Init', _init, n=20), case('CHudAccountBalance_VidInit', _vid, n=3), case('CHudAccountBalance_Reset', _self, n=3), case('CHudAccountBalance_Draw', _draw, n=400), case('CHudAccountBalance_MsgFunc_Money', _money, n=60), case('CHudAccountBalance_MsgFunc_BlinkAcct', _blink, n=20)]
