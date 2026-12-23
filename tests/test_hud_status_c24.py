from hud24lib import *
gaps(a1D3600=0x20, a1D4A90=0x20, a1D4E90=0x20, a1D5ED0=0x20, a1D5EF0=0x40, a1D62B0=0x20, a1D62D0=0x50, a1D7290=0x50, a1D7540=0x20)
TR, TI, PB, SA, BA, GE, SI, FL = GH + 0x1330, GH + 0x1878, GH + 0x18A4, GH + 0x170C, GH + 0x1300, GH + 0x12E8, GH + 0x174C, GH + 0x134C
VP = 0x552B7C
def _init(a, n=0):
    def f(e): hud(e); hudlist(e); elem(e, a, 0); rbytes(e, a + 4, n or 0x18); return [a]
    return f
def fwd(n, l=5):
    def f(e): e.stub(n, 1); return [e.cstr('x'), l, 0x1234]
    return f
def one(a, *fmtv):
    """a message for the element at a: format, function giving its values"""
    def f(e): hud(e); elem(e, a, 0); m = msg(e, fmtv[0], *fmtv[1](e)); return ([a] if len(fmtv) < 3 else fmtv[2](m)) + m[1:]
    return f
def _pane(e): a = e.alloc(6400); rbytes(e, a, 6400); return [a]
def _list(e):
    l = [e.alloc(8) for _ in range(c_(e, 0, 1, 3))]
    for i, x in enumerate(l):
        b = e.alloc(0x20)
        if B(e, .8): elem(e, b, 0); e.wi(x, b)
        e.wi(x + 4, l[i + 1] if i + 1 < len(l) else 0)
    e.wi(GH, l[0] if l else 0); e.wi(0x552B8C, 0)
    if B(e): pman(e)
def _rh(e): hud(e); _list(e); e.wi(GH + 0x100, cvarp(e, c_(e, 90.0, 110.0, 40.0))); return [GH]
def _ih(e): hud(e); _list(e); rbytes(e, 0x548E64, 32); e.stub('CEnvironment_Reset'); [e.w(0x57F0A8 + 6400 * i + 400, b'abcd') for i in (0, 20, 39)]; return [GH]
def _con(e): hud(e); [e.stub('CHudStatusIcons_' + n) for n in ('EnableIcon', 'DisableIcon')]; m = msg(e, 'B', c_(e, 0, 3, 255)); return [GH] + m[1:]
def _rel(e): cl24(e); return msg(e, 'BB', c_(e, 0, 100, 255), c_(e, 0, 1))[1:]
def _train(e): hud(e); e.wi(TR + 0x14, c_(e, 0, 77), c_(e, 0, 1, 5)); clset(e, 'SPR_Load', 88); clset(e, 'SPR_Width', e.r.randrange(90)); clset(e, 'SPR_Height', 25); return [TR, 1.0]
def _rt(e): hud(e); e.wi(0x74A27C, c_(e, 0, 0, 1)); e.stub('Xbox_StatsStart'); e.b(0x55234C, 0); return [TI] + msg(e, 'hB', c_(e, 0, 120, -5), c_(e, 0, 3, 3))[1:]
def vport(e, menu=None):
    v = e.alloc(0xB00); e.wi(VP, v); e.panels = []
    for o in (0xA5C, 0xA60): p = e.alloc(0x100); e.wi(p, e.vtable('Panel', 58)); e.wi(v + o, p); e.virtual(p, 'Panel', 'isVisible', B(e, .2)); e.panels.append(p)
    if B(e): p = e.alloc(0x100); e.wi(p + 0xC4, e.r.randrange(8)); e.wi(v + 0xA20, p)
    e.wi(0x54873C, c_(e, 0, 0, 2)); return v
def _timer(e): t = hud(e); [e.stub(n, lambda a: 300 + len(e.log)) for n in ('CHud_DrawHudNumber', 'CHud_DrawHudString')]; vport(e); e.f(TI + 0x14, t + c_(e, -1, 0, 1.5, 4, 9, 15, 25, 31, 100, 300)); e.f(TI + 0x20, c_(e, 0.0, 0.0, 90.0)); e.f(TI + 0x24, t + c_(e, -1, 0, 1)); e.wi(TI + 0x28, B(e)); return [TI, t]
def _bar(e):
    t = hud(e); w = c_(e, 272, 100); e.wi(PB + 0x20, w, 10, 136, 268, 407, 277); s = t - c_(e, 0, 1, 3); e.f(PB + 0x14, s + c_(e, 2, 5, 3), s); e.f(PB + 0x1C, c_(e, 0.0, 0.0, -1.0, 5.0)); return [PB, c_(e, t, t, t - 4)]
def _sai(e): hud(e); return msg(e, 'z', c_(e, 'd_ak47', 'nothing'))
def _sad(e): hud(e); e.wi(SA + 0x14, c_(e, 0, 3), *[c_(e, -1, 0, 5, 10, 99, 100, 200) for _ in range(4)]); e.f(SA + 0x28, c_(e, 0.0, 200.0, 100.0, 150.5, .1)); return [SA, 1.0]
def _sam(e): hud(e); e.wi(SA + 0x18, *[c_(e, -1, 0, 0, 5) for _ in range(4)]); return [SA] + msg(e, 'BB', c_(e, 0, 1, 3, 4, 255), c_(e, 0, 0, 5))[1:]
def _bat(e): hud(e); e.wi(BA + 0x24, c_(e, 0, 50)); return [BA] + msg(e, 'h', c_(e, 0, 50, 100, -3))[1:]
def _bad(e): hud(e); e.wi(0x548748, B(e, .1)); e.wi(BA + 0x14, 3, 4, 5, 6, c_(e, 0, 1, 50, 99, 100, 120)); e.f(BA + 0x28, c_(e, 0.0, 100.0, 1.0, .1, 150.0)); e.wi(BA + 0x2C, B(e)); return [BA, 1.0]
def _ged(e): hud(e); e.wi(GE + 0x14, c_(e, 0, -4, 1000, 999, *[x + d for x in (800, 600, 500, 400, 300, 200, 150, 100, 75, 50) for d in (0, 1)], 4)); l = [e.r.getrandbits(15) for _ in range(40)]; e.stub_addr(0x22D58D, 'rand', 'i', 'c', [], lambda a: l.pop()); return [GE, 1.0]
IC = ['buyzone', 'defuser', 'dmg_cold', 'cross', 'BuyZone', 'smokegrenade', 'c4']
def icons(e):
    for i in range(4):
        a = SI + 0x20 + 0x34 * i
        rbytes(e, a, 0x34); e.w(a, c_(e, *IC).encode() + b'\0'); e.wi(a + 24, c_(e, 0, 1005)); e.wi(a + 48, B(e))
        if B(e, .3): e.w(a, bytes(0x34))
def _sim(e): hud(e); [e.stub('CHudStatusIcons_' + n) for n in ('EnableIcon', 'DisableIcon')]; return [SI] + msg(e, 'BzBBB', c_(e, 0, 1, 2), c_(e, *IC), 1, 200, 255)[1:]
def _sid(e): t = hud(e); icons(e); e.wi(SI + 0x14, 31, B(e)); e.f(SI + 0x1C, t + c_(e, -1, 1, 0)); clset(e, 'IsSpectateOnly', B(e, .1)); return [SI, t]
def _sie(e): hud(e); icons(e); p = cent(e); clset(e, 'GetLocalPlayer', p); e.b(0x552346, 0); return [SI, e.cstr(c_(e, *IC)), 200, 100, 50, B(e)]
def _six(e): hud(e); icons(e); e.b(0x552346, 1); return [SI, e.cstr(c_(e, *IC))]
def _fl(e):
    hud(e); e.wi(0x548748, B(e, .1)); rc = e.alloc(48); e.wi(rc, *[e.r.randrange(200) for _ in range(12)]); e.wi(FL + 0x14, 101, 102, 103, rc, rc + 16, rc + 32); e.f(FL + 0x2C, c_(e, 0.0, .1, .2, .5, 1.0, e.r.random())); e.wi(FL + 0x30, 5, B(e)); e.wi(FL + 0x3C, c_(e, 32, 45)); return [FL, 1.0]
CASES = [case('GlassPane_Clear', _pane, n=3), case('CHud_MsgFunc_ResetHUD', _rh, n=40), case('GetClientColor', lambda e: (e.w(0x57E978 + 0x4C * 3 + 0x2A, struct.pack('<h', e.r.randrange(-1, 7))), [3])[1], n=30),
    case('CHud_MsgFunc_InitHUD', _ih, n=10), case('CHud_MsgFunc_Concuss', _con, n=30), case('MsgFunc_ReloadSound_', _rel, n=40),
    case('MsgFunc_Train', fwd('CHudTrain_MsgFunc_Train'), n=2), case('CHudTrain_MsgFunc_Train', one(TR, 'B', lambda e: [c_(e, 0, 3)]), n=30), case('CHudTrain_Init', _init(TR), n=20), case('CHudTrain_VidInit', _init(TR), n=3), case('CHudTrain_Draw', _train, n=60),
    case('MsgFunc_RoundTime', fwd('CHudTimer_MsgFunc_RoundTime'), n=2), case('CHudTimer_MsgFunc_RoundTime', _rt, n=60), case('CHudTimer_Init', _init(TI), n=20), case('CHudTimer_VidInit', _init(TI), n=5), case('CHudTimer_Reset', _init(TI), n=5), case('CHudTimer_Draw', _timer, n=300),
    case('MsgFunc_BarTime', fwd('CHudProgressBar_MsgFunc_BarTime'), n=2), case('CHudProgressBar_MsgFunc_BarTime', one(PB, 'h', lambda e: [c_(e, 0, 5, 10)]), n=30), case('CHudProgressBar_Init', _init(PB), n=20), case('CHudProgressBar_Reset', _init(PB), n=5), case('CHudProgressBar_Draw', _bar, n=200),
    case('MsgFunc_SecAmmoVal', fwd('CHudAmmoSecondary_MsgFunc_SecAmmoVal'), n=2), case('MsgFunc_SecAmmoIcon', _sai, n=30), case('CHudAmmoSecondary_MsgFunc_SecAmmoVal', _sam, n=100), case('CHudAmmoSecondary_Init', _init(SA), n=20), case('CHudAmmoSecondary_Reset', _init(SA), n=3), case('CHudAmmoSecondary_Draw', _sad, n=200),
    case('MsgFunc_Battery', fwd('CHudBattery_MsgFunc_Battery'), n=2), case('MsgFunc_ArmorType', one(BA, 'B', lambda e: [B(e)], lambda m: [m[0]]), n=20), case('CHudBattery_MsgFunc_Battery', _bat, n=60), case('CHudBattery_Init', _init(BA), n=20), case('CHudBattery_VidInit', _init(BA), n=20), case('CHudBattery_Draw', _bad, n=300),
    case('MsgFunc_Geiger', one(GE, 'B', lambda e: [e.r.randrange(256)], lambda m: [m[0]]), n=20), case('CHudGeiger_Init', _init(GE), n=20), case('CHudGeiger_Draw', _ged, n=400),
    case('MsgFunc_StatusIcon', fwd('CHudStatusIcons_MsgFunc_StatusIcon'), n=2), case('CHudStatusIcons_MsgFunc_StatusIcon', _sim, n=100), case('CHudStatusIcons_Init', _init(SI), n=20), case('CHudStatusIcons_VidInit', _init(SI), n=20), case('CHudStatusIcons_Reset', _init(SI, 0x100), n=4), case('CHudStatusIcons_Draw', _sid, n=200), case('CHudStatusIcons_EnableIcon', _sie, n=300), case('CHudStatusIcons_DisableIcon', _six, n=100),
    case('CHudFlashlight_Init', _init(FL), n=4), case('CHudFlashlight_Reset', _init(FL), n=4), case('CHudFlashlight_Draw', _fl, n=300)]
