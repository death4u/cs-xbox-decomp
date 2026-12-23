"""hud23lib: helpers of the HUD / viewport tests"""
from clc23 import *
import re as _re2
G = {}
for _n in ('', '1', '2', '3', '4'):
    for _m in _re2.finditer(r'PROVIDE\((\w+) = 0x(\w+)\)', open(ROOT + '/src/test/globals_c2%s.ld' % _n).read()): G.setdefault(_m[1], int(_m[2], 16))
HUD, SPEC, XINFO, PINFO = 0x5623D0, 0x562670, 0x57E978, 0x5487B0
def msg(e, n=12, data=None):
    """a message: [pszName, iSize, pbuf], sometimes too short"""
    d = data if data is not None else bytes(e.r.randrange(256) for _ in range(n)); k = e.r.choice([len(d)] * 4 + [e.r.randrange(len(d) + 1)]); return [0, k, _put(e, d)]
def _put(e, d): a = e.alloc(len(d) + 4); e.w(a, d); return a
def msgr(e, n=12, data=None): return msg(e, n, data)[1:]
def hud(e, **kw): e.set(HUD, 'CHud', **kw)
def obj(e, cls, size, n=64, rnd=0):
    """an object of a class with a vtable of fakes"""
    o = e.alloc(size)
    if rnd: e.randomize(o, size // 4)
    e.wu(o, e.vtable(cls, n)); return o
def viewport(e, p=1.0, rnd=0):
    """gViewPort"""
    o = obj(e, 'CounterStrikeViewport', 0xC00, 160, rnd) if B(e, p) else 0; e.wu(G['gViewPort'], o); return o
def setcvar(e, name, *vals): a = cvarp(e, e.r.choice(vals)); e.wu(G[name], a); return a
def heap(e): e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: e.alloc(max(4, a[0]), 16)); e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')])
def fmtcl(e, *names):
    """log the variable arguments of client printf functions"""
def xinfo(e, i, **kw): e.set(XINFO + 0x4C * i, 'extra_player_info_t', **kw)
def infos(e):
    for i in range(18): rbytes(e, XINFO + 0x4C * i, 0x4C); xinfo(e, i, teamnumber=e.r.choice([0, 1, 1, 2, 2, 3]), frags=e.r.randrange(-3, 30), deaths=e.r.randrange(30), has_c4=B(e, .2), vip=B(e, .2))
def pinfos(e, p=.8):
    """g_PlayerInfoList: names of some players"""
    for i in range(1, 18):
        if B(e, p): e.wu(PINFO + 0x14 * i, e.cstr('Player%d' % i)); e.h(PINFO + 0x14 * i + 4, e.r.randrange(300)); e.b(PINFO + 0x14 * i + 6, i == 1, 0, 0)
def weapons(e, n=.6, slots=.5):
    """rgWeapons, their slots, the ammunition counts"""
    W = 0x545B08; c = e.r.choice; ids = list(range(32)); names = {4: 'weapon_hegrenade', 9: 'weapon_smokegrenade', 25: 'weapon_flashbang', 6: 'weapon_c4', 29: 'weapon_knife'}
    for i in range(32):
        a = W + 0x14C * i
        if not B(e, n): continue
        rbytes(e, a + 0xAC, 0xA0); e.w(a, names.get(i, 'weapon_%d' % i).encode() + b'\0'); s = e.r.randrange(5)
        for o in (0xB0, 0xC4, 0xD8, 0xEC, 0x100, 0x114, 0x128, 0x13C): e.wi(a + o, *[e.r.randrange(200) for _ in range(4)])
        for o in (0xAC, 0xC0, 0xD4, 0xE8, 0xFC, 0x110, 0x124, 0x138): e.wi(a + o, c([0, 5, 9]))
        e.wi(a + 0x80, c([-1, 1, 2, 3, 0]), c([-1, -1, 4, 5, 0]), c([-1, 30, 90]), -1, s, e.r.randrange(21), c([0, 0, 0, 1]), 0, i, c([-1, 0, 0, 5, 30]), 0)
        if B(e, slots): e.wu(0x548488 + 4 * (22 * s + e.ri(a + 0x94)), a)
    e.wi(0x548698, *[c([0, 0, 1, 30]) for _ in range(32)]); return W
def hudsprites(e):
    """the sprite tables of gHUD, 40 entries"""
    a = e.alloc(160); e.wi(a, *[100 + i for i in range(40)]); b = e.alloc(640); e.wi(b, *[e.r.randrange(100) for _ in range(160)]); hud(e, m_rghSprites=a, m_rgrcRects=b, m_HUD_number_0=e.r.choice([5, 5, 5, -1]) if 0 else 5, m_iFontHeight=e.r.randrange(10, 40))
