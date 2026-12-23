"""eng22lib: set-ups of the engine tests of agent 2, round 3 (0x0A0000-0x0AFFFF)"""
from c22lib import *
import gen_c2
def B(e, p=0.5): return int(e.r.random() < p)
def G(name): return machine().sym[name]
def fmtlog(e, a, name):
    """logs what the format string (the last declared argument) of a variadic call asks for"""
    sp = e.u.reg_read(UC_X86_REG_ESP) + 4 * len(SIGS[name][3]) + 4; rec = []; i = len(SIGS[name][3]) - 1
    if not a[i]: return
    for m in re.finditer(rb'%[-+0 #]*\d*(?:\.\d+)?([a-zA-Z%])', e.cs(a[i])):
        c = m.group(1)
        if c == b'%': continue
        if c in b'fgeE': rec.append(('d', struct.unpack('<d', e.rd(sp, 8))[0])); sp += 8
        else: x = e.ru(sp); rec.append(('s', e.cs(x)) if c == b's' else ('i', x)); sp += 4
    e.log.append((name + ' args', rec))
def pr(e, *names, ret=0):
    """stubs of printf-like functions that log the formatted values too"""
    for n in names or ('Con_Printf',): e.stub(n, ret, (lambda n: lambda e, a: fmtlog(e, a, n))(n))
def vt(e, n, **slots):
    """an object with a vtable of n slots; name=(slot, ret, argtypes, value)"""
    o = e.alloc(16); t = e.alloc(4 * n); e.wu(o, t); [e.wu(t + 4 * i, e.fn('slot%d' % i, 'i', '', 't')) for i in range(n)]
    for k, (s, r, a, v) in slots.items(): e.wu(t + 4 * s, e.fn(k, r, a, 't', v))
    return o
def imp(e, addr, name, ret, args, val=0):
    """a kernel import of the original (0x321xxx): stdcall"""
    e.u.mem_write(addr, struct.pack('<I', e.fn(name, ret, args, 'r', val)))
def cvarv(e, addr, v): e.f(addr + 12, v)
def argv(e, *l):
    a = e.alloc(4 * len(l) + 8); e.wu(a, *[e.cstr(x) for x in l]); e.wu(0x7482E4, a); e.wu(0x748528, len(l))
def fs(e, files, fn=None):
    """a file system object with the files {name: bytes}"""
    o = e.alloc(16); t = e.alloc(4 * 64); e.wu(o, t); e.wu(0x438C28, o); h = {}
    for i in range(64): e.wu(t + 4 * i, e.fn('fs slot %d' % i, 'i', '', 't'))
    def opn(a):
        n = e.cs(a[1]).decode('latin1')
        if n not in files: return 0
        k = 0x7000 + 16 * len(h); h[k] = [files[n], 0]; return k
    def read(e, a): d, p = h[a[3]][:2]; b = d[p:p + a[2]]; h[a[3]][1] += len(b); h[a[3]].append(len(b)); e.w(a[1], b)
    e.wu(t + 4 * 11, e.fn('Open', 'p', 'sss', 't', opn)); e.wu(t + 4 * 12, e.fn('Close', 'v', 'p', 't')); e.wu(t + 4 * 15, e.fn('Size', 'i', 'p', 't', lambda a: len(h[a[1]][0])))
    e.wu(t + 4 * 21, e.fn('Read', 'i', 'pip', 't', lambda a: h[a[3]][-1], read)); e.wu(t + 4 * 13, e.fn('Seek', 'v', 'pii', 't', cb=lambda e, a: h[a[1]].__setitem__(1, a[2])))
    e.fsh = h; e.fst = t; return o
def crtfloat(e):
    """what the C runtime's _cfltcvt_init does: %f in sprintf"""
    e.wu(0x370670, 0x23523C, 0x234EE9, 0x234F4E, 0x234E91, 0x234F34, 0x23523C)
