"""texts by key: std::map<string, wchar_t *>, std::map<int, string>, the language files, std::wstring"""
from eng23lib import *
import mesh23lib
TEXTS, LANGS = 0x55385C, 0x553850
def mstr(e, a, s):
    s = s.encode('latin1') if isinstance(s, str) else s; n = len(s); r = 15
    if n > 15 or flip(e, .1): r = (n | 15) + 16 * (e.r.randrange(2) or n < 16); p = e.alloc(r + 1); e.w(p, s + b'\0'); e.wu(a + 4, p)
    else: e.w(a + 4, s + b'\0')
    e.wu(a + 20, n, r); return a
def wstr(e, a, s):
    n = len(s); r = 7
    if n > 7 or flip(e, .1): r = (n | 7) + 8 * (e.r.randrange(3) or n < 8); p = e.alloc(2 * r + 2); e.wu(a + 4, p)
    else: p = a + 4
    e.h(p, *[ord(c) for c in s], 0); e.wu(a + 20, n, r); return a
def newm(e, s): return mstr(e, e.alloc(0x1C), s)
def neww(e, s): return wstr(e, e.alloc(0x1C), s)
def widetext(e, s): a = e.alloc(2 * len(s) + 2); e.h(a, *[ord(c) for c in s], 0); return a
KEYS = sorted(['', 'A', 'AB', 'Cancel', 'Continue the game', 'Continue the game now', 'Friends', 'Okay', 'Quit', 'Quit to the dashboard?', 'Z', 'a', 'b', 'cancel', '#Cstrike_TitlesTXT_Yes', '\xe9t\xe9', 'x' * 40])
class Map:
    """a red-black tree of nodes with 0x30 bytes; fill writes key and value of node n"""
    def __init__(s, e, a, keys, fill, colors=True):
        s.e, s.a, s.keys = e, a, keys; s.head = h = e.alloc(0x30); e.b(h + 0x2C, 1, 1); s.nodes = {}; depth = {}
        def b(lo, hi, par, d):
            if lo >= hi: return h
            m = (lo + hi) // 2 if flip(e) else (lo + hi - 1) // 2; n = e.alloc(0x30); s.nodes[keys[m]] = n; depth[n] = d; l = b(lo, m, n, d + 1); r = b(m + 1, hi, n, d + 1); e.wu(n, l, par, r); fill(e, n, keys[m]); return n
        root = b(0, len(keys), h, 0); mx = max(depth.values(), default=0)
        for n, d in depth.items(): e.b(n + 0x2C, 0 if d == mx and d else 1, 0)
        e.wu(h, s.nodes[keys[0]] if keys else h, root, s.nodes[keys[-1]] if keys else h); e.wu(a + 4, h, len(keys))
    def range(s, i, j): L = [s.nodes[k] for k in s.keys] + [s.head]; return L[i], L[j]
def subset(e, L, sizes=(0, 1, 2, 3, 4, 5, 6, 7, 11, 15)): return sorted(e.r.sample(L, e.r.choice(sizes)))
def ltext(e, n, k): mstr(e, n + 12, k); e.wu(n + 40, widetext(e, k[:5] + '!') if flip(e, .95) else 0)
def lname(e, n, k): e.wu(n + 12, k); mstr(e, n + 16, e.r.choice(['English', 'French', 'a language with a long name']))
def lang(e, a=None, keys=None): return Map(e, a or e.alloc(12), subset(e, KEYS) if keys is None else keys, ltext)
def names(e, a=None): return Map(e, a or e.alloc(12), subset(e, range(1, 40)), lname)
def _find(e): m = lang(e); return [m.a, e.alloc(4), newm(e, e.r.choice(KEYS))]
def _lower(e): m = lang(e); return [m.a, newm(e, e.r.choice(KEYS))]
def _at(e): mesh23lib.libc(e); return _lower(e)
def pair(e): v = e.alloc(0x20); mstr(e, v, e.r.choice(KEYS)); e.wu(v + 0x1C, 77); return v
def _ins(e): mesh23lib.libc(e); m = lang(e); return [m.a, e.alloc(8), pair(e)]
def _hint(e):
    mesh23lib.libc(e); m = lang(e); v = pair(e); k = e.cs(e.ru(v + 4) if e.ru(v + 24) > 15 else v + 4).decode('latin1'); w = m.head
    c = [m.nodes[x] for x in [x for x in m.keys if x >= k][:1] + [x for x in m.keys if x < k][-1:]] + [m.head] + ([m.nodes[m.keys[0]]] if m.keys else [])
    return [m.a, e.alloc(4), e.r.choice(c), v]
def _sub(mk): return lambda e: (mesh23lib.libc(e), (lambda m: [m.a, e.ru(m.head + 4)])(mk(e)))[1]
def _range(mk):
    def f(e): mesh23lib.libc(e); m = mk(e); n = len(m.keys); i = e.r.randint(0, n); j = e.r.randint(i, n); i, j = (0, n) if flip(e, .3) else (i, j); return [m.a, e.alloc(4), *m.range(i, j)]
    return f
def _dtor(mk): return lambda e: (mesh23lib.libc(e), [mk(e).a])[1]
def redblack(e):
    """random insertions and removals give all kinds of trees: made with the erase function's own neighbours"""
def _erase(e):
    mesh23lib.libc(e); k = e.r.choice([1, 2, 3, 4, 7, 7, 10, 15, 20]); m = Map(e, e.alloc(12), sorted(e.r.sample(range(1, 60), k)), lname)
    # other valid colourings: a full tree may be all black; a red level in the middle
    depth = {}
    def d(n, x): depth[n] = x; [d(c, x + 1) for c in (e.ru(n), e.ru(n + 8)) if c != m.head]
    d(e.ru(m.head + 4), 0); mx = max(depth.values()); full = k == (1 << mx + 1) - 1
    if full:
        red = e.r.choice([set(), {mx}, {mx - 1}, {1}]) - {0}
        for n, x in depth.items(): e.b(n + 0x2C, 0 if x in red else 1)
        if mx >= 2 and not red and flip(e):      # one child of the root red with black children, its sibling lighter: move colours
            pass
    return [m.a, e.alloc(4), e.r.choice(list(m.nodes.values()))]
def _node(e): mesh23lib.libc(e); m = Map(e, e.alloc(12), [1, 2, 3], lname); return [e.r.choice(list(m.nodes.values()))]
def _min(e): m = Map(e, e.alloc(12), subset(e, range(1, 40), (1, 3, 7, 11)), lname); return [e.ru(m.head + 4)]
def _rot(e): m = Map(e, e.alloc(12), subset(e, range(1, 40), (3, 4, 7, 11)), lname); return [e.r.choice([n for n in m.nodes.values() if e.ru(n + 8) != m.head]), m.a]
# texts
def statics(e): e.wu(0x37A1EC, e.cstr('\r\n~\r\n')); e.wu(0x37A1F0, widetext(e, '\r\n~\r\n'))
def _ltext(e): mesh23lib.libc(e); statics(e); lang(e, TEXTS); return [e.cstr(e.r.choice(KEYS + ['new', 'new\r\n~\r\nnext', 'an unknown and long text', '\xe9']))]
def _lwide(e): mesh23lib.libc(e); statics(e); lang(e, TEXTS); a = neww(e, e.r.choice(KEYS + ['new', 'new\r\n~\r\nnext', 'an unknown and long text'])); return [e.ru(a + 4 * i) for i in range(7)]
def _clear(e): mesh23lib.libc(e); lang(e, TEXTS); return []
def files(e, asc, uni):
    fs = {}; pos = {}
    def opn(a): n = e.cs(a[1]); k = 0x100 if b'tex' not in n else 0x200; pos[k] = 0; return k if fs.get(k, 0) is not None else 0
    fs[0x100], fs[0x200] = asc, uni
    def read(e, a): d = fs[a[3]]; p = pos[a[3]]; e.u.mem_write(a[1], d[p:p + a[2]]); pos[a[3]] = p + a[2]
    short = e.r.choice([0, 0, 0, 0, 0, 1]); filesystem(e, Open=(opn, None), Size=(lambda a: len(fs[a[1]]), None), Seek=(0, lambda e, a: pos.__setitem__(a[1], a[2])), Read=(lambda a: a[2] - (short and a[2] > 2), read))
SEP = '\r\n~\r\n'
def content(e): n = e.r.randrange(0, 6); k = [e.r.choice(KEYS + ['new', 'another new text of some length']) for _ in range(n)]; t = [x[::-1] if flip(e, .9) else '' for x in k]; t = t[:-1] if flip(e, .15) else t; return SEP.join(k).encode('latin1'), SEP.join(t).encode('utf-16le')
def damage(e, d, bom): d = bom + d; return e.r.choice([d] * 9 + [None, b'', b'\xff\xfe' if not bom else d[2:] or b'xx', d + b'x' if bom else d])
def _load(e):
    mesh23lib.libc(e); statics(e); lang(e, TEXTS); Map(e, LANGS, [1, 2, 3, 4], lname); e.stub('GetLanguage_xb', e.r.choice([1, 2, 4])); a, u = content(e); files(e, damage(e, a or b'k', b''), damage(e, u, b'\xff\xfe'))
    for p, s in ((0x384DDC, 'keys.txt'), (0x384DF8, e.r.choice(['tex_', 'texts of the menus '])), (0x384E14, '.txt')): mstr(e, p, s)
    p = newm(e, e.r.choice(['D:\\cstrike\\', 'D:\\a longer directory\\'])); return [e.ru(p + 4 * i) for i in range(7)]
def _runi(e): mesh23lib.libc(e); a, u = content(e); files(e, None, damage(e, u, b'\xff\xfe')); return [e.alloc(4), e.cstr('tex')]
def _rasc(e): mesh23lib.libc(e); a, u = content(e); files(e, damage(e, a, b''), None); return [e.alloc(4), e.cstr('keys')]
def _widen(e): mesh23lib.libc(e); return [e.cstr(e.r.choice(KEYS))]
def _ui(e): mesh23lib.libc(e); wstr(e, 0x384DA4, e.r.choice(['', 'abc', 'some older text'])); return [e.cstr(e.r.choice(KEYS)) if flip(e, .9) else 0]
# std::wstring and searches
WT = ['', 'a', 'abc', 'abcdefg', 'abcdefgh', 'a much longer text than that']
def _wctor(e): mesh23lib.libc(e); return [e.alloc(0x1C), widetext(e, e.r.choice(WT))]
def _wd(e): mesh23lib.libc(e); return [neww(e, e.r.choice(WT))]
def _wsub(e): mesh23lib.libc(e); s = e.r.choice(WT); return [neww(e, s), e.alloc(0x1C), e.r.randint(0, len(s)), e.r.choice([0, 1, 5, 9, -1])]
def _was(e): mesh23lib.libc(e); s = e.r.choice(WT); a = neww(e, s); return [a if flip(e, .3) else neww(e, e.r.choice(WT)), a, e.r.randint(0, len(s)), e.r.choice([0, 1, 5, 9, -1])]
def _wass(e):
    mesh23lib.libc(e); s = e.r.choice(WT); a = neww(e, s)
    if s and flip(e, .3): i = e.r.randrange(len(s) + 1); return [a, (e.ru(a + 4) if e.ru(a + 24) > 7 else a + 4) + 2 * i, e.r.randint(0, len(s) - i)]
    t = e.r.choice(WT); return [a, widetext(e, t), len(t)]
def _wapp(e): mesh23lib.libc(e); return [neww(e, e.r.choice(WT)), e.r.choice([0, 1, 3, 9, 20]), 65]
def _wgrow(e): mesh23lib.libc(e); return [neww(e, e.r.choice(WT)), e.r.choice([0, 3, 7, 8, 20, 50]), flip(e)]
def _wre(e): mesh23lib.libc(e); s = e.r.choice(WT); return [neww(e, s), e.r.choice([len(s), 9, 30, 0]) + len(s), len(s)]
def _wtidy(e): mesh23lib.libc(e); s = e.r.choice(WT); return [neww(e, s), flip(e), e.r.randint(0, min(len(s), 7))]
FT = ['abababc', 'aab', '', 'xaxaaxaaab', 'the quick brown fox ababc']; FN = ['ababc', 'a', 'aab', '', 'fox', 'zz']
def _mfind(e): return [newm(e, e.r.choice(FT)), e.cstr(e.r.choice(FN)), e.r.choice([0, 0, 1, 3, 7, 30])] + [e.r.choice([5, 1, 3, 2, 0])]
def _wfind(e): n = e.r.choice(FN); return [neww(e, e.r.choice(FT)), widetext(e, n + '\1\1\1\1\1'), e.r.choice([0, 0, 1, 3, 7, 30]), e.r.choice([len(n)] * 4 + [1])]
def _mf2(e): a = _mfind(e); a[3] = e.r.choice([len(e.cs(a[1]))] * 5 + [1 if e.cs(a[1]) else 0]); return a
def _wer(e): mesh23lib.libc(e); s = e.r.choice(WT); a = neww(e, s); b = e.ru(a + 4) if e.ru(a + 24) > 7 else a + 4; i = e.r.randint(0, len(s)); j = e.r.randint(i, len(s)); return [a, e.alloc(4), b + 2 * i, b + 2 * j]
CASES = [case('LangMap_LowerBound', _lower), case('LangMap_Find', _find), case('LangMap_At', _at), case('LangMap_Insert', _ins), case('LangMap_InsertHint', _hint, n=400), case('LangMap_EraseSubtree', _sub(lang), n=50), case('LangMap_EraseRange', _range(lang)), case('LangMap_Destruct', _dtor(lang), n=40),
    case('LanguageMap_DestroyValue', _node, n=30), case('LanguageMap_EraseSubtree', _sub(names), n=50), case('LanguageMap_EraseRange', _range(names)), case('LanguageMap_Destruct', _dtor(names), n=40), case('LanguageMap_Min', _min, n=40), case('MapIS_Lrotate', _rot, n=100), case('LanguageMap_Erase', _erase, n=600, note='the exception is not translated'),
    case('UI_LocalizeText', _ltext), case('UI_LocalizeWide', _lwide), case('Lang_Clear', _clear, n=60), case('Lang_LoadFile', _load, n=300), case('Lang_ReadUnicodeFile', _runi, n=100), case('Lang_ReadAsciiFile', _rasc, n=100), case('UI_WidenText', _widen, n=40), case('UI_Localize', _ui, n=100), case('UI_LocalizeSaveName', _ui, n=20),
    case('WString_ConstructText', _wctor, n=60), case('WString_Destroy', _wd, n=30), case('WString_Substring', _wsub), case('WString_AssignSub', _was, n=300), case('WString_Assign', _wass, n=300), case('WString_AppendChars', _wapp), case('WString_Grow', _wgrow), case('WString_Reallocate', _wre), case('WString_Tidy', _wtidy, n=100), case('MStr_Find', _mf2, n=400), case('WStr_Find', _wfind, n=400), case('WStr_EraseRange', _wer)]
