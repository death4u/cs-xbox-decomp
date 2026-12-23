from hud24lib import *
gaps(a1D2810=0x1C, a1D2830=0x3D)
def title(e, eff=None):
    """a client_textmessage_t"""
    a = e.alloc(44); e.wi(a, c_(e, 0, 1, 2, 2, 3, -1) if eff is None else eff); rbytes(e, a + 4, 8); e.f(a + 12, c_(e, -1.0, -.2, 0.0, .3, .95), c_(e, -1.0, -.2, 0.0, .3, .95), c_(e, 0.0, .1, 1.0, 2.0), c_(e, 0.0, .5, 1.0), c_(e, 0.0, 3.0), c_(e, .07, .25)); e.wi(a + 36, e.cstr('name'), e.cstr(c_(e, 'hello world', 'a\nb\nccc', 'x' * 60, 'ab'))); return a
def _ht(e): hud(e); e.stub('CHudMessage_MessageAddText'); a = msg(e, 'zB', c_(e, '#Hint', 'TITLE'), B(e)); e.wi(HM + 16, c_(e, 0, 1, 3)); return [HM, a[1], a[2]]
def _ht2(e): e.stub('CHudMessage_MsgFunc_HudText', 1); return [e.cstr('x'), 3, 0x1234]
def _gt(e): hud(e); clset(e, 'TextMessageGet', c_(e, 0, 0x1234)); e.wi(HM + 16, c_(e, 0, 1, 2)); return [e.cstr('x'), 3, 0x1234]
def _init(e): hud(e); hudlist(e); return [elem(e, HM, 0)]
def _obj(e): hud(e); rbytes(e, HM, 0xE8); return [HM]
def _fb(e): return [c_(e, 0.0, 1.0, .5), c_(e, 0.0, 1.0), c_(e, 0.0, 2.0), c_(e, -1.0, 0.0, .3, 1.0, 2.5, 3.0, 3.5)]
def _xp(e): return [c_(e, -1.0, -.5, -.01, 0.0, .3, .99, 1.5), e.r.randrange(1, 700), e.r.randrange(1, 700)]
def _yp(e): return [c_(e, -1.0, -.5, -.01, 0.0, .3, .99, 1.5), e.r.randrange(1, 500)]
def _scan(e): m = title(e); hud(e); t = c_(e, 0.0, .5, 1.0, 3.0, 3.5, 4.0, 5.0, 9.0); e.wi(HM + 0x94, m); e.f(HM + 0x98, t); e.wi(HM + 0xB8, c_(e, 2, 10)); e.wi(HM + 0xCC, c_(e, -5, 0, 100, 255, 300)); e.f(HM + 0xD0, c_(e, 0.0, 1.0, t), c_(e, t, t - 1, 9.0)); e.stub_addr(0x22D58D, 'rand', 'i', 'c', [], c_(e, 5, 109, 50, 10)); return [HM]
def _ds(e): hud(e); fonts(e); m = title(e); [e.stub(n, r) for n, r in (('CHudMessage_MessageScanStart', 0), ('CHudMessage_MessageScanNextChar', 200))]; e.stub('WString_AppendChars', 0, lambda e, a: e.w(a[0] + 0x18, struct.pack('<I', 7))); e.wi(HM + 0xBC, 40, 255, 40); return [m, HM, 1.5]
def _dr(e):
    t = hud(e); e.stub('CHudMessage_MessageDrawScan'); e.wi(HM + 16, 1); g = title(e); e.wi(HM + 0xDC, g, *([17, 16] if not e.nospr else [-1, -1])); e.f(HM + 0xD8, c_(e, 0.0, t, t - .5, t - 2, t - 9, t + 1)); e.f(HM + 0x98, t - 5)
    for i in range(16): e.wi(HM + 0x14 + 4 * i, title(e, c_(e, 0, 1, 2)) if B(e, .3) else 0); e.f(HM + 0x54 + 4 * i, c_(e, 1.0, t, t - 1, t - 5, t + 3))
    if B(e, .1): e.w(HM + 0x14, bytes(64))
    return [HM, t]
def _add(e): hud(e); clset(e, 'TextMessageGet', title(e) if B(e, .9) else 0); e.wi(HM + 0x14, *[0x1000 if B(e, c_(e, 0, .8, 1)) else 0 for _ in range(16)]); return [e.cstr(c_(e, '#Hint', 'NAME')), HM, 5.5, B(e, .7)]
def _add2(e): hud(e); e.wi(HM + 0x14, *[0x1000 if B(e, c_(e, 0, .8, 1)) else 0 for _ in range(16)]); e.wi(HM + 16, c_(e, 0, 1, 2)); return [HM, 0x4567]
M = 'CHudMessage_'
CASES = [case(M + 'MsgFunc_HudText', _ht, n=60), case('MsgFunc_HudText', _ht2, n=2), case('MsgFunc_GameTitle', _gt, n=20), case(M + 'Init', _init, n=20), case(M + 'VidInit', _obj, n=9), case(M + 'Reset', _obj, n=3), case(M + 'FadeBlend', _fb), case(M + 'XPosition', _xp), case(M + 'YPosition', _yp), case(M + 'MessageScanNextChar', _scan, n=500), case(M + 'MessageScanStart', _scan, n=500), case(M + 'MessageDrawScan', _ds, n=100),
    case(M + 'Draw', _dr, n=300), case(M + 'MessageAddText', _add), case(M + 'MessageAdd', _add2, n=60)]
