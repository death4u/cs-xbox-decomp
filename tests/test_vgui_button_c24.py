"""vgui::Button, borders, BorderLayout (src/ui/vgui_button_c2.c)"""
from vgui21lib import *
import vgui21lib, c2lib
SLOTS.update(Button=152, CommandButton=154, CImageLabel=141, LineBorder=27, ButtonGroup=2, ButtonController=2, LayoutInfo=1, ActionSignal=1)
def btn(e, cls='Button', size=0x150):
    p = panel(e, cls, size=size); h = lambda c, q=.75: new(e, c) if B(e, q) else 0
    e.b(p + 0xD4, B(e), B(e), B(e)); dar(e, p + 0xD8, many(e, 'ActionSignal')); e.wi(p + 0xE4, e.r.getrandbits(12)); e.wu(p + 0xE8, h('ButtonGroup'), h('ButtonController')); return p
def ctl(e): return e.alloc(12)
def _inp(e): b = btn(e); a = e.alloc(8); e.wu(a, 0x3659C4, b); return [a, e.r.randrange(3), 0]
def mem(e): world(e); libc(e); a = e.alloc(0x100); rnd(e, a, 60); return a
def _con(e): return [mem(e), e.cstr(e.r.choice(['', 'ok', 'a longer text'])), 5, 6, 70, 80]
def _init(e): b = btn(e); libc(e); e.on['x'] = 1; return [b] if B(e, .9) else (e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], 0), [b])[1]
def _prop(e): b = btn(e); libc(e); return [b]
def cast(e): e.stub('RTDynamicCast', lambda a: a[0])
def _bl(e):
    p = panel(e, kids=7); cast(e); ks = [e.ru(e.ru(p + 0x34) + 4 * i) for i in range(e.ri(p + 0x2C))]; st = e.alloc(8); e.wi(st, 0, e.r.randrange(9)); inf = []
    for i, k in enumerate(ks): o = e.alloc(8); e.wi(o, 0, e.r.choice([0, 1, 2, 3, 4, 1, 2, 3, 4, 7])); inf.append(o if B(e, .85) else 0)
    e.on['ret:getChild'] = lambda a: ks[a[1]]; V = vt(e, 'Panel'); e.virtual(p, 'Panel', 'getChildCount', len(ks))
    e.on['ret:getLayoutInfo'] = lambda a: inf[ks.index(a[0])]; return [st, p]
def lb(e): world(e); a = new(e, 'LineBorder', 0x44); rnd(e, a + 4, 4); rnd(e, a + 0x24, 4, 0, 9); e.wu(a + 0x14, new(e, 'Panel', 0x100)); e.wu(a + 0x38, vt(e, 'Color'), e.r.getrandbits(32), 2); return a
col = lambda e: [0x344C2C, e.r.getrandbits(32), e.r.randrange(9)]
B_ = 'Button_'; D = 'DefaultButtonController_'
CASES = [case(D + 'addSignals', lambda e: [ctl(e) if B(e, .8) else 0, btn(e)], n=10), case(D + 'removeSignals', lambda e: [ctl(e) if B(e, .8) else 0, btn(e)], n=10), case(D + 'mousePressed', _inp, n=40), case(D + 'mouseReleased', _inp, n=40),
    case(B_ + 'init', _init, n=20), case(B_ + 'Construct', _con, n=10), case(B_ + 'createPropertyPanel', _prop, n=5),
    *auto('setButtonBorderEnabled setSelected setSelectedDirect setArmed isArmed doClick isSelected fireActionSignal', btn, B_, n=30), case(B_ + 'paintBackground', lambda e: [btn(e)], n=100), *auto('setMouseClickEnabled isMouseClickEnabled', btn, B_, n=30, code=lambda e: e.r.randrange(4)),
    *auto('setButtonGroup', btn, B_, n=20, buttonGroup=lambda e: new(e, 'ButtonGroup') if B(e, .8) else 0), *auto('addActionSignal', lambda e: (libc(e), btn(e))[1], B_, n=30, s=lambda e: new(e, 'ActionSignal') if B(e, .8) else 0), *auto('setButtonController', btn, B_, n=20, buttonController=lambda e: new(e, 'ButtonController')),
    case('BorderLayout_createLayoutInfo', lambda e: (libc(e), [0, 3])[1], n=3), case('BorderLayout_performLayout', _bl, n=200), case('LineBorder_Construct', lambda e: [mem(e)] + col(e), n=10), case('LineBorder_init', lambda e: [lb(e), 3] + col(e), n=10), case('LineBorder_paint', lambda e: [lb(e), new(e, 'Panel')], n=30),
    *auto('setInset getInset drawFilledRect', lb, 'Border_', n=20)]
