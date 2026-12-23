"""CXBFont: creation, text extent, the text drawing into the push buffer"""
from d3dc22 import *
from eng23lib import flip
import eng23lib
RS, TS = 0x316FF8, 0x314930
SAVED = [59, 62, 63, 60, 61, 58, 139, 147, 143, 144, 151]; ON = [1, 0x302, 0x303, 1, 8, 0x206, 0x1B02, 0x901, 0, 0, 0, 2, 2]
def dev(e):
    d3d(e); e.wi(DEV, e.alloc(0x4000)); e.wi(DEV + 4, e.ru(DEV) + e.r.choice([0x4000, 0x4000, 60])); e.wi(DEV + 8, e.r.choice([0, 0x10])); e.wi(DEV + 0x1A08, 1); e.stub('D3D_MakeRequestedSpace', e.alloc(0x4000))
    for n in SIGS:
        if n.startswith('D3DDevice_') and n not in ('D3DDevice_SetRenderState_ZEnable', 'D3DDevice_CreateVertexShader'): e.stub(n)
    e.stub('D3D_LazySetState'); e.stub_addr(0x304E30, 'zcull1', 'v', 'c', []); e.stub_addr(0x3079B0, 'zcull2', 'v', 'c', []); e.stub_addr(0x304980, 'zcull3', 'p', 'r', [('s', 'p')], e.alloc(0x100)); e.stub_addr(0x304780, 'zcull4', 'p', 'c', [], e.alloc(0x4000))
    e.wi(0x316FF0, 0); e.wi(0x552040, 77); e.wi(0x552044, e.alloc(16)); e.wi(0x317140, 5)
    for i, v in zip(SAVED, ON): e.wi(RS + 4 * i, v if flip(e) else e.r.choice([0, 1, 2, 3, -1]))
    for i in (3, 4): e.wi(TS + 4 * i, e.r.choice([2, 1]))
def font(e, nest=0):
    e.stub_addr(0x200E2C, 'QPC', 'i', 'r', [('s', 'o')], 1, lambda e, a: e.u.mem_write(a[0], struct.pack('<q', 10 ** 9 + e.rs.choice([0, 200000, 500000, 700000, 1200000]))))
    o = e.alloc(0xB8); mx = e.r.choice([40, 60, 127]); t = e.alloc(2 * mx + 2); e.h(t, *[e.r.randrange(0, 12) if c != 10 else 0 for c in range(mx + 1)]); g = e.alloc(0x18 * 12)
    if mx < 0x2E: e.wi(o, 0)
    for i in range(12): e.f(g + 0x18 * i, *[e.r.uniform(0, 1) for _ in range(4)]); e.h(g + 0x18 * i + 16, e.r.randrange(-3, 4), e.r.randrange(1, 20), e.r.randrange(1, 22))
    e.f(o, 20.0, 1.0, 2.0, 22.5, e.r.choice([1.0, .75, e.r.uniform(.3, 2)]), e.r.choice([1.0, e.r.uniform(.3, 2)]), e.r.choice([0, 0, 2.5]), 0, 0); e.h(o + 0x24, mx); e.wi(o + 0x28, t, 0, 12, g, flip(e, .8)); e.wi(o + 0x8C, e.alloc(0x20), nest); e.f(o + 0x98, 1e-6); e.w(o + 0xA0, struct.pack('<qqi', 10 ** 9 - 1, e.r.choice([0, 100000]), 1)); e.wi(0x551E70, flip(e))
    if nest or flip(e): [e.wi(o + 0x3C + 4 * i, ON[i] if flip(e) else e.r.choice([0, 1, 2, 3, -1])) for i in range(13)]
    return o
TEXT = ['hello world', 'a/65/b', '/33/', '//', 'a/b', '/0x/', 'x/66//67/ y', 'two\nlines', 'w\r\nx\n', '', '\n\n', 'A longer text that does not fit\nnext', '~' * 5, 'L/64/' * 60, 'end /']
def wstr(e, s=None): s = e.r.choice(TEXT) if s is None else s; a = e.alloc(2 * len(s) + 2); e.h(a, *[ord(c) for c in s], 0); return a
def _ext(e): o = font(e); return [o, wstr(e) if flip(e, .95) else 0, e.alloc(4) if flip(e, .95) else 0, e.alloc(4) if flip(e, .95) else 0, flip(e)]
def _begin(e): dev(e); return [font(e, e.r.choice([0, 0, 0, 1]))]
def _end(e): dev(e); return [font(e, e.r.choice([1, 1, 1, 0, 2]))]
def _draw(e):
    libc(e); dev(e); o = font(e); e.b(0x552048, flip(e, .2)); e.stub('RandomFloat', lambda a: e.rs.uniform(1, 1.2)); e.wi(0x37A034, e.r.choice([1, 2])); e.wi(0x37A030, 1)
    return [o, e.r.uniform(0, 640), e.r.uniform(0, 480), e.r.choice([0xFF, 0xFF, 0x80, 0]) << 24 | 0x123456, wstr(e), e.r.choice([0, 0, 1, 2, 4, 6, 8, 8, 10, 0xE, 0x10, 0x18]), e.r.choice([0.0, 60.0, 60.0, 150.0, 400.0])]
def _ctor(e): o = e.alloc(0xB8); e.randomize(o, 46); e.stub_addr(0x200E3D, 'QPF', 'i', 'r', [('s', 'o')], 1, lambda e, a: e.u.mem_write(a[0], struct.pack('<q', 733333333))); e.stub_addr(0x200E2C, 'QPC', 'i', 'r', [('s', 'o')], 1, lambda e, a: e.u.mem_write(a[0], struct.pack('<q', 1 << 35 | 99))); s = e.r.choice(['!!UNDONE!!', 'Player', '']); e.h(0x552F78, *[ord(c) for c in s], 0); return [o]
def _rel(e): libc(e); o = font(e); e.stub('CXBPackedResource_Destroy'); e.wi(o + 0x2C, flip(e)); flip(e, .2) and e.wi(o + 0x28, 0); return [o]
def _shaders(e):
    e.wi(0x552040, 0 if flip(e, .6) else 5); e.wi(0x552044, 0 if flip(e, .6) else 5); e.stub('D3DDevice_CreateVertexShader', e.r.choice([0, 0, 0x80004005]), lambda e, a: (e.log[-1][1].append(('s', e.rd(a[0], 16))), e.u.mem_write(a[2], struct.pack('<I', 9)))); e.stub('XMemAlloc', e.alloc(0xFC) if flip(e, .9) else 0); return []
def _create(e):
    o = e.alloc(0xB8); k = e.r.choice([0, 32]); h = e.alloc(0x60); e.wi(h + k, e.r.choice([1, 1, 2, 0x10001]) | e.r.choice([4, 2, 1]) << 16, 0x80012340); e.stub('CXBPackedResource_Create', e.r.choice([0, 0, 0, 0x80004005]), lambda e, a: e.wi(o + 0x70, h, 0x60, 0x80100000, 0x1000)); e.stub('CXBFont_CreateFromTexture', 0x55); return [o, e.cstr('font.xpr'), k]
def _tex(e):
    libc(e); d3d(e); o = e.alloc(0xB8); v = e.r.choice([4, 5, 4, 5, 6]); e.stub('CXBFont_CreateFontShaders', e.r.choice([0, 0, 0, 0x80004005])); d = e.alloc(0x400); e.wi(d + 8, v); mx, first = e.r.choice([(9, 0), (12, 5), (12, 12), (3, 5)])
    if v == 4: e.wi(d + 12, e.r.choice([20, 0x80000010]), e.r.choice([256, 0x80000100]), e.r.choice([128, 512]), 7); e.h(d + 28, first, mx, 0, 0); g = d + 36
    else: e.f(d + 12, 20.0, 1.0, 2.0, 24.0); e.h(d + 28, mx, *range(mx + 1)); g = d + 30 + 2 * mx + 2; e.wi(g, 13); g += 4
    for i in range(13): e.f(g + 24 * i, *[e.r.uniform(0, 1) for _ in range(4)]); e.h(g + 24 * i + 16, 1, 9, 10)
    return [o, 0x7777, d]
def _sock(e): a = e.alloc(16); e.randomize(a, 4); return [a, e.on.setdefault('ad', e.alloc(4)), e.r.randrange(65536)]
c2lib.fsize(0); c2lib._fsize[0x0B9B20] = 0x0BA328 - 0x0B9B20
CASES = [case('Font_GetTextExtent', _ext, n=300), case('CXBFont_Begin', _begin), case('CXBFont_End', _end), case('Font_DrawText', _draw, n=500), case('CXBFont_Construct', _ctor, n=20), case('CXBFont_Release', _rel, n=40), case('CXBFont_CreateFontShaders', _shaders, n=60), case('CXBFont_Create', _create, n=100), case('CXBFont_CreateFromTexture', _tex), case('SockAddr_Set', _sock, n=20),
    case('XBFont_Destroy', lambda e: (libc(e), e.stub('CXBFont_Release'), e.stub('CXBPackedResource_Destroy'), [font(e)])[-1], n=5)]
