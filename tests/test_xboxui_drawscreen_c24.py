"""drawing the menus (src/ui/xboxui_drawscreen_c2.c)"""
from eng24lib import *
from test_xboxui_client_c21 import screen, link
from test_xboxui_frame_c24 import stack, piece
from test_xbox_util_c24 import clock
GL = {0x6A89E8: ('qglEnable', 'i'), 0x6A862C: ('qglDisable', 'i'), 0x6A86D8: ('qglBlendFunc', 'ii'), 0x6A8AA0: ('qglBindTexture', 'ii'), 0x6A8DE0: ('qglColor4f', 'ffff'), 0x6A8A84: ('qglColor3f', 'fff'), 0x6A88A0: ('qglPolygonMode', 'ii'), 0x6A8608: ('qglTexEnvf', 'iif'), 0x6A8C6C: ('qglBegin', 'i'), 0x6A8990: ('qglEnd', ''), 0x6A8B28: ('qglVertex2f', 'ff')}
def gl(e, w=640.):
    for a, (n, t) in GL.items(): e.wu(a, e.fn(n, args=t, conv='r'))
    e.f(0x385400, w, 480., 640., 480.); e.stub('Draw_TexturedQuad'); e.f(0x3853D0, 1., 1., 1., 1.)
    e.wu(0x5523E8, 0x77); e.wi(0x37A81C, e.r.choice([14, 18, 23])); e.f(0x37AA98, .8)
def txt(e, a): w = a[0]; n = e.ru(w + 0x14); p = e.ru(w + 4) if e.ru(w + 0x18) >= 8 else w + 4; e.log[-1][1][0] = ('s', e.rd(p, 2 * n))
def v2(e, *x): a = e.alloc(4 * len(x)); e.f(a, *x); return a
def _rect(e): gl(e, e.r.choice([640., 720.])); return [e.alloc(4) for _ in range(4)]
def _norm(e): e.f(0x554200, 6.2831855); return [v2(e, e.r.choice([0., 6.2831855, -6.2831855, e.r.uniform(-20, 20), e.r.uniform(-20, 20)]))]
def pie(e, n): e.f(0x554200, 6.2831855); e.f(0x385418, e.r.uniform(-3, 3), 6.2831855 / n); e.b(0x385410, B(e)); e.f(0x38542C, .3)
def _slice(e): gl(e); n = e.r.randrange(1, 9); pie(e, n); return [v2(e, 80., 90.), v2(e, 500., 300.), e.r.randrange(n), B(e)]
def dlg(e, **kw):
    gl(e); d = screen(e, 'Main', e.r.choice(['buymenu', 'buymenu', 'mainmenu', 'generic']), tab=0); e.wi(0x385420, e.r.randrange(-1, 4)); e.wi(d + 0xB8, 4)
    for i in range(4): p = piece(e); e.wu(d + 0xC4 + 4 * i, p); e.f(p + 0x10, *[e.r.uniform(0, 300) for _ in range(4)]); img(e, p + 0x20); img(e, p + 0x38); e.wu(p + 0x50, e.r.choice([0, box(e)])); n = e.r.randrange(4); e.wi(p + 0x54, n); [e.wu(p + 0x58 + 4 * k, text(e)) for k in range(n)]
    n = e.r.randrange(7); e.wi(d + 0xE4, n); [e.wu(d + 0xE8 + 4 * k, box(e)) for k in range(n)]; n = e.r.randrange(4); e.wi(d + 0x108, n); [e.wu(d + 0x10C + 4 * k, text(e)) for k in range(n)]
    n = e.r.randrange(4); e.wi(d + 0x1FC, n); [e.wu(d + 0x200 + 4 * k, text(e)) for k in range(n)]; n = e.r.randrange(3); e.wi(d + 0x2F0, n); e.wu(d + 0x2F4, img(e) if n and B(e, .8) else 0); e.f(0x380944, e.r.uniform(.5, 2)); e.b(0x5523F7, B(e), B(e)); e.stub('UI_DrawText', fn=txt); e.stub('UI_CanBuyAmmo', lambda a: e.rs.random() < .5); e.stub('UIPiece_IsGreyedOut', lambda a: e.rs.random() < .5); return d
def img(e, p=0): p = p or e.alloc(0x18); e.wi(p, e.r.choice([-1, 5, 6, 7])); e.f(p + 4, *[e.r.random() for _ in range(4)]); e.wu(p + 0x14, e.r.choice([0, e.cstr('img')])); return p
def box(e, p=0): p = p or e.alloc(0x14); e.wu(p, img(e)); e.f(p + 4, *[e.r.uniform(0, 600) for _ in range(4)]); return p
def text(e): p = e.alloc(0x44); e.f(p, *[e.r.uniform(0, 600) for _ in range(4)]); e.f(p + 0x10, *[e.r.random() for _ in range(4)]); wstring(e, p + 0x20, rtext(e)); e.wi(p + 0x3C, e.r.choice([2, 8, 10])); e.f(p + 0x40, .9); return p
def _pie(e): d = dlg(e); e.b(0x5523E0, B(e, .8)); e.stub('UI_DrawPieSlice', fn=lambda e, a: e.log[-1][1].append(('v', e.rv(a[0], 2) + e.rv(a[1], 2)))); return [d]
def _image(e): gl(e, e.r.choice([640., 720.])); return [img(e), v2(e, .1, .2, .3, .4), v2(e, 10., 20.), v2(e, 110., 220.)]
def _canbuy(e):
    i = e.alloc(28); e.wi(i + 4, e.r.choice([0x18697, 0x18699, 0x1869A, 0x1869B, 0x1869C, 0x18698, 4, 9, 25, 1, 28])); e.wi(i + 8, e.r.choice([100, 5000])); e.wi(i + 12, e.r.choice([1, 2, 3])); e.wi(i + 20, e.r.randrange(4)); e.wi(0x552C74, e.r.choice([99, 100, 9000, 9000])); e.wi(0x548740, e.r.choice([0, 1, 1, 2, 2])); e.wi(0x5636F4, e.r.choice([0, 99, 100])); e.wi(0x5636FC, e.r.randrange(3)); e.b(0x563F94, B(e), B(e)); e.stub('HUD_HasGun', B(e)); e.stub('HUD_HasAmmoInSlot', B(e)); return [i]
def _ammo(e): e.stub('HUD_GetWeaponInSlot', e.r.randrange(-1, 33)); e.stub('HUD_NeedsAmmo', e.r.choice([0, 1, 256])); e.wi(0x552C74, e.r.choice([0, 20, 25, 40, 49, 50, 60, 65, 80, 124, 125, 800])); return [e.r.choice([0, 1, 2, 1, 2, 3])]
def _grey(e): p = piece(e); e.b(p + 12, B(e, .1)); e.wu(p + 4, e.r.choice([0, e.cstr('buy ak47'), e.cstr('BUY   m4a1'), e.cstr('buy '), e.cstr('open x')])); e.stub('UI_FindBuyItem', e.r.choice([0, 0x99, 0x99])); e.stub('UI_CanBuy', B(e)); printf(e, 'UI_FatalError'); return [0 if B(e, .05) else p]
def _piece(e): d = dlg(e); k = e.r.randrange(4); e.wu(d + 0xC4, 0 if B(e, .2) else e.ru(d + 0xC4)); return [d, k, B(e)]
def _d(e): return [dlg(e)]
def _dp(e): return [dlg(e), e.r.randrange(-1, 4)]
def _bi(e):
    d = dlg(e); n = e.ri(d + 0xE4)
    if not n: e.wu(d + 0xE8, box(e)); n = 1
    return [d, e.r.randrange(n)]
def _text(e): gl(e); e.stub('UI_DrawText', fn=txt); return [text(e)]
def _isopen(e): stack(e); return [e.cstr(e.r.choice(e.names).swapcase())]
def tab(e, rows=None, inner=False):
    c = e.r.randrange(4); t = table(e, rows, cells=c); f = e.rv(t + 0x2C, 4); row(e, t + 0x3C, cells=e.r.choice([0, c, c])); e.wu(t + 0x3C + 0x18, 0, 0); vector(e, t + 0x6C, 4, e.r.choice([c, c, c, c + 1]), lambda e, p, k: e.f(p, e.r.choice([.2, .4, .9]))); vector(e, t + 0x7C, 4, e.r.randrange(4), lambda e, p, k: e.f(p, 4.5)); vector(e, t + 0x8C, 4, e.r.randrange(4), lambda e, p, k: e.wi(p, e.r.choice([1, 2, 8])))
    box(e, t + 0x130); box(e, t + 0x144); n = (e.ru(t + 0x64) - e.ru(t + 0x60)) >> 5 if e.ru(t + 0x60) else 0; r = e.ru(t + 0x60)
    for k in range(n): e.wu(r + 32 * k + 0x18, 0 if inner or B(e, .7) else tab(e, e.r.randrange(4), True), e.r.choice([0, 0, box(e)]))
    for a in [t + 0x3C] + [r + 32 * k for k in range(n)]:
        cs = e.ru(a + 12); m = (e.ru(a + 16) - cs) // 0x78 if cs else 0
        for k in range(m):
            q = cs + 0x78 * k
            if e.ru(q + 12) == e.ru(q + 16): cell(e, q, k, choices=2)     # every cell that is drawn has a label
    return t
def tabs(e): libc(e); gl(e); e.stub('UI_DrawText', fn=txt); e.stub('UI_LoadTexture', 9); e.wi(0x5D3520, 1)
def _cell(e):
    tabs(e); t = tab(e, 1); q = cell(e, e.alloc(0x78), e.r.randrange(4), choices=e.r.randrange(1, 4)); e.wi(q, e.r.choice([-1, 0, 0, 1, 7])) ; e.wu(t + 0xA0, *[e.r.getrandbits(30) for _ in range(32)])
    n = (e.ru(q + 16) - e.ru(q + 12)) // 28
    if e.ri(q) == n: e.wi(q, 0)      # the entry after the last one is garbage in the original
    if e.r.random() < .5: e.f(q + 0x60, -1.0)
    return [t, q, row(e, e.alloc(32), cells=0), v2(e, 10., 20., 200., 40.), B(e)]
def _row(e): ui(e); tabs(e); e.wi(0x5D3520, B(e, .8)); t = tab(e, 1); d = screen(e, 'x'); r = e.ru(t + 0x60) if B(e) else t + 0x3C; return [d, t, r, e.r.uniform(0, 300), e.r.uniform(0, 300), B(e)]
def _table(e): tabs(e); return [screen(e, 'x'), tab(e), B(e)]
def _tables(e):
    tabs(e); d = screen(e, 'x', tab=0); [e.wu(d + o, e.r.choice([0, tab(e), tab(e)])) for o in (0x380, 0x384)]; t = e.ru(d + 0x380)
    def mv(e, a):
        if t: n = (e.ru(t + 0x64) - e.ru(t + 0x60)) // 32 if e.ru(t + 0x60) else 0; e.wi(t + 0x9C, max(0, min(n - 1, e.ri(t + 0x9C) + c2(a[0]))))
    e.stub('UITable_MoveSelection', 1, fn=mv); return [0 if B(e, .05) else d]
def c2(x): return x - (1 << 32) if x >> 31 else x
def _frame(e): gl(e); return [v2(e, .1, .2, .3, .4), 1., 2., 3., 4.]
DRAW = ('UI_DrawPassCode', 'UIDialog_DrawEditBox', 'UIDialog_DrawKeyboard', 'UIDialog_DrawProfileList', 'UIDialog_DrawStatusBox', 'UIDialog_Draw', 'UIDialog_DrawTables')
def _active(e): l = stack(e); gl(e); [e.stub(n) for n in DRAW]; e.wi(0x5523EC, e.r.randrange(7)); [e.wu(d + 0x2F0, B(e, .8), B(e, .8) * 5) for d in l[:1]]; return []
def m(e):
    for n, f in (('atan2', math.atan2),): e.stub_addr(e.mc.sym.get(n), n, 'f', 'c', [('s', 'd'), ('s', 'd')], lambda a: f(*a)) if 0 else None
def _stick(e):
    l = stack(e, lo=1 if B(e, .9) else 0); n = e.r.choice([0, 1, 2, 4, 5, 8]); e.f(0x554200, 6.2831855); e.stub('UI_HighlightPiece'); e.stub('UIDialog_KeyboardInput'); e.stub('UIDialog_ProfileListInput'); e.f(0x38542C, .3); e.b(0x552358, B(e)); e.wi(0x552368, 16)
    if l: e.wi(l[0] + 0xB8, n); e.f(l[0] + 0xB4, e.r.choice([0., 1.5707964, .5])); e.wu(0x5523DC, e.r.choice([l[0], l[0], 0])); e.wu(l[0] + 0x380, e.r.choice([0, 5, 5]))
    a = e.r.uniform(-3.1, 3.1); r = e.r.choice([0., .1, .29, .31, 1.]); e.f(0x552DD0, r * math.cos(a), r * math.sin(a)); e.wi(0x5BD99C, e.r.choice([0, 484, 485, 500, 501, 600])); e.wi(0x385420, 0 if n == 1 else e.r.randrange(-1, 4)); e.wi(0x5523C0, e.r.choice([0, 1, 0x1000, 2])); e.b(0x385410, 0, 0); return []
def _select(e): l = stack(e, lo=1); e.stub('UI_CommandOfNoPiece'); e.stub('UI_CommandOfPiece'); e.b(0x37ABA0, B(e, .9)); e.wi(0x5523C0, e.r.choice([0, 1, 0x1000, 0x1001, 2])); e.wi(0x385420, e.r.choice([-1, 2])); e.b(0x385410, B(e), B(e)); e.wu(l[0] + 0x60, B(e) * 5); return []
def _run(e):
    l = stack(e); clock(e); [e.stub(n) for n in ('UI_UpdateClock', 'UI_OpenBuyMenu', 'ShowFinalScoreBoard', 'UI_RunDelayedCommand', 'UI_CheckSelect', 'UI_MoveStick', 'UI_DrawActiveScreen', 'Cmd_ExecuteString')]; e.stub('CStopwatch_GetSeconds', e.r.choice([1., 4.4, 4.6])); e.b(0x552358, B(e)); e.wi(0x552368, 16); e.wi(0x37CA8C, e.r.choice([0, 5, 16, 17, 900]))
    e.b(0x55234C, B(e)); e.b(0x552346, B(e)); e.b(0x552408, *(b'open x\0' if B(e) else b'\0')); e.b(0x5523F9, B(e)); e.wi(0x7812E0, e.r.choice([4, 5, 5])); e.f(0x37A91C, .25); e.wi(0x552C74, 500); e.wi(0x552350, e.r.choice([400, 500, 501])); e.b(0x552345, B(e)); e.wi(0x5EF7C4, B(e)); e.wi(0x5BD998, e.r.randrange(4)); [e.wu(d + o, e.r.choice([0, e.cstr('!sim%d' % o)])) for d in l[:1] for o in (0x20, 0x24)]; return []
CASES = [case('UI_GetPieRect', _rect), case('UI_NormalizeAngle', _norm), case('UI_DrawPieSlice', _slice, n=100, atol=1e-4, note='the centre is added to small products: the last bit of the sum'), case('UIDialog_DrawPie', _pie), case('UI_DrawImage', _image), case('UI_CanBuy', _canbuy, n=600), case('UI_CanBuyAmmo', _ammo, n=600), case('UIPiece_IsGreyedOut', _grey),
    case('UIDialog_DrawPiece', _piece), case('UIDialog_DrawPieces', _d), case('UIText_Draw', _text), case('UIDialog_DrawHighlightTexts', _dp), case('UIDialog_DrawAimRate', _d), case('UIDialog_DrawBackgroundImage', _bi), case('UIDialog_DrawBackgroundImageGrey', _bi),
    case('UIDialog_DrawBackgroundImages', _d), case('UIDialog_DrawBackgroundTexts', _d), case('UI_IsDialogOpen', _isopen), case('UIDialog_Draw', _d), case('UITable_DrawCell', _cell, n=300), case('UITable_DrawRow', _row, n=300), case('UITable_Draw', _table, n=300), case('UIDialog_DrawTables', _tables),
    case('UI_DrawFrame', _frame), case('UI_DrawActiveScreen', _active), case('UI_MoveStick', _stick, n=500), case('UI_CheckSelect', _select), case('UI_RunFrame', _run, n=300)]
