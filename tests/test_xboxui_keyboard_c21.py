"""edit box and keyboard on the screen (src/ui/xboxui_keyboard_c2.c)"""
from xui21lib import *
from test_xboxui_data_c21 import imagetext, num, flt
from test_xboxui_parse_c21 import boxes, value
sizes({0xD1370: 0x28, 0xD13A0: 0x22, 0xD13D0: 0x22, 0xD1400: 0xCC, 0xD14D0: 0xCF, 0xD15A0: 0xCD, 0xD1720: 0x12, 0xD1740: 0x23, 0xD1770: 0x24, 0xDA040: 0xB9, 0xD02A0: 0x195})
KB = 0xA60
def U(name, f, **kw):
    def s(e):
        ui(e); e.stub('S_Play2D'); e.stub('ClientUI_Command'); e.f(0x37AA98, 0.5); return f(e)
    return case(name, s, **kw)
def draw(e):
    f = e.alloc(0x40); e.wu(0x5523E8, f); e.f(f + 0x10, 1, 1)
    def ext(e, a): e.f(a[2], e.rs.choice([0.0, 20.0, 120.0, 900.0])) if a[2] >= SCR and a[2] < SCR_END else e.u.mem_write(a[2], struct.pack('<f', e.rs.choice([0.0, 20.0, 120.0, 900.0]))); e.u.mem_write(a[3], struct.pack('<f', 12.0)); e.log[-1][1][2:4] = []; e.log[-1][1].append(('v', e.rv(f + 0x10, 2)))
    e.stub('Font_GetTextExtent', 0, fn=ext); e.stub('UI_DrawFrame')
    e.stub('UI_DrawText', fn=lambda e, a: textarg(e, 0, a[0])); e.stub('Font_DrawText')
    def img(e, a): e.log[-1][1][2:4] = [('v', e.rv(a[1], 4)), ('v', e.rv(a[2], 2)), ('v', e.rv(a[3], 2))]
    e.stub('UI_DrawImage', fn=img)
def textarg(e, i, w):
    n = e.ru(w + 0x14); p = e.ru(w + 4) if e.ru(w + 0x18) >= 8 else w + 4; e.log[-1][1][i] = ('s', e.rd(p, 2 * n))
def style(e, a):
    l, t = e.r.uniform(0, 200), e.r.uniform(0, 200); e.f(a, l, t, l + e.r.uniform(50, 400), t + e.r.uniform(50, 300)); e.f(a + 0x10, *[e.r.random() for _ in range(8)]); e.f(a + 0x30, e.r.choice([1.0, 0.8, 1.3]))
def edit(e, text=None):
    b = e.alloc(0x78); style(e, b); t = rtext(e)[:15] if text is None else text; wstring(e, b + 0x34, t); wstring(e, b + 0x50, e.r.choice(['*', '#', 'x', '#x', ''])); e.b(b + 0x6C, B(e, .3)); e.wi(b + 0x70, e.r.randrange(len(t) + 1), e.r.randrange(40)); return b
def dialog(e, kb=None, eb=None, pl=0):
    d = e.alloc(0x398); e.wu(d + 0x388, eb if eb is not None else e.r.choice([0, edit(e)]), kb if kb is not None else keyboard(e), pl)
    e.wu(d + 0xC, e.cstr('select.wav'), e.cstr('hi.wav'), e.cstr('err.wav')); e.wu(d + 0x28, e.r.choice([0, e.cstr('accept')])); return d
def keys(e, k, wide_=True):
    """a sensible keyboard: wide keys on the left, single ones on the right"""
    for r in range(5):
        for c, w in ([(0, 4)] + [(i, 1) for i in range(4, 14)] if r < 3 else [(0, 4)] + [(i, 1) for i in range(4, 10)] + [(10, 4)] if r == 3 else [(0, 4), (4, 6), (10, 2), (12, 2)]):
            a = k + 0x3C + 20 * (14 * r + c)
            if e.r.random() < .06: continue
            e.wu(a, w); e.f(a + 4, e.r.choice([0, 0.5])); e.wu(a + 8, wide(e, e.r.choice(['a', 'Shift', '', 'Wide key 9'])), e.act); e.b(a + 0x10, B(e, .12), B(e, .12))
def keyboard(e):
    k = e.alloc(KB); style(e, k); e.wu(k + 0x34, 5, 14); e.act = e.fn('action', 'b', '', 't', B(e)); keys(e, k)
    for i in range(9): e.wu(k + 0xA14 + 4 * i, k + 0x3C + 20 * e.r.randrange(70))
    r, c = e.r.randrange(5), e.r.randrange(14)
    while not e.ru(k + 0x44 + 20 * (14 * r + c)) or e.rd(k + 0x4C + 20 * (14 * r + c), 1) != b'\0': r, c = e.r.randrange(5), e.r.randrange(14)
    e.wu(k + 0xA38, k + 0x3C + 20 * (14 * r + c)); e.b(k + 0xA3C, *[B(e) for _ in range(4)]); e.wi(k + 0xA40, c, r, c, r, e.r.choice([0, 480, 500, 501, 700])); e.b(k + 0xA54, *[B(e, .3) for _ in range(5)]); e.wu(k + 0xA5C, e.r.choice([0, edit(e), edit(e)])); return k
def K(e): return [keyboard(e)]
def junk(e, n): a = e.alloc(n); e.w(a, bytes(e.r.randrange(256) for _ in range(n))); return a
def stick(e):
    import math
    e.f(0x554200, 6.2831855); e.f(0x385424, e.r.choice([e.r.uniform(-7, 14), e.r.uniform(0, 6.3), .78539819, 2.3561945, 3.9269907, 5.4977875]), e.r.choice([0.1, 0.3, 0.9, 1.0]), 0.3); e.wi(0x5523C0, e.r.getrandbits(3)); e.b(0x552358, B(e, .8)); e.wi(0x552368, 16)
def _box(e): e.f(0x37AA98, 0.8); draw(e); return [dialog(e, 0, 0 if B(e, .05) else edit(e))]
def _reset(e):
    n = e.r.randrange(5); names = [e.r.choice(['NewPlayer%03d' % e.r.choice([0, 1, 2, 5, 998, 999]), 'NewPlayer%03d' % e.r.choice([0, 1, 999]), 'Bob', 'NewPlayerX', 'OldPlayer001']) for _ in range(n)]
    if B(e, .3): names = ['NewPlayer999'] + ['NewPlayer%03d' % i for i in range(e.r.randrange(4))]
    def lst(e, a):
        for i, x in enumerate(names): e.w(a[0] + 32 * i, (''.join(x)).encode('utf-16le')[:30] + b'\0\0')
    e.stub('Profile_ListNames', len(names), fn=lst); e.h(0x552398, *[ord(c) for c in e.r.choice(['Me', 'A long name', ''])], 0)
    e.stub_addr(0x22C31D, 'atexit', 'i', 'c', [('s', 'p')])
    def fmt(e, a):
        p = e.ru(e.u.reg_read(UC_X86_REG_ESP) + 12); n = e.ru(e.u.reg_read(UC_X86_REG_ESP) + 16); s = b''
        while e.rd(p + len(s), 2) != b'\0\0': s += e.rd(p + len(s), 2)
        e.u.mem_write(a[0], s + ('%03d' % n).encode('utf-16le') + b'\0\0'); e.log[-1][1].append(('i', n))
    e.stub_addr(0x22D313, 'swprintf', 'i', 'c', [('s', 'o'), ('s', 's')], 12, fn=fmt)
    if B(e): wstring(e, 0x5CFDC8, 'NewPlayer'); e.b(0x5CFDE4, 1)
    return [dialog(e, 0, 0 if B(e, .05) else edit(e))]
def _rkb(e): e.stub('GetLanguage_xb', e.r.choice([1, 2, 7])); return [dialog(e, 0 if B(e, .1) else junk(e, KB))]
def _dkb(e):
    draw(e); d = dialog(e, 0 if B(e, .02) else keyboard(e))
    for i in range(5):
        if B(e): b = e.alloc(0x18); e.wu(d + 0x314 + 4 * i, b)
        e.f(d + 0x328 + 16 * i, *[e.r.choice([2.0, 5.5, 3.0]) for _ in range(4)])
    return [d]
def _done(e): e.wu(0x5523D4, dialog(e, 0, 0)); return [0]
def _kin(e): stick(e); return [dialog(e, 0 if B(e, .03) else None)]
def _pl(e):
    stick(e); e.stub('UIProfileList_MoveUp'); e.stub('UIProfileList_MoveDown'); p = e.alloc(0x800); e.wi(p + 0x7F4, e.r.choice([0, 480, 484, 485, 700])); e.b(p + 0x7F8, B(e, .4), B(e, .4)); return [dialog(e, 0, 0, 0 if B(e, .03) else p)]
def _sel(e): import random; return [dialog(e, 0, 0), e.r.randrange(5), e.cstr(value(e, 'SelectBox0'))]
def _selx(e): a = _sel(e); e.wu(a[0] + 0x314 + 4 * a[1], e.r.choice([0, 0, 0x99])); return a
def _akb(e): return [dialog(e, e.r.choice([0, 0, 0, 0x99]), 0), e.cstr(boxes(e))]
def _aeb(e): return [dialog(e, 0, e.r.choice([0, 0, 0, 0x99])), e.cstr(boxes(e)), e.cstr(rtext(e))]
def _pcb(e): draw(e); d = dialog(e, 0, 0); e.wi(d + 0x2F0, B(e, .8)); e.wu(d + 0x2F4, e.r.choice([0, 0x99, 0x99])); e.wu(0x5523D4, e.r.choice([0, d, d, d])); return [B(e), B(e), 300.0, 40.0]
def _pc(e): e.wi(0x5523EC, e.r.randrange(6)); _pcb(e); return []
CASES = [U('UIEditBox_Construct', lambda e: [junk(e, 0x78)], n=5), U('UIEditBox_InsertChar', lambda e: [edit(e), 65]), U('UIEditBox_Backspace', lambda e: [edit(e)]), U('UIDialog_AddEditBox', _aeb, n=60), U('UIDialog_ResetEditBox', _reset), U('UIDialog_DrawEditBox', _box),
    U('UIKeyboard_Construct', lambda e: [junk(e, KB)], n=5)] + [U('UIKeyboard_' + n, K) for n in ('MoveUp', 'MoveDown', 'MoveLeft', 'MoveRight', 'Press', 'UpdateKeys', 'ToggleShift', 'ToggleCapsLock', 'ShowLetters', 'ShowSymbols', 'ShowAccents', 'TypeSpace', 'TypeKey', 'Backspace', 'CursorLeft', 'CursorRight')] + \
    [U('UIKeyboard_' + n, K, n=5) for n in ('SetLowerCase', 'SetUpperCase', 'SetSymbols', 'SetAccentsLowerCase', 'SetAccentsUpperCase')] + [U('UIKeyboard_Done', _done, n=20), U('UIDialog_AddSelectBox', _selx), U('UIDialog_AddKeyboard', _akb, n=60), U('UIDialog_ResetKeyboard', _rkb, n=40),
    U('UIDialog_DrawKeyboard', _dkb, n=60), U('UIDialog_KeyboardInput', _kin, n=600), U('UIDialog_ProfileListInput', _pl, n=300), U('UI_DrawPassCodeBox', _pcb, n=60), U('UI_DrawPassCode', _pc, n=30)]
