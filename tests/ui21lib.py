"""helpers of the engine/menu tests of 0x100000-0x110030"""
from c21lib import *
import c2lib as _c2
def sizes(d): _c2.fsize(0); _c2._fsize.update(d)
def logva(e, raw, fmtarg=-1):
    """append the variable arguments that the format string asks for to the last log entry"""
    sp = e.u.reg_read(UC_X86_REG_ESP); a = sp + 4 + 4 * len(raw); rec = e.log[-1][1]
    for m in re.finditer(rb'%[-+0 #]*\d*(?:\.\d+)?([a-zA-Z%])', e.cs(raw[fmtarg])):
        c = m.group(1)
        if c == b'%': continue
        if c in b'fgeE': rec.append(('f', struct.unpack('<d', e.u.mem_read(a, 8))[0])); a += 8
        else: x = e.ru(a); rec.append(('s', e.cs(x)) if c == b's' else ('i', x)); a += 4
def printf(e, *names):
    for n in names or ('Con_Printf',): e.stub(n, fn=logva)
def libc(e):
    e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: e.alloc(max(a[0] & 0xFFFFFFFF, 4))); e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')])
def cstrs(e, *l): return [e.cstr(x) for x in l]
def bits(e, a, n, p=0.5): e.wu(a, *[e.r.getrandbits(32) if e.r.random() < p else 0 for _ in range(n)])
