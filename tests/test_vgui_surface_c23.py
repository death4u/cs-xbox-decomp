"""the engine's VGUI surface, its adapter, the calls of the engine into VGUI, vgui::Dar"""
from vgui21lib import *
from eng23lib import gl, filesystem, vec23, flip
import eng23lib
SLOTS.update(EngineSurface=21, EngineSurfaceWrap=41)
def surf(e):
    gl(e); o = new(e, 'EngineSurface', 0x30); rnd(e, o + 8, 8, -5, 300); [e.wu(o + k, 255) for k in (0x14, 0x24) if flip(e, .15)]; textures(e); e.wu(0x552010, e.r.choice([0, 0, 1, 4])); e.b(0x55201C, flip(e)); e.wi(0x4E511C, *[e.r.randrange(-20, 60), e.r.randrange(-20, 60), e.r.randrange(40, 300), e.r.randrange(40, 300)]); return o
def textures(e):
    e.wu(0x552014, e.r.choice([0, 1, 1])); e.wu(0x4E5100, 7, 60, 30, *map(c2lib.f2i, (0.0, 0.0, .9375, .75))); e.wu(0x552018, e.r.choice([0, 0x4E5100, 0x4E5100, 0x4E5100])); e.wu(0x372A24, e.r.choice([7, 8]))
import c2lib
TID = lambda e: e.r.choice([7, 7, 8])
XY = lambda e: [e.r.randrange(-30, 200), e.r.randrange(-30, 200), e.r.randrange(-10, 400), e.r.randrange(-10, 400)]
def _tl(k): return lambda e: [surf(e)] + k(e)
def _rect(e, tex):
    o = surf(e); x = XY(e); x[2] = max(x[2], x[0] + 1); x[3] = max(x[3], x[1] + 1); out = e.alloc(16)
    return x + [e.r.uniform(0, 1) for _ in range(4)] + [out, e.alloc(16) if flip(e, .8) else 0] if tex else x + [out]
def _pc(e): o = surf(e); return [o, *XY(e)[:2], e.r.randrange(1, 60), e.r.randrange(1, 60)] + [e.r.uniform(0, 1) for _ in range(4)]
def pix(e, w, h): a = e.alloc(4 * w * h + 4); e.wu(a, *[e.r.getrandbits(32) for _ in range(w * h)]); return a
def _rgba(e):
    eng23lib.libc(e); o = surf(e); w, h = e.r.choice([1, 2, 3, 8, 9, 16]), e.r.choice([1, 2, 3, 8, 9, 16])
    gl(e, TexImage2D=lambda e, a: e.log[-1][1].append(('s', e.rd(a[8], 4 * a[3] * a[4]))))
    if flip(e, .1): e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], 0)
    return [o, TID(e), pix(e, w, h), w, h, e.r.randrange(2)]
def _pline(e): n = e.r.randrange(1, 6); a = e.alloc(8 * n); rnd(e, a, 2 * n); return [surf(e), a, n]
def _push(e): return [surf(e), vec23(e, *XY(e)), vec23(e, *XY(e)), vec23(e, *XY(e)), 1]
def size(e, a): e.u.mem_write(a[3], struct.pack('<I', e.rs.choice([16, 100]))); e.u.mem_write(a[4], struct.pack('<I', e.rs.choice([16, 100])))
def _file(e):
    o = surf(e); tga = flip(e); e.stub('LoadTGA', int(tga), size); filesystem(e, Open=(e.r.choice([0, 9]), None)); e.f(0x371CC8, flip(e))
    e.stub('VGui_LoadBMP', 1, lambda e, a: (e.u.mem_write(a[2], struct.pack('<I', 16)), e.u.mem_write(a[3], struct.pack('<I', 32)))); return [o, TID(e), e.cstr('gfx/vgui/x'), e.r.randrange(2), flip(e)]
def bmpdata(e, w, h):
    n = 40 + 1024 + w * h; return (b'BM' if flip(e, .85) else b'XX') + bytes(12) + struct.pack('<Iii', 40, w, h) + bytes(28) + bytes(e.r.randrange(256) for _ in range(1024 + w * h))
def _bmp(e):
    w, h = e.r.randrange(0, 9), e.r.randrange(0, 9); d = bmpdata(e, w, h); k = [0]; m = e.alloc(len(d))
    def read(e, a): e.u.mem_write(a[1], d[k[0]:k[0] + a[2]]); k[0] += a[2]
    filesystem(e, Size=(len(d), None), Read=(1, read)); e.stub('GlobalAlloc_xb', 0x77); e.stub('GlobalLock_xb', m); e.stub('GlobalUnlock_xb', 1); e.stub('GlobalFree_xb'); return [0x55, e.alloc(4 * 81), e.alloc(4), e.alloc(4)]
# the adapter
def wrap(e): world(e); o = new(e, 'EngineSurfaceWrap', 0x30); e.wu(o + 0xC, new(e, 'Panel', 0x100)); e.wu(o + 0x1C, new(e, 'ImagePanel', 0x100)); e.wu(o + 0x20, e.on['cursor']); e.wu(o + 0x24, new(e, 'BitmapTGA')); e.wu(o + 0x28, new(e, 'EngineSurface', 0x30)); e.b(o + 0x2C, flip(e)); return o
def _ctor(e):
    eng23lib.libc(e); world(e); e.randomize(0x553844, 1); e.wi(0x553848, e.r.choice([-1, 0, 4])); e.wu(0x552024, 3); e.wu(0x525178, 5); e.stub_addr(0x22D56D, 'fopen', 'p', 'c', [('s', 's'), ('s', 's')], 0x99); e.stub('FileInputStream_closeQuietly')
    e.stub('SurfaceBase_Construct', lambda a: a[0]); o = e.alloc(0x30); e.randomize(o, 12); return [o, 5, 6]
def _dtor(e): eng23lib.libc(e); o = wrap(e); e.wu(o + 0x24, flip(e) and e.ru(o + 0x24)); return [o]
def _cur(e): o = wrap(e); e.randomize(0x525170, 20); d = e.r.choice([-1, 0, 1, 2, 5, 13, 14]); e.virtual(e.on['cursor'], 'Cursor', 'getDefaultCursor', d); return [o, e.on['cursor'] if flip(e, .85) else 0]
def fontinfo(e, id, n):
    f = e.alloc(0x141C); e.wu(f, id, 1); e.wu(f + 8, *[e.r.randrange(4) for _ in range(256)]); e.wu(f + 0x408, *[e.r.choice([0, 11 + i]) for i in range(4)]); e.f(f + 0x418, *[e.r.uniform(0, 1) for _ in range(1024)]); e.wu(f + 0x1418, n); return f
def _font(e):
    eng23lib.libc(e); o = wrap(e); f = new(e, 'Font', 32); e.wu(0x552024, 3); L = [fontinfo(e, e.r.choice([5, 6]), e.r.choice([2, 3])) for _ in range(e.r.randrange(4))]; dar(e, 0x553844, L); e.virtual(f, 'Font', 'getId', 5); big = e.r.choice([0, 0, 1, 2]); e.on['idx'] = 40
    def tex(a): e.on['idx'] += 1; return e.on['idx']
    e.virtual(o, 'SurfaceBase', 'createNewTextureID', tex); e.virtual(f, 'Font', 'getTall', [15, 25, 60][big]); w = [9, 20, 30][big]
    e.virtual(f, 'Font', 'getCharABCwide', 0, lambda e, a: [e.u.mem_write(a[2 + i], struct.pack('<i', x)) for i, x in enumerate((1, e.rs.randrange(1, w), 2))])
    e.virtual(f, 'Font', 'getCharRGBA', 0, lambda e, a: e.u.mem_write(a[6] + 4 * (a[3] * a[4] + a[2]), struct.pack('<I', a[1] + 1)))
    e.virtual(o, 'SurfaceBase', 'drawSetTextureRGBA', 0, lambda e, a: e.log[-1][1].append(('i', hash(e.rd(a[2], 0x40000))))); return [o, f if flip(e, .9) else 0]
def _print(e): o = wrap(e); f = new(e, 'Font', 32); e.wu(0x5255C4, f if flip(e, .9) else 0); e.wu(0x5255C0, fontinfo(e, 5, 3) if flip(e, .9) else 0); t = bytes(e.r.randrange(256) for _ in range(8)); a = e.alloc(8); e.w(a, t); return [o, a if flip(e, .9) else 0, e.r.randrange(-1, 9)]
def _mk(e): o = wrap(e); return [o, new(e, 'Panel', 0x100), flip(e)]
# the engine's calls
def _shut(e): eng23lib.libc(e); w = wrap(e); e.wu(0x552028, flip(e) and 0x44); e.wu(0x55202C, flip(e) and w); e.wu(0x55200C, flip(e) and new(e, 'EngineSurface', 0x30)); return []
def hook(e, a, *at): e.wu(a, e.fn('hook%X' % a, 'v', at))
def _start(e):
    eng23lib.libc(e); w = wrap(e); hook(e, 0x3785F4); e.wu(0x55202C, w if flip(e, .2) else 0); p = new(e, 'Panel', 0x100); e.stub('Panel_Construct', p); e.stub('EngineSurfaceWrap_Construct', w); e.stub('Sys_CreateInterface', 0x66); e.stub('Cvar_FindVar', e.r.randrange(2)); e.stub('Cvar_RegisterVariable'); return []
def _panel(e): hook(e, 0x3785F4); e.wu(0x552028, e.r.randrange(2)); return []
def _paint(e): w = wrap(e); hook(e, 0x3785F4); e.wu(0x55202C, w); e.wu(0x552028, new(e, 'Panel', 0x100) if flip(e, .85) else 0); e.f(0x37A114, e.r.choice([0, 0, 1, .5])); e.stub('VGui_ViewportPaintBackground', fn=lambda e, a: e.log[-1][1].append(('s', e.rd(a[0], 16)))); return [flip(e)]
def _view(e):
    gl(e); e.wu(0x3785F8, e.fn('hook', 'v', 'o')); [e.wu(a, e.r.randrange(0, 700)) for a in (0x6CE528, 0x6CE27C, 0x6CE3C8, 0x6CE274)]; e.f(0x37772C, e.r.choice([0, 0, 0, 1])); e.wu(0x7812E0, e.r.choice([5, 5, 5, 3])); e.w(0x74A290, struct.pack('<d', e.r.uniform(0, 999)))
    e.wu(0x74A27C, e.r.choice([0, 1, 1, 2])); e.wu(0x551DF0, flip(e)); e.wu(0x6CE288, flip(e, .3)); e.wu(0x7D6D4C, 0)
    rec = lambda e, a: e.log[-1][1].extend(('i', e.ru(x)) for x in (0x6CE528, 0x6CE27C, 0x6CE3C8, 0x6CE274, 0x5520A4, 0x7D6D4C))
    for n in ('V_RenderView', 'SCR_CalcRefdef', 'GL_Set2D', 'Con_DrawConsole', 'SCR_DrawPause', 'SCR_DrawCrosshair', 'R_DrawPostEffects'): e.stub(n, fn=rec)
    e.wu(0x7D6CAC, e.fn('HUD_Redraw', 'v', 'fi', cb=rec) if flip(e, .9) else 0); return [vec23(e, *XY(e))]
# Dar
def d4(e, n=None): d = e.alloc(12); L = [e.r.randrange(1, 9) for _ in range(e.r.randrange(0, 7) if n is None else n)]; c = len(L) + e.r.choice([0, 0, 1, 5]); a = e.alloc(4 * c + 4); e.wu(a, *(L + [0])); e.wu(d, len(L), c, a if c else 0); return d
def _ens(e): eng23lib.libc(e); return [d4(e), e.r.randrange(-1, 30)]
def _el(e): eng23lib.libc(e); return [d4(e), e.r.randrange(1, 9)]
def _at(e): eng23lib.libc(e); return [d4(e), 77, e.r.randrange(-1, 8)]
S4 = lambda e: [e.r.randrange(0, 256) for _ in range(4)]
ES = lambda nm, k, **kw: case('EngineSurface_' + nm, _tl(k), **kw)
WR = [('drawFilledRect', XY), ('drawOutlinedRect', XY), ('drawPolyLine', lambda e: [5, 6]), ('drawLine', XY), ('drawSetTextureRGBA', lambda e: [1, 2, 3, 4]), ('drawSetTexture', lambda e: [5]), ('drawTexturedRect', XY), ('createNewTextureID', lambda e: []), ('drawSetColor', XY), ('drawSetTextColor', XY), ('drawSetTextPos', lambda e: [5, 6]),
    ('drawGetTextPos', lambda e: [e.alloc(4), e.alloc(4)]), ('drawPrintChar', lambda e: XY(e) + [e.r.uniform(0, 1) for _ in range(4)]), ('lockCursor', lambda e: []), ('unlockCursor', lambda e: []), ('isWithin', lambda e: [1, 2]), ('popMakeCurrent', lambda e: [5])]
c2lib.fsize(0); c2lib._fsize[0x0B53A0] = 0x0B54AC - 0x0B53A0
CASES = [case('EngineSurface_Destruct', lambda e: [e.alloc(0x30)], n=3), case('EngineSurface_DeletingDestruct', lambda e: (eng23lib.libc(e), [e.alloc(0x30), e.r.randrange(4)])[1], n=20), case('EngineSurface_Construct', lambda e: [e.alloc(0x30)], n=3), ES('drawSetColor', XY, n=10), ES('drawSetTextColor', XY, n=10), ES('drawSetTextPos', lambda e: [5, 6], n=10),
    ES('drawGetTextPos', lambda e: [e.alloc(4), e.alloc(4)], n=10), ES('createNewTextureID', lambda e: [], n=10), case('staticGetTextureById', lambda e: (textures(e), [TID(e)])[1], n=30), case('ScissorRect_TexturedRect', lambda e: _rect(e, 1), n=300), case('ScissorRect', lambda e: _rect(e, 0), n=100), ES('drawFilledRect', XY), case('EngineSurface_drawPolyLine', _pline, n=40), ES('drawLine', XY, n=30),
    ES('drawOutlinedRect', XY, n=60), case('EngineSurface_drawPrintChar', _pc), case('EngineSurface_drawSetTextureRGBA', _rgba), ES('drawSetTexture', lambda e: [TID(e)], n=60), ES('drawFlushText', lambda e: [], n=40), ES('drawTexturedRect', XY), case('EngineSurface_pushMakeCurrent', _push, n=40), ES('popMakeCurrent', lambda e: [], n=10), case('EngineSurface_drawSetTextureFile', _file),
    ES('drawUpdateRegionTextureRGBA', lambda e: [1, 2, 3, 4, 5, 6], n=5), ES('drawGetTextureSize', lambda e: [TID(e), e.alloc(4), e.alloc(4)], n=30), ES('isTextureIDValid', lambda e: [TID(e)], n=30),
    case('EngineSurfaceWrap_Construct', _ctor, n=30), case('EngineSurfaceWrap_Destruct', _dtor, n=20), case('EngineSurfaceWrap_setCursor', _cur, n=100), case('EngineSurfaceWrap_drawSetTextFont', _font, n=60), case('EngineSurfaceWrap_drawPrintText', _print, n=100), case('EngineSurfaceWrap_pushMakeCurrent', _mk, n=30),
    case('VGui_Shutdown', _shut, n=60), case('VGui_LoadBMP', _bmp, n=100), case('VGui_Startup', _start, n=60), case('VGui_GetPanel', _panel, n=10), case('VGui_Paint', _paint, n=100), case('VGui_ViewportPaintBackground', _view),
    case('Dar_ensureCapacity', _ens), case('DarChar_ensureCapacity', _ens), case('Dar_removeElement', _el), case('Dar_appendElement', _el), case('Dar_putElement', _el), case('Dar_insertElementAt', _at)]
CASES += [case('EngineSurfaceWrap_' + n, (lambda k: lambda e: [wrap(e)] + k(e))(k), n=10) for n, k in WR]
