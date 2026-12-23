from hud23lib import *
size(a1A78A0=13)
FF = 'ForceFeedbackPlayback'
def steps(e, n=None):
    n = e.r.randrange(4) if n is None else n; l = [e.alloc(12) for _ in range(n)]; t = 0.0
    for i, a in enumerate(l): t += e.r.choice([0.0, 50.0, 100.0]) if i else 0.0; e.f(a, t); e.b(a + 4, e.r.randrange(130), B(e)); e.wu(a + 8, l[i + 1] if i + 1 < n else 0)
    return l
def play(e, vt=None):
    p = e.alloc(0x1C); e.wu(p, vt or e.vtable(FF, 1)); a, b = steps(e), steps(e); ef = e.alloc(8); e.wu(ef, a[0] if a else 0, b[0] if b else 0)
    e.f(p + 4, e.r.choice([1.0, .5, 2.0, 0.0, -1.0, 400.0])); e.wi(p + 8, e.r.randrange(0, 250)); e.wu(p + 16, ef, e.r.choice([0] + a), e.r.choice([0] + b)); return p
def _eff(e): heap(e); a, b = steps(e), steps(e); ef = e.alloc(8); e.wu(ef, a[0] if a else 0, b[0] if b else 0); return [ef]
def file(e, data, short=0, nofile=0):
    f = e.alloc(4); e.wu(f, e.vtable('IFileSystem', 70)); e.wu(G['g_pFullFileSystem'], f); e.virtual(f, 'IFileSystem', 'Open', 0 if nofile else 0x5000); e.virtual(f, 'IFileSystem', 'Size', len(data)); e.virtual(f, 'IFileSystem', 'Read', len(data) - short, lambda e, a: e.w(a[1], data) if len(a) == 4 else 0)
def _load(e): heap(e); file(e, b'hello world', e.r.choice([0, 0, 3]), B(e, .2)); return [e.cstr('a.dat'), e.alloc(4)]
def _dtor(e): heap(e); return [play(e), e.r.choice([0, 1, 2, 3])]
def _pdt(e): return [play(e), e.r.choice([0, 16, 50, 100, 400])]
def _speed(e): a = steps(e, 3); e.f(a[0], 10.0); e.f(a[1], e.r.choice([20.0, 110.0])); e.f(a[2], 200.0); return [play(e), a[0] * B(e, .8), a[1] * B(e, .8), e.r.randrange(-100, 300)]
def lib(e, a):
    e.wu(a, G['ForceFeedbackLibrary_vtbl'])
    for i in range(4): e.wu(a + 4 + 4 * i, _eff(e)[0] * B(e, .7))
def _lib(e): a = e.alloc(20); lib(e, a); return [a]
def _libd(e): return _lib(e) + [e.r.choice([0, 1])]
def player(e, a=None, full=.7, p=.7):
    a = a or e.alloc(36); vt = e.vtable(FF, 1); e.wu(a, G['ForceFeedbackPlayer_vtbl']); f = B(e, full)
    for i in range(8): e.wu(a + 4 + 4 * i, play(e, vt) if f or B(e, p) else 0)
    return a
def _pl(e): heap(e); return [player(e, None, .3)]
def _pld(e): return _pl(e) + [B(e)]
def _add(e): return [player(e, None, .8, .8), 0x5000]
def _gs(e): return [player(e, None, .3, .3), e.r.choice([0, 16, 50])]
def fsys(e):
    heap(e); s = e.alloc(0x48); e.wu(s, e.vtable('ForceFeedbackSystem', 1)); lib(e, s + 4); player(e, s + 0x18, .2, .4); e.wi(s + 0x3C, 1000, B(e), B(e)); e.wi(G['g_Feedback'], e.r.choice([0, 0, 0, 997])); e.h(G['g_Feedback'] + 0x42, e.r.choice([0, 1000, 65000]), e.r.choice([0, 1000, 65000]))
    e.wi(G['g_iActiveGamepad'], e.r.randrange(4)); [e.wu(0x38504C + 0xE0 * i, B(e, .7) * (0x5000 + i)) for i in range(4)]; e.stub('XInputSetState'); e.stub('GetTickCount', 1000 + e.r.choice([0, 16, 100])); e.stub('Con_Printf') if 'Con_Printf' in c2lib.SIGS else 0; return s
def _sys(e): return [fsys(e)]
def _sysd(e): return [fsys(e), B(e)]
def _mot(e): s = fsys(e); return [s, e.r.choice([0, 1000]), e.r.choice([0, 1000])]
def _start(e): return [fsys(e), e.r.randrange(4), e.r.choice([1.0, .3]), B(e)]
TXT = b'''1 rumble 50 0.0 ramp rumble 80 100 no hiss 20 50 ramp hiss 30 10 x rumble 10 40 x hiss 5 50 ramp rumble 1 100 x end
3 hiss 5 1 ramp end 1 rumble 9 5 x end 0 end'''
def _le(e): s = fsys(e); k = e.r.choice([0, 1, 2, 3]); file(e, [TXT, TXT[:60], b'', b'2 rumble 10 5 ramp'][k], 0, B(e, .1)); return [s, e.cstr('f.dat')]
def _init(e): s = fsys(e); e.wu(G['g_pForceFeedback'], s * B(e)); file(e, TXT); e.stub('ForceFeedbackSystem_LoadEffects') if B(e, .5) else 0; e.b(G['g_ProfileOptions'] + 4, e.r.choice([0, 1, 255])); return []
CASES = [case('ForceFeedbackEffect_Delete', _eff, n=30), case('UTIL_LoadFile', _load, n=30), case('ForceFeedbackPlayback_ScalarDeletingDtor', _dtor, n=10), case('ForceFeedbackPlayback_GetLeftSpeed', _pdt), case('ForceFeedbackPlayback_GetRightSpeed', _pdt), case('ForceFeedbackPlayback_GetSpeed', _speed, n=400),
         case('ForceFeedbackLibrary_ScalarDeletingDtor', _libd, n=10), case('ForceFeedbackLibrary_Destruct', _lib, n=20), case('ForceFeedbackPlayer_ScalarDeletingDtor', _pld, n=10), case('ForceFeedbackPlayer_StopAll', _pl, n=20), case('ForceFeedbackPlayer_Destruct', _pl, n=10), case('ForceFeedbackPlayer_Add', _add, n=100),
         case('ForceFeedbackPlayer_GetLeftSpeed', _gs, n=60), case('ForceFeedbackPlayer_GetRightSpeed', _gs, n=60), case('ForceFeedbackPlayer_RemoveFinished', _pl, n=60), case('ForceFeedbackSystem_ScalarDeletingDtor', _sysd, n=10), case('ForceFeedbackSystem_Destruct', _sys, n=10),
         case('ForceFeedbackSystem_SetMotors', _mot, n=60), case('ForceFeedbackSystem_Think', _sys, n=60), case('ForceFeedbackSystem_StartEffect', _start, n=80), case('ForceFeedbackSystem_LoadEffects', _le, n=40), case('ForceFeedback_Init', _init, n=20)]
