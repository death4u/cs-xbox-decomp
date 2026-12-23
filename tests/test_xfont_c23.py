"""the fonts by number"""
from test_xbfont_c23 import *
from mesh23lib import Tree, pick
import mesh23lib
MAP = 0x553920
def fkeys(e): return sorted(e.r.sample(range(-20, 20), e.r.choice([0, 1, 2, 3, 4, 5, 6, 7, 11, 15])))
def tree(e, a=None, k=None): return Tree(e, fkeys(e) if k is None else k, 0x18, 0x15, a, lambda e, p: e.wi(p, e.r.randrange(1, 9999)))
def _hint(e):
    mesh23lib.libc(e); k = fkeys(e); t = tree(e, k=k); v = e.alloc(8); x = pick(e, k, -21, 21); e.wi(v, x, 55); c = [t.head] + [t.nodes[y] for y in [y for y in k if y >= x][:1] + [y for y in k if y < x][-1:]]
    return [t.a, e.alloc(4), e.r.choice(c) if flip(e, .75) or not k else t.nodes[e.r.choice(k)], v]
def key(e, k): v = e.alloc(8); e.wi(v, pick(e, k, -21, 21), 66); return v
def _idx(e): mesh23lib.libc(e); k = fkeys(e); return [tree(e, k=k).a, key(e, k)]
def _ins(e): mesh23lib.libc(e); k = fkeys(e); return [tree(e, k=k).a, e.alloc(8), key(e, k)]
def _range(e):
    mesh23lib.libc(e); k = fkeys(e); t = tree(e, k=k); i = e.r.randint(0, len(k)); j = e.r.randint(i, len(k)); i, j = (0, len(k)) if flip(e, .3) else (i, j); n = [t.nodes[x] for x in k] + [t.head]; return [t.a, e.alloc(4), n[i], n[j]]
def _sub(e): mesh23lib.libc(e); t = tree(e); return [t.a, e.ru(t.head + 4)]
def _con(e): mesh23lib.libc(e); return [e.alloc(12)]
def _des(e): mesh23lib.libc(e); return [tree(e).a]
def fonts(e, loaded=None):
    """two or more fonts in the map; LoadFonts is only called"""
    t = tree(e, MAP, [0, 1, 2, 7]); [e.wi(n + 16, font(e)) for n in t.nodes.values()]; e.b(0x552049, flip(e, .8)); e.stub('LoadFonts')
def _width(e): dev(e); fonts(e); return [e.r.choice([0, 1, 2, 7]), wstr(e)]
def _scale(e): fonts(e); return [e.r.choice([0, 1, 2, 7]), e.r.uniform(.5, 2)]
def _draw2(e):
    libc(e); dev(e); fonts(e); t = e.alloc(0x20); p = e.alloc(0x20); e.wi(t, e.r.choice([0x50000, 0x50001, 0x10000, 0x40001]), 0, 0, 0, 0, p if flip(e) else 0); e.wi(DEV + 0xF88, t if flip(e, .8) else 0); e.wi(DEV + 0x798, e.r.choice([-1, 5])); e.wi(DEV + 0x784, e.r.choice([-1, 6])); e.stub('D3DResource_Release'); e.stub('Font_DrawText')
    return [wstr(e), e.r.choice([0, 1, 2, 3, 8]), e.r.uniform(0, 600), e.r.uniform(0, 400), 0x112, 0x21, 0x31, 0x1FF, e.r.randrange(700), e.r.choice([1, 2])]
def lang(e, name):
    def f(e, a): s = name + b'\0'; e.u.mem_write(a[0] + 4, s.ljust(16, b'\0')) if len(s) <= 16 else (e.u.mem_write(e.on['ln'], s), e.u.mem_write(a[0] + 4, struct.pack('<I', e.on['ln']))); e.u.mem_write(a[0] + 20, struct.pack('<2I', len(name), 15 if len(s) <= 16 else 31))
    e.on['ln'] = e.alloc(64); e.stub('UI_GetLanguageName', lambda a: a[0], f)
def _load(e): mesh23lib.libc(e); lang(e, e.r.choice([b'English', b'Korean', b'Koreanisch', b'A language with a long name'])); tree(e, MAP); e.stub('UIFont_ConstructNamed', lambda a: a[0]); e.stub('CXBFont_Create'); return []
CASES = [case('FontMap_Construct', _con, n=3), case('FontMap_Destruct', _des, n=40), case('FontMap_Index', _idx), case('FontMap_InsertHint', _hint, n=400), case('FontMap_Insert', _ins), case('FontMap_EraseRange', _range), case('FontMap_EraseSubtree', _sub, n=60),
    case('LoadFonts', _load, n=60), case('XFont_TextWidth', _width, n=100), case('XFont_TextHeight', _width, n=100), case('XFont_SetScale', _scale, n=40), case('XFont_DrawText', _draw2)]
