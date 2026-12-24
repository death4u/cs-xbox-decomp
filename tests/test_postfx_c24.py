"""the bloom effect (src/engine/postfx_c2.c, postfx_vectors_c2.c)"""
import d3dc22
from d3dc22 import d3d, DEV
from eng24lib import *
import re
E0, SAVED = 0x5539F8, 0x55208C
NAMES = sorted({l.split()[1] for f in ('c21', 'c22', 'c23', 'c24') for l in open(__import__('os').path.join(__import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__))), 'src/test/sigs_%s.txt' % f)) if re.match(r'30\w+ D3DDevice_Set(RenderState|TextureState|Texture\b|Scissors|VertexShader\b|PixelShader\b|RenderTarget)', l)} - {'D3DDevice_SetRenderState_ZEnable'})
def resource(e, kind=0x50000, refs=None, parent=True):
    r = e.alloc(0x20); e.wu(r, (e.r.choice([0, 1, 2]) if refs is None else refs) | kind, 0x3000000, 0, 0x12345, 0x5678, resource(e, 0x40000, None, False) if parent and B(e, .3) else 0); return r
def dev(e):
    d3d(e)
    for n in NAMES: e.stub(n)
    put = e.alloc(0x100)
    e.stub_addr(0x3079B0, 'D3D_Dirty', 'v', 'c', []); e.stub_addr(0x304780, 'D3D_SetViewport', 'p', 'c', [], put); e.stub_addr(0x304E30, 'D3D_ZRange', 'v', 'c', []); e.stub_addr(0x304980, 'D3D_ZFormat', 'p', 'r', [('s', 'p')], put)
    e.stub('glDisable'); e.wu(DEV + 0x1A04, resource(e, refs=e.r.choice([0, 1, 2])) if B(e, .9) else 0, resource(e, refs=e.r.choice([0, 1, 2])) if B(e, .8) else 0); e.wi(0x317234, e.r.choice([0, 1, 2])); e.wi(0x317140, 0x203); e.wi(0x316FF0, 0)
    for i in range(4): e.wu(DEV + 0xF88 + 4 * i, e.r.choice([0, resource(e, 0x40000 | e.r.choice([0x80000, 0x100000]), 1, False), resource(e, 0x50000)]))
    e.wi(0x5539F8, 0, 0); e.wi(0x551E88, e.r.choice([0, 0x800])); e.wi(0x452A98, e.r.choice([0x1B01, 0x1B02])); vals(e)
def vals(e): e.f(0x37A594, e.r.choice([0., .6, .25, 1.5])); e.f(0x37A5A8, e.r.choice([0., 1., 1.7, 2.])); e.f(0x37A2FC, B(e))
def vec(e, a, items): n = len(items); p = e.alloc(4 * n) if n else 0; e.wi(a, 0); e.wu(a + 4, p, p + 4 * n, p + 4 * n); (e.wu(p, *items) if n else 0); return p
def states(e):
    rs = e.r.sample(range(0xA6), e.r.choice([0, 3, 30, 90])); ts = e.r.sample(range(0x1F), e.r.choice([0, 2, 10, 31])); vec(e, 0x553E48, ts); vec(e, 0x553E58, rs); return ts, rs
def rv(e): return e.r.choice([0xFFFFFFFF, 0, 1, 2, 0x8006, e.r.randrange(1 << 32)])
def _save(e):
    dev(e); libc(e); ts, rs = states(e); vec(e, 0x553E68, [7] * e.r.choice([0, len(rs), len(rs) + 2])); n = e.r.choice([0, len(ts), len(ts) + 1, len(ts) // 2]); p = e.alloc(16 * n) if n else 0; e.wu(0x5539EC, p, p + 16 * n, p + 16 * n)
    e.wu(0x316FF8, *[e.r.randrange(1 << 32) for _ in range(0xA6)]); e.wu(0x314930, *[e.r.randrange(1 << 32) for _ in range(128)])
    for i in range(4):
        if (t := e.ru(DEV + 0xF88 + 4 * i)) and not e.ru(t) & 0xFFFF: e.wu(t, e.ru(t) | 3)
    return [e.alloc(4)]
def _restore(e):
    dev(e); ts, rs = states(e); vec(e, 0x553E68, [rv(e) for _ in rs]); p = e.alloc(16 * len(ts) + 4)
    if ts: e.wu(p, *[rv(e) for _ in range(4 * len(ts))])
    e.wu(0x5539EC, p); e.wu(SAVED, *[e.r.choice([0, 0x1234]) for _ in range(4)]); s = e.alloc(4); e.b(s, 0, B(e, .95)); return [s]
FORMATS = [0, 6, 7, 0xB, 8, 0x12, 0x1E, 0x19, 0x27, 0x2D, 0x2E, 0x32, 0x3C, 0x3D]
def desc(e):
    d = lambda e, a: e.w(a[2], struct.pack('<7I', e.rs.choice(FORMATS), 3, 0, 0, 0, e.rs.choice([640, 320, 256, 128, 33]), e.rs.choice([480, 240, 256, 64, 17])))
    def lvl(e, a): e.w(a[3], struct.pack('<I', 0x1000)); e.w(a[4], struct.pack('<I', 1)); e.w(a[5], struct.pack('<I', 2)); e.w(a[6], struct.pack('<I', 3)); e.w(a[7], struct.pack('<I', 4))
    sf = resource(e, refs=1); e.stub('D3DTexture_GetLevelDesc', fn=d); e.stub('D3D_GetLevelInfo', fn=lvl); e.stub('D3D_CreateLevelSurface', sf)
def up(e): e.stub('D3DDevice_DrawVerticesUP', fn=lambda e, a: e.log.append(('vertices', [('f', x) for x in e.rv(a[2], a[1] * a[3] // 4)])))
def effect(e): s = e.alloc(0x480); e.wu(s + 4, *[resource(e, 0x40000, 1, False) for _ in range(3)]); e.wu(s + 0x448, 0x77, 0x88); return s
def _add(e): dev(e); desc(e); up(e); s = effect(e); e.wu(s + 0x10, resource(e, 0x40000, 1, False) if B(e, .95) else 0); e.stub('FloatColor_ToDwordRounded', fn=d3dc22.data('color', 0, 4)); return [s, B(e)]
def rect(e): a = e.alloc(16); e.wi(a, x := e.r.randrange(50), y := e.r.randrange(50), x + e.r.randrange(1, 500), y + e.r.randrange(1, 400)); return a
def sci(e): e.stub('D3DDevice_SetScissors', fn=lambda e, a: e.log.append(('rect', [('i', x) for x in struct.unpack('<4i', e.rd(a[2], 16))])))
def _blur(e):
    dev(e); desc(e); up(e); sci(e); s = effect(e); n = e.r.choice([0, 1, 2, 3, 4, 5, 8, 9]); p = e.alloc(12 * n + 4)
    if n: e.f(p, *[x for _ in range(n) for x in (e.r.choice([.333, -.5, 0., 1., .1]), e.r.randrange(-4, 5), e.r.randrange(-4, 5))])
    return [s, resource(e, 0x40000, 1, False), resource(e, 0x40000, 1, False), n, p, e.r.choice([1, 2]), e.r.choice([1, 2, 4]), rect(e) if B(e, .4) else 0, rect(e) if B(e, .4) else 0]
def _shrink(e): dev(e); desc(e); up(e); sci(e); return [effect(e), resource(e, 0x40000, 1, False), resource(e, 0x40000, 1, False), e.r.choice([1, 2, 4]), e.r.choice([4, 8]), rect(e) if B(e, .4) else 0, rect(e) if B(e, .4) else 0]
def _bloom(e):
    dev(e); desc(e); e.wu(DEV + 0x1A04, resource(e, refs=e.r.choice([1, 2])))
    def enc(e, a): e.w(a[8], struct.pack('<I', 0x111)); e.w(a[9], struct.pack('<I', 0x222))
    e.stub('XG_EncodeFormat', fn=enc); e.stub('PostEffect_Shrink', fn=lambda e, a: e.log.append(('picture', [('i', x) for x in struct.unpack('<5i', e.rd(a[2], 20))])))
    e.stub('PostEffect_Blur', fn=lambda e, a: e.log.append(('samples', [('f', x) for x in e.rv(a[4], 12)]))); return [effect(e)]
def calls(e):
    vals(e); e.b(E0, B(e), B(e))
    for n in 'SaveStates MakeBloom AddToPicture RestoreStates'.split(): e.stub('PostEffect_' + n)
    e.stub('DynamicGamma_Frame'); e.stub('DynamicGamma_BindTable'); return []
# --- vectors
def ivec(e, sz=4, spare=None):
    libc(e); n = e.r.choice([0, 1, 3, 6, 9]); c = n + (e.r.choice([0, 0, 1, 3, 8]) if spare is None else spare); v = e.alloc(16); p = e.alloc(sz * c) if c else 0; e.wu(v + 4, p, p + sz * n, p + sz * c)
    if n: e.wi(p, *[e.r.randrange(99) for _ in range(sz * n // 4)])
    return v, p, n
def ival(e): a = e.alloc(16); e.wi(a, 1001, 1002, 1003, 1004); return a
def _push(e): v, p, n = ivec(e); return [v, ival(e)]
def _insn(e): v, p, n = ivec(e); i = e.r.randrange(n + 1); return [v, p + 4 * i, e.r.choice([0, 1, 2, 5]), p + 4 * e.r.randrange(n) if n and B(e, .2) else ival(e)]
def _resize(e): v, p, n = ivec(e, 16); return [v, e.r.randrange(12), 1, 2, 3, 4]
def _back(e): v, p, n = ivec(e, 4, 4); return [p, p + 4 * n, p + 4 * (n + 2)]
def _copy(e): v, p, n = ivec(e, 16, 1); return [p, p + 16 * n, e.alloc(16 * n + 4)]
def _fill(e): v, p, n = ivec(e, 16, 1); return [p, p + 16 * n, ival(e)]
CASES = [case('PostEffect_SaveStates', _save), case('PostEffect_RestoreStates', _restore, n=300), case('PostEffect_AddToPicture', _add), case('PostEffect_Blur', _blur, n=400), case('PostEffect_Shrink', _shrink, n=300), case('PostEffect_MakeBloom', _bloom),
    case('PostEffect_Draw', calls, n=30), case('PostEffect_Begin', calls, n=30), case('PostEffect_End', calls, n=10), case('IntVector_PushBack', _push), case('StageValuesVector_Resize', _resize), case('IntVector_InsertN', _insn, n=400),
    case('IntVector_CopyBackward', _back, n=30), case('StageValuesVector_Copy', _copy, n=30), case('BrushVertexVector_Fill', _fill, n=30)]
