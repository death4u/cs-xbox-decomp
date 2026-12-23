"""the soundtrack choices of the launcher's sound options (src/ui/xboxui_soundtracks_c2.c)"""
from xui21lib import *
S = 0x553ED8
NAMES = ['CSX launcher track', 'My Mix', 'A very long soundtrack name that does not fit', 'x' * 31, '', 'Rock', 'WWWWWWWWWWWWWWWWWWWW']
def tracks(e):
    def mk(e, p, k):
        e.w(p, bytes(0x4C)); s = e.r.choice(NAMES)[:31]
        if s: e.h(p, *[ord(c) for c in s], 0)
        e.wi(p + 0x40, k + 1, int(k == 0), k)
    vector(e, S + 0x84, 0x4C, e.r.choice([0, 1, 1, 2, 3, 6]), mk)
def wlen(e, p):
    n = 0
    while e.ru(p + 2 * n) & 0xFFFF: n += 1
    return n
def extent(e, a):
    n = wlen(e, a[1]); w = 7.5 * n * e.rv(e.ru(0x5523E8) + 0x10, 1)[0]
    e.f(a[2], w); e.f(a[3], 12.0)
def _show(e):
    ui(e)
    t = table(e, 7, cells=e.r.choice([2, 2, 3]))
    e.wi(t + 0x12C, 0); e.f(t + 0x12C, e.r.choice([1.0, 0.8, 1.5]))
    d = screen(e, 'SuperLauncher_Sound', 'generic', t)
    link(e, screen(e, 'Other', 'x', 0), d)
    e.wi(0x551854, int(B(e, .9)))
    tracks(e)
    font = e.alloc(0x40); e.wu(0x5523E8, font); e.f(font + 0x10, 3.0, 4.0); e.f(0x37AA98, 0.92)
    e.stub('Font_GetTextExtent', 1, fn=extent)
    return [S]
def screen(e, name, type_, tab):
    d = e.alloc(0x398); e.wu(d, e.cstr(name), e.cstr(type_)); e.wu(d + 0x380, tab); return d
def link(e, *l):
    for a, b in zip(l, l[1:] + (0,)): e.wu(a + 0x378, b)
    e.wu(0x5523D0, l[0])
CASES = [case('SoundSystem_ShowSoundtracks', _show, n=200)]
