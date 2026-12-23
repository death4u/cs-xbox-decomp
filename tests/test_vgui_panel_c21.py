"""vgui::Panel (src/ui/vgui_panel_c2.c)"""
from vgui21lib import *
sizes({0x10B0C0: 0x4B, 0x10B8F0: 0x80})
def _init(e): return [new(e, 'Panel'), 1, 2, 3, 4]
def _cons(e): libc(e); e.stub('Panel_init'); return [e.alloc(0x100), 1, 2, 3, 4]
def child(e, p):
    libc(e); k = [e.ru(e.ru(p + 0x34) + 4 * i) for i in range(e.ru(p + 0x2C))]; return e.r.choice(k) if k and B(e) else panel(e, kids=0)
def _add(e, extra=()): p = panel(e, kids=5); return [p, child(e, p)] + [x(e) for x in extra]
def _dar(o, name):
    def f(e):
        libc(e); p = panel(e, kids=1); n = e.r.randrange(0, 9); l = [e.alloc(4) for _ in range(n)]; d = e.alloc(32); e.wu(d, *l); e.wu(p + o, n, 8, d); return [p, e.r.choice(l) if l and B(e) else e.alloc(4)]
    return case(name, f, n=100)
def _get(e): p = panel(e, kids=4); return [p, e.r.randrange(-1, 6)]
def _within(e): p = panel(e); e.on['ret:isWithinTraverse'] = lambda a: a[0] if e.rs.random() < .4 else 0; return [p, 3, 4]
def _up(e): p = panel(e); q = panel(e); par = [q, 0]; e.on['ret:getParent'] = lambda a: par.pop(0); return [p]
def _focus(e): p = panel(e); w = B(e); e.on['ret:getFocus'] = lambda a: p if w else 0; return [p]
def _paint(e): p = panel(e); w = B(e); e.on['ret:getPanel'] = lambda a: p if w else 0; e.r.random() < .1 and e.wi(p + 0x60, 0, 0); return [p, B(e)]
def _all(e): p = panel(e); q = panel(e); e.on['ret:getPanel'] = lambda a: q; return [p]
def _curs(e): p = panel(e); e.on['ret:getCursor'] = lambda a: B(e) and e.on['cursor']; w = B(e, .7); z = e.r.randrange(3); e.mc.act[e.ru(vt(e, 'Cursor') + 12)] = e._mk('v:getDefaultCursor', 'i', [('ecx', 'p')], 'r', None, z); c = w and e.on['cursor']; e.on['ret:getCursor'] = lambda a: c; return [p]
def _typed(e): p = panel(e); return [p, e.r.choice([66, 66, 5])]
def _keep(e): p = panel(e); e.wu(p + 0x98, e.on['bg'] or new(e, 'BuildGroup')); return [p, e.alloc(8), 0] if False else p
P = 'Panel_'
CASES = [case(P + 'init', _init, n=5), case(P + 'Construct', _cons, n=5), case(P + 'addChild', _add), case(P + 'setParent', lambda e: [panel(e, kids=0), panel(e, kids=5) if B(e, .8) else 0] if not libc(e) else 0), case(P + 'insertChildAt', lambda e: _add(e, [lambda e: e.r.randrange(-1, 7)])), case(P + 'removeChild', _add),
    _dar(0x40, P + 'addInputSignal'), _dar(0x40, P + 'removeInputSignal'), _dar(0x4C, P + 'addRepaintSignal'), _dar(0x4C, P + 'removeRepaintSignal'), _dar(0x80, P + 'addFocusChangeSignal'), case(P + 'getChild', _get), case(P + 'isWithinTraverse', _within), case(P + 'isVisibleUp', _up), case(P + 'hasFocus', _focus), case(P + 'paintTraverse_Repaint', _paint, n=400), case(P + 'repaintAll', _all, n=5), case(P + 'isCursorNone', _curs), case(P + 'internalKeyTyped', _typed)] + \
    auto('setPos getPos setSize getSize setBounds getBounds getTall getParent setVisible isVisible repaint getAbsExtents getClipRect wasMousePressed wasMouseDoublePressed isMouseDown wasMouseReleased wasKeyPressed isKeyDown wasKeyTyped wasKeyReleased isWithin localToScreen screenToLocal setCursor setCursor_Scheme getCursor setMinimumSize getMinimumSize requestFocus getChildCount setLayout invalidateLayout internalPerformLayout requestFocusPrev requestFocusNext isAutoFocusNavEnabled setAutoFocusNavEnabled setBorder setPaintBorderEnabled setPaintBackgroundEnabled setPaintEnabled getInset getPaintSize setPreferredSize getPreferredSize getSurfaceBase isEnabled setEnabled isBuildGroupEnabled removeAllChildren repaintParent getPersistanceText applyPersistanceText setFgColor_Scheme setBgColor_Scheme setFgColor_RGBA setBgColor_RGBA getFgColor_RGBA getBgColor_RGBA setBgColor_Color setFgColor_Color getBgColor_Color getFgColor_Color setAsMouseCapture setAsMouseArena getApp getVirtualSize setLayoutInfo getLayoutInfo solveTraverse paintTraverse solve paintBackground paintBuildOverlay drawSetColor_RGBA drawFilledRect drawOutlinedRect drawSetTextFont_Font drawSetTextColor_RGBA drawSetTextPos drawPrintText drawPrintText_At drawPrintChar drawPrintChar_At drawSetTexture drawTexturedRect internalCursorEntered internalCursorExited internalMousePressed internalMouseDoublePressed internalMouseReleased internalMouseWheeled internalKeyPressed internalKeyReleased internalKeyFocusTicked internalFocusChanged internalSetCursor setSurfaceBaseTraverse', panel, P) + \
    auto('internalCursorMoved', panel, P, n=200) + auto('drawSetColor_Scheme drawSetTextColor_Scheme', panel, P, sc=lambda e: e.r.randrange(9)) + auto('drawSetTextFont_Scheme', panel, P, sf=lambda e: e.r.randrange(5)) + auto('setFocusNavGroup', panel, P, focusNavGroup=lambda e: B(e, .7) and new(e, 'FocusNavGroup')) + auto('setBuildGroup', panel, P, buildGroup=lambda e: new(e, 'BuildGroup')) + auto('drawSetTextureRGBA', lambda e: (lambda p: (B(e) or e.wu(p + 0x3C, 0), p)[1])(panel(e)), P)
