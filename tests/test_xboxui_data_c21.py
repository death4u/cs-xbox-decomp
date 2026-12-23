"""constructors and small functions of the menu data (src/ui/xboxui_data_c2.c)"""
from xui21lib import *
def num(e): return e.r.choice(['0', '255', '128', '17', '%d' % e.r.randrange(256)])
def flt(e): return e.r.choice(['0', '1', '100.5', '%.2f' % e.r.uniform(-50, 600), '0.3'])
def cut(e, l): return ' '.join(l if e.r.random() < 0.6 else l[:e.r.randrange(1, len(l) + 1)])
def imagetext(e): return cut(e, ['pic%d.bmp' % e.r.randrange(99)] + [num(e) for _ in range(4)] + [flt(e) for _ in range(4)])
def junk(e, n): a = e.alloc(n); e.w(a, bytes(e.r.randrange(256) for _ in range(n))); return a
def U(name, f, **kw):
    def s(e): ui(e); return f(e)
    return case(name, s, **kw)
def _point(e): return [junk(e, 8), e.cstr(cut(e, [flt(e), flt(e)]))]
def _add(e): a, b, c = e.alloc(8), e.alloc(8), e.alloc(8); e.f(b, e.r.uniform(-9, 9), 5.1); e.f(c, 0.7, e.r.uniform(-9, 9)); return [e.r.choice([a, b, c]), b, c]
def _color(e): return [junk(e, 16), e.cstr(cut(e, [flt(e) for _ in range(4)]))]
def _image(e): return [junk(e, 0x18), e.cstr(imagetext(e))]
def _text(e): return [junk(e, 0x44), e.cstr(cut(e, [num(e) for _ in range(4)] + [flt(e) for _ in range(5)])), e.cstr(rtext(e))]
def _raw(n): return lambda e: [junk(e, n)]
def S(e, p=0.7): return e.cstr('text') if e.r.random() < p else 0
def imagebox(e):
    b = e.alloc(0x14); i = e.alloc(0x18); e.wu(i + 0x14, S(e)); e.wu(b, i); return b
def piece(e):
    p = e.alloc(0x148); e.wu(p, S(e), S(e), S(e)); e.wu(p + 0x34, S(e)); e.wu(p + 0x4C, S(e)); e.wu(p + 0x50, imagebox(e) if B(e) else 0); return p
def _delpiece(e): return [piece(e)]
def _deldialog(e):
    d = e.alloc(0x398)
    for i in range(12): e.wu(d + 4 * i, S(e))
    for i in range(32): e.wu(d + 0x30 + 4 * i, S(e, 0.5))
    for off, lst, n, mk in ((0xB8, 0xC4, 8, piece), (0xE4, 0xE8, 8, lambda e: e.r.choice([imagebox(e), e.alloc(0x14)])), (0x108, 0x10C, 60, lambda e: (lambda t: (wstring(e, t + 0x20, rtext(e)), t)[1])(e.alloc(0x44)) if B(e, .8) else 0), (0x2F0, 0x2F4, 8, S)):
        k = e.r.randrange(4); e.wi(d + off, k)
        for i in range(k): e.wu(d + lst + 4 * i, mk(e))
    for i in range(5): e.wu(d + 0x314 + 4 * i, S(e))
    return [d]
def _label(e): return [e.alloc(0x78), wstring(e, e.alloc(28), rtext(e))] + [e.r.random() for _ in range(8)] + [B(e)]
def _choice(e): c = e.alloc(0x78); cell(e, c); return [c, wstring(e, e.alloc(28), rtext(e)), cstring(e, e.alloc(28), rtext(e)), B(e), B(e)]
def R(e): return row(e, e.alloc(0x20))
def _addcell(e): e.b(0x5523FA, B(e)); return [R(e), cell(e, e.alloc(0x78))]
def _addlabel(e): e.b(0x5523FA, B(e)); a, b = e.alloc(16), e.alloc(16); e.f(a, 1, .5, .2, 1); e.f(b, 0, .5, .2, 1); return [R(e), a, wstring(e, e.alloc(28), rtext(e)), b]
def _colorall(e): a = e.alloc(16); e.f(a, 1, .5, .2, e.r.random()); return [R(e), a]
def _newtable(e): f = e.alloc(16); e.f(f, 1, 2, 300, 400); return [junk(e, 0x158), f, cstring(e, e.alloc(28), rtext(e))]
def T(e): return [table(e)]
def _visible(e): return [table(e), e.r.randrange(8, 30), e.r.choice([1.0, 0.8, 1.3]), e.alloc(4), e.alloc(4)]
def _addcol(e):
    t = table(e)
    for o in (0x6C, 0x7C, 0x8C): vector(e, t + o, 4, e.r.randrange(4), lambda e, p, i: e.wi(p, 9 + i))
    return [t, e.r.uniform(-9, 9)]
def _addjust(e): return [_addcol(e)[0], 8]
def _sel(e): n = e.r.randrange(1, 5); return [table(e, n), e.r.randrange(n)]
def filled(e, cells=None):
    """a table whose cells all have at least one choice"""
    t = table(e, 0); vector(e, t + 0x5C, 32, e.r.randrange(4), lambda e, p, i: (e.wi(p + 4, e.r.randrange(4)), vector(e, p + 8, 0x78, e.r.randrange(3) if cells is None else cells, lambda e, q, k: cell(e, q, k, e.r.randrange(1, 4)))))
    return t
def tostr(e): e.stub('ClientUI_Command')
def _run(e): tostr(e); return [filled(e)]
def _collect(e): e.wu(0x5523FC, S(e, .5)); return [filled(e, 2), e.r.randrange(2), B(e)]
CASES = [U('UIPoint_Parse', _point), U('UIPoint_Add', _add), U('UIColor_Parse', _color), U('UIImage_Construct', _image), U('UIImageBox_ConstructDefault', _raw(0x14), n=5), U('UIImageBox_Construct', _image), U('UIText_Construct', _text),
    U('UIText_Destroy', lambda e: [wstring(e, e.alloc(0x44) + 0x20, rtext(e)) - 0x20]), U('UIPiece_Construct', _raw(0x148), n=5), U('UIDialog_Construct', _raw(0x398), n=5), U('UIPiece_Delete', _delpiece), U('UIDialog_Delete', _deldialog),
    U('UICell_Construct', _raw(0x78), n=5), U('UICell_ConstructLabel', _label), U('UICell_AddChoice', _choice), U('UIRow_Construct', _raw(0x20), n=5), U('UIRow_AppendCell', _addcell), U('UIRow_AddLabel', _addlabel), U('UIRow_AddText', _addlabel),
    U('UIRow_SetForeground', _colorall), U('UIRow_SetBackground', _colorall), U('UITable_Clear', T), U('UITable_Construct', _newtable), U('UITable_UpdateInner', T), U('UITable_GetVisibleRows', _visible), U('UITable_AddColumnWidth', _addcol),
    U('UITable_AddColumnMargin', _addcol), U('UITable_AddColumnJustify', _addjust), U('UITable_NextChoice', _sel), U('UITable_PreviousChoice', _sel), U('UITable_ResetChoices', T), U('UITable_RunCommands', _run), U('UITable_CollectValues', _collect)]
