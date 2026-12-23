"""Valve's VGUI controls and the spectator panel (src/ui/vgui_CustomObjects_c2.c, vgui_SpectatorPanel_c2.c)"""
import hud24lib as H24
from hud24lib import *
from vgui21lib import *
from vgui21lib import vt, new, panel, rnd, world, libc
from test_vgui_button_c24 import btn, SLOTS, mem
SLOTS.update(ClassButton=154, ColorButton=154, ImageButton=154, CTransparentPanel=128, SpectatorPanel=128, CCommandMenu=128)
GH = H24.GH; VP = 0x552B7C
def _fix(e):
    """slot 153 (setText) of the buttons takes this in ecx"""
    pass
def cbtn(e, cls='CommandButton', size=0x160):
    p = btn(e, cls, size); e.w(p + 0x104, c_(e, b'', b'Buy a weapon', b'x' * 31).ljust(32, b'\0')); e.b(p + 0x124, c_(e, 0, 255, 65, 200)); e.b(p + 0xF4, B(e)); e.wu(p + 0xF8, 0, 0, btn(e, 'CommandButton') if B(e) else 0); e.b(p + 0x12C, B(e)); return p
def clr(e): c = new(e, 'Color', 12); return c if B(e, .8) else 0
def colb(e): p = cbtn(e, 'ColorButton'); e.wu(p + 0x130, *[clr(e) for _ in range(4)]); return p
def imgb(e): p = colb(e); e.wu(p + 0x140, btn(e, 'CImageLabel')); return p
def scr(e): e.wi(0x553620, c_(e, 640, 720), c_(e, 480, 576))
def real(e): world(e); cl24(e); scr(e); libc(e); a = e.alloc(0x200); rnd(e, a, 100); return a
def T(e): return e.cstr(c_(e, '', 'ok', 'a longer text that does not fit into 32'))
def _load(e): cl24(e); scr(e); world(e); libc(e); p = btn(e, 'CImageLabel'); i = new(e, 'BitmapTGA', 0x30); e.wu(p + 0xD0, i if B(e) else 0); e.stub('vgui_LoadTGA', i if B(e, .8) else 0); e.stub_addr(0x22D56D, 'fopen', 'p', 'c', [('s', 's'), ('s', 's')], 0x7770); e.stub_addr(0x22D75E, 'fclose', 'i', 'c', [('s', 'p')], 0); return [p, e.cstr('banner')]
def _img(e): p = btn(e, 'CImageLabel'); e.wu(p + 0xD0, new(e, 'BitmapTGA', 0x30) if B(e, .8) else 0); return [p]
def cmenu(e, par=0):
    m = panel(e, 'CCommandMenu', size=0x270); n = e.r.randrange(4); bs = [cbtn(e) for _ in range(n)]; e.wu(m + 0xC8, *(bs + [0])); e.wi(m + 0x258, n); e.wu(m + 0xBC, par); e.wi(m + 0x268, B(e)); [e.wu(b + 0xF8, 0, m, 0) for b in bs]; return m, bs
def _cur(e):
    g, gb = cmenu(e); m, mb = cmenu(e, g if gb and B(e, .7) else 0)
    if gb: e.wu(gb[-1] + 0xF8, m)
    b = cbtn(e); e.wu(b + 0xFC, m if B(e, .8) else 0); return [b]
def _cls(e): hud(e); v = e.alloc(0xB00); e.wi(VP, v); p = cbtn(e, 'ClassButton'); e.wi(p + 0x130, c_(e, -1, 1, 2, 3, 10)); e.wi(v + 0x818, c_(e, 0, 0, 2), *[c_(e, 0, 0, -1, 4) for _ in range(4)]); e.wi(0x548740, e.r.randrange(4)); e.wi(v + 0x83C, B(e)); e.wi(0x54873C, c_(e, 1, 2, 3)); clset(e, 'GetCvarFloat', c_(e, 0.0, 1.0)); return [p]
def _cmd(e): hud(e); e.wi(VP, e.alloc(0xB00)); a = e.alloc(0x108); e.w(a + 4, b'joinclass 1\0'); e.wi(a + 0x104, B(e)); e.wi(0x54873C, c_(e, 0, 2)); clset(e, 'GetCvarFloat', c_(e, 0.0, 1.0)); [e.stub('CounterStrikeViewport_' + n) for n in ('HideVGUIMenu', 'HideCommandMenu')]; return [a, 0]
def _ddb(e): a = real(e); return [a, T(e), 15, 6, 96, 20, B(e), B(e)]
def _ib(e): a = real(e); return [a, e.cstr('arrowleft'), 126, 6, 24, 20, B(e), B(e)]
def _tp(e): p = panel(e, 'CTransparentPanel', size=0x100); e.wi(p + 0xBC, c_(e, 0, 64)); return [p]
def acts(e): hud(e); v = e.alloc(0xB00); e.wi(VP, v); e.wi(v + 0xA30, 7); [e.stub(n) for n in ('CHudSpectator_FindNextPlayer', 'CHudSpectator_SetModes', 'CounterStrikeViewport_ShowCommandMenu', 'SpectatorPanel_ShowMenu')]
def _act(e): acts(e); return [0x1234, e.r.randrange(-1, 10)]
def _hc(e): acts(e); a = e.alloc(12); e.wi(a, 0, 0x1234, e.r.randrange(8)); return [a, 0]
def spanel(e):
    world(e); p = panel(e, 'SpectatorPanel', size=0x120)
    for o in (0xBC, 0xC0, 0xC4, 0xC8, 0xD4, 0xD8): e.wu(p + o, new(e, 'ColorButton', 0x150))
    for o in (0xCC, 0xD0): e.wu(p + o, new(e, 'CTransparentPanel', 0x100))
    for o in (0xDC, 0xF8): e.wu(p + o, new(e, 'CImageLabel', 0x100))
    for o in (0xE0, 0xE4, 0xE8, 0xF0, 0xF4): e.wu(p + o, new(e, 'Label', 0x100))
    e.wu(p + 0xEC, new(e, 'Panel', 0x100)); e.b(p + 0xFC, B(e), B(e)); hud(e); e.wi(GH + 0x978, 3, 5, 200, 240); e.wi(0x563578, cvarp(e, c_(e, 0.0, 1.0, 1.0))); return p
def _sm(e): p = spanel(e); e.wi(VP, 0x5550); [e.stub('CounterStrikeViewport_' + n) for n in ('HideCommandMenu', 'ShowDuckMessage')]; e.stub('SetLocalisedText'); return [p, B(e)]
def _ei(e): p = spanel(e); clset(e, 'IsSpectateOnly', B(e)); e.stub('SetLocalisedText'); e.wi(0x548748, e.r.randrange(8)); return [p]
def _spi(e):
    a = real(e); p = panel(e, 'SpectatorPanel', size=0x120); hud(e); v = e.alloc(0xB00); e.wi(VP, v); s = e.alloc(0x7C * 3); e.w(s + 0x7C, b'Team Info Text\0'); e.w(s, b'other\0'); [e.wu(s + 0x7C * i + 0x58, 0) for i in range(3)]; e.wi(v + 0x1BC, s, c_(e, 1, 2, 3)); titles_ = clset(e, 'TextMessageGet', 0); f = new(e, 'Font', 32); [e.wu(s + 0x7C * i + 0x58, new(e, 'Font', 32)) for i in range(3)]; return [p]
def hist(e):
    t = hud(e, e.r.uniform(1, 50)); e.wi(0x549620, c_(e, 0, 13, 20)); e.wi(0x380DA0, 5); a = 0x549560
    for i in range(12):
        k = c_(e, 0, 1, 2, 3); e.wi(a + 16 * i, k); e.f(a + 16 * i + 4, t + c_(e, -1, 0, 1, 3, 5, 9, 2.7)); e.wi(a + 16 * i + 8, c_(e, 1, 30), c_(e, 0, 5, 6, 9))
        if B(e, .3): e.wi(a + 16 * i, 0, 0, 0, 0)
    e.wi(a + 0xC4, c_(e, 0, 1, 5, 11, 12)); clset(e, 'GetCvarFloat', c_(e, 5.0, 3.7)); return t
WP = 0x545B08
def _hd(e):
    t = hist(e); e.stub('SPR_SetRGBA'); e.stub('CHud_DrawHudNumberString', 5); sp = e.alloc(4); e.wi(sp, c_(e, 0, 77)); e.stub('WeaponsResource_GetAmmoPicFromWeapon', c_(e, 0, sp, sp), lambda e, a: e.wi(a[2], 1, 20, 3, 40)); e.stub('WeaponsResource_HasAmmo', B(e))
    for i in range(12): e.wi(WP + 0x14C * i + 0xC0, 500 + i, 10, 100, 20, 60)
    if B(e, .1): [e.wi(0x549560 + 16 * i, 0, 0, 0, 0) for i in range(1, 12)]
    return [0x549560, t]
def _ha(e): hist(e); return [0x549560, c_(e, 1, 2), 7, c_(e, 0, 5)]
def _hi(e): hist(e); return [0x549560, c_(e, 1, 3, 3, 3), e.cstr(c_(e, 'suit_full', 'nothing')), 1]
CB = 'CommandButton_'; SP = 'SpectatorPanel_'
CASES = [case('GetTGANameForRes', lambda e: (scr(e), [e.cstr('%d_arrow')])[1], n=3), case('LoadTGAForRes', lambda e: (scr(e), [e.cstr('arrow')])[1], n=3), case('vgui_LoadTGA', lambda e: [e.cstr('x')], n=1), case('CImageLabel_Construct', lambda e: [real(e), e.cstr('arrowup'), 3, 4], n=6), case('CImageLabel_Construct_Size', lambda e: [real(e), e.cstr('arrowup'), 3, 4, 50, 60], n=6), case('CImageLabel_getImageWide', _img, n=10), case('CImageLabel_getImageTall', _img, n=10), case('CImageLabel_LoadImage', _load, n=100),
    case(CB + 'init', lambda e: (libc(e), [cbtn(e)])[1], n=10), case(CB + 'Construct_NoFlat', lambda e: [real(e), T(e), 1, 2, 30, 40, B(e)], n=10), case(CB + 'Construct_Class', lambda e: [real(e), 3, T(e), 1, 2, 30, 40, B(e)], n=10), case(CB + 'Construct', lambda e: [real(e), T(e), 1, 2, 30, 40, B(e), B(e)], n=10),
    case(CB + 'RecalculateText', lambda e: (e.stub('Label_setText'), [cbtn(e)])[1], n=20), case(CB + 'setText', lambda e: (e.stub('Label_setText'), [cbtn(e), T(e)])[1], n=20), case(CB + 'paint', lambda e: (e.stub('Label_paint'), [cbtn(e)])[1], n=60), case(CB + 'paintBackground', lambda e: [cbtn(e)], n=100), case(CB + 'cursorEntered', _cur, n=60),
    case('ClassButton_IsNotValid', _cls, n=300), case('CCommandMenu_paintBackground', lambda e: [cmenu(e)[0]], n=10), case('CMenuHandler_StringCommandClassSelect_actionPerformed', _cmd, n=30),
    case('ColorButton_paintBackground', lambda e: [colb(e)], n=40), case('ColorButton_paint', lambda e: (e.stub('Label_paint'), [colb(e)])[1], n=60), case('DropDownButton_Construct', _ddb, n=20), case('ImageButton_Construct', _ib, n=20), case('ImageButton_setVisible', lambda e: [imgb(e), B(e)], n=10), case('CTransparentPanel_paintBackground', _tp, n=10),
    case(SP + 'ActionSignal', _act, n=60), case('CSpectatorHandler_Command_actionPerformed', _hc, n=30), case(SP + 'ScalarDeletingDtor', lambda e: (libc(e), [spanel(e), B(e)])[1], n=6), case(SP + 'Initialize', _spi, n=10), case(SP + 'ShowMenu', _sm, n=60), case('GetSpectatorLabel', lambda e: [e.r.randrange(-1, 9)], n=40), case(SP + 'UpdateTopBar', lambda e: [spanel(e)], n=60), case(SP + 'EnableInsetView', _ei, n=60),
    case('HistoryResource_AddToHistory', _ha, n=60), case('HistoryResource_AddItemToHistory', _hi, n=60), case('HistoryResource_DrawAmmoHistory', _hd, n=300)]
