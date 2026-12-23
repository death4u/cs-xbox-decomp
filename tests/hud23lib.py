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
    for i in range(1, 17):
        if B(e, p): e.wu(PINFO + 0x14 * i, e.cstr('Player%d' % i)); e.h(PINFO + 0x14 * i + 4, e.r.randrange(300)); e.b(PINFO + 0x14 * i + 6, i == 1, 0, 0)
