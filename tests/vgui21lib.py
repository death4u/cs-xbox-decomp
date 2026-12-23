"""helpers of the VGUI tests: objects with fake vtables whose methods give random (but repeatable) results"""
from ui21lib import *
SLOTS = dict(Panel=128, DefaultCursorBitmap=26, FileImageStream=2, Label=139, TextEntry=151, TreeFolder=131, ImagePanel=128, Image=24, Bitmap=26, BitmapTGA=26, TextImage=32, Border=26, SurfaceBase=34, App=55, Font=7, Scheme=6, Color=5, Cursor=4, Layout=1, BuildGroup=14, FocusNavGroup=4, InputSignal=11, BaseFontPlat=6, InputStream=8, FileInputStream=8)
def vt(e, cls, real=None):
    """the fake vtable of a class, one per test case"""
    k = 'vt:' + cls
    if k not in e.on or real:
        v = e.vtable(cls, SLOTS.get(cls, 2), real); c = cls; seen = set(real or ())
        while c:
            for (c1, nm), (c2, slot, ret, _, at) in VT_BY_NAME.items():
                if c1 == c and slot not in seen and slot < SLOTS.get(cls, 2):
                    seen.add(slot); e.mc.act[e.ru(v + 4 * slot)] = e._mk('v:' + nm, ret, [('ecx', 'p')] + [('s', t) for t in at], 'r', _text if nm.startswith('drawPrintText') else _outs(at, 1 if 'InputStream' in c else 4), _ret(e, nm, ret))
            c = CLASSES[c][0]
        if cls == 'Label': e.mc.act[e.ru(v + 4 * 128)] = e._mk('v:setText', 'v', [('s', 'p'), ('s', 's')], 'c', None, 0)      # varargs: C convention
        if cls == 'Font': e.mc.act[e.ru(v + 4 * 2)] = e._mk('v:getCharABCwide', 'v', [('ecx', 'p')] + [('s', t) for t in 'iooo'], 'r', lambda e, a: [e.u.mem_write(p, struct.pack('<i', e.rs.randrange(-1, 7))) for p in a[2:]], 0)
        if real: return v
        e.on[k] = v
    return e.on[k]
def _text(e, a): e.log[-1][1].append(('b', bytes(e.u.mem_read(a[-2], a[-1])) if 0 < a[-1] < 5000 else b''))
def _outs(at, n):
    ix = [i + 1 for i, t in enumerate(at) if t == 'o']
    if not ix: return None
    def f(e, a):
        for i in ix: e.u.mem_write(a[i], struct.pack('<i', e.rs.randrange(-40, 300) if n == 4 else e.rs.randrange(2))[:n])
    return f
def _ret(e, nm, ret):
    if nm == 'isBuildGroupEnabled': return lambda a: e.on.get('bg') and e.rs.randrange(2)
    if ret == 'b': return lambda a: e.rs.randrange(2)
    if ret == 'p':
        def g(a):
            f = e.on.get('ret:' + nm); return f(a) if f else 0
        return g
    if ret == 'i': return lambda a: e.rs.randrange(0, 60)
    return 0
def new(e, cls, size=0x140, fill=True):
    o = e.alloc(size)
    if fill: e.randomize(o + 4, size // 4 - 1)
    e.wu(o, vt(e, cls)); return o
def rnd(e, a, n, lo=-20, hi=200): e.wi(a, *[e.r.randrange(lo, hi) for _ in range(n)])
def dar(e, a, objs):
    d = e.alloc(4 * max(8, len(objs) + 1)); e.wu(d, *(objs + [0])); e.wu(a, len(objs), e.r.choice([len(objs), 8]) or 1, d)
def many(e, cls, n=3): return [new(e, cls) for _ in range(e.r.randrange(0, n + 1))]
def world(e):
    """app with a scheme, a surface"""
    if 'app' in e.on: return
    e.on['app'] = a = new(e, 'App', 0x240); e.wu(0x552740, a); e.on['scheme'] = s = new(e, 'Scheme'); e.on['surface'] = sf = new(e, 'SurfaceBase'); e.b(sf + 4, B(e)); e.on['cursor'] = c = new(e, 'Cursor')
    for i in range(5): e.wu(s + 0x94 + 4 * i, new(e, 'Font', 32))
    e.on['font'] = e.ru(s + 0x94); cu = [c if B(e, .7) else 0 for _ in range(4)]; e.on['ret:getApp'] = lambda x: a; e.on['ret:getScheme'] = lambda x: s
    e.on['ret:getCursor'] = lambda x: cu[0]; e.on['ret:getCursorOveride'] = lambda x: cu[1]; e.on['ret:getFont'] = lambda x: e.on['font']; e.on['ret:getSurfaceBase'] = lambda x: sf
def panel(e, cls='Panel', kids=3, size=None):
    world(e); p = new(e, cls, size or 0x100); h = lambda c, q=.75: new(e, c) if B(e, q) else 0
    rnd(e, p + 4, 10); rnd(e, p + 0x14, 2); ks = [new(e, 'Panel') for _ in range(e.r.randrange(kids + 1))]; [e.wu(k + 0x38, p) for k in ks]; dar(e, p + 0x2C, ks); par = h('Panel')
    if par: rnd(e, par + 0x14, 2); rnd(e, par + 0x58, 2, 0, 60); rnd(e, par + 0x60, 2, 50, 200); dar(e, par + 0x2C, many(e, 'Panel') + ([p] if B(e) else [])); e.wu(par + 0x3C, e.on['surface'])
    e.wu(p + 0x38, par, e.on['surface']); dar(e, p + 0x40, many(e, 'InputSignal')); dar(e, p + 0x4C, many(e, 'RepaintSignal')); rnd(e, p + 0x58, 2, 0, 60); rnd(e, p + 0x60, 2, 30, 200)
    e.wu(p + 0x68, e.on['cursor'] if B(e) else 0, e.r.choice([0, 0, 1, 2, 5])); e.b(p + 0x70, B(e, .9)); e.wu(p + 0x74, h('Layout')); e.b(p + 0x78, B(e)); e.wu(p + 0x7C, h('FocusNavGroup')); dar(e, p + 0x80, many(e, 'FocusChangeSignal')); e.b(p + 0x8C, B(e))
    e.wu(p + 0x90, h('Border')); e.b(p + 0x94, B(e), B(e)); bg = h('BuildGroup'); e.wu(p + 0x98, bg); e.on['bg'] = bg
    for o in (0x9C, 0xA8): e.wu(p + o, vt(e, 'Color'), e.r.getrandbits(32), e.r.randrange(9))
    e.b(p + 0xB8, B(e), B(e), B(e)); return p
def args(e, name, self, **kw):
    """arguments for a method by the types in its signature; kw: values by parameter name"""
    l = [self]
    for x in RAW[name][1:]:
        t, n = x[1], x[2] if len(x) > 2 else ''
        if n in kw: l.append(kw[n](e) if callable(kw[n]) else kw[n])
        elif t == 'i': l.append(e.r.randrange(-5, 120))
        elif t == 'b': l.append(e.r.choice([0, 1]))
        elif t == 'o': a = e.alloc(8); rnd(e, a, 2); l.append(a)
        elif t == 's': l.append(e.cstr('text'))
        elif t == 'p': l.append(e.alloc(0x100))
        elif t == 'f': l.append(e.r.random())
        else: raise ValueError(t)
    return l
RAW = {}
import glob as _g
for _f in _g.glob(ROOT + '/src/test/sigs_c2*.txt'):
    for _l in open(_f):
        _p = _l.split('#')[0].split()
        if len(_p) > 3: RAW[_p[1]] = [q.split(':') for q in _p[4:]]
def auto(names, mk, pre='', n=30, **kw):
    """cases for many simple methods of one class"""
    k2 = {k: v for k, v in kw.items() if k in ('mincov', 'note')}; kw = {k: v for k, v in kw.items() if k not in k2}
    return [case(pre + nm, (lambda nm: lambda e: args(e, pre + nm, mk(e), **kw))(nm), n=n, **k2) for nm in names.split()]

def image(e, cls='Image', size=0x60):
    world(e); o = new(e, cls, size); rnd(e, o + 4, 4); e.wu(o + 0x14, new(e, 'Panel', 0x100) if B(e, .95) or cls == 'Image' else 0); e.wu(o + 0x18, vt(e, 'Color'), e.r.getrandbits(32), e.r.randrange(9)); return o
