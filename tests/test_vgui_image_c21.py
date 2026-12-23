"""vgui::Color, Image, Bitmap, TextImage, Font, Scheme, Cursor (src/ui/vgui_image_c2.c, vgui_scheme_c2.c)"""
from vgui21lib import *
sizes({0x10C0F0: 0xB, 0x10FC70: 0x280, 0x10E3E0: 0x12, 0x10D330: 0x15})
def color(e): world(e); c = e.alloc(16); e.wu(c, vt(e, 'Color'), e.r.getrandbits(32), e.r.choice([0, 0, 1, 5])); return c
def _ctor(e): libc(e); o = e.alloc(0x40); return [o]
def bmp(e, tid=None): o = image(e, 'Bitmap'); e.wu(o + 0x24, B(e) * 5); e.b(o + 0x28, B(e)); e.wu(o + 0x2C, B(e, .85) and e.alloc(0x1000)); return o
def _bsize(e): libc(e); o = bmp(e); return [o, e.r.randrange(0, 20), e.r.randrange(0, 20)]
def _px(e):
    o = bmp(e); w, h = e.r.randrange(1, 12), e.r.randrange(1, 12); e.mc.act[e.ru(vt(e, 'Bitmap') + 8)] = e._mk('v:getSize', 'v', [('ecx', 'p'), ('s', 'o'), ('s', 'o')], 'r', lambda e, a: (e.u.mem_write(a[1], struct.pack('<I', w)), e.u.mem_write(a[2], struct.pack('<I', h))), 0)
    return [o, e.r.randrange(-1, 13), e.r.randrange(-1, 13), 1, 2, 3, 4]
def _bpaint(e): o = bmp(e); w = B(e, .8); sf = e.on['surface']; e.on['ret:getSurfaceBase'] = lambda a: w and sf; return [o, e.ru(o + 0x14) or new(e, 'Panel')]
def ipan(e): p = panel(e, 'ImagePanel'); e.wu(p + 0xBC, B(e, .7) and image(e)); return p
TXT = ['hello world', 'a bb  ccc\ndd\r\nee', '', ' ', 'word', ' lead', 'trail ', 'x \ny', 'x \rz', 'long' * 10, '\n\n', 'aaaa bbbb cccc dddd eeee ffff gggg', '\xe9t\xe9 \xff']
def ti(e, ln=None):
    o = image(e, 'TextImage'); t = e.r.choice(TXT); e.wu(o + 0x24, B(e, .9) and e.cstr(t), 20, e.r.randrange(5), B(e) and e.on['font']); w = e.r.choice([10, 30, 60, 1000])
    e.mc.act[e.ru(vt(e, 'TextImage') + 8)] = e._mk('v:getSize', 'v', [('ecx', 'p'), ('s', 'o'), ('s', 'o')], 'r', lambda e, a: (e.u.mem_write(a[1], struct.pack('<I', w)), e.u.mem_write(a[2], struct.pack('<I', 50))), 0); return o
def _tset(e): libc(e); o = ti(e); n = e.r.choice([0, 0, 5, 20]); e.wu(o + 0x24, n and e.alloc(32), n); t = e.r.choice(TXT); return [o, e.r.choice([len(t) + 1, len(t) + 1, 3, 40]), e.cstr(t)]
def _tcons(e): libc(e); world(e); w = B(e, .9); f = e.on['font']; e.on['ret:getFont'] = lambda a: w and f; return [e.alloc(0x48), e.cstr(e.r.choice(TXT))]
def _tsz(e): o = ti(e); w = B(e, .8); f = e.on['font']; e.on['ret:getFont'] = lambda a: w and f; return [o, e.alloc(4), e.alloc(4)]
# fonts
def fp(e):
    o = e.alloc(0x107C); e.randomize(o + 4, 0x40 // 4); e.wu(o, 0x344704); [e.wi(o + 0x48 + 12 * i, e.r.randrange(-3, 5), e.r.randrange(9), e.r.randrange(4)) for i in range(256)]; e.wu(o + 0x105C, B(e) * 0x555); return o
FA = lambda e: [e.r.choice([14, 14, 15]), e.r.choice([0, 0, 3]), e.r.choice([0.0, 0.0, 1.0]), e.r.choice([400, 400, 0]), e.r.random() < .1, e.r.random() < .1, e.r.random() < .1, e.r.random() < .1]
def _fpc(e): libc(e); o = e.alloc(0x107C); e.randomize(o, 0x40 // 4); return [o, e.r.choice([0, e.cstr(''), e.cstr('Arial')])] + FA(e)
def _fpe(e):
    o = fp(e); e.wu(o + 0x1064, B(e, .9) and e.cstr('Arial'), 0, 14); e.f(o + 0x1070, 0.0); e.wi(o + 0x1074, 400); e.b(o + 0x1078, 0, 0, 0, 0); n = FA(e)
    if B(e): n = [14, 0, 0.0, 400, 0, 0, 0, 0]
    return [o, e.r.choice([0, e.cstr('ARIAL'), e.cstr('ARIAL'), e.cstr('ARIAL'), e.cstr('x')])] + n
def _abc(e): return [fp(e), e.r.randrange(256), e.alloc(4), e.alloc(4), e.alloc(4)]
def bf(e, w=None, h=None):
    o = e.alloc(0x414); e.wu(o, 0x344758); w, h = e.r.randrange(1, 5), e.r.randrange(0, 5); e.wi(o + 4, *[e.r.randrange(9) for _ in range(256)]); b = e.alloc(257 * w * (h + 1)); e.w(b, bytes(e.r.randrange(2) for _ in range(256 * w * h))); e.wu(o + 0x404, w, h, b, e.cstr('nm')); return o
def _bfd(e): libc(e); o = bf(e); B(e) or e.wu(o + 0x40C, 0); B(e) or e.wu(o + 0x410, 0); return [o]
def _bfr(e): return [bf(e), e.r.choice([-3, 0, 65, 255, 300]), e.r.randrange(0, 6), e.r.randrange(0, 6), 8, 7, e.alloc(400)]
def _bfcreate(e): libc(e); e.stub('LoadVFontDataFrom32BitTGA', B(e, .8)); w = B(e, .8); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: 0 if a[0] < 20 and not w else e.alloc(a[0])); return [e.cstr('font'), 0x77]
def fstream(e, data):
    o = e.alloc(8); v = vt(e, 'FileImageStream'); e.wu(o, v); st = [0]
    def rd(e, a):
        n = _s32(a[2]); b = (data[st[0]:st[0] + n] + b'\0' * n)[:n]; st[0] += n; e.u.mem_write(a[1], b)
    e.mc.act[e.ru(v)] = e._mk('v:Read', 'v', [('ecx', 'p'), ('s', 'o'), ('s', 'i')], 'r', rd, 0); return o
def _s32(x): return x - (1 << 32) if x >> 31 else x
def rle32(e, w, h, bad=False, runs=True):
    b = b''
    for y in range(h):
        x = 0
        while x < w:
            n = min(e.r.randrange(1, 129), w - x) + (bad and e.r.random() < .3)
            if B(e): b += bytes([0x7F + n]) + bytes(e.r.choice([0, 0, 1]) * e.r.randrange(256) for _ in range(4))
            else: b += bytes([n - 1]) + b''.join(e.r.choice([b'\0\0\0\0', bytes(e.r.randrange(256) for _ in range(4))]) for _ in range(n))
            x += n
    return b
def tga(e, w, h, typ=10, bpp=32, idl=0): return struct.pack('<BBBHHBHHHHBB', idl, 0, typ, 0, 0, 0, 0, 0, w, h, bpp, 0) + b'i' * idl
def _l32(e):
    w = B(e, .92); libc(e); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: w and e.alloc(max(a[0], 4))); im = e.alloc(12); e.wu(im, 1, 2, B(e) * 0x55); x, y = e.r.randrange(1, 200), e.r.randrange(0, 5)
    return [fstream(e, tga(e, x, y, e.r.choice([10] * 8 + [2]), e.r.choice([32] * 8 + [24]), e.r.choice([0, 0, 3])) + rle32(e, x, y, bad=B(e, .2))), im]
def _lv(e):
    n = [0]; f = e.r.random() < .1; libc(e)
    def m(a): n[0] += 1; return 0 if f and n[0] == 2 else e.alloc(max(a[0], 4))
    e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], m); x, y = 256 * e.r.randrange(1, 5), e.r.randrange(1, 4); return [fstream(e, tga(e, x, y, 10 if B(e, .9) else 2) + rle32(e, x, y)), e.alloc(0x40C)]
def _term(e): libc(e); o = e.alloc(12); e.wu(o, 1, 2, B(e) * 0x55); return [o]
def ms(e): o = e.alloc(20); d = e.alloc(32); e.w(d, b'0123456789'); e.wu(o, 0x344EA8, d, 10, e.r.randrange(11)); e.b(o + 16, B(e)); return o
def _finit(e):
    libc(e); world(e); l = [new(e, 'BaseFontPlat') for _ in range(e.r.randrange(0, 5))]; dar(e, 0x5620A8, l); e.wi(0x37BAC0, 8); e.stub('FontPlat_Bitmap_Create', B(e, .8) * 0x777); w = [e.r.random() < .15 for _ in range(6)]
    e.mc.act[e.ru(vt(e, 'BaseFontPlat') + 4)] = e._mk('v:equals', 'b', [('ecx', 'p')] + [('s', t) for t in 'siifibbbb'], 'r', None, lambda a: w.pop(0)); e.stub('FontPlat_Construct', lambda a: a[0])
    return [e.alloc(16), e.r.choice([0, e.cstr(''), e.cstr('Arial'), e.cstr('Arial')]), B(e, .3) and 0x99, 5] + FA(e)[:2] + FA(e)[2:]
def font(e): world(e); f = new(e, 'Font', 16); e.wu(f + 8, new(e, 'BaseFontPlat')); return f
def _dcb(e): libc(e); return [e.alloc(0x38), e.r.choice([1, 2, 5])]
def _cur(e): libc(e); return [e.alloc(0x14), e.r.choice([1, 2])]
def _sch(e): libc(e); w = [B(e, .9) for _ in range(20)]; e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: w.pop() and e.alloc(a[0])); e.stub('Font_init'); e.stub('Cursor_Construct', lambda a: a[0]); return [e.alloc(0xE0)]
def sch(e): world(e); return new(e, 'Scheme', 0xE0)
def scu(e): world(e); return new(e, 'Cursor', 0x14)
IM = 'Image_'
CASES = auto('init setColor_RGBA setColor_Scheme getColor_RGBA getColor_Scheme', color, 'Color_') + auto('index', color, 'Color_', index=lambda e: e.r.randrange(4)) + \
    auto('setSize setColor getColor drawSetColor_Scheme drawSetColor_RGBA drawFilledRect drawOutlinedRect drawSetTextFont_Scheme drawSetTextFont_Font drawSetTextColor_Scheme drawSetTextColor_RGBA drawSetTextPos drawPrintText drawPrintText_At drawPrintChar drawPrintChar_At drawSetTextureRGBA drawSetTexture drawTexturedRect doPaint', image, IM) + \
    [case('BitmapTGA_Construct', _ctor, n=5), case('Bitmap_setSize', _bsize, n=40), case('Bitmap_setRGBA', _px), case('Bitmap_paint', _bpaint, n=100), case('ImagePanel_setImage', lambda e: [ipan(e), B(e) and image(e)], n=40), case('ImagePanel_paintBackground', lambda e: [ipan(e)], n=40)] + \
    [case('TextImage_init', lambda e: [ti(e), 5, e.cstr('text')], n=20), case('TextImage_Construct', _tcons, n=80), case('TextImage_setText_Len', _tset), case('TextImage_getTextSize', _tsz, n=60), case('TextImage_getTextSizeWrapped', _tsz, n=300), case('TextImage_paint', lambda e: [ti(e), new(e, 'Panel')], n=300)] + auto('setText setFont_Scheme setFont_Font getFont', ti, 'TextImage_') + \
    [case('BaseFontPlat_DeletingDestructor', lambda e: (libc(e), [e.alloc(8), e.r.randrange(4)])[1], n=10), case('FontPlat_Construct', _fpc, n=40), case('FontPlat_Destruct', lambda e: (libc(e), [fp(e)])[1], n=10), case('FontPlat_DeletingDestructor', lambda e: (libc(e), [fp(e), B(e)])[1], n=10), case('FontPlat_equals', _fpe, n=500), case('FontPlat_getCharRGBA', lambda e: [fp(e), 1, 2, 3, 4, 5, 6], n=2), case('FontPlat_getCharABCwide', _abc, n=40),
     case('FontPlat_Bitmap_Destruct', _bfd, n=20), case('FontPlat_Bitmap_DeletingDestructor', lambda e: _bfd(e) + [B(e)], n=20), case('FontPlat_Bitmap_Create', _bfcreate, n=40), case('FontPlat_Bitmap_equals', lambda e: [bf(e), 0] + FA(e), n=3), case('FontPlat_Bitmap_getCharRGBA', _bfr), case('FontPlat_Bitmap_getCharABCwide', lambda e: [bf(e), e.r.choice([-3, 0, 77, 255, 256, 900]), e.alloc(4), e.alloc(4), e.alloc(4)], n=50), case('FontPlat_Bitmap_getTall', lambda e: [bf(e)], n=5),
     case('Load32BitTGA', _l32, n=100), case('LoadVFontDataFrom32BitTGA', _lv, n=40), case('FileImage_Term', _term, n=10), case('FileImageStream_Memory_Read', lambda e: [ms(e), e.alloc(16), e.r.randrange(0, 9)], n=50), case('FileImageStream_Memory_ErrorStatus', lambda e: [ms(e)], n=10), case('Font_init', _finit)] + \
    auto('getCharRGBA getCharABCwide getTall', font, 'Font_') + [case('Font_getTextSize', lambda e: [font(e), e.r.choice([0] + [e.cstr(t) for t in TXT]), e.alloc(4), e.alloc(4)])] + \
    [case('DefaultCursorBitmap_Construct', _dcb, n=6), case('DefaultCursorBitmap_getHotspot', lambda e: [(lambda o: (e.wi(o + 0x30, 5, 6), o)[1])(e.alloc(0x38)), e.alloc(4), e.alloc(4)], n=3), case('Cursor_Construct', _cur, n=6), case('Scheme_Construct', _sch, n=20)] + auto('privateInit', scu, 'Cursor_') + auto('setColor getColor', sch, 'Scheme_', sc=lambda e: e.r.randrange(9)) + auto('setFont', sch, 'Scheme_', sf=lambda e: e.r.randrange(5), font=lambda e: B(e) * 0x55) + auto('getFont', sch, 'Scheme_', sf=lambda e: e.r.randrange(5)) + auto('setCursor getCursor', sch, 'Scheme_', sc=lambda e: e.r.randrange(14), cursor=lambda e: B(e) * 0x55)
