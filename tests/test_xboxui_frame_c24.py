"""the menus at run time (src/ui/xboxui_frame_c2.c)"""
from eng24lib import *
from test_xboxui_client_c21 import screen, link
from test_xbox_util_c24 import clock, launcher
sizes({0xCA5E0: 5})
TYPES = ['generic', 'buymenu', 'teamselectroot', 'spectator', 'tutorial', 'BuyMenu', 'teamSelectRoot']
def _floor(e): e.stub_addr(0x22CF46, 'floor', 'f', 'c', [('s', 'd')], lambda a: a[0] // 1); return [e.r.uniform(-99, 99)]
def _clk(e):
    e.f(0x55235C, e.r.choice([1.36e-9, 1e-6, 0.001])); e.b(0x552358, B(e)); e.wu(0x55236C, 5, 900); e.wu(0x552360, 77)
    e.stub('QueryPerformanceCounter', 1, fn=lambda e, a: e.u.mem_write(a[0], struct.pack('<q', e.rs.randrange(1 << 28)))); e.stub('QueryPerformanceFrequency', B(e, .8), fn=lambda e, a: e.u.mem_write(a[0], struct.pack('<q', e.rs.choice([733333333, 1000, 1000000])))); return []
def textures(e):
    libc(e); l = [e.cstr(x) for x in e.r.sample(['a', 'menu/x.tga', 'B', 'c'], e.r.randrange(4))]; p = 0
    for i, n in enumerate(l): q = e.alloc(12); e.wu(q, 0 if False else n, 50 + i, p); p = q
    e.wu(0x552354, p)
def _clear(e): textures(e); return []
def _loadtex(e): textures(e); e.stub('GL_LoadXboxTexture', e.r.choice([-1, 7, 7, 7])); e.wi(0x723268, e.r.choice([0, 5, 1498, 1499, 1500])); e.wi(0x377788, 9); return [e.cstr(e.r.choice(['A', 'menu/x.tga', 'b', 'new', '']))]
def _loc(e): libc(e); w = wide(e, e.r.choice(['', 'short', 'a translated text of some length'])); e.stub('UI_Localize', w); return [e.alloc(28), cstring(e, e.alloc(28), rtext(e))]
def _tostr(e): libc(e); return [e.alloc(28), wstring(e, e.alloc(28), e.r.choice(['', 'abc', 'seven77', 'eight888', 'x' * 15, 'y' * 16, 'q' * 1022, 'q' * 1023, 'q' * 1100, 'ab\0cd', '\u0141x']))]
def _fatal(e):
    def se(e, a): sp = e.u.reg_read(UC_X86_REG_ESP); e.log[-1][1].append(('s', e.cs(e.ru(sp + 8)))) if e.ru(sp + 8) > 0x1000 else 0
    e.stub('Sys_Error'); return [e.cstr(e.r.choice(['simple %% text', 'long ' * 90]))]
def _parse(e):
    e.wu(0x5523C8, e.cstr('some text of the file that goes on for a while')); e.wi(0x5523CC, e.r.randrange(500)); escape(e, 0x22C5B1, 'sprintf', 5); return [e.cstr('bad %% thing')]
def _stri(e): s = [e.cstr(e.r.choice(['', 'Hello World', 'aab', 'aaB aab', 'AAA', 'xyz', 'heLLo'])), e.cstr(e.r.choice(['lo', 'AAB', 'x', 'world', 'hello', 'HELLO WORLDS', 'z']))]; return [0 if B(e, .05) else s[0], s[1]]
def _delc(e): libc(e); return [e.alloc(8), e.r.choice([0, e.cstr(''), e.cstr('open Main')])]
def delayed(e):
    libc(e); p = 0
    for i in range(e.r.randrange(4)): q = e.alloc(8); e.wu(q, e.cstr('cmd%d' % i), p); p = q
    e.wu(0x5523E4, p)
def _delay(e): delayed(e); return _delc(e)[1:]
def _rundel(e): delayed(e); e.stub('Cbuf_AddText'); return []
def game(e): launcher(e); e.stub('Cbuf_AddText'); e.wu(0x552C70, e.alloc(0x100)); [e.stub(n) for n in ('ForceFeedbackPlayer_StopAll', 'SoundSystem_Pause', 'SoundSystem_Resume')]
def _pause(e): game(e); e.b(0x552345, B(e)); e.wi(0x5EF7C4, B(e)); return [B(e)]
CALLS = ('ClientUI_Command', 'S_Play2D', 'UI_LoadScreenResources', 'UI_FreeScreenResources', 'UIDialog_ResetEditBox', 'UIDialog_ResetKeyboard', 'UIDialog_ResetProfileList', 'Cbuf_AddText', 'UI_FetchPlayerData', 'UITable_RunCommands')
def stack(e, n=None, lo=0, **kw):
    """n open screens"""
    for x in CALLS: e.stub(x)
    printf(e, 'UI_FatalError'); names = ['Main', 'Second', 'InGame_Root', 'InGame_Buy', 'Scoreboard', 'SuperLauncher_Root', 'SuperLauncher_MainScreen', 'InGame_RootSinglePlayer']; e.r.shuffle(names)
    l = [scr(e, x) for x in names[:e.r.randrange(lo, 4) if n is None else n]]; e.names = names; link(e, *l); e.wu(0x5523D8, e.r.choice([0, scr(e, 'Prev')] + l[:1])); e.b(0x385410, 1, 1, 1); e.wi(0x385420, 2); e.b(0x5523F0, B(e)); e.wu(0x552348, 0x77); return l
def scr(e, name): d = screen(e, name, e.r.choice(TYPES)); e.wi(d + 0xBC, e.r.choice([0, 0, 5, 99, 100, 500])); [e.wu(d + o, e.r.choice([0, 0, 0x99])) for o in (0x388, 0x38C, 0x390)]; return d
def _closeall(e): stack(e); e.stub('UI_PauseGame'); e.stub('UI_CheckTutorial'); return []
def _leave(e): e.stub('S_Play2D'); e.wu(0x543170, e.fn('GetViewAngles', args='o', cb=lambda e, a: e.u.mem_write(a[0], struct.pack('<3f', 1.5, 2.5, 3.5)))); return []
def _push(e): l = stack(e); return [e.r.choice(l) if l and B(e, .2) else scr(e, 'New')]
def _swap(e):
    l = stack(e); [e.wi(d + 0xBC, e.r.choice([0, 99, 100, 101])) for d in l[:-1]]; [e.wi(d + 0xBC, e.r.choice([0, 99])) for d in l[-1:]]; return [e.r.choice(l) if l and B(e, .2) else scr(e, 'New')]
def _tut(e):
    stack(e); e.wu(0x552348, 0 if B(e, .1) else screen(e, 'x', e.r.choice(['buymenu', 'buymenu', 'buymenu', 'buymen']))); e.wu(0x55209C, 0 if B(e, .1) else e.cstr(e.r.choice(['cs_training', 'cs_training', 'cs_trainings', 'de_dust']))); e.b(0x55234C, 1); e.b(0x5523F4, B(e), B(e), B(e, .7)); e.wi(0x548740, e.r.randrange(4)); return []
def _pop(e): stack(e); return []
def _scale(e): p = e.alloc(8); e.f(p, e.r.uniform(0, 640), e.r.uniform(0, 480)); e.f(0x385400, e.r.choice([640., 720.]), 480., 640., e.r.choice([480., 440.])); return [e.alloc(8), p]
def _stick(e):
    l = stack(e); [e.wu(l[0] + o, e.r.choice([0, 0x99])) for o in (0x380, 0x38C, 0x390) if l]; e.wi(0x5523C0, e.r.choice([0, 0x100, 0x200, 0x400, 0x800, 0xF00, 0xFFFF, 1])); return [e.r.uniform(-1, 1), e.r.uniform(-1, 1)]
def _cmd(e): e.stub('Cbuf_AddText'); return [0 if B(e, .1) else e.cstr(e.r.choice(['back', '!pause', '', '!', 'open Main']))]
def _opened(e):
    l = stack(e); e.b(0x37A818, B(e))
    if l:
        [e.wu(l[0] + o, e.r.choice([0, e.cstr('sim%d' % o)])) for o in (0x20, 0x24, 0xB0)]; t = e.ru(l[0] + 0x380)
        if t: e.wi(t + 0x9C, e.r.randrange(-2, 12))
    return []
def _buy(e): stack(e); e.stub('UI_CloseAll'); e.stub('UI_IsDialogOpen', B(e, .2)); e.b(0x552346, B(e, .8)); e.wi(0x548740, e.r.randrange(4)); e.b(0x5BD9A0, B(e)); e.wu(0x55209C, e.cstr(e.r.choice(['cs_training', 'de_dust']))); return []
def _main(e):
    stack(e, 0); launcher(e); e.wi(0x5259E0, e.r.randrange(1, 7)); e.wi(0x5259E0 + 0x204, B(e)); e.b(0x554344, B(e), B(e), B(e)); e.f(0x37772C, e.r.choice([0., 1.])); e.f(0x37BF9C, e.r.choice([0., 5.])); e.f(0x37BFB0, e.r.choice([0., 1.])); e.wi(0x37CA8C, e.r.choice([0, 77]))
    d = screen(e, 'x', 'y', tab=0 if B(e, .05) and e.ri(0x5259E0) in (2, 3) else table(e, e.r.randrange(3, 7))); t = e.ru(d + 0x380); e.stub('UI_FindDialog', d)
    if t:
        for k in range(e.ru(t + 0x64) - e.ru(t + 0x60) >> 5): e.wu(e.ru(t + 0x60) + 32 * k, e.cstr(e.r.choice(['open x', 'open y', 'open InGame_ConfirmRestartMatch', 'OPEN InGame_ConfirmRestartMatch'])))
    return []
def _team(e): stack(e, 0); launcher(e); e.f(0x37772C, e.r.choice([0., 0., 1.])); e.stub('UI_FindDialog', screen(e, 'Scoreboard')); return []
def piece(e): p = e.alloc(0x148); [e.wu(p + 4 * i, e.r.choice([0, e.cstr('piece%d' % i)])) for i in range(3)]; return p
def pieces(e):
    l = stack(e, lo=1); [e.wu(l[0] + 0xC4 + 4 * i, 0 if B(e, .1) else piece(e)) for i in range(8)]; e.wu(l[0] + 0x28, e.r.choice([0, e.cstr('sel')])); e.wi(0x385420, e.r.randrange(8)); e.wi(0x5523C4, e.r.choice([0, 1, 0x1000, 0x1001, 2])); e.stub('UIPiece_IsGreyedOut', B(e, .4)); return l
def _piece(e): pieces(e); return []
def _nopiece(e): l = stack(e); [e.wu(l[0] + 0x28, e.r.choice([0, e.cstr('sel'), e.cstr('sel')])) for i in l[:1]]; return []
def _high(e): l = pieces(e); e.wu(l[0] + 0xC4 + 4 * e.ru(0x385420), piece(e)); return []
def _close(e):
    l = stack(e); e.stub('UI_PauseGame'); e.stub('UI_CloseAll'); e.stub('UI_LeaveMenus'); e.stub('UI_ScreenOpened'); e.wi(0x551854, B(e)); e.wi(0x552C94, B(e)); e.f(0x37772C, e.r.choice([0., 1.]))
    if B(e, .4): [e.wu(d + 0x37C, 0) for d in l[:1]]
    return [e.cstr(e.r.choice(['', ''] + e.names[:3]).swapcase())]
def _ammo(e): l = stack(e); [e.wu(l[0] + 4, 0) for i in l[:1] if B(e, .1)]; e.b(0x5523F4, 0); return []
def _letter(e): return [e.r.choice([1 << e.r.randrange(17), 0, 3, 0x81, 0x101, 0x1001, 0x3000])]
def _pcode(e): e.wu(0x526D60, *[1 << e.r.randrange(14) for _ in range(4)]); return []
def _addpc(e): _pcode(e); e.stub('UI_PassCodeEntered'); e.wi(0x5523EC, e.r.randrange(-1, 7)); return [1 << e.r.randrange(14)]
def buttons(e, o):
    l = stack(e, lo=0 if B(e, .1) else 1); e.stub('UI_AddPassCodeButton'); e.stub('UI_BuyPrimaryAmmo'); e.stub('UI_BuySecondaryAmmo'); e.stub('UI_CanBuyAmmo', B(e)); p = e.r.choice([.2, .9]); e.b(0x37ABA0, B(e, .85)); e.b(0x5523F7, B(e), B(e)); e.wi(0x5523C4, e.r.getrandbits(16)); e.wi(0x5523EC, e.r.randrange(3))
    if l: e.wi(l[0] + 0x2F0, B(e)); e.wu(l[0] + 0x2F4, B(e) * 0x55); [e.wu(l[0] + o + 4 * i, e.cstr('btn%d' % i) if B(e, p) else 0) for i in range(16)]
    return [e.r.choice([1 << e.r.randrange(16), 1 << e.r.randrange(16), e.r.getrandbits(16)])]
def _down(e): return buttons(e, 0x30)
def _up(e): return buttons(e, 0x70)
def _gm(e): e.stub('UI_OpenTeamMenu'); return [e.r.choice([1, 2, 2, 3, 26, 99])]
CASES = [case('UI_Floor', _floor), case('UI_StartClock', _clk), case('UI_ResetClock', _clk), case('UI_UpdateClock', _clk), case('UI_ClearTextures', _clear), case('UI_LoadTexture', _loadtex), case('UI_LocalizeString', _loc), case('WString_ToString', _tostr),
    case('UI_FatalError', _fatal, n=20), case('UI_ParseError', _parse, n=20), case('stristr_', _stri), case('UIDelayedCommand_Construct', _delc), case('UI_DelayCommand', _delay), case('UI_RunDelayedCommand', _rundel), case('UI_PauseGame', _pause, n=300),
    case('UI_CloseAll', _closeall), case('UI_LeaveMenus', _leave), case('UI_PushScreen', _push), case('UI_SwapScreen', _swap), case('UI_CheckTutorial', _tut, n=300), case('UI_PopScreen', _pop), case('UI_PopScreen_', _pop), case('UI_ScaleToScreen', _scale), case('UI_SetLeftStick', _stick),
    case('ClientUI_Command', _cmd), case('UI_ScreenOpened', _opened), case('UI_OpenBuyMenu', _buy), case('UI_ShowMainMenu', _main, n=400), case('UI_OpenTeamMenu', _team), case('UI_CommandOfPiece', _piece), case('UI_CommandOfNoPiece', _nopiece), case('UI_HighlightPiece', _high),
    case('UI_CloseScreen', _close, n=600), case('UI_BuyPrimaryAmmo', _ammo), case('UI_BuySecondaryAmmo', _ammo), case('UI_GetButtonLetter', _letter), case('UI_PassCodeEntered', _pcode), case('UI_AddPassCodeButton', _addpc), case('UI_ButtonsDown', _down, n=400), case('UI_ButtonsUp', _up), case('UI_OpenGameMenu', _gm)]
