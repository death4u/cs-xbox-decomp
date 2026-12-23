from hud24lib import *
import c2lib as _c
_c.fsize(0); _c._fsize[0x1DBDB0] = 0x32; _c._fsize[0x1DC470] = 0xCFC; _c._fsize[0x1DD2A0] = 0xDB0
NAMES = ['wood', 'concrete', 'c1a_wall', 'metal', 'duct', 'snow1', 'grass_01', 'sky', 'BRICK', 'out_wall']; TYPES = 'concrete metal dirt tile slosh glass snow paper grass custom generic wood other'.split()
SPARE = 0x57F090
def mats(e, at, n=None, names=NAMES):
    n = c_(e, 0, 1, 2, 5) if n is None else n; l = [e.alloc(0x4C) for _ in range(n)]; nm = e.r.sample(names, n)
    for i, a in enumerate(l):
        e.wi(a, i + 1); e.w(a + 4, nm[i].encode()); f = e.alloc(0xEC); rbytes(e, f, 0xEC); e.wi(a + 0x44, l[i + 1] if i + 1 < n else 0, f if B(e, .9) else 0)
    e.wi(at, n, 0, l[0] if n else 0, l[-1] if n else 0); return l
def _guess(e): t = e.r.choice(NAMES); e.stub('PM_FindTextureType', ord(e.r.choice('CMVNDTSYWXPGF'))); return [e.cstr(t)]
def _add(e): libc(e); a = e.alloc(20); mats(e, a); e.wi(a, c_(e, 0, 5, 0x1FF, 0x200)) if B(e, .3) else 0; return [a, e.cstr(c_(e, '', 'abc', 'abcdef'))]
def _clr(e): libc(e); a = e.alloc(20); mats(e, a); return [a]
def _merge(e): libc(e); a, b = e.alloc(20), e.alloc(20); [e.wi(m + 0x48, e.alloc(0xEC)) for m in mats(e, a) if not e.ru(m + 0x48)]; mats(e, b); return [a, b]
PRE = ['', '', '-0', '+1', '{', '!', '~', ' ', '+0{', '-3~']
def _trace(e): cl24(e); mats(e, SPARE); t = e.alloc(0x44); e.wi(t + 0x30, 7); clset(e, 'EV_TraceTexture', e.cstr(c_(e, *PRE) + c_(e, *NAMES)) * B(e, .95)); return [t, pvec(e), pvec(e)]
TOOLS = 'aaatrigger invisible sky hint skip black white yellow red blue translucent fade fade2 clip origin'.split()
def maptex(e, l): e.wi(0x552CCC, len(l)); [e.w(0x549790 + 64 * i, n.encode() + b'\0') for i, n in enumerate(l)]
def _ismap(e): maptex(e, e.r.sample(NAMES, c_(e, 0, 1, 5))); return [e.cstr(c_(e, *NAMES))]
def bsp(e):
    b = e.alloc(0x2000); o = 0x200; e.wi(b + 0x14, o); n = c_(e, 0, 1, 8, 12); e.wi(b + o, n)
    for i in range(n): p = 0x100 + 0x40 * i; e.wi(b + o + 4 + 4 * i, p); e.w(b + o + p, (c_(e, *PRE) + c_(e, *NAMES, *TOOLS)).encode())
    return b
def _names(e): libc(e); b = bsp(e); e.wi(0x551790, b); return [b + 0x14]
def _miss(e): mats(e, SPARE); return [e.cstr(c_(e, *NAMES, *TOOLS))]
def _err(e): cl24(e); stdio(e, B(e, .2)); e.wi(0x552C58, cvarp(e, c_(e, 0.0, 1.0, 1.0))); clset(e, 'GetLevelName', e.cstr('maps/de_dust.bsp')); clset(e, 'GetGameDirectory', e.cstr('czero')); return [e.cstr('wall'), e.cstr('( %s unknown )'), e.cstr('foo')]
KEYS = {'debris': [('size', 'f'), ('spritenum', 'i'), ('scalespeed', 'f'), ('brightness', 'f'), ('fadespeed', 'f'), ('life', 'f'), ('original_gravity', 'f'), ('afterdamp_gravity', 'f'), ('damp_vel_mod', 'f'), ('sprite', 's'), ('rendermode', 'r'), ('flags', 'i'), ('afterdamp_flags', 'i'), ('velmod', 'f'), ('color', 'c'), ('damping_time', 'f'), ('allow', 'i')],
        'smoke': [('allow', 'i'), ('color', 'c')], 'sparks': [('allow', 'i')], 'impacts': [('allow', 'i'), ('decalname', 'n'), ('minscale', 'f'), ('maxscale', 'f'), ('decalnum', 'i'), ('randomflip', 'i')]}
def section(e, bad=.03):
    s = e.r.choice(list(KEYS)); o = [s, '{' if not B(e, bad) else 'x']
    for k, t in e.r.sample(KEYS[s], e.r.randrange(len(KEYS[s]) + 1)):
        o.append(k if not B(e, bad) else 'bogus'); f = lambda: '%.2f' % e.r.uniform(-5, 200)
        o += {'f': [f()], 'i': [str(e.r.randrange(-3, 99))], 'r': [c_(e, 'kRenderTransAdd', 'kRenderNormal', '3')], 'c': [f(), f(), f()], 's': [c_(e, 'sprites/wood3.spr', 'gibs')], 'n': [c_(e, '{shot', 'decal1')]}[t]
    return o + ['}']
def script(e, tex=None):
    o = []
    for t in tex or [c_(e, *PRE) + c_(e, *NAMES) for _ in range(e.r.randrange(4))]:
        o += ['texture' if B(e, .95) else 'junk', '"%s"' % t] + block(e)
    return ' '.join(o)
def block(e):
    o = ['[']
    if B(e, .9): o += ['material', '{' if B(e, .97) else 'z'] + (['type' if B(e, .97) else 'tipe', c_(e, *TYPES)] if B(e, .95) else []) + ['}']
    for _ in range(e.r.randrange(5)): o += section(e) if B(e, .95) else ['other']
    return o + [']']
def files(e): return {'materials/defaults/%s.mat' % t: ' '.join(sum([section(e, .01) for _ in range(3)], [])) + c_(e, '', ' junk') for t in TYPES if B(e, .9)}
def conlog(e): clset(e, 'Con_Printf', fn=logva); clset(e, 'Con_DPrintf', fn=logva); e.w(0x7E0000, bytes(4))
def _def(e): cl24(e); conlog(e); t = e.r.randrange(1, 13); f = files(e); parser(e, f); i = e.alloc(0xEC); e.w(i + 0xCC, c_(e, *NAMES).encode()); e.stub('PM_FindTextureType', ord(c_(e, *'CPG'))); return [t, i]
def matstubs(e): e.stub('Material_Error', fn=logva); e.stub('PM_FindTextureType', ord(c_(e, *'CPG')))
def _load(e):
    cl24(e); libc(e); conlog(e); matstubs(e); parser(e, files(e)); l = c_(e, SPARE, e.alloc(20)); mats(e, l, names=NAMES[:5]); e.wi(l, 0x200) if B(e, .05) else 0; e.wi(0x380DA4, l); e.wi(0x552CBC, e.cstr(' '.join(block(e))) * B(e, .96)); return [l, e.cstr(c_(e, '', *NAMES[4:], *NAMES[4:]))]
def _ps(e): cl24(e); libc(e); matstubs(e); parser(e); maptex(e, e.r.sample(NAMES, 7)); e.wi(0x552CBC, e.cstr(script(e)) * B(e, .95)); e.stub('Material_Load', B(e, .7)); return []
def _create(e): cl24(e); stdio(e, B(e, .2)); parser(e, {'materials/de_x.mat': 'a'}); mats(e, SPARE, 2); maptex(e, e.r.sample(NAMES + TOOLS, 6)); e.stub('PM_FindTextureType', ord(c_(e, *'CMDNV'))); clset(e, 'GetGameDirectory', e.cstr('czero')); return [e.cstr('de_x')]
def _map(e):
    cl24(e); libc(e); conlog(e); f = {k: v for k, v in (('materials/czero.mat', ''), ('maps/de_x.bsp', bsp(e)), ('materials/de_x.mat', '')) if B(e, .7)}; parser(e, f); clset(e, 'GetLevelName', e.cstr('maps/de_x.bsp' if B(e, .95) else '')); e.wi(0x552C54, cvarp(e, c_(e, 0.0, 1.0))); mats(e, SPARE); e.wi(SPARE + 4, 3)
    def ps(e, a): l = e.ru(0x380DA4); m = e.alloc(0x4C); e.wi(m, 1); e.w(m + 4, c_(e, 'aa', 'bb').encode()); e.wi(m + 0x48, e.alloc(0xEC)); e.wi(l, 1, e.ru(l + 4), m, m); e.log[-1][1].append(('i', e.ru(0x552CBC) != 0))
    e.stub('Materials_ParseScript', fn=ps); e.stub('Materials_CreateScript'); return []
def _rel(e): cl24(e); e.stub('Materials_LoadMap'); e.wi(0x552C54, cvarp(e, c_(e, 0.0, 1.0))); return []
def _err(e): cl24(e); stdio(e, B(e, .2)); e.wi(0x552C58, cvarp(e, c_(e, 0.0, 1.0, 1.0))); clset(e, 'GetLevelName', e.cstr('maps/de_x.bsp')); clset(e, 'GetGameDirectory', e.cstr('czero')); return [e.cstr('brick'), e.cstr(c_(e, 'no name!', 'expected { found it', '100% wrong'))]
CASES = [case('Material_Error', _err, n=30), case('Material_GuessType', _guess), case('MaterialList_Add', _add), case('MaterialList_Clear', _clr, n=60), case('MaterialList_Merge', _merge), case('Material_FromTrace', _trace), case('IsVisibleTexture', lambda e: [e.cstr(c_(e, *NAMES, *TOOLS, 'Sky'))]), case('IsMapTexture', _ismap), case('LoadMapTextureNames', _names), case('Material_IsMissing', _miss),
    case('Material_TypeFromName', lambda e: [e.cstr(c_(e, *TYPES, 'x', 'WOOD'))]), case('RenderModeFromName', lambda e: [e.cstr(c_(e, 'kRenderNormal', 'kRenderTransColor', 'kRenderTransTexture', 'kRenderGlow', 'kRenderTransAlpha', 'krendertransadd', '3', 'q'))]), case('Material_LoadDefaults', _def, n=600), case('Material_Load', _load, n=800),
    case('Materials_ParseScript', _ps), case('Materials_CreateScript', _create, n=60), case('Materials_LoadMap', _map, n=100), case('Mat_Reload_f', _rel, n=6)]
