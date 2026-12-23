"""std::wstring methods of the menus (src/ui/wstring_c2.c)"""
from xui21lib import *
def W(e, s=None): return wstring(e, e.alloc(28), rtext(e) if s is None else s)
def at(e, w, n):
    b = e.ru(w + 4) if e.ru(w + 0x18) >= 8 else w + 4; return b + 2 * e.r.randrange(n + 1)
def H(name, f, **kw):
    def s(e): heap(e); return f(e)
    return case(name, s, **kw)
def _assign(e): return [W(e), wide(e, rtext(e))]
def _ins(e): w = W(e); return [w, e.alloc(4), 0 if B(e, .1) else at(e, w, e.ru(w + 0x14)), e.r.choice([65, 0x1234])]
def _era(e): w = W(e, 'x' + rtext(e)); return [w, e.alloc(4), 0 if B(e, .1) else at(e, w, e.ru(w + 0x14) - 1)]
def _insn(e): w = W(e); return [w, e.r.randrange(e.ru(w + 0x14) + 1), e.r.choice([0, 1, 1, 2, 3, 9]), 0x41]
def _app(e): w = W(e); f = w if B(e, .1) else W(e); return [w, f, e.r.randrange(e.ru(f + 0x14) + 1), e.r.choice([0, 1, 5, 0xFFFFFFFF, 0xFFFFFFFF])]
def _cat(e): return [e.alloc(28), W(e), W(e)]
def _catt(e): return [e.alloc(28), wide(e, rtext(e)), W(e)]
def _rng(e): w = W(e, '') if B(e, .7) else W(e); t = rtext(e); a = wide(e, t); return [w, a, a + 2 * len(t), 0]
CASES = [H('WString_AssignText', _assign), H('WString_InsertAt', _ins), H('WString_EraseAt', _era), H('WString_InsertChars', _insn), H('WString_AppendSub', _app), H('WString_Concat', _cat), H('WString_ConcatText', _catt), H('WString_ConstructRange', _rng)]
