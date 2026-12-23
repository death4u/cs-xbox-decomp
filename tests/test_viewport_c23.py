"""the viewport, the command menus and their buttons (vgui_TeamFortressViewport)"""
from hud23lib import *
import vgui21lib as VG, xui21lib as X
from vgui21lib import new, vt, world, VT_BY_NAME
VG.SLOTS.update(CounterStrikeViewport=128, SpectatorPanel=128, ScorePanel=128, Button=152, CommandButton=154, CCommandMenu=128, CMenuPanel=134, CImageLabel=141)
size(a1AF400=30, a1AF710=101)
C = 'CounterStrikeViewport_'; XI = 0x57E978; TI = 0x548A28
def setv(e, cls, name, val):
    """what a fake virtual function of vt(cls) returns"""
    v = vt(e, cls); c = cls
    while (c, name) not in VT_BY_NAME: c = CLASSES[c][0]
    _, slot, ret, _, at = VT_BY_NAME[c, name]; e.mc.act[e.ru(v + 4 * slot)] = e._mk('v:' + name, ret, [('ecx', 'p')] + [('s', t) for t in at], 'r', None, val)
CLASSES = c2lib.CLASSES
def button(e, sub=.4, cls='CommandButton', size=0x140):
    b = new(e, cls, size, 0); e.wi(b + 0xC, e.r.randrange(200), e.r.randrange(60)); e.wi(b + 0xF0, e.r.choice([0, 0, 0, 1, 2])); e.w(b + 0x104, b'Some text\0'); e.b(b + 0x124, e.r.choice([0x31, 0x32, 0x30, 0])); return b
def menu(e, n=None, depth=1, parent=0, y=30.0):
    """a CCommandMenu with buttons, some of them with submenus"""
    m = new(e, 'CCommandMenu', 0x26C, 0); e.wi(m + 4, 5, 7, 0) if 0 else e.wi(m + 4, 11, 22, 160, e.r.choice([30, 90, 300, 500])); n = e.r.randrange(5) if n is None else n; e.wu(m + 0xBC, parent); e.wi(m + 0xC0, e.r.randrange(200), e.r.randrange(300))
    for i in range(n):
        b = button(e); e.wu(m + 0xC8 + 4 * i, b); e.wu(b + 0xFC, m)
        if depth and B(e, .4): e.wu(b + 0xF8, menu(e, None, depth - 1, m, y))
    e.wi(m + 0x258, n); e.wi(m + 0x260, B(e)); e.f(m + 0x264, y); return m
def vp(e, real=0):
    """gViewPort with a few menus"""
    cl(e); heap(e); world(e); v = new(e, 'CounterStrikeViewport', 0xA84, 0); e.wu(G['gViewPort'], v); w = lambda o, *x: e.wu(v + o, *x); setv(e, 'CommandButton', 'IsNotValid', lambda a: int(e.rs.random() < .25)); e.wi(G['g_iScreenWidth'], 640); e.wi(G['g_iScreenHeight'], 480)
    e.wi(v + 4, 0, 0, 640, 480); w(0xC4, B(e, .9)); ms = [menu(e, None, 1) for _ in range(4)]; w(0xC8, *ms); w(0x1A0, 4); w(0xA24, 0, 1, 2, 3); w(0x190, e.r.choice(ms + [0])); e.wi(G['g_iPlayerClass'], e.r.choice([0, 1, 4, 8, 8, 9, 9, 9])); e.wi(G['g_iTeamNumber'], e.r.randrange(6))
    w(0xA5C, new(e, 'ScorePanel', 0x294, 0) if B(e, .9) else 0, new(e, 'SpectatorPanel', 0x100, 0) if B(e, .9) else 0); pm = [new(e, 'CMenuPanel', 0xD4, 0) for _ in range(3)]; k = e.r.randrange(4); [e.wu(p + 0xC0, pm[i + 1] if i + 1 < k else 0) for i, p in enumerate(pm)]
    [e.wi(p + 0xC4, e.r.choice([2, 2, 3, 3, 4, 5, 6, 9])) for p in pm]; w(0xA20, pm[0] if k else 0); w(0xA34, *[new(e, 'CMenuPanel', 0xD4, 0) * B(e, .8) for _ in range(10)]); e.pm = pm
    w(0x814, B(e), *[e.r.choice([0, 1, -1, 512]) for _ in range(5)], B(e), e.r.randrange(3), e.r.randrange(1, 5), e.r.getrandbits(5), B(e)); hud(e, m_flTime=5.5, m_iIntermission=B(e, .15)); e.wi(0x1C8 + v, B(e)); e.w(v + 0x1CC, b'motd ' * e.r.randrange(4) + b'\0')
    h = new(e, 'IVoiceStatusHelper', 8, 0) if 0 else obj(e, 'IVoiceStatusHelper', 16, 8); e.wu(G['g_ClientVoiceMgr'] + 0x7C40, h); e.b(G['g_ClientVoiceMgr'] + 0x7CAC, 1); pinfos(e); infos(e); clset(e, 'GetMaxClients', e.r.choice([16, 16, 1])); e.wi(G['g_iUser1'], e.r.choice([0, 1, 3, 4, 5, 6])); e.wi(G['g_iUser2'], e.r.choice([0, 1, 5, 17]))
    d = e.alloc(0x40); e.wu(0x54323C, d); play = int(e.r.random() < .15); e.wu(d + 4, e.fn('IsPlayingback', 'i', '', val=play)); return v
def imagelabel(e):
    """the arrow and the marks: a fake label instead of the image from the disk"""
    vt(e, 'CImageLabel')
    def f(e, a): e.wu(a[0], e.on['vt:CImageLabel'])
    e.stub('CImageLabel_Construct', lambda a: a[0], fn=f)
S_ = lambda e: e.cstr(e.r.choice(['Buy', 'Some text', 'A long text of more than thirty-two characters']))
# buttons
def mk(e, sz=0x240): vp(e); imagelabel(e); return e.alloc(sz)
def b_xywh(e): return [e.r.randrange(300), e.r.randrange(300), e.r.randrange(20, 300), e.r.randrange(10, 60)]
def _spect(e): return [mk(e), S_(e)] + b_xywh(e)
def _class(e): return [mk(e), e.r.randrange(-1, 9), S_(e)] + b_xywh(e) + [B(e)]
def _state(e): return [mk(e), e.r.randrange(4), S_(e)] + b_xywh(e)
def _build(e): return [mk(e), e.r.randrange(4), e.r.randrange(2), S_(e)] + b_xywh(e)
def _toggle(e): s = mk(e); clset(e, 'GetCvarPointer', cvarp(e, 1.0)); return [s, e.cstr('cl_autowepswitch'), S_(e)] + b_xywh(e) + [B(e)]
def _btn(e, **kw):
    vp(e); b = button(e, size=0x240); e.wu(b + 0xF8, 0x5000 * B(e)); p = menu(e, 2); q = menu(e, 2, 0); e.wu(e.ru(q + 0xC8) + 0xF8, p); e.wu(p + 0xBC, q * B(e)); e.wu(b + 0xFC, p * B(e, .8)); return b
def _self(e): return [_btn(e)]
def _valid(e): b = _btn(e); e.wi(b + 0x130, e.r.choice([0, 1, 2, 3, 4, 5, 8, 9, 0]), e.r.randrange(3)); return [b]
def _map(e): b = _btn(e); e.w(b + 0x130, b'maps/a.bsp\0'); clset(e, 'GetLevelName', e.r.choice([0, e.cstr('maps/a.bsp'), e.cstr('maps/b.bsp')])); return [b]
def mark(e, b): e.wu(b + 0x130, 0x35F7E0, B(e, .8) * cvarp(e, e.r.choice([0.0, 1.0])), new(e, 'CImageLabel', 0xD4, 0), new(e, 'CImageLabel', 0xD4, 0)); return b
def _paint(e): return [mark(e, _btn(e))]
def _sig(e): return [mark(e, _btn(e)) + 0x130, 0x5000]
def _sigm(e): return [mark(e, _btn(e)) + 0x130, 0, 0x5000]
# signals
CMDS = ['jointeam 1', 'jointeam 2', 'jointeam 3', 'jointeam 4', 'jointeam 5', 'spectate']
def _cmd(e): vp(e); s = e.alloc(0x108); e.w(s + 4, e.r.choice(CMDS).encode() + b'\0'); e.wi(s + 0x104, B(e)); return [s, 0x5000]
def _cons(e): return [e.alloc(0x108), e.cstr(e.r.choice(['feign', 'y' * 300]))]
def _move(e): return [0x5000, 1, 2, 0x5000]
def _pop(e): v = vp(e); s = e.alloc(12); e.wu(s + 4, e.ru(v + 0xC8), button(e) * B(e)); return [s, 0x5000]
def _text(e): vp(e); e.stub(C + 'ShowVGUIMenu'); s = e.alloc(8); e.wi(s + 4, e.r.choice([0, 4, 5])); return [s, 0x5000]
def _cvar(e): vp(e); e.stub(C + 'UpdateSpectatorPanel'); s = e.alloc(12); e.wu(s + 4, cvarp(e, e.r.choice([0.0, 1.0, 2.5]))); return [s, 0x5000]
def _follow(e): vp(e); e.stub('CHudSpectator_FindPlayer'); s = e.alloc(0x104); e.w(s + 4, b'Player3\0'); return [s, 0x5000]
def _hl(e): b = _btn(e); s = e.alloc(12); e.wu(s + 4, b, b); return [s, 0x5000]
# menus
def _menuc(e): vp(e); return [e.alloc(0x26C), 0x5000 * B(e), B(e), 10, 20, 160, e.r.choice([0, 300])]
def _next(e): vp(e); return [e.pm[0], new(e, 'CMenuPanel', 0xD4)]
def _add(e): vp(e); m = menu(e, 1); e.wi(m + 0x258, e.r.choice([0, 3, 8, 9, 10, 99, 100])); return [m, button(e)]
def _key(e): vp(e); return [menu(e, 4), e.r.choice([0x30, 0x31, 0x32])]
def _menu(e): vp(e); return [menu(e, None, 2)]
def _findb(e): vp(e); m = menu(e, 4, 1); return [m, e.r.choice([e.ru(e.ru(m + 0xC8) + 0xF8), e.ru(e.ru(m + 0xCC) + 0xF8), 0x5000])]
def _vis(e): vp(e); return [menu(e, None, 2, y=e.r.choice([15.0, 30.0, 30.5])), e.r.choice([0, 25]), B(e, .2)]
def _pos(e): vp(e); return [menu(e, None, 2, y=e.r.choice([15.0, 30.0, 30.5])), e.r.choice([0, 25, 300, -500])]
def _chain(e): vp(e); return [menu(e, 0, 0, menu(e, 0, 0, menu(e, 0, 0)))]
def full(e):
    """a viewport that can make real menus and buttons"""
    v = vp(e); imagelabel(e); e.wi(v + 0x1A0, 4); [e.wu(v + 0xC8 + 4 * i, menu(e, 1, 0)) for i in range(4)]; e.wu(v + 0x190, e.ru(v + 0xC8)); e.stub('SetLocalisedText', fn=lambda e, a: e.u.mem_write(a[1], b'Localised\0')); clset(e, 'GetCvarPointer', cvarp(e, 1.0)); return v
def _sub(e): v = full(e); b = button(e, size=0x140); return [v, b, e.ru(v + 0xC8) * B(e, .8), e.r.randrange(200)]
def _mouse(e): cl(e); return [0x5000, B(e), 0x5000]
def item(e, k, d=1):
    r = e.r; t = []
    for i in range(k):
        x = r.random(); key = str(i + 1)
        if d and x < .25: t += [key, 'Menu%d' % i, '{'] + item(e, r.randrange(1, 3), d - 1) + ['}']
        elif x < .35: t += ['MAP', 'de_dust', key, 'Map button', 'cmd']
        elif x < .45: t += ['TEAM%d' % r.randrange(1, 3), key, 'Team button', 'cmd']
        elif x < .6: t += ['TOGGLE', key, 'Toggle button', 'hud_x']
        elif x < .7: t += [r.choice(['SCOUT', 'ENGINEER', 'SPY']), key, 'Class button', 'cmd']
        elif x < .8: t += ['CUSTOM', key, 'Custom', r.choice(['!CHANGETEAM', '!OTHER', '!SPY'])] + (['{', '}'] if d and B(e, .3) else [])
        else: t += [key, 'Button %d of the menu with a long name' % i, 'cmd %d' % i]
    return t
def _create(e):
    v = full(e); t = item(e, e.r.randrange(5)) + ['}'] * e.r.choice([0, 1, 1, 1, 2]) + (['1', 'x', 'y'] if B(e, .1) else []); st = [0]; n = e.r.choice([4, 4, 4, 48]); e.wi(v + 0x1A0, n); [e.wu(v + 0xC8 + 4 * i, menu(e, 0, 0)) for i in range(4, n)]
    def pf(e, a): s = t[st[0]] if st[0] < len(t) else ''; st[0] += 1; e.u.mem_write(a[1], s.encode() + b'\0')
    clset(e, 'COM_ParseFile', lambda a: 0x5000 + st[0], fn=pf); clset(e, 'COM_LoadFile', 0x5000 * B(e, .93)); e.stub(C + 'CreateCustomButton', button(e) * B(e, .9)); return [v, e.cstr('commandmenu.txt'), B(e), 64, B(e), 160.0, e.r.choice([30.0, 15.0]), e.r.randrange(100)]
def _dis(e): v = full(e); return [v, button(e), e.ru(v + 0xC8), e.cstr('disguise_enemy'), 10]
CUST = '!CHANGETEAM !CHANGECLASS !MAPBRIEFING !CLASSDESC !SERVERINFO !SPY !FEIGN !FEIGNSILENT !FEIGNSTOP !DISGUISEENEMY !DISGUISEFRIENDLY !DISGUISE !DETPACKSTART !DETPACKSTOP !BUILD !BUILDSENTRY !BUILDDISPENSER !ROTATESENTRY180 !ROTATESENTRY !DISMANTLEDISPENSER !DISMANTLESENTRY !DETONATEDISPENSER !DETONATESENTRY !BUILDSTOP !OTHER'.split()
def _cust(e): v = full(e); e.w(v + 0x980, b'Five\0'); e.w(v + 0x9A0, b'Twenty\0'); return [v, S_(e), e.cstr(e.r.choice(CUST)), e.r.randrange(100)]
def _malloc0(f):
    """the same without memory for the signals"""
    return f
# viewport
def _ctor(e):
    vp(e); s = e.alloc(0xA84); e.stub('CSchemeManager_Construct', fn=lambda e, a: e.u.mem_write(a[0] + 4, struct.pack('<II', lst, 3))); lst = e.alloc(0x7C * 3); rbytes(e, lst, 0x7C * 3); e.stub('CSchemeManager_getSchemeHandle', lambda a: e.rs.randrange(4)); e.stub(C + 'Initialize'); e.stub(C + 'CreateSpectatorMenu'); e.stub(C + 'CreateScoreBoard'); e.stub(C + 'UpdatePlayerMenu')
    def cm(e, a): n = e.ru(s + 0x1A0); e.u.mem_write(s + 0x1A0, struct.pack('<I', n + 1))
    e.stub(C + 'CreateCommandMenu', lambda a: e.ru(s + 0x1A0) - 1, fn=cm); return [s, 0, 0, 640, 480]
def _init(e): v = vp(e); e.b(v + 0x9E0, 5); e.b(v + 0xA64, 5); return [v]
def _v(e): return [vp(e)]
def _show(e): v = vp(e); e.wu(v + 0xA20, e.pm[0] * B(e, .1)); clset(e, 'Cmd_Argc', e.r.randrange(1, 5)); s = e.cstr(e.r.choice(['1', '2', '3x'])); clset(e, 'Cmd_Argv', lambda a: s if a[0] else 0 if 0 else s * (a[0] != 2)); ents(e); return [v, e.r.randrange(4)]
def ents(e):
    en = [cent(e, i) for i in range(1, 18)]; [e.wi(x + 4, B(e, .9)) for x in en]; [e.b(x + 0x204, B(e, .8)) for x in en]; clset(e, 'GetEntityByIndex', lambda a: en[a[0] - 1] if a[0] % 5 else 0); clset(e, 'GetLocalPlayer', en[2])
def _final(e): vp(e); e.stub('ScorePanel_Open'); e.wu(G['gViewPort'], e.ru(G['gViewPort']) * B(e, .8)); return []
def _sb(e): v = vp(e); e.stub('ScorePanel_Open'); return [v]
def _setm(e): v = vp(e); return [v, e.r.choice([0, e.ru(v + 0xC8)])]
def _updm(e): v = vp(e); ents(e); return [v, e.r.randrange(4)]
def _updp(e): v = full(e); ents(e); return [v, 3]
def _duck(e): e.stub('CHudMessage_MessageAdd'); return [e.cstr('Press DUCK')]
def _csb(e): v = vp(e); e.stub('ScorePanel_Construct', lambda a: a[0], fn=lambda e, a: e.wu(a[0], e.on['vt:ScorePanel'])); vt(e, 'ScorePanel'); return [v]
def _csp(e): v = vp(e); e.stub('SpectatorPanel_Initialize'); return [v]
def loc(e): e.stub('SetLocalisedText', fn=lambda e, a: e.u.mem_write(a[1], b'Localised\0')); s = e.cstr('Buffered'); e.stub('BufferedLocaliseText', s)
def _textw(e):
    v = vp(e); loc(e); e.wi(G['g_iPlayerClass'], e.r.randrange(13)); e.w(v + 0x9E0, e.r.choice([b'\0', b'\0', b'de_dust\0'])); e.w(v + 0xA64, b'Server\0' if B(e) else b'\0'); clset(e, 'GetLevelName', e.r.choice([0, e.cstr('maps/cs_italy.bsp'), e.cstr('maps/cs_italy.bsp'), e.cstr('noslash.bsp')])); clset(e, 'COM_LoadFile', 0x5000 * B(e, .8)); return [v, e.r.choice([1, 1, 1, 2, 2, 2, 2, 3, 4, 5])]
def _showm(e): v = vp(e); loc(e); e.w(v + 0xA64, b'Server\0' if B(e) else b'\0'); e.stub('UI_OpenGameMenu', int(B(e, .1))); e.stub(C + 'CreateTextWindow', new(e, 'CMenuPanel', 0xD4) * B(e, .8)); return [v, e.r.choice([1, 2, 3, 4, 5, 5, 6, 7, 8, 9])]
def _info(e): v = vp(e); e.wu(v + 0xA5C, new(e, 'ScorePanel', 0x294, 0)); k = e.r.randrange(1, 18); clset(e, 'GetPlayerInfo', fn=lambda e, a: e.u.mem_write(a[1] + 6, bytes([a[0] == k]))); return [v]
def _pbg(e): v = vp(e); e.wu(v + 0xA5C, new(e, 'ScorePanel', 0x294, 0)); w = lambda o, *x: e.wi(v + o, *x); w(0x1A4, e.r.randrange(6), e.r.randrange(3), e.ri(G['g_iUser1']) if B(e) else 9, e.ri(G['g_iUser2']) if B(e) else 9); e.f(v + 0x198, e.r.choice([5.0, 6.0]), e.r.choice([5.0, 6.0])); ents(e); e.stub(C + 'UpdateSpectatorPanel'); e.stub('ScorePanel_Update'); e.stub('VGui_ViewportPaintBackground', fn=lambda e, a: e.log[-1][1].append(('x', e.rd(a[0], 16)))); return [v]
def _slot(e): return [vp(e), 3]
def _keyi(e): v = vp(e); e.wu(v + 0xA34, new(e, 'CMenuPanel', 0xD4)); clset(e, 'Con_IsVisible', B(e, .1)); return [v, B(e, .8), e.r.choice([27, 27, 13, 32, 0xA9, 0xCB, 0xD6, 0xDB, 0x30, 0x31, 0x32, 0x39, 0x3A, 0x2F, 97]), e.r.choice([0, e.cstr('slot3'), e.cstr('slot3'), e.cstr('+jump'), e.cstr('+use')])]
def M(n, f=None, data=None):
    def s(e): v = vp(e); ents(e); loc(e); f(e, v) if f else 0; return [v] + msgr(e, n, data(e) if data else None)
    return s
def _names(e, v): e.wu(v + 0x7CC, *[button(e) * B(e, .8) for _ in range(6)]); e.wu(v + 0x7E4, *[button(e) * B(e, .8) for _ in range(5)])
def _vg(e, v): e.stub(C + 'ShowVGUIMenu'); hud(e, m_fWaitingForMore=B(e)); e.w(G['g_szPrelocalisedMenuString'], b'Old menu ' * e.r.choice([1, 60]) + b'\0'); t = e.alloc(16); e.w(t, b'Replaced\0'); e.stub('UTIL_ReplaceKeyBindings', (k := B(e)), fn=lambda e, a: e.u.mem_write(a[1], struct.pack('<I', t)) if k else None)
def _vgd(e): return bytes([e.r.choice([4, 4, 5])]) + b'de_dust\0' * B(e) + bytes([e.r.choice([0, 1, 3]), 0, e.r.choice([0, 5, 255]), B(e)]) + b'Menu text\0'
def _motd(e, v): e.stub(C + 'ShowVGUIMenu'); clset(e, 'IsSpectateOnly', B(e, .3)); e.w(v + 0x1CC, b'm' * e.r.choice([0, 5, 1530, 1535]) + b'\0')
def _score(e, v): e.stub('ScorePanel_Update')
def _scored(e): return bytes([e.r.randrange(20)]) + bytes(e.r.randrange(256) for _ in range(8))
def tms(e, v): e.wu(v + 0xA5C, new(e, 'ScorePanel', 0x294, 0) if e.r.random() < .9 or not e.tm else 0); s = e.ru(v + 0xA5C); e.wi(s + 0x190, e.r.randrange(4)) if s else 0; [e.w(TI + 0x2C * i, n) for i, n in enumerate([b'\0', b'TERRORIST\0', b'CT\0', b'SPEC\0'])]
def _tscore(e, v): e.tm = 0; tms(e, v)
def _tinfo(e, v): e.tm = 1; tms(e, v); e.stub('ScorePanel_RebuildTeams')
def _spec(e):
    v = vp(e); X.localize(e); loc(e); pn = new(e, 'SpectatorPanel', 0x100, 0) * B(e, .96); e.wu(v + 0xA60, pn); d = e.alloc(0x398); e.wu(d, e.cstr('Spectator')); e.stub('UI_FindDialog', d)
    for o in (0x380, 0x384):
        t = e.alloc(0x158); r = e.alloc(64); e.wu(t + 0x60, r, r + 64, r + 64); e.wu(d + o, t)
        for k in range(2):
            c = e.alloc(0x78 * 3); e.wu(r + 32 * k + 0xC, c, c + 0x168, c + 0x168)
            for j in range(3): l = e.alloc(28); X.wstring(e, l, 'old'); e.wu(c + 0x78 * j + 0xC, l, l + 28, l + 28)
    if pn: e.wu(pn + 0xD8, button(e), 0, new(e, 'Label', 0xD0, 0), new(e, 'Label', 0xD0, 0), new(e, 'Label', 0xD0, 0)); e.wu(pn + 0xF0, new(e, 'Label', 0xD0, 0), new(e, 'Label', 0xD0, 0))
    e.wi(G['g_fOnlineGame'], B(e)); e.wi(G['g_fLinkGame'], B(e)); e.wi(G['g_iGameMode'], e.r.choice([1, 2, 3])); hud(e, m_iIntermission=B(e, .1), m_pCvarDraw=cvarp(e, float(B(e, .93))), m_iHealthPlayer=e.r.randrange(17), m_flRoundEnd=e.r.uniform(0, 200))
    e.wu(HUD + 0x2A0 + 0xF0C, cvarp(e, float(B(e))), cvarp(e, float(B(e)))); e.wi(HUD + 0x2A0 + 0xEEC, 5); clset(e, 'IsSpectateOnly', B(e, .3)); clset(e, 'GetLevelName', e.cstr('maps/de_dust.bsp')); clset(e, 'GetMaxClients', 16); e.wi(G['g_iTeamNumber'], e.r.randrange(4))
    for i in range(17): e.w(TI + 0x2C * i, e.r.choice([b'\0', b'TERRORIST\0', b'CT\0', b'SPECTATOR\0', b'\0'])); e.h(TI + 0x2C * i + 0x12, e.r.randrange(30)); e.f(XI + 0x4C * i + 0x40, e.r.choice([5.0, 6.5]), 0); e.wi(XI + 0x4C * i + 0x44, e.r.choice([0, 50, 100]))
    e.f(0x552F04, 0, 0, 0, 0); col = e.alloc(12); e.f(col, .25, .5, .75); e.stub('GetClientColor', col); e.stub('UI_IsDialogOpen', B(e))
    u1, u2, hp = e.ri(G['g_iUser1']), e.ri(G['g_iUser2']), e.ri(HUD + 0x1B4); p = u2 if 0 < u2 <= 16 and u1 != 3 else hp if e.rf(XI + 0x4C * hp + 0x40) > 6 else 0
    if not p or not e.ru(PINFO + 0x14 * p) or u1 == 5 and e.rf(e.ru(HUD + 0x2A0 + 0xF10) + 12) == 0: e.wi(G['g_iUser1'], 0)      # nobody to name: the original copies uninitialised text
    [e.stub(n) for n in ('CHudSpectator_CheckSettings', 'SpectatorPanel_ShowMenu', 'ClientUI_Command', 'SpectatorPanel_UpdateTopBar')]; return [v]
M_ = C + 'MsgFunc_'
CASES = [case('SpectButton_Construct', _spect, n=20), case('SpectButton_paint', _self, n=10), case('ClassButton_Construct', _class, n=20), case('TeamButton_IsNotValid', _valid, n=100), case('FeignButton_Construct', _state, n=10), case('FeignButton_IsNotValid', _valid, n=60), case('SpectateButton_IsNotValid', _valid, n=10),
         case('DisguiseButton_Construct', _state, n=10), case('DisguiseButton_IsNotValid', _valid, n=100), case('DetpackButton_Construct', _state, n=10), case('DetpackButton_IsNotValid', _valid, n=100), case('BuildButton_Construct', _build, n=10), case('BuildButton_IsNotValid', _valid, n=400), case('MapButton_IsNotValid', _map, n=20), case('TeamOnlyCommandButton_IsNotValid', _valid, n=30),
         case('ToggleCommandButton_Construct', _toggle, n=20), case('SpectToggleButton_Construct', _toggle, n=20), case('ToggleCommandButton_paint', _paint, n=30), case('SpectToggleButton_paint', _paint, n=30), case('SpectButton_paintBackground', _self, n=10), case('ToggleButton_cursorEntered', _sig, n=30), case('ToggleButton_cursorExited', _sig, n=30), case('ToggleButton_mousePressed', _sigm, n=5),
         case('CMenuHandler_StringCommand_Construct', _cons, n=8), case('CMenuHandler_StringCommand_actionPerformed', _cmd, n=20), case('CMenuHandler_StringCommandWatch_actionPerformed', _cmd, n=60), case('InputSignal_ignoreMove', _move, n=2), case('CMenuHandler_PopupSubMenuInput_cursorEntered', _pop, n=10), case('CMenuHandler_TextWindow_actionPerformed', _text, n=20),
         case('CMenuHandler_ToggleCvar_actionPerformed', _cvar, n=20), case('CMenuHandler_SpectateFollow_actionPerformed', _follow, n=5), case('CHandler_CommandButtonHighlight_cursorEntered', _hl, n=30), case('CHandler_CommandButtonHighlight_cursorExited', _hl, n=30),
         case('CCommandMenu_Construct', _menuc, n=20), case('CMenuPanel_SetNextMenu', _next, n=10), case('CCommandMenu_AddButton', _add, n=60), case('CCommandMenu_KeyInput', _key, n=60), case('CCommandMenu_ClearButtonsOfArmedState', _menu, n=20), case('CCommandMenu_FindButtonWithSubmenu', _findb, n=30), case('CCommandMenu_RecalculateVisibles', _vis, n=200), case('CCommandMenu_RecalculatePositions', _pos, n=200),
         case('CCommandMenu_MakeVisible', _chain, n=5), case(C + 'CreateSubMenu', _sub, n=30), case('CViewPortInputHandler_mousePressed', _mouse, n=6), case(C + 'CreateCommandMenu', _create, n=100), case(C + 'CreateDisguiseSubmenu', _dis, n=5), case(C + 'CreateCustomButton', _cust, n=150),
         case(C + 'Construct', _ctor, n=20), case(C + 'Initialize', _init, n=30), case(C + 'ShowCommandMenu', _show, n=60), case(C + 'HideCommandMenu', _v, n=30), case('ShowFinalScoreBoard', _final, n=20), case(C + 'ShowScoreBoard', _sb, n=20), case(C + 'HideScoreBoard', _sb, n=20), case(C + 'SetCurrentCommandMenu', _setm, n=20), case(C + 'UpdateCommandMenu', _updm, n=30),
         case(C + 'UpdatePlayerMenu', _updp, n=20), case(C + 'ShowDuckMessage', _duck, n=2), case(C + 'UpdateSpectatorPanel', _spec, n=400, note='left out: no player to name; the original then copies uninitialised text'), case(C + 'CreateScoreBoard', _csb, n=3), case(C + 'CreateTextWindow', _textw, n=200), case(C + 'ShowVGUIMenu', _showm, n=150), case(C + 'HideVGUIMenu', _v, n=20), case(C + 'HideTopMenu', _v, n=20), case(C + 'CreateSpectatorMenu', _csp, n=3),
         case(C + 'GetAllPlayersInfo', _info, n=10), case(C + 'paintBackground', _pbg, n=100), case(C + 'SlotInput', _slot, n=10), case(C + 'KeyInput', _keyi, n=500), case(M_ + 'ValClass', M(10), n=30), case(M_ + 'TeamNames', M(10, _names, lambda e: bytes([e.r.randrange(5)]) + b'Red\0Blue\0#Green\0x\0'), n=60), case(M_ + 'Feign', M(1), n=10), case(M_ + 'Detpack', M(1), n=10), case(M_ + 'BuildSt', M(2), n=10),
         case(M_ + 'VGUIMenu', M(0, _vg, _vgd), n=250), case(M_ + 'MOTD', M(0, _motd, lambda e: bytes([B(e)]) + b'Welcome\0'), n=60), case(M_ + 'ScoreInfo', M(0, _score, _scored), n=100), case(M_ + 'TeamScore', M(0, _tscore, lambda e: e.r.choice([b'CT\0', b'TERRORIST\0', b'zz\0']) + bytes([e.r.randrange(256), e.r.randrange(4)])), n=60),
         case(M_ + 'TeamInfo', M(0, _tinfo, lambda e: bytes([e.r.randrange(20)]) + e.r.choice([b'CT\0', b'TERRORIST\0', b'SPECTATOR\0'])), n=60), case(M_ + 'Spectator', M(0, None, lambda e: bytes([e.r.randrange(20), B(e)])), n=60), case(M_ + 'AllowSpec', M(1), n=20)]
