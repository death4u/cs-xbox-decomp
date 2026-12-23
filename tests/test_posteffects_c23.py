"""dynamic gamma, set-up of the picture effects, color conversion"""
from test_xbfont_c23 import *
FX = 0x5539F8; GA = FX + 0x14
def w32(e, a, *v): e.u.mem_write(a, struct.pack('<%dI' % len(v), *[x & 0xFFFFFFFF for x in v]))
def fx(e, dims=((640, 480),)):
    libc(e); dev(e); n = [0]
    e.stub('D3DDevice_SetRenderTarget'); e.stub('D3DDevice_SetScreenSpaceOffset'); e.stub('D3DDevice_SetTextureState_TexCoordIndex'); e.stub('D3DDevice_DrawVerticesUP', fn=lambda e, a: e.log.append(('quad', [('f', x) for x in e.rv(a[2], 24)])))
    fmt = e.r.choice([6, 0x12, 0x13, 0x1E, 0x2E]) if flip(e, .6) else e.r.randrange(0x42); ds = e.r.choice(dims)
    def desc(e, a):
        k = e.log[-1][1]; w32(e, a[2], fmt, 1, 0, ds[0] * ds[1], 0x11, *ds)
    e.stub('D3DTexture_GetLevelDesc', fn=desc); e.stub('D3D_EncodeFormat', 0x1000, lambda e, a: (w32(e, a[8], 0x1234 + a[0]), w32(e, a[9], 0x99 + a[1])))
    e.on['fail'] = e.r.choice([0, 0, 0, 1, 2, 3, 4]); e.on['al'] = [0]
    def al(a): e.on['al'][0] += 1; return 0 if e.on['al'][0] == e.on['fail'] else e.on['mem'] + 0x100 * e.on['al'][0]
    e.on['mem'] = e.alloc(0x2000); e.stub('XMemAlloc', al); e.stub('XMemFree'); e.stub('D3DResource_Release')
    return ds
def res(e, surface=1):
    p = e.alloc(0x14); w32(e, p, 0x1040001); s = e.alloc(0x18); w32(e, s, e.r.choice([0x50000, 0x50001, 0x1040001]), 0x8000000, 0, 0, 0, p if flip(e) else 0); return s
def _ginit(e): fx(e); e.on['fail'] = e.r.choice([0, 0, 1, 2, 3, 4]); e.randomize(GA, 0x10D); w32(e, DEV + 0x1A14, res(e)); return [GA]
def _pinit(e): fx(e, ((640, 480), (720, 480), (1280, 720), (641, 487))); e.randomize(FX, 0x11C); w32(e, DEV + 0x1A04, res(e)); e.stub('X_GpuMemTextureAlloc'); e.stub('IntVector_PushBack', fn=lambda e, a: e.log.append(('value', [('i', e.ri(a[1]))]))); e.stub('DynamicGamma_Init'); return [FX]
def ramp(e):
    cur = flip(e); w32(e, DEV + 0x240C, cur); w32(e, DEV + 0x2404, 0, 0); w32(e, DEV + 0x2478, e.r.randrange(9)); e.u.mem_write(DEV + 0x1E04 + 0x300 * cur, bytes(range(256)) * 3) if flip(e) else e.randomize(DEV + 0x1E04, 0x180); flip(e, .2) and e.b(DEV + 0x1E04 + 0x300 * cur + e.r.choice([0, 767, 300]), 77)
def _reset(e): dev(e); ramp(e); return []
def gammas(e):
    e.randomize(GA, 0x10D); f = e.r.uniform; e.f(GA + 0x404, *[e.r.choice([0, 1, .5, f(0, 1), f(0, 1)]) for _ in range(3)]); d, m, l = sorted([f(0, 1) for _ in range(3)])
    e.f(GA + 0x424, *e.r.choice([(d, l, m), (d, l, m), (0, 1, .5), (0, .3, .1), (l, d, m), (-.02, 1.02, .5), (.5, .2, .1)])); e.wi(GA + 0x430, e.r.choice([1, 1, 1, 1, 0, 2]))
    for k, v in enumerate((1, .8, .3, .4, .15, .07, .04, .03, .06)): e.f(0x37A2FC + 0x14 * k, v if flip(e, .6) else f(0, 1))
def _adapt(e): gammas(e); flip(e) and e.f(GA + 0x404, *[x + e.r.choice([0, .005, -.02]) for x in e.rv(GA + 0x424, 3)]); return [GA, e.r.choice([0, .016, .033, 1.0, e.r.uniform(0, 3)])]
def info(e, data, pitch): e.stub('D3D_GetLevelInfo', fn=lambda e, a: (w32(e, a[3], data), w32(e, a[4], pitch), w32(e, a[5], 1), w32(e, a[6], 0x111), w32(e, a[7], 0x222)))
def _measure(e):
    w, h = fx(e, ((40, 30), (1, 1), (0, 0), (40, 0), (13, 7))); gammas(e); pitch = w + e.r.choice([0, 24]); d = e.alloc(pitch * h + 64); c = e.alloc(pitch * h + 64); k = e.r.choice([1, 2, 30, 256]); base = e.r.randrange(0, 257 - k); e.w(d, bytes(e.r.randrange(base, base + k) for _ in range(w * h)))
    info(e, d, pitch); w32(e, GA + 0x410, res(e), c); return [GA]
def _ramp(e): dev(e); gammas(e); ramp(e); info(e, e.alloc(64), 64); e.stub('XGSwizzleRect', fn=lambda e, a: e.log.append(('table', [('s', e.rd(0x5D14C8, 0x2000))]))); return [GA]
def _bind(e): dev(e); gammas(e); e.wi(0x316FF0, e.r.randrange(1 << 12)); return [GA]
def _small(e):
    fx(e, ((640, 480), (40, 30), (720, 576))); gammas(e); w32(e, DEV + 0x1A04, res(e) if flip(e, .8) else 0, res(e) if flip(e, .8) else 0); w32(e, GA + 0x410, res(e) if flip(e, .7) else 0, e.alloc(16) if flip(e) else 0); e.wi(0x5BD988, *e.r.choice([(16, 16), (16, 16), (8, 16), (16, 8)])); info(e, 0x80001000, 64); e.stub('D3D_CreateLevelSurface', e.alloc(0x18)); e.wi(0x317234, e.r.choice([0, 1, 2]))
    return [GA, res(e), 16, 16]
def _frame(e):
    fx(e); gammas(e); ramp(e); w32(e, GA + 0x420, res(e)); w32(e, GA + 0x410, res(e) if flip(e, .8) else 0); e.stub('GetTickCount', e.r.choice([5000, 123456, 0x90000000])); e.wi(0x5BD990, e.r.choice([0, 0, 1, 1, 2, 3])); e.f(0x5D34C8, 4.5); e.wi(0x5D34CC, flip(e)); e.wi(0x551854, flip(e, .2)); e.wi(0x5523F0, flip(e, .2)); e.stub('D3DResource_IsBusy', flip(e))
    e.stub('XG_EncodeFormat', 5, lambda e, a: (w32(e, a[8], 0x777), w32(e, a[9], 0x888))); e.stub('DynamicGamma_DrawSmall', fn=lambda e, a: e.log.append(('source', [('i', x) for x in struct.unpack('<5i', e.rd(a[1], 20))])))
    for n in ('Measure', 'Adapt', 'SetRamp'): e.stub('DynamicGamma_' + n)
    return [GA]
def _color(e): c = e.alloc(16); e.f(c, *[e.r.choice([0, 1, .5, -.1, 1.2, .999, .002, e.r.uniform(0, 1), e.r.uniform(0, 1), e.r.randrange(256) / 255]) for _ in range(4)]); return [c]
CASES = [case('DynamicGamma_Init', _ginit, n=60), case('PostEffects_Init', _pinit, n=60), case('D3D_ResetGammaRamp', _reset, n=60), case('DynamicGamma_Adapt', _adapt, n=400), case('DynamicGamma_Measure', _measure, n=150), case('DynamicGamma_SetRamp', _ramp, n=150), case('DynamicGamma_BindTable', _bind, n=20),
    case('DynamicGamma_DrawSmall', _small, n=300), case('DynamicGamma_Frame', _frame, n=300), case('FloatColor_ToDword', _color, n=300), case('FloatColor_ToDwordRounded', _color, n=300)]
