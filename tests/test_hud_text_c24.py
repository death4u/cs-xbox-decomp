from hud24lib import *
gaps(a1D6700=0x20, a1D6810=0x20, a1D7A10=0x20, a1D8050=0x20, a1D8070=0x20, a1D8380=0x20, a1D83A0=0x20, a1D8DF0=0x10, a1D9010=0x2E0, a1CED20=0x30)
from test_hud_status_c24 import vport, fwd, _init
PX, PI = 0x57E978, 0x57EE90
DN, MN, ST, SB, TM, UI = GH + 0x16B4, GH + 0x16E8, GH + 0x16CC, GH + 0x1474, GH + 0x1738, GH + 0x18DC
TITLES = {b'Health': 'Health', b'Friend': 'Friend', b'Enemy': 'Enemy !', b'Hostage': 'Geisel', b'Menu_OK': '\\y1.\\w OK\n', b'Cstrike_X': 'one\ntwo', b'Radio': '%s (RADIO): %s', b'Chat': '%s says hello\n', b'Mid': 'Hello %s and %s\r', b'Dest': 'over\r\n', b'Fire': 'Fire!\n'}
def titles(e):
    c = {}
    def f(a):
        k = e.cs(a[0])
        if k not in TITLES: return 0
        if k not in c: m = e.alloc(64); e.wi(m, -3 if k == b'Dest' else 0); e.wi(m + 36 + 4, 0); c[k] = m; e.wi(m + TMSG, e.cstr(TITLES[k]))
        return c[k]
    clset(e, 'TextMessageGet', f)
TMSG = 40
def names(e, l=('Bob', 'x' * 31, 'Al\xe9x', 'Anna')):
    """g_PlayerInfoList and g_PlayerExtraInfo"""
    for i in range(18): e.wi(PLI + PLS * i, e.cstr(c_(e, *l)) if B(e, .85) else 0); e.w(PX + 0x4C * i + 0x2A, struct.pack('<h', e.r.randrange(5)))
PLI, PLS = 0x5487B0, 0x14
# --- menu
def _minit(e): hud(e); hudlist(e); elem(e, MN, 0); rbytes(e, MN + 4, 0x20); return [MN]
def _esc(e): e.wi(0x549550, 0, 0, 0); return [e.cstr(c_(e, '\\', '\\w', '\\dx', '\\y1', '\\rab', '\\R2', '\\q', 'abc', ''))]
def _mdraw(e):
    t = hud(e); vport(e); e.wi(0x552B7C, 0) if B(e, .1) else 0; e.wi(MN + 0x14, 1, 0x3FF); e.f(MN + 0x1C, c_(e, -1.0, t, t + 1, t - 1)); e.w(0x549350, ''.join(c_(e, '\\yBuy', '\\w', '\n', '\n', '\\R300', '\\d3. x', '\\', 'abc', '\\r', '\\q') for _ in range(e.r.randrange(12))).encode() + b'\0')
    for n in ('CHud_DrawHudString', 'CHud_DrawHudStringReverse'): e.stub(n, lambda a: 40 + len(e.log))
    return [MN, t]
def _msel(e): hud(e); vport(e); e.wi(MN + 0x14, 1, 0x155); return [MN, c_(e, 0, 1, 2, 3, 9, 10, -1)]
def _mshow(e):
    hud(e); libc(e); titles(e); e.wi(MN + 0x14, B(e), 0, 0, B(e)); e.w(0x549148, b'old text ' * c_(e, 0, 2, 40) + b'\0'); e.b(0x549347, 0); x = e.cstr('bound keys')
    e.stub('UTIL_ReplaceKeyBindings', B(e), lambda e, a: e.wi(a[1], x)); return [MN] + msg(e, 'hbBz', c_(e, 0, 0x3FF, 5), c_(e, -1, 0, 5), B(e), c_(e, '#Menu_OK', 'abc #Cstrike_X end', 'z' * 300, ''))[1:]
# --- radio
SND = ['%!MRAD_GO', 'abc %!MRAD_FIREINHOLE Bob', 'nothing', '%!', '%!x{y']
def _play(e): e.stub('hudPlaySound'); return [e.cstr(c_(e, *SND))]
def _aud(e): hud(e); e.stub('hudPlaySound'); return [ST] + msg(e, 'Bz', e.r.randrange(17), c_(e, *SND))[1:]
def _bot(e): a = _aud(e); return a
# --- status bar
SBT = ['1 %c1: %p2\n2  %h: %i3%%', '%p1', '0 a%%b%x4%i9 %i12', '\n\n1 %c1 %p2 %h %i3', '', '9 no\n7 maybe', '#Cstrike_X', '-1 x\n3 %c3%c4%c5', '1 ' + 'w' * 100 + '%p2%p2%p2%p2']
def bar(e): titles(e); names(e); e.wi(SB + 0x214, 1, *[c_(e, 0, 1, 2, 3), c_(e, 0, 1, 2, 3, 4), *[c_(e, 1, 2, 3) for _ in range(3)], 0, 4]); [e.w(SB + 0x14 + 128 * i, c_(e, *SBT)[:120].encode() + b'\0') for i in range(2)]; e.wi(HH + 0x54, 0)
def _par(e): hud(e); bar(e); rbytes(e, SB + 0x114, 0x100); return [SB, B(e)]
def _sbd(e):
    t = hud(e); bar(e); fonts(e); libc(e); e.stub('UI_WidenText', c_(e, 0, 0x5550)); e.wi(SB + 0x234, B(e)); e.wi(0x548748, c_(e, 0, 0, 0, 0, 1)); e.wi(SB + 0x238, *[c_(e, 0, 0x380D60, 0x380D6C) for _ in range(2)])
    [e.w(SB + 0x114 + 128 * i, c_(e, b'\0', b' Friend: Bob\0', b' Enemy\0', b' Hostage\0', b'#x\0')) for i in range(2)]; e.stub('CHudStatusBar_ParseStatusString'); return [SB, t]
def _sbt(e): hud(e); return [SB] + msg(e, 'Bz', c_(e, 0, 1, 2, 255), c_(e, 'abc', 'q' * 150, 'q\n'))[1:]
def _sbv(e): hud(e); return [SB] + msg(e, 'Bh', c_(e, 0, 1, 7, 8, 255), c_(e, 5, -300))[1:]
# --- text messages
TX = ['#Cstrike_X', '#Radio', '#Chat', '#Mid', '#Dest', '#none', 'plain\n\n', '', 'a #Fire b', '#', '%s (RADIO): %s', '%s \n']
def _loc(e): cl24(e); titles(e); return [e.cstr(c_(e, *TX)), e.alloc(100), c_(e, 64, 64, 5)]
def _bloc(e): cl24(e); titles(e); return [e.cstr(c_(e, *TX))]
def _nl(e): a = e.alloc(80); e.w(a + 8, c_(e, b'abc\n\r\n\0', b'abc\0', b'a\rb\n\0', b'\r\r\0')); return [a + 8]
def _txt(e): hud(e); titles(e); vport(e); e.wi(0x552B7C, 0) if B(e, .1) else 0; e.stub('UI_SetRadioText'); e.stub('UI_SetChatText'); return msg(e, 'Bzzzzz', c_(e, 1, 2, 3, 3, 4, 5), *[c_(e, *TX) for _ in range(5)])[1:]
# --- death notices
def dlist(e, n):
    t = e.rf(GH + 0x68)
    for i in range(5):
        a = 0x548F50 + 100 * i; e.w(a, bytes(100))
        if i < n: e.w(a, c_(e, b'Bob\0', b'Kil ler\0')); e.w(a + 0x23, c_(e, b'Al\0', b'sentry\0')); e.wi(a + 0x48, c_(e, -1, 5, 24, 3), B(e, .3), B(e, .2), B(e, .2)); e.f(a + 0x58, t + c_(e, 5, 1, 50, 5, -1)); e.wi(a + 0x5C, c_(e, 0, 0x380D60), c_(e, 0, 0x380D54))
def width(e): clset(e, 'DrawConsoleStringLen', fn=lambda e, a: (e.wi(a[1], 7 * len(e.cs(a[0]))), e.wi(a[2], 12)))
def _dd(e): t = hud(e); vport(e); e.wi(0x552B7C, 0) if B(e, .1) else 0; dlist(e, e.r.randrange(5)); e.wi(0x380D48, 6); e.wi(DN + 0x14, 23); width(e); clset(e, 'DrawConsoleString', 21); return [DN, t]
def _di(e): rbytes(e, 0x548F50, 520); return [DN]
def _dm(e):
    hud(e); vport(e); e.wi(0x552B7C, 0) if B(e, .1) else 0; dlist(e, e.r.randrange(5)); names(e); width(e); p = cent(e, e.r.randrange(1, 4)); clset(e, 'GetLocalPlayer', p); clset(e, 'GetCvarFloat', c_(e, 6.0, 3.7)); e.wi(0x552CB8, c_(e, 0, 0, 25))
    e.wi(0x380D4C, c_(e, 200, 200, 90)); s = e.alloc(16); e.wi(s, e.vtable('CPlayerStats', 12)); e.wi(GPS, s); e.stub('ScorePanel_DeathMsg'); e.stub('CHudSpectator_DeathMessage'); e.stub('CounterStrikeViewport_GetAllPlayersInfo')
    return [DN] + msg(e, 'BBBBz', e.r.randrange(4), c_(e, 0, 1, 2, 3, 255), B(e, .3), B(e, .3), c_(e, 'ak47', 'teammate', 'world', 'egon', 'gauss', 'knife', 'x' * 28))[1:]
GPS, VA, BZ, GTT, PCG = 0x552C98, 0x56D690, 0x552B9C, 0x548740, 0x552B94
# --- use icon
def _uinit(e): hud(e); hudlist(e); elem(e, UI, 0); rbytes(e, UI + 4, 0xC4); return [UI]
def _udraw(e): hud(e); e.wi(HH + 0x14, c_(e, 0, 50, 100, 100)); e.wi(0x548748, B(e, .1)); e.stub('UI_LocalizeText', e.alloc(20)); e.stub('XFont_TextWidth', e.r.uniform(0, 400)); e.stub('XFont_TextHeight', e.r.uniform(5, 40)); e.stub('XFont_DrawText', 5.0); e.w(UI + 0x44, c_(e, b'\0', b'hint\0', b'hint\0')); e.wi(UI + 0x2C, c_(e, 0, 7)); e.f(0x553620); e.wi(0x553620, 640, 480); return [UI, 1.0]
MOD = ['models/w_c4.mdl', 'models/hostage.mdl', 'models/hostage2.mdl', 'models/w_backpack.mdl', 'models/w_ak47.mdl']
def _uthink(e):
    hud(e); e.b(UI + 0x44, 65); e.f(0x56D69C, *vec(e)); o = e.rv(0x56D69C); ang = c_(e, [0.0, 0.0, 0.0], [80.0, 20.0, 0.0], vec(e, 60)); e.f(VA, *ang); e.b(BZ, B(e, .3)); e.wi(GTT, c_(e, 0, 1, 2)); g = e.alloc(0x100); e.wi(PCG, g if B(e, .95) else 0)
    if B(e, .05): e.wi(c2lib.G_GLOBALS, 0)
    h = [B(e), B(e, .7)]; e.stub('CHudAmmo_HasC4', lambda a: h[a[1] & 1])
    clset(e, 'GetCvarFloat', lambda a: 75.0 if e.cs(a[0]).endswith(b'radius') else .97); y = math.radians(ang[1]); p = math.radians(ang[0]); f = (math.cos(p) * math.cos(y), math.cos(p) * math.sin(y), -math.sin(p)); n = [e.r.randrange(5)]
    def it(e, a):
        n[0] -= 1
        if n[0] < 0: return
        d = e.r.uniform(5, 110); s = c_(e, .02, .3, .9); at = [o[i] + f[i] * d + e.r.uniform(-s, s) * d for i in range(3)]; e.wi(a[0], e.ru(a[0]) + 3); e.f(a[3], *at); e.f(a[4], *[x + 10 for x in at]); e.f(a[5], at[0] - 10, at[1] - 10, at[2] - 31); m = c_(e, *MOD); e.b(a[6], 'hostage' not in m and B(e, .8)); e.w(a[7], m.encode() + b'\0'); e.f(a[8], d)
    e.stub('NextUseEntity', lambda a: n[0] >= 0, it); return [UI]
N = 'CHudDeathNotice_'
CASES = [case('MsgFunc_ShowMenu', fwd('CHudMenu_MsgFunc_ShowMenu'), n=2), case('CHudMenu_Init', _minit, n=20), case('CHudMenu_InitHUDData', _minit, n=3), case('CHudMenu_Reset', _minit, n=3), case('ParseEscapeToken', _esc, n=60), case('CHudMenu_Draw', _mdraw, n=300), case('CHudMenu_SelectMenuItem', _msel, n=100), case('CHudMenu_MsgFunc_ShowMenu', _mshow, n=200),
    case('MsgFunc_SendAudio', fwd('CHudSayText_MsgFunc_SendAudio'), n=2), case('MsgFunc_BotRadio', fwd('CHudSayText_MsgFunc_BotRadio'), n=2), case('CHudSayText_Init', _init(ST), n=20), case('PlayRadioSentence', _play, n=40), case('CHudSayText_MsgFunc_SendAudio', _aud, n=60), case('CHudSayText_MsgFunc_BotRadio', _bot, n=100),
    case('MsgFunc_StatusText', fwd('CHudStatusBar_MsgFunc_StatusText'), n=2), case('MsgFunc_StatusValue', fwd('CHudStatusBar_MsgFunc_StatusValue'), n=2), case('CHudStatusBar_Init', _init(SB), n=20), case('CHudStatusBar_Reset', _init(SB, 0x23C), n=3), case('CHudStatusBar_ParseStatusString', _par, n=300), case('CHudStatusBar_Draw', _sbd, n=200), case('CHudStatusBar_MsgFunc_StatusText', _sbt, n=60), case('CHudStatusBar_MsgFunc_StatusValue', _sbv, n=60),
    case('MsgFunc_TextMsg', fwd('CHudTextMessage_MsgFunc_TextMsg'), n=2), case('CHudTextMessage_Init', _init(TM), n=20), case('SetLocalisedText', _loc, n=100), case('BufferedLocaliseText', _bloc, n=30), case('StripEndNewlinesFromString', _nl, n=20), case('StripEndNewlineFromString', _nl, n=20), case('ConvertCRtoNL', _nl, n=20), case('CHudTextMessage_MsgFunc_TextMsg', _txt, n=300),
    case('MsgFunc_DeathMsg', fwd(N + 'MsgFunc_DeathMsg'), n=2), case(N + 'Init', _init(DN), n=20), case(N + 'InitHUDData', _di, n=3), case(N + 'VidInit', _init(DN), n=10), case(N + 'Draw', _dd, n=300), case(N + 'MsgFunc_DeathMsg', _dm, n=400),
    case('MsgFunc_UseFeedback', lambda e: [e.cstr(c_(e, 'hint', 'u' * 200)), 5, 6], n=10), case('CHudUseIcon_Init', _uinit, n=20), case('CHudUseIcon_Reset', _uinit, n=4), case('CHudUseIcon_Draw', _udraw, n=60), case('CHudUseIcon_Think', _uthink, n=400)]
