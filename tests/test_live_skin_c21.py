"""the drawing plug-in for UIX (src/ui/live_skin_c2.c)"""
from d3dc22 import *
import c2lib
from xui21lib import *
from test_live_match_c21 import live
UIXP = 0x7777; TEXTVT, LISTVT, PICVT = 0x33E820, 0x33E8C4, 0x33E8A0
def d3(e):
    """the device: 1800h bytes of it are part of the data of the game image"""
    libc(e); put = e.alloc(0x200); room = e.r.random() < .8; e.wi(DEV, put, put + (0x180 if room else 0), 0); e.wi(PDEV, DEV); e.wi(SEG, 0x8000); e.stub('D3D_MakeRequestedSpace', e.alloc(0x200))
    for n in 'SetRenderState_ZBias SetPixelShader SetTexture SetShaderConstantMode SetVertexShader SetVertexDataColor End SetRenderTarget SetScreenSpaceOffset SetRenderState_TwoSidedLighting SetRenderState_VertexBlend SetRenderState_NormalizeNormals SetRenderState_MultiSampleMode SetRenderState_Simple SetRenderState_FillMode SetRenderState_CullMode SetRenderState_TextureFactor SetRenderState_LogicOp SetRenderState_EdgeAntiAlias SetRenderState_YuvEnable SetRenderState_Dxt1NoiseEnable SetRenderState_ZEnable SetRenderState_StencilEnable SetTextureState_TexCoordIndex'.split(): e.stub('D3DDevice_' + n)
    e.stub('D3D_LazySetState'); e.stub('D3DResource_Release'); e.stub('D3DDevice_SetViewport', fn=lambda e, a: e.log[-1][1].append(('s', e.rd(a[0], 24))))
    e.wu(0x552050, 0x5550, 0x5554); e.b(0x552058, B(e)); e.b(0x5619C8, B(e, .3)); e.wi(0x316FF0, e.r.choice([0, 0x4000])); e.randomize(0x314930, 96)
def tex(e): t = e.alloc(0x18); e.wu(t, 0x40001, 0x1000, 0, 0x1234, e.r.choice([0, 0x0F0F0F0F])); return t
def style(e, **kw):
    s = e.alloc(0x24); e.h(s, 50, 60, e.r.choice([200, 0, 37]), e.r.choice([150, 40])); e.wu(s + 8, e.r.choice([5, 0xFFFFFFFF]), e.r.choice([0x80112233, 0xFF000000, 0x00FFFFFF]), 0xFF111111, 0xFF222222, 0); e.h(s + 0x1C, e.r.choice([12, 24])); e.wu(s + 0x20, e.r.choice([0, 1, 3, 9])); return s
def skin(e):
    s = e.alloc(0x1C4); f = e.alloc(0x18); e.f(f, 21.0, 1.0, 2.0, 24.0, 1.0, 1.0); e.wu(s, 0x33E868, e.r.choice([1, 2, 3])); e.wu(s + 0x198, f, UIXP)
    for k in range(3): e.wu(s + 0x1A0 + 12 * k, tex(e), e.r.choice([16, 31, 250]), e.r.choice([8, 15]))
    return s
def uix(e):
    e.stub('UIXSkin_GetStyle', res(e), fn=lambda e, a: e.u.mem_write(a[3], struct.pack('<I', e._style))); e._style = style(e); t = tex(e)
    def wr(k):
        def f(e, a): e.wu(a[k], t) if not STK0 <= a[k] < STK1 else e.u.mem_write(a[k], struct.pack('<I', t))
        return f
    e.stub('UIXSkin_GetPicture', res(e), fn=wr(3)); e.stub('UIXSkin_GetIcon', res(e), fn=wr(2)); e.stub('OutputDebugStringA'); e.stub('D3DTexture_GetLevelDesc', fn=lambda e, a: e.u.mem_write(a[2], struct.pack('<7I', 1, 2, 3, 4, 5, e._w, 17))); e._w = e.r.choice([16, 33, 0x80000001])
def res(e): return e.r.choice([0, 0, 0, 1, 0x80004005])
def ext(e):
    """texts: 7 units for a character"""
    def f(e, a):
        n = 0
        while e.rd(a[1] + 2 * n, 2) != b'\0\0': n += 1
        e.log[-1][1].append(('s', e.rd(a[1], 2 * n))); e.u.mem_write(a[2], struct.pack('<f', 7.25 * n)); e.u.mem_write(a[3], struct.pack('<f', 9.0))
    e.stub('Font_GetTextExtent', fn=f); e.stub('Font_DrawText', fn=lambda e, a: e.log[-1][1].append(('s', wstr(e, a[4]))))
def wstr(e, p):
    n = 0
    while e.rd(p + 2 * n, 2) != b'\0\0': n += 1
    return e.rd(p, 2 * n)
def head(e, size, vt, kind=0): o = e.alloc(size); e.wu(o, vt, kind, 0, skin(e), style(e)); e.h(o + 0x14, e.r.choice([0x10, 0x15, 3]), 4); e.wi(o + 0x18, e.r.randrange(3)); return o
WORDS = ['Sign in', 'A longer text with several words', 'x', 'Player  is online now', 'two\nlines here']
def text(e, icons=None):
    t = head(e, 0x30, TEXTVT, 1); s = e.r.choice(WORDS); n = e.r.choice([0, 1, 2, 2, 3]) if icons is None else icons; e.wu(t + 0x1C, B(e, .3), B(e)); p = e.alloc(4 * len(s) + 4, 4); e.h(p, *[ord(c) for c in s], 0); e.wu(t + 0x2C, p)
    if n:
        ic = e.alloc(20 * n); pos = last = 0
        for i in range(n):
            pos = e.r.randint(pos, len(s)) if i else e.r.choice([0, 1, len(s)]); e.wu(ic + 20 * i, tex(e)); e.f(ic + 20 * i + 4, e.r.choice([16.0, 30.5, 500.0]), e.r.choice([16.0, 11.0])); e.wi(ic + 20 * i + 12, pos if n > 1 or B(e, .7) else -1, e.r.choice([1, 1, 2, 2, 3]))
            if n == 1 and e.ri(ic + 12) == -1: e.wi(ic + 16, 2)        # -1 (behind the text) inside a text: the original copies for ever
            if 1 < n and e.ri(ic + 20 * i + 16) == 1: pos = max(min(pos, len(s) // n), last); e.wi(ic + 20 * i + 12, pos)       # the original counts from the picture before
            if e.ri(ic + 20 * i + 16) != 2: last = max(last, pos)
        e.wu(t + 0x24, ic)
    e.wi(t + 0x28, n); return t
def lst(e, n=None, fake=False):
    l = head(e, 0x1BC, LISTVT, 2); n = e.r.choice([0, 1, 2, 5, 9]) if n is None else n; rows = e.r.choice([1, 3, 5]); first = e.r.randrange(max(n, 1)); sel = e.r.randrange(max(n, 1)); e.wu(l + 0x1C, sel, first, rows)
    for i in range(n):
        t = e.alloc(0x30); e.wu(t, visualvt(e) if fake else TEXTVT); e.wu(t + 0x1C, i + 5); e.wu(l + 0x28 + 4 * i, t)
        if not fake: e.wu(t + 0x24, B(e) * e.alloc(20), 0, B(e) * e.alloc(20))
    e.wi(l + 0x1B8, n); return l
def visualvt(e):
    v = e.alloc(36); e.wu(v, *[e.fn(nm, 'v' if nm == 'Free' else 'i', a, 't', val=e.r.choice([0, 1, 0x80004001])) for nm, a in (('Init', ''), ('Free', ''), ('Key', 'i'), ('GetValue', 'iip'), ('SetValue', 'iii'), ('RemoveItems', 'i'), ('InsertItem', 'ip'), ('Render', 'ffi'), ('SetText', 'ipip'))]); return v
def D(name, f, n=100, **kw):
    def s(e): d3(e); uix(e); ext(e); e.stub('UIX_FindLineBreak', fn=brk); return f(e)
    return case(name, s, n=n, **kw)
def brk(e, a):
    w = wstr(e, a[1]).decode('utf-16le'); n = min([w.index(c) + 1 for c in ' \n' if c in w] + [len(w)]); e.log[-1][1].append(('i', n)); e.u.mem_write(a[2], struct.pack('<i', n))
def pic(e): p = head(e, 0x20, PICVT, 3); e.wu(p + 0x1C, B(e) * tex(e)); return p
def xy(e): return [e.r.uniform(0, 600), e.r.uniform(0, 400), B(e)]
def req(e):
    n = e.r.randrange(4); a = e.alloc(12 * n + 4)
    for i in range(n): e.wi(a + 12 * i, 30 + i, i, 1 + B(e))
    return [e.r.choice([0, wide(e, e.r.choice(WORDS))]), n, a]
def _settext(e): t = fits(e, text(e)); e.wu(t + 0x24, B(e) * e.ru(t + 0x24)); return [t, 1] + req(e)
def fits(e, t):
    """a word wider than the box hangs the original (it adds line feeds for ever)"""
    s = e.ru(t + 0x10); e.h(s + 4, max(e.rh(s + 4) if hasattr(e, 'rh') else struct.unpack('<H', e.rd(s + 4, 2))[0], 60)); return t
def _wrap(e): return [fits(e, text(e, 0))]
def full(e, fake=True):
    s = skin(e)
    for i in range(100):
        if e.r.random() < (.6 if i < 5 else .05): v = head(e, 0x30, visualvt(e)); e.wu(s + 8 + 4 * i, v)
    return s
def P(name, *a, **kw): return D(name, lambda e: [full(e), e.r.randrange(5)] + [x(e) if callable(x) else x for x in a], **kw)
def _begin(e):
    z = tex(e); e.wu(z, e.r.choice([0x50000, 0x50001, 0x40000]), 0, 0, 0, 0, B(e) * tex(e)); e.wu(DEV + 0x1A08, B(e, .8) * z); e.wu(DEV + 0x1DDC, e.r.choice([0, 0x200000, 0x1000000])); e.wu(DEV + 0x1DF8, B(e, .3))
    e.stub('D3DDevice_GetDisplayMode', fn=lambda e, a: e.u.mem_write(a[0], struct.pack('<5I', 640, 480, 60, e._mode, 6))); e._mode = e.r.choice([0x80, 0x80, 0x40, 0]); return tex(e)
_key = lambda e: [lst(e), e.r.choice([0x1005, 0x1006, 0x1009, 0x100A, 0x1007, 0x1004, 0x100B])]
def _app(e):
    heap(e); l = e.alloc(0x2C); wstring(e, l, 'title'); vector(e, l + 0x1C, 28, e.r.randrange(4), lambda e, p, i: wstring(e, p, rtext(e))); return [l, wstring(e, e.alloc(0x1C), rtext(e))]
def _insert(e): l = lst(e); return [l, e.r.choice([0, 0xFFFFFFFF, 1, 99]), B(e) * e.alloc(4)]
def _create(e):
    s = skin(e); [e.wu(s + 8 + 4 * i, 0x123) for i in range(e.r.randrange(6))]; return [s, e.r.choice([1, 2, 3, 1, 2, 3, 4]), 9, 0x10, 0x15, e.alloc(4)]
CASES = [case('WStringList_Append', _app, n=60), D('LiveVisual_Init', lambda e: [pic(e)], n=2), D('LiveVisual_Property', lambda e: [pic(e), 1, 2, 3], n=2), D('LiveVisual_RemoveItems', lambda e: [pic(e), 1], n=2), D('LiveVisual_InsertItem', lambda e: [pic(e), 1, 0], n=2), D('LiveVisual_Destruct', lambda e: [pic(e)], n=2),
    D('LivePicture_Init', lambda e: [pic(e)]), D('LivePicture_Render', lambda e: [pic(e)] + xy(e)), D('LiveText_Init', lambda e: [text(e)], n=5), D('LiveText_Free', lambda e: [text(e)], n=20), D('LiveText_SetValue', lambda e: [text(e), 0, e.r.randrange(4), 7], n=20), D('LiveText_SetText', _settext, n=200), D('LiveText_Render', lambda e: [text(e)] + xy(e), n=400),
    D('LiveText_WrapLines', _wrap, n=100), D('LiveList_Init', lambda e: [lst(e)], n=20), D('LiveList_Free', lambda e: [lst(e)], n=20), D('LiveList_RemoveAll', lambda e: [lst(e)], n=20), D('LiveList_RemoveItems', lambda e: [lst(e), B(e)], n=20), D('LiveList_InsertItem', _insert, mincov=60), D('LiveList_SetValue', lambda e: [lst(e), e.r.randrange(6), e.r.choice([0, 0, 0, 1, 2]), e.r.choice([0, 1, 2, 4, 8, 9])], n=300),
    D('LiveList_GetValue', lambda e: [lst(e), e.r.randrange(6), e.r.randrange(3), e.alloc(4)]), D('LiveList_SetText', lambda e: [lst(e, fake=True), e.r.randrange(6)] + req(e)), D('LiveList_Key', _key, n=300), D('LiveList_Render', lambda e: [lst(e, fake=True)] + xy(e), n=200), D('LiveSkin_DrawPicture', lambda e: [tex(e), 10.5, 20.25, 100.0, 50.0]),
    D('LiveSkin_LoadPicture', lambda e: [skin(e), 20, e.alloc(12)]), D('LiveSkin_Release', lambda e: [skin(e)], n=20), D('LiveSkin_Init', lambda e: [skin(e), 0x6666]), D('LiveSkin_CreateVisual', _create, n=200), P('LiveSkin_DestroyVisual'), D('LiveSkin_DestroyGroup', lambda e: [full(e), e.r.randrange(3)]), P('LiveSkin_RenderVisual'), P('LiveSkin_RemoveItems', B),
    P('LiveSkin_SetText', 3, 0x1111, 2, 0x2222), P('LiveSkin_InsertItem', 3, 0x1111), P('LiveSkin_GetValue', 1, 2, 0x1111), P('LiveSkin_SetValue', 1, 2, 3), P('LiveSkin_Key', 0x1005), D('LiveSkin_Render', lambda e: [skin(e), B(e) * _begin(e)], mincov=60), D('LiveSkin_BeginRender', lambda e: [B(e) * _begin(e)], n=200), D('LiveSkin_EndRender', lambda e: [], n=5)]
