from hud24lib import *
gaps(a1D3840=0x5A, a1D38A0=0x1B, a1D38C0=0x10, a1D38D0=0xD, a1D38E0=0x10, a1D38F0=0x4B, a1D37D0=0x17, a1D37F0=0x2A, a1D3820=8, a1D3830=8, a1D2810=0x1C, a1D2830=0x3D, a1D5CE0=0x32)
rd = lambda e, f='bhl': [e.r.randrange(-100, 100) for _ in f]
def _rd(e): cl24(e); a = msg(e, 'bbbbbb', *[e.r.randrange(-128, 128) for _ in range(6)]); e.wi(0x548F3C, e.r.randrange(4), a[2], 0, a[1]); return []
def _rs(e): cl24(e); a = msg(e, 'bz', 1, c_(e, 'hello', '', 'a\xe9'.encode('latin1').decode('latin1'), 'x' * 60, 'x\nxx')); s = a[2]; e.b(s + 4, c_(e, 0x41, 0xFF)) if B(e) else 0; e.wi(0x548F3C, c_(e, 0, 1), a[2], 0, a[1]); return []
def _rl(e): a = e.alloc(4000); e.w(a, b'y' * 3000); e.wi(0x548F3C, 0, a, 0, 3000); return []
crd = lambda e: [e.r.randrange(-30000, 30000) for _ in range(3)]
def m3(e): a = msg(e, 'hhh', *crd(e)); return [a[1], a[2]]
def _bomb(e): hud(e); return m3(e)
def _hp(e): hud(e); a = msg(e, 'BBhhh', B(e), c_(e, 0, 1, 4, 5, 200), *crd(e)); return [a[1], a[2]]
def _hk(e): hud(e); a = msg(e, 'B', c_(e, 0, 1, 4, 5)); return [a[1], a[2]]
def _health(e): hud(e); a = msg(e, 'B', c_(e, 0, 50, 100, 255)); e.wi(HH + 0x14, c_(e, 50, 100)); return a
def fwd(n):
    def f(e): e.stub('CHudHealth_MsgFunc_' + n, 1); return [e.cstr('x'), 5, 0x1234]
    return f
def _rw(e): return msg(e, 'B', e.r.randrange(3))
def _cmd(e): e.wi(HH + 0x54, c_(e, 0, 1, 5, 32, 33)); rbytes(e, HH + 0x34, 0x20); return []
def _init(e): hud(e); hudlist(e); rbytes(e, HH + 4, 0x138); return [HH]
def dmg(e):
    """damage icons: bits, images"""
    bits = 0
    for i in range(12):
        if B(e, .4): bits |= e.ru(0x380D18 + 4 * i)
        t = e.rf(GH + 0x68); e.f(HH + 0x78 + 16 * i, c_(e, t, t + 1, t - 1, 0.0, t + 3), c_(e, 0.0, t)); e.wi(HH + 0x80 + 16 * i, *[c_(e, 0, 30, 100, 200) for _ in range(2)])
    e.wi(HH + 0x138, bits if B(e, .9) else 0); e.wi(0x548F34, 32, 40)
def _reset(e): hud(e); dmg(e); return [HH]
def _vid(e): hud(e); return [HH]
def _ut(e): hud(e); dmg(e); return [HH, e.rf(GH + 0x68), e.r.getrandbits(32) & e.r.getrandbits(32)]
def _dmg(e): hud(e); a = msg(e, 'BBihhh', c_(e, 0, 5), c_(e, 0, 20), c_(e, 1 << 24, 0x40, 0x20, 2, 0x774118, -1, 0x80) * (1 if B(e, .9) else 0), *crd(e)); e.wi(0x552C70, c_(e, 0, 0x5000, 0x5000)); [e.stub(n) for n in ('ForceFeedbackSystem_StartEffect', 'CHudHealth_UpdateTiles', 'CHudHealth_CalcDamageDirection')]; return [HH] + a[1:]
def _dir(e): hud(e); o = e.rv(GH + 0x78); e.f(HH + 0x24, *[c_(e, 0.0, .5, 1.0) for _ in range(4)]); return [HH] + c_(e, [0.0] * 3, [x + e.r.uniform(-400, 400) for x in o], [x + e.r.uniform(-400, 400) for x in o], [x + e.r.uniform(-30, 30) for x in o])
def pain(e): e.wi(HH + 0x14, c_(e, 0, 10, 15, 25, 26, 100)); e.f(HH + 0x24, *[c_(e, 0.0, .4, .45, 1.0, .7) for _ in range(4)]); e.wi(HH + 0x60, 77); clset(e, 'SPR_Width', 31); clset(e, 'SPR_Height', 25)
def _pain(e): hud(e); pain(e); e.f(HH + 0x24, 0, 0, 0, 0) if B(e, .1) else 0; return [HH]
def _dd(e): t = hud(e, e.r.uniform(0, 9)); dmg(e); e.wi(HH + 0x18, e.r.randrange(-1, 3)); return [HH, c_(e, t, 0.0, 3.1415926 * e.r.randrange(5))]
def _dot(e): cl24(e); return [e.r.randrange(128), e.r.randrange(128), c_(e, 0.0, -128.0, -129.0, 128.0, 500.0, -500.0, 5000.0, -5000.0), c_(e, 2, 4), c_(e, 0, 1, 2, 4), 10, 20, 30, 240]
PX, HG = 0x57E978, 0x576C78
def radar(e):
    t = e.rf(GH + 0x68); o = e.rv(GH + 0x78); near_ = lambda: [x + c_(e, 0.0, e.r.uniform(-1500, 1500), e.r.uniform(-4000, 4000)) for x in o]; e.wi(HH + 0x58, e.r.randrange(1, 5)); fl = lambda: (c_(e, -1.0, t - 1, t, t + 1), c_(e, 0, 1), c_(e, 0, 1, 5))
    for i in range(18): a = PX + 0x4C * i; e.wi(a + 8, B(e, .1), B(e, .1)); e.f(a + 0x10, *near_()); f = fl(); e.f(a + 0x1C, f[0]); e.wi(a + 0x20, f[1], f[2]); e.w(a + 0x2C, c_(e, b'CT\0', b'CT\0', b'CT\0', b'TERRORIST\0')); e.b(a + 0x3C, B(e, .15))
    for i in range(5): a = HG + 0x30 * i; e.b(a, B(e, .4)); e.f(a + 4, *near_()); f = fl(); e.f(a + 0x14, f[0]); e.wi(a + 0x18, f[1], f[2]); e.w(a + 0x20, c_(e, b'CT\0', b'CT\0', b'TERRORIST\0'))
    [e.b(HH + 0x34 + i, B(e, .3)) for i in range(32)]; e.wi(0x548740, c_(e, 0, 1, 2)); e.wi(HH + 0x68, 0x3333, 55)
def _rad(e): hud(e); radar(e); return [HH, e.rf(GH + 0x68)]
def _mr(e): hud(e); a = msg(e, 'Bhhh', e.r.randrange(1, 17), *crd(e)); return [a[1], a[2]]
def pinfo(e): k = e.r.randrange(17); clset(e, 'GetPlayerInfo', fn=lambda e, a: e.w(a[1] + 6, bytes([a[0] == k])))
def _glp(e): cl24(e); pinfo(e); return [HH]
def _sa(e): hud(e); a = msg(e, 'BB', c_(e, 0, 1, 16, 17, 18), e.r.randrange(256)); return [a[1], a[2]]
def _cc(e): hud(e); e.wi(0x552BB8, cvarp(e, c_(e, 0.0, 1.0))); e.wi(0x5430D8, e.cstr('a.mdl'), e.cstr('leet.mdl'), e.cstr('gign.mdl')); e.stub('CreateCorpse'); a = msg(e, 'ziiihhhiBBBB', c_(e, 'sas', 'arctic'), *crd(e), *crd(e), 250, 3, 4, 5, 6); return a[1:]
def _draw(e):
    t = hud(e); e.wi(0x548748, B(e, .1)); e.b(GH + 0x1BBC, B(e, .2)); pinfo(e); [e.stub(n) for n in ('CHudHealth_DrawRadar', 'CHudHealth_DrawDamage', 'CHud_DrawHudNumber')]; e.stub('CHudHealth_DrawPain', 1); e.stub('LoadSprite', 88); pain(e); e.wi(HH + 0x60, c_(e, 0, 5)); e.b(HH + 0x5C, B(e, .8)); e.f(HH + 0x20, c_(e, 0.0, 100.0, 1.0, .1)); e.wi(HH + 0x1C, e.r.randrange(-1, 5)); return [HH, t]
H = 'CHudHealth_'
CASES = [case('parsemsg_READ_BYTE', _rd), case('parsemsg_READ_SHORT', _rd), case('parsemsg_READ_LONG', _rd), case('READ_FLOAT', lambda e: (_rd(e), e.wi(0x548F3C, 0), e.f(e.ru(0x548F40), 1.5))[0], n=9), case('READ_STRING', _rs), case('READ_STRING', _rl, n=1), case('READ_COORD', _rd), case('MsgFunc_BombDrop_', _bomb, n=60), case('MsgFunc_HostagePos_', _hp), case('MsgFunc_HostageK_', _hk, n=60),
    case('MsgFunc_Health', _health, n=60), case('MsgFunc_Damage', fwd('Damage'), n=2), case('MsgFunc_ScoreAttrib', fwd('ScoreAttrib'), n=2), case('MsgFunc_Radar', fwd('Radar'), n=2), case('MsgFunc_ClCorpse', fwd('ClCorpse'), n=2), case('MsgFunc_ReceiveW', _rw, n=30), case('TrackPlayer_f', _cmd, n=20), case('ClearPlayers_f', _cmd, n=3), case('DrawRadar_f', _cmd, n=2), case('HideRadar_f', _cmd, n=2),
    case(H + 'Init', _init, n=20), case(H + 'Reset', _reset, n=5), case(H + 'VidInit', _vid, n=20), case(H + 'UpdateTiles', _ut), case(H + 'MsgFunc_Damage', _dmg, n=300), case(H + 'CalcDamageDirection', _dir, n=300), case(H + 'DrawPain', _pain), case(H + 'DrawDamage', _dd, n=300), case('DrawRadarDot', _dot), case(H + 'DrawRadar', _rad, n=300), case(H + 'MsgFunc_Radar', _mr, n=60), case(H + 'GetLocalPlayer', _glp, n=20), case(H + 'MsgFunc_ScoreAttrib', _sa), case(H + 'MsgFunc_ClCorpse', _cc, n=60), case(H + 'Draw', _draw, n=300)]
