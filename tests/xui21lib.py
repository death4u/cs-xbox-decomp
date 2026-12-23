"""objects of the Xbox menus (src/ui/xboxui_c2.h) for the tests of 0x0D0000-0x0E7FFF"""
from ui21lib import *
def wide(e, s):
    a = e.alloc(2 * len(s) + 2, 4); e.h(a, *[ord(c) for c in s], 0); return a
def cstring(e, a, s):
    """a std::string at a"""
    b = s.encode('latin1') if isinstance(s, str) else s; cap = 15 if len(b) < 16 else len(b) | 15
    if cap == 15: e.w(a + 4, (b + bytes(16))[:16])
    else: p = e.alloc(cap + 1); e.w(p, b + b'\0'); e.wu(a + 4, p)
    e.wi(a + 0x14, len(b), cap); return a
def wstring(e, a, s):
    b = b''.join(struct.pack('<H', ord(c)) for c in s); cap = 7 if len(s) < 8 else len(s) | 7
    if cap == 7: e.w(a + 4, (b + bytes(16))[:16])
    else: p = e.alloc(2 * cap + 2); e.w(p, b + b'\0\0'); e.wu(a + 4, p)
    e.wi(a + 0x14, len(s), cap); return a
def rtext(e, long=0.4):
    return ''.join(e.r.choice('abcXYZ #_9') for _ in range(e.r.choice([0, 1, 3, 7, 6]) if e.r.random() > long else e.r.choice([8, 15, 16, 17, 40])))
def vector(e, a, size, n, make, spare=None):
    """a std::vector at a of n elements made by make(e, address, i)"""
    spare = e.r.choice([0, 0, 1, 2, 7]) if spare is None else spare
    if n + spare == 0: e.wu(a + 4, 0, 0, 0); return 0
    p = e.alloc((n + spare) * size)
    for i in range(n): make(e, p + size * i, i)
    e.wu(a + 4, p, p + n * size, p + (n + spare) * size); return p
def cell(e, a, i=0, choices=None, values=None, text=rtext):
    n = e.r.randrange(4) if choices is None else choices
    e.wi(a, e.r.randrange(max(n, 1)), e.r.randrange(max(n, 1))); vector(e, a + 8, 28, n, lambda e, p, k: wstring(e, p, text(e)))
    vector(e, a + 0x18, 28, n, lambda e, p, k: cstring(e, p, values[k] if values else text(e)))
    en = [int(e.r.random() < 0.6) for _ in range(40)]; en[e.r.randrange(max(n, 1))] = 1
    e.b(a + 0x28, B(e, 0.3), *en); e.f(a + 0x54, *[e.r.choice([-1.0, e.r.random()]) for _ in range(8)]); e.wi(a + 0x74, i); return a
def row(e, a, i=0, cells=None, **kw):
    e.wu(a, e.r.choice([0, e.cstr('cmd%d' % i)]), e.r.randrange(8)); vector(e, a + 8, 0x78, e.r.randrange(4) if cells is None else cells, lambda e, p, k: cell(e, p, k, **kw))
    e.wu(a + 0x18, e.r.choice([0, 0x111]), e.r.choice([0, 0x222])); return a
def new(e, size): return e.alloc(size)
def table(e, rows=None, **kw):
    """a UITable"""
    t = e.alloc(0x158); cstring(e, t, 'table'); l, tp = e.r.uniform(0, 200), e.r.uniform(0, 200); f = [l, tp, l + e.r.uniform(50, 400), tp + e.r.uniform(50, 300)]
    e.f(t + 0x1C, *f, f[0] + 8, f[1] + 8, f[2] - 8, f[3] - 8); row(e, t + 0x3C); n = e.r.randrange(8) if rows is None else rows
    vector(e, t + 0x5C, 32, n, lambda e, p, k: row(e, p, k, **kw)); e.wi(t + 0x9C, e.r.randrange(max(n, 1)))
    e.f(t + 0xA0, *[e.r.random() for _ in range(32)]); e.wi(t + 0x120, e.r.choice([0, 0, 1, 2, 3])); e.b(t + 0x124, B(e), B(e)); e.wi(t + 0x128, e.r.choice([0, 2, 5])); e.f(t + 0x12C, e.r.choice([1.0, 0.8])); return t
def heap(e):
    """malloc / free: real memory, logged"""
    libc(e)
def image(e): return e.wu(e.brk, 0) or None
def parse_text(e, s): e.wu(0x5523C8, e.cstr(s), 1)
def localize(e):
    pool = [wide(e, x) for x in ('', 'Wide', 'Seven77', 'Eight888', 'A longer translated text')]
    def bytext(s): return pool[sum(s) % len(pool)]
    def lw(e, a):
        w = struct.pack('<7I', *a); n = a[5]; s = e.rd(a[1], 2 * n) if a[6] >= 8 else w[4:4 + 2 * n]; e.log[-1][1].append(('s', s)); e._lw = bytext(s)
    e.stub('UI_LocalizeWide', lambda a: e._lw, fn=lw); e.stub('UI_LocalizeText', lambda a: bytext(e.cs(a[0]))); e.stub('UI_Localize', lambda a: bytext(e.cs(a[0])))
def sscanf(e):
    """the C library's float conversions need its start-up code: sscanf and atof are done here"""
    def f(e, a):
        sp = e.u.reg_read(UC_X86_REG_ESP) + 12; s = e.cs(a[0]).decode('latin1'); t = s.split(); n = 0; fm = e.cs(a[1]).decode().split(); out = []
        for k, c in enumerate(fm):
            p = e.ru(sp + 4 * k); assert c in ('%s', '%d', '%f'), c
            if k >= len(t):
                if c == '%s': e.u.mem_write(p, b'\0')            # uninitialised in the original
                break
            try: b = t[k].encode() + b'\0' if c == '%s' else struct.pack('<i', int(t[k])) if c == '%d' else struct.pack('<f', float(t[k]))
            except ValueError: break
            n += 1
            if STK0 <= p < STK1: e.u.mem_write(p, b)
            else: e.w(p, b)
        e._n = n
    e.stub_addr(0x22CBE7, 'sscanf', 'i', 'c', [('s', 's'), ('s', 's')], lambda a: e._n, fn=f)
    def at(a):
        m = re.match(rb'\s*[-+]?\d*\.?\d*', e.cs(a[0])); return float(m.group(0) or 0) if m.group(0).strip() not in (b'', b'-', b'.', b'+') else 0.0
    e.stub_addr(0x22C555, 'atof', 'f', 'c', [('s', 's')], at)
def ui(e):
    heap(e); sscanf(e); localize(e); e.stub('UI_ParseError', fn=logva); e.stub('UI_LoadTexture', 77)
# functions that Ghidra cut at their catch blocks: the real sizes
sizes({0x0D9D00: 0x32E, 0x0DD8B0: 0x332, 0x0DDC10: 0x2A5, 0x0DD570: 0x320, 0x0DCC20: 0x126, 0x0D0580: 0x252})
