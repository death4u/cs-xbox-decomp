"""gamma tables, shake, fade, the parameters of the client DLL's view code, V_RenderView"""
from eng23lib import *
SH, SF, T, OT = 0x5E32E0, 0x74A244, 0x74A290, 0x74A298
f32 = lambda x: i2f(f2i(x))
def time(e): t = e.r.uniform(1, 500); t = f32(t) if flip(e) else t; e.w(T, struct.pack('<2d', t, t - e.r.uniform(0, .1))); return t
def cv(e, a, *v): e.f(a + 12, e.r.choice(v))
def gammas(e):
    cv(e, 0x37A184, 1.0, 1.8, 2.5, 3.0, e.r.uniform(1, 3)); cv(e, 0x37A198, 0.0, -1.0, 1.0, 2.0, 3.0, .5, e.r.uniform(0, 3)); cv(e, 0x37A1AC, 1.0, 1.8, 2.5, e.r.uniform(1, 3)); cv(e, 0x37A1C0, 1.0, 1.8, 2.0, e.r.uniform(1, 3))
    e.wu(0x778A5C, e.r.choice([1, 16])); srv(e)
def srv(e): e.wu(SYM['sv_active'], flip(e)); e.wu(SYM['svs_maxclients'], e.r.choice([1, 8]))
import glob as _g
SYM = {m[1]: int(m[2], 16) for f in _g.glob(ROOT + '/src/test/*.ld') for m in re.finditer(r'(\w+)\s*=\s*0x([0-9A-Fa-f]+)', open(f).read())}
def _gamma(e): gammas(e); return [e.r.choice([1.0, 1.8, 2.5, 3.0, 4.0, e.r.uniform(1, 3)])]
def _check(e):
    gammas(e)
    for a, b in ((0x5255F0, 0x37A184), (0x5255F4, 0x37A1AC), (0x525608, 0x37A1C0), (0x5255EC, 0x37A198)): e.wu(a, e.ru(b + 12)); flip(e, .15) and e.f(a, 9.0)
    e.stub('BuildGammaTable'); return []
def _pal(e): e.stub('V_CheckGamma', e.r.randrange(2)); e.randomize(0x5E4320, 4); e.w(0x5E6340, bytes(e.r.randrange(256) for _ in range(256))); return []
REF = [(0x6E7A90, 6), (0x5255CC, 3), (0x5255F8, 3), (0x5255E0, 3), (0x74A144, 6), (0x74A238, 3), (0x74A234, 1), (0x74A120, 9), (0x377660, 1), (0x74A068, 2), (0x6CE2BC, 2), (0x74A274, 1), (0x778A64, 1), (0x771224, 1), (0x749D40, 1), (0x785458, 1), (0x778A5C, 1), (0x74A268, 1)]
def state(e): [e.randomize(a, n) for a, n in REF]; time(e); e.w(0x6CE0E0, struct.pack('<d', e.r.uniform(0, .1))); [e.wi(a, e.r.choice([0, 0, 1, -1])) for a in (0x74A27C, 0x74A25C, 0x78578C, 0x74A260)]
def _set(e): state(e); o = e.alloc(0xE8); e.randomize(o, 58); return [o]
def shake(e):
    t = time(e); d = e.r.choice([0, 0, 0, 0, .5, 2]); e.f(SH, e.r.choice([f32(t), f32(t) + e.r.uniform(0, 3), f32(t) + 1, f32(t) - .5, 0]), e.r.choice([2.0, 2.0, 2.0, .5, 0, -1]), e.r.choice([4.0, 4.0, 4.0, 1.5, 0, -1]), e.r.choice([10.0, 10.0, 3.0, 0, -1]), e.r.choice([0, 0, f32(t), t + 1, 9999])); e.f(SH + 20, *[e.r.uniform(-4, 4) for _ in range(8)])
def _calc(e): shake(e); hooks(e); e.stub('RandomFloat', lambda a: e.rs.uniform(i2f(a[0]), i2f(a[1]))); return []
def hooks(e, cb=None): e.wu(0x37859C, e.fn('shake')); e.wu(0x3785A0, e.fn('apply', 'v', 'ooo', cb=cb))
def _apply(e): shake(e); hooks(e, (lambda e, a: e.u.mem_write(a[2], struct.pack('<f', 2.0))) if flip(e, .2) else None); return [vec23(e, 1.0, 2.0, 3.0) if flip(e, .8) else 0, vec23(e, 1.0, 2.0, 3.0) if flip(e, .8) else 0, e.r.choice([1.0, .5, .01])]
def _sshake(e): shake(e); e.stub('ForceFeedbackSystem_StartEffect'); e.wu(SYM['g_pForceFeedback'], flip(e) * 0x55); m = e.alloc(8); e.h(m, *[e.r.choice([0, 0x1000, 0x4000, 0xFFFF, e.r.randrange(65536)]) for _ in range(3)]); return [0, 6, m]
def _sfade(e): time(e); e.randomize(SF, 6); m = e.alloc(12); e.h(m, *[e.r.choice([0, 0x1000, 0x4000, 0xFFFF, e.r.randrange(65536)]) for _ in range(2)], e.r.choice([0, 1, 2, 4, 5, 0x8001, 0x11, 0x100])); e.b(m + 6, *[e.r.randrange(256) for _ in range(4)]); return [0, 10, m]
def _alpha(e): t = time(e); x = lambda: e.r.choice([f32(t), t + e.r.uniform(0, 2), t - e.r.uniform(0, 2), t + 100, t - 100]); e.f(SF, e.r.choice([0, 51.0, -51.0, 128.0, -2000.0, 2000.0, e.r.uniform(-300, 300)]), x(), x(), x()); e.b(SF + 16, 1, 2, 3, e.r.choice([0, 255, 128])); e.wu(SF + 20, e.r.choice([0, 1, 4, 5, 0x10, 0x11, 0x14, 0x15])); return []
def _level(e): time(e); e.randomize(SF, 6); e.randomize(SH, 13); e.f(0x37A154, e.r.choice([0, 1, .5])); return []
def _render(e):
    state(e); e.wu(0x55190C, flip(e, .05)); e.wu(0x7812E0, 5 if flip(e, .95) else 4); e.wu(0x784800, 2 if flip(e, .95) else 1); e.randomize(0x6E7FD0, 3); e.randomize(0x552030, 3); e.wu(0x785458, flip(e)); e.wu(0x78578C, flip(e, .3)); e.f(0x37A12C, e.r.choice([0, 0, 1.5])); e.f(0x37A140, 3.0); e.f(0x3718E4, flip(e))
    e.wu(0x6CE2B8, 1280); e.f(0x6CE2C4, 1.25); e.wu(0x6CE2A0, 0x1000); e.wu(0x6E7A2C, 480); e.stub('CL_GetModelByIndex', 0x123); k = [e.r.choice([0, 0, 1, 2])]; oc = flip(e, .3); r = [e.r.uniform(-99, 99) for _ in range(6)]
    def ref(e, a, n=1):
        p = a[0]; e.log[-1][1].append(('i', e.ru(0x7D6D4C))); e.u.mem_write(p, struct.pack('<6f', *r)); e.u.mem_write(p + 0xD0, struct.pack('<4i', 0, 0, 640, 480)); e.u.mem_write(p + 0xE0, struct.pack('<2i', k[0] > 0, oc)); k[0] -= 1
    e.wu(0x7D6CEC, e.fn('CalcRefdef', 'v', 'o', cb=ref) if flip(e, .9) else 0); dp = e.alloc(4); v = e.alloc(160); e.wu(dp, v); e.wu(v + 0x90, e.fn('demo:interp', 'v', 'opp', 't')); e.wu(0x438A24, flip(e) and dp); e.wu(0x438A20, flip(e, .7)); e.wu(0x6A8DA0, e.fn('ClearColor', 'v', 'ffff', 'r')); e.wu(0x6A8C8C, e.fn('Clear', 'v', 'i', 'r'))
    see = lambda e, a: e.log[-1][1].extend([('v', e.rv(0x6E7A90, 6)), ('i', e.ru(0x6CE2B8)), ('f', e.rf(0x6CE2C4)), ('i', e.ru(0x6CE2A0)), ('i', e.ru(0x779184))])
    e.stub_addr(0x1DE40, 'setdemo', 'v', 'c', [('eax', 'p'), ('s', 'i')]); a = e.mc.sym['CL_SetDemoViewInfo']; e.mc.hook(a, e._mk('setdemo', 'v', [('s', 'o'), ('s', 'p'), ('s', 'i')], 'c', None, 0)) if a != 0x1DE40 else None
    def keep(e, a): e.log[-1][1][:] = [x for x in e.log[-1][1] if x[0] != 'o']
    e.stub('CL_SetDemoViewInfo', fn=keep); e.stub_addr(0x1DEB0, 'interp', 'v', 'c', [('s', 'o'), ('s', 'p'), ('s', 'p')]); e.stub('CL_DemoInterpolateView'); e.stub('Chase_Update', fn=see); e.stub('R_PushDlights'); e.stub('R_RenderView', fn=see); return []
CASES = [case('BuildGammaTable', _gamma, n=100), case('V_CheckGamma', _check, n=100), case('V_UpdatePalette', _pal, n=20), case('V_SetRefParams', _set, n=100), case('V_GetRefParams', _set, n=60), case('V_CalcShake', _calc, n=600), case('V_ApplyShake', _apply), case('V_ScreenShake', _sshake), case('V_ScreenFade', _sfade, n=400), case('V_FadeAlpha', _alpha, n=800), case('V_InitLevel', _level, n=100), case('V_RenderView', _render, n=300)]
