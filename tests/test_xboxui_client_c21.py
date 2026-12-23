"""menu client and console commands (src/ui/xboxui_client_c2.c, xboxui_commands_c2.c)"""
from xui21lib import *
sizes({0xD7450: 0x90, 0xD7520: 0x23, 0xD7550: 0x1B8, 0xD8480: 9, 0xD9410: 0x2C, 0xD8660: 0x2B})
def U(name, f=lambda e: [], **kw):
    def s(e): ui(e); return f(e)
    return case(name, s, **kw)
def args(e, *a):
    e.wu(0x378558, e.fn('Cmd_Argc')); e.wu(0x37855C, e.fn('Cmd_Argv', 'v', 'o')); e.wi(0x4253E8, len(a)); e.wu(0x4251A8, *[e.cstr(x) for x in a]); e.wu(0x3720A8, e.cstr(''))
NAMES = ['Main', 'Second', 'InGame_Root', 'Buy']
def screen(e, name='Main', type_=None, tab=None, **kw):
    d = e.alloc(0x398); e.wu(d, e.cstr(name), e.cstr(type_ if type_ is not None else e.r.choice(['generic', 'buymenu', 'teamselectroot', 'spectator', 'tutorial', 'superlauncher', 'other', 'BuyMenu'])))
    for o in (8, 12, 16, 20, 24, 28): e.wu(d + o, e.r.choice([0, e.cstr('snd%d.wav' % o)]))
    e.wu(d + 0x380, tab if tab is not None else e.r.choice([0, table(e, e.r.randrange(1, 8), cells=2, choices=2)])); return d
def link(e, *l, active=None):
    for a, b in zip(l, l[1:] + (0,)): e.wu(a + 0x378, b)
    e.wu(0x5523D0, l[0] if l else 0); act = active if active is not None else l
    for a, b in zip(act, act[1:] + type(act)((0,))): e.wu(a + 0x37C, b)
    e.wu(0x5523D4, act[0] if act else 0)
def calls(e): 
    for n in ('ClientUI_Command', 'S_Play2D', 'UI_CloseAll', 'UI_PushScreen', 'UI_SwapScreen', 'UI_ScreenOpened', 'UI_LoadScreenResources', 'UI_FreeScreenResources', 'UI_PauseGame', 'UI_ClearTextures', 'UI_StartClock', 'UI_OpenBuyMenu', 'UI_ShowMainMenu', 'UI_CloseScreen', 'Profile_MakeCurrent'): e.stub(n)
    e.stub('UI_FatalError', fn=logva); e.stub_addr(0x3B970, 'Cbuf_AddText', 'v', 'c', [('edi', 's')])
def cbuf(e):
    s = e.mc.sym.get('Cbuf_AddText')
def someui(e):
    calls(e); l = tuple(screen(e, n) for n in NAMES[:e.r.randrange(4)]); link(e, *l); e.wu(0x5523D8, e.r.choice([0, screen(e, 'Prev')] + list(l[:1]))); return l
def _find(e): someui(e); return [e.cstr(e.r.choice(['main', 'Second', 'InGame_Root', 'none']))]
def _open(e):
    someui(e); e.stub('UI_StorePlayerData'); e.stub('UIDialog_LoadImages'); e.f(0x371BB0, e.r.choice([0.0, 0.0, -1.0, 1.0, 2.0])); e.wi(0x55248C, e.r.choice([0, 0, 1, 2])); return [e.cstr(e.r.choice(NAMES)), B(e)]
def _join(e): calls(e); return [e.r.randrange(5)]
def image(e, tex=None): i = e.alloc(0x18); e.wi(i, e.r.choice([-1, -1, 3, 5, 6])); e.wu(i + 0x14, e.r.choice([0, e.cstr('img')]) if tex is None else tex); return i
def ibox(e): b = e.alloc(0x14); e.wu(b, image(e, e.cstr('box.bmp'))); return b
def _images(e):
    e.stub('UI_LoadTexture', [3, 5, 0xFFFFFFFF, 6, 3, 3, 3, 3]); e.stub('ExportPrecacheList_Find', [0x111, 0x222, 0x333, 0x444]); d = screen(e); t = e.ru(d + 0x380)
    a = e.alloc(12); b = e.alloc(12); e.wu(a, e.cstr('n5'), 5, b); e.wu(b, e.cstr('n3'), 3, 0); e.wu(0x552354, e.r.choice([0, a, a]))
    for c, l, mk in ((0xE4, 0xE8, lambda: ibox(e)), (0x2F0, 0x2F4, lambda: image(e, e.cstr('c')))):
        n = e.r.randrange(3); e.wi(d + c, n)
        for i in range(n): e.wu(d + l + 4 * i, mk())
    for i in range(5): e.wu(d + 0x314 + 4 * i, e.r.choice([0, image(e, e.cstr('s'))]))
    n = e.r.randrange(3); e.wi(d + 0xB8, n)
    for i in range(n):
        p = e.alloc(0x148); e.wu(d + 0xC4 + 4 * i, p); e.wi(p + 0x20, -1); e.wi(p + 0x38, 3); e.wu(p + 0x34, e.r.choice([0, e.cstr('n')])); e.wu(p + 0x4C, e.r.choice([0, e.cstr('h')])); e.wu(p + 0x50, e.r.choice([0, ibox(e)]))
    if t:
        for i in range((e.ru(t + 0x64) - e.ru(t + 0x60)) // 32): e.wu(e.ru(t + 0x60) + 32 * i + 0x1C, e.r.choice([0, ibox(e)]))
    return [d]
def _lang(e): e.stub('GetLanguage_xb', 2); e.stub('LanguageMap_Get', cstring(e, e.alloc(28), rtext(e))); return [e.alloc(28)]
def _init(e):
    calls(e); e.stub_addr(0x3C760, 'Cmd_AddCommand', 'v', 'c', [('s', 's'), ('s', 'p')]); e.stub('Cvar_RegisterVariable'); e.stub('UI_LoadScreens')
    for a in (0x552084, 0x552080, 0x525BE4): e.wi(a, B(e, .3))
    e.wi(0x551854, B(e)); e.wi(0x5523B8, B(e, .2), B(e, .2)); e.b(0x552492, B(e, .7)); e.b(0x526FC0, *range(1, 22))
    def nm(e, a, i): s = e.rs.choice(['Office', 'Inferno', 'Office and Inferno', 'Other', '']); e.u.mem_write(a, b'\0' * 0x350); e.u.mem_write(a + 0x250, s.encode('utf-16le') + b'\0\0')
    e.stub('XFindFirstContent', e.r.choice([0x77, 0x77, 0xFFFFFFFF]), fn=lambda e, a: nm(e, a[2], 0)); e.stub('XFindNextContent', B(e), fn=lambda e, a: nm(e, a[1], 1)); e.stub('XFindClose')
    e.stub('UI_FindDialog', screen(e, 'PlayerMapVoting', tab=table(e, e.r.choice([19, 20, 21, 21]) if False else 21 if B(e, .3) else 22, cells=2, choices=2))); return []
def _free(e): calls(e); l = tuple(screen(e, n, tab=0) for n in NAMES[:e.r.randrange(4)]); link(e, *l); [e.w(d + 4, bytes(0x374)) for d in l]; link(e, *l); return []
def _restart(e): _free(e); e.stub('UI_LoadFile', 0 if B(e, .3) else e.cstr(' Main { } Second { modal "1" }')); a = e.ru(0x5523D4); e.wu(0x5523D8, e.r.choice([0, a, screen(e, 'Prev', tab=0)])); e.wu(0x37AA90, e.cstr('Menus.txt')); return []
def _any(e): someui(e); return []
def _move(e): someui(e); e.wi(0x37A81C, e.r.choice([24, 60, 100])); return [e.r.choice([1, -1])]
def _mv(e): _move(e); return []
def numtable(e, n, tab_cells=2, vals=(0, 1, 2, 5, 100, 255)): return table(e, n, cells=tab_cells, choices=len(vals), values=[str(v) for v in vals])
def _vol(e): calls(e); e.stub('SoundSystem_SetVolume'); t = numtable(e, e.r.randrange(1, 7), e.r.choice([1, 2, 2])); e.wi(t + 0x9C, e.r.randrange(7)); return [t]
def _volc(e): t = _vol(e)[0]; e.wi(t + 0x9C, 0); link(e, *([screen(e, tab=t if B(e, .8) else 0)] if B(e, .9) else [])) if False else link(e, *((screen(e, tab=t if B(e, .8) else 0),) if B(e, .9) else ())); return []
def _fval(e): c = e.alloc(0x78); cell(e, c, 0, 4, ['0', '12', '-1', '7']); return [c, e.r.choice([0, 12, -1, 7, 3])]
def pdata(e):
    l = [screen(e, n, 'generic', numtable(e, k, 2)) for n, k in (('SuperLauncher_Sound', 7), ('SuperLauncher_OnlineOptions', 4), ('SuperLauncher_ControllerOptions', 6), ('SuperLauncher_ControllerSetup', 2), ('InGame_OnlineOptions', 4), ('InGame_ControllerOptions', 8), ('PlayerMapVoting', 2), ('Other', 1))] + [screen(e, 'None', 'x', 0)]
    link(e, *l); e.b(0x5523FB, B(e, .9)); e.wi(0x551854, B(e)); e.w(0x552F78, bytes(0x152)); e.h(0x552F78, *[ord(c) for c in e.r.choice(['!!UNDONE!!', 'Me'])], 0); e.b(0x552F98, *[e.r.choice([0, 1, 2, 5, 100, 255, 3]) for _ in range(0x31)]); e.b(0x552FC7, 1, 2)
    e.b(0x552344, B(e)); e.stub('SoundSystem_ShowSoundtracks'); e.stub('Profile_Save'); e.stub('UI_SendShowHints')
def _store(e): pdata(e); return []
def _stored(e):
    """the original stores the uninitialised rest of its buffer"""
    for a in (0x552FC9, 0x553049):
        n = e.rd(a, 1)[0]; n = n if n < 128 else 1; e.u.mem_write(a + max(n, 1), bytes(0x80 - max(n, 1)))
def _fetch(e):
    pdata(e); n = 1 + 2 * (7 + 4 + 6 + 2 + 4 + 8 + 1); ch = [n if B(e, .7) else e.r.choice([0, 5])] + [e.r.randrange(6) for _ in range(127)]; e.b(0x552FC9, *ch); e.b(0x553049, *ch); return []
def _hints(e):
    p = e.player(); e.wi(e.edict(p), B(e, .1)); e.engine('PEntityOfEntIndex', e.edict(p) if B(e, .85) else 0); e.wi(e.globals + 0x90, e.r.choice([0, 1, 1, 8]))
    if B(e, .1): e.wu(0x527CE8, 0)
    e.wu(0x781344, 0, 0, e.r.choice([0, e.alloc(64), e.alloc(64)]), 64, 0); e.stub_addr(0x3ECE0, 'SZ_GetSpace', 'p', 'c', [('s', 'p'), ('s', 'i')], e.alloc(4)); e.stub('MSG_WriteString')
    e.stub_addr(0x65760, 'Info_SetValueForStarKey', 'v', 'c', [('s', 'p'), ('s', 's'), ('s', 's'), ('s', 'i')]); e.stub_addr(0x3F300, 'va', 'p', 'c', [('s', 's')], lambda a: a[0])
    e.wi(0x552084, B(e, .3)); e.wi(0x552080, B(e, .3)); e.wi(0x5259E0, e.r.choice([2, 2, 1, 4])); e.b(0x552FA8, B(e, .7)); return []
def _font(e): e.stub('CXBFont_Construct'); e.stub('CXBFont_Create'); return [e.alloc(0x100), e.cstr('Arial'), e.cstr('12')]
def _dtext(e): f = e.alloc(0x40); e.stub('Font_DrawText', fn=lambda e, a: e.log[-1][1].append(('v', e.rv(f + 0x10, 2)))); return [wstring(e, e.alloc(28), rtext(e)), f, 10.5, 20.0] + [e.r.random() for _ in range(4)] + [0.8, 0.7, 6, 300.0]
# --- commands
def cmd(*names):
    def f(e): someui(e); e.stub('UI_OpenScreen'); args(e, *(('xbui', 'cmd', 'Main', 'x')[:e.r.randrange(1, 5)] if B(e, .8) else ('xbui', 'cmd', 'Nothing'))); return []
    return f
def _xbui(e):
    fs = [e.fn('f%d' % i) for i in range(3)]; args(e, *('xbui', e.r.choice(['open', 'BACK', 'list', 'none', '']))[:e.r.choice([1, 2, 2, 2])]); e.wu(0x37A928, *([x for i, n in enumerate(['open', 'back', 'list']) for x in (e.cstr(n), fs[i])] if B(e, .95) else []), 0); return []
def _delay(e): args(e, *('xbui', 'delayedcommand', 'say', 'hello', '"x y"')[:e.r.randrange(2, 6)]); e.stub('UI_DelayCommand'); return []
def _buy(e):
    calls(e); e.stub('UI_CanBuy', B(e, .7)); link(e, *((screen(e, type_=e.r.choice(['buymenu', 'buymenu', 'BuyMenu', 'generic'])),) if B(e, .95) else ())); e.stub('UI_PlayBuyFailure')
    if B(e, .1) and e.ru(0x5523D4): e.wu(e.ru(0x5523D4) + 4, 0)
    return [e.cstr(e.r.choice(['weapon_ak47', 'item_kevlar', 'item_assaultsuit', 'weapon_glock18', 'weapon_none', 'item_defuser']))]
def _buyc(e): _buy(e); e.stub('UI_Buy'); args(e, *('xbui', 'buy', 'weapon_ak47')[:e.r.choice([1, 2, 3, 3])]); return []
def _item(e): return [e.cstr(e.r.choice(['weapon_ak47', 'item_kevlar', 'WEAPON_M4A1', 'none']))]
def _scale(e): _any(e); e.f(0x37AA98, e.r.choice([0.1, 0.11, 0.5, 1.0, 0.105])); return []
def disk(e):
    fr = e.r.choice([0, 0x4000, 0x8000, 0xC000, 0x10000, 0x7FFF, 0x140000000]); e.stub('GetDiskFreeSpaceExA', 1, fn=lambda e, a: e.u.mem_write(a[1], struct.pack('<Q', fr)))
def _dash(e): disk(e); e.stub('XLaunchNewImageA', fn=lambda e, a: e.log[-1][1].append(('s', e.rd(a[1], 0xC00)))); return [e.r.randrange(1, 5)]
def _dashc(e): e.stub('UI_LaunchDashboard'); return []
def wname(e, a): 
    b = b''; 
    while e.rd(a + len(b), 2) != b'\0\0' and len(b) < 64: b += e.rd(a + len(b), 2)
    return ('s', b)
def prof(e):
    calls(e); e.stub('Profile_LoadCurrent', e.r.choice([0, 0, 1, 2, 3, 0xFFFFFFFF])); lg = lambda e, a: e.log[-1][1].append(wname(e, a[0]))
    e.stub('Profile_LoadData', e.r.choice([0, 1, 1, 2, 3, 0xFFFFFFFF]), fn=lg); e.stub('Profile_Save', e.r.choice([0, 0, 1]), fn=lg); e.stub('Profile_Delete', B(e), fn=lg); e.stub('Profile_ListNames', B(e))
    e.w(0x552F78, bytes(e.r.randrange(256) for _ in range(0x152))); e.h(0x552F78, *[ord(c) for c in 'Current'], 0); e.h(0x552398, *([ord(c) for c in 'Picked'] if B(e) else []), 0)
def _load(e):
    prof(e); disk(e); l = [e.r.choice([0, 1, 1, 1]) for _ in range(9)]; sz = [e.r.choice([0, 5, 5, 5, 0xFFFFFFFF]) for _ in range(9)]
    e.stub('GetFileAttributesExA', lambda a: l.pop(), fn=lambda e, a: e.u.mem_write(a[2], bytes(32) + struct.pack('<I', sz.pop()))); e.stub('XFindFirstSaveGame', e.r.choice([0x77, 0xFFFFFFFF]), fn=lambda e, a: e.u.mem_write(a[1], b'\0' * 0x344))
    e.stub('XCreateSaveGame', fn=lambda e, a: e.u.mem_write(a[4], b'U:\\1234\\\0')); e.stub('XFindClose'); return []
def _prof(e): prof(e); return []
def _blank(e): return [wide(e, e.r.choice(['', ' ', '   ', 'x', '  x']))]
def _edit(e):
    prof(e); d = screen(e, tab=0); b = e.alloc(0x78); wstring(e, b + 0x34, e.r.choice(['', '  ', 'Name', 'A longer name', 'Picked', 'Current'])); e.wu(d + 0x388, b if B(e, .95) else 0); link(e, *((d,) if B(e, .97) else ())); return []
def _plist(e):
    prof(e); d = screen(e, tab=0); p = e.alloc(0x800); n = e.r.choice([0, 1, 2, 50]); e.wi(p + 0x50, n); s = e.r.randrange(max(n, 1)); e.h(p + 0x54 + 32 * s, 65, 66, 0); e.wi(p + 0x694, s, e.r.choice([s, 0])); e.wu(d + 0x390, p if B(e, .8) else 0); e.b(0x552375, B(e))
    e.stub('UIProfileList_LoadSelected', B(e)); e.stub('UIProfileList_DeleteSelected', B(e, .8), fn=lambda e, a: e.wi(p + 0x50, e.rs.choice([0, 1, 5]))); link(e, *((d,) if B(e, .95) else ())); return []
def _live(e): e.wi(0x561A98, B(e)); e.stub('LiveAware_Restart'); e.stub('LiveAware_Start'); return []
def _root(e):
    t = table(e, e.r.randrange(4), cells=1); p = e.ru(t + 0x60)
    for i in range((e.ru(t + 0x64) - p) // 32): e.wu(p + 32 * i, e.cstr(e.r.choice(['!LiveAware', '!liveaware', 'other'])))
    d = screen(e, e.r.choice(['InGame_Root', 'InGame_Root_CS', 'Other']), tab=t); a, b = e.alloc(0x44), e.alloc(0x44); wstring(e, a + 0x20, 'x'); wstring(e, b + 0x20, 'y'); e.wu(d + 0x10C, a, b); link(e, *((d,) if B(e, .95) else ()))
    now = e.r.choice([1000, 100, 0x7FFFFFFF]); e.stub('GetTickCount', now); e.wu(0x5D0E18, e.r.choice([now - 500, now - 501, now - 10, now + 5]), B(e)); e.b(0x5BD996, B(e)); e.stub('XNetGetEthernetLinkStatus', B(e)); e.stub('lstrcmpiA', lambda a: int(e.cs(a[0]).lower() != e.cs(a[1]).lower())); e.stub('LiveAware_GetStatusText')
    e.wi(0x552084, B(e, .3)); e.wi(0x552080, B(e, .3)); e.wi(0x5259E0, e.r.choice([4, 4, 2])); e.wi(0x561AA4, e.r.randrange(3)); return []
CASES = [U('UI_FindDialog', _find, n=60), U('UI_FindOpenDialog', _find, n=60), U('UI_JoinTeam', _join, n=20), U('UI_OpenScreen', _open, n=400), U('UIDialog_LoadImages', _images), U('UI_GetLanguageName', _lang, n=20), U('XboxUI_Init', _init, n=100), U('UI_FreeScreens', _free, n=20),
    U('UI_Restart', _restart, n=60), U('UI_PlayBuyFailure', _any, n=60), U('UITable_MoveSelection', _move, n=500), U('UITable_PlayVolume', _vol), U('UICell_FindValue', _fval, n=60), U('UI_StorePlayerData', _store, n=60, setup_after=_stored), U('UI_FetchPlayerData', _fetch, n=60),
    U('UI_SendShowHints', _hints), U('UIFont_ConstructNamed', _font, n=5), U('UI_DrawText', _dtext, n=60),
    U('xbui_f', _xbui), U('XUICmd_Open', cmd(), n=60), U('XUICmd_SilentOpen', cmd(), n=60), U('XUICmd_Swap', cmd(), n=60), U('XUICmd_Back', cmd(), n=60), U('XUICmd_List', cmd(), n=60), U('XUICmd_Stack', cmd(), n=60), U('XUICmd_Restart', _restart, n=20), U('XUICmd_Exit', _any, n=5),
    U('XUICmd_Debug', lambda e: (e.b(0x5523E0, B(e)), [])[1], n=10), U('XUICmd_MainMenu', _any, n=5), U('XUICmd_BuyMenu', _any, n=5), U('XUICmd_DelayedCommand', _delay, n=60), U('XUICmd_SetAppearance', cmd(), n=30), U('XUICmd_EnterPassCode', n=5), U('UI_FindBuyItem', _item, n=60),
    U('UI_Buy', _buy), U('XUICmd_Buy', _buyc, n=30), U('XUICmd_CanBuy', _any, n=5), U('XUICmd_TableMoveUp', _mv, n=60), U('XUICmd_TableMoveDown', _mv, n=60), U('XUICmd_TableIncreaseValue', _any, n=60), U('XUICmd_TableDecreaseValue', _any, n=60), U('XUICmd_SoundTableIncreaseValue', _volc, n=60),
    U('XUICmd_SoundTableDecreaseValue', _volc, n=60), U('XUICmd_TableIncreaseFontSize', _scale, n=60), U('XUICmd_TableDecreaseFontSize', _scale, n=60), U('XUICmd_TableToggleRowDisable', _any, n=60), U('XUICmd_TableToggleRowHighlight', _any, n=60), U('XUICmd_RowSelect', _any, n=60), U('UI_LaunchDashboard', _dash, n=30)] + \
    [U('XUICmd_DashboardFree%d' % i + ('Block' if i == 1 else 'Blocks'), _dashc, n=3) for i in (1, 2, 3, 4)] + [U('XUICmd_InitialLoadPlayerProfile', _load, n=400), U('XUICmd_InitialCreateDefaultPlayerProfile', _prof, n=60), U('UI_IsNotBlank', _blank, n=40)] + \
    [U('XUICmd_' + n, _edit) for n in ('CreatePlayerProfile', 'CreatePlayerProfile2', 'RenamePlayerProfile', 'RenamePlayerProfile2')] + [U('XUICmd_' + n, _plist, n=100) for n in ('ChangePlayerProfile', 'CancelChangePlayerProfile', 'DeletePlayerProfileRequested', 'CreatePlayerProfileRequested', 'RenamePlayerProfileRequested', 'DeletePlayerProfile')] + \
    [U('LiveAware_f', _live, n=10), U('InGame_Root_Simulate_f', _root, n=300)]
