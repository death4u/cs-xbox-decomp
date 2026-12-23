"""eng23lib: helpers of the engine tests (0B0000-0BFFFF): formatted prints, the file system object, kernel locks, maps from pointers"""
from c2lib import *
import c2lib, mesh23lib
from mesh23lib import libc
def flip(e, p=.5): return e.r.random() < p
def vargs(e, raw, k):
    """log the variable arguments the format string raw[k] asks for (called while the stub runs)"""
    sp = e.u.reg_read(UC_X86_REG_ESP) + 8 + 4 * k; j = 0
    for m in re.finditer(rb'%[-+0 #]*\d*(?:\.\d+)?([a-zA-Z%])', e.cs(raw[k])):
        c = m.group(1); a = sp + 4 * j
        if c == b'%': continue
        if c in b'fgeE': e.log[-1][1].append(('f', struct.unpack('<d', e.rd(a, 8))[0])); j += 2
        else: x = e.ru(a); e.log[-1][1].append(('s', e.cs(x)) if c == b's' else ('i', x)); j += 1
def printf(e, *names):
    """stub printf-like functions of the signature files (format is the last declared argument) and log what they print"""
    for n in names:
        k = len(SIGS[n][3]) - 1; assert all(l == 's' for l, t in SIGS[n][3]); e.stub(n, fn=lambda e, raw, k=k: vargs(e, raw, k))
FS = dict(Close=(12, 'v', 'p'), Seek=(13, 'v', 'pii'), Read=(21, 'i', 'oip'), Open=(11, 'p', 'sss'), Size=(15, 'i', 'p'))
def filesystem(e, **over):
    """g_pFileSystem with logging methods; over: Name=(value, callback)"""
    o = e.alloc(4); v = e.alloc(4 * 64); e.wu(o, v); e.wu(0x438C28, o)
    for n, (slot, ret, at) in FS.items(): val, cb = over.get(n, (0, None)); e.wu(v + 4 * slot, e.fn('fs:' + n, ret, at, 't', val, cb))
    return o
def locks(e):
    for i, n in enumerate(('EnterCriticalSection', 'LeaveCriticalSection', 'InitializeCriticalSection')): e.u.mem_write(0x3210C0 + 4 * i, struct.pack('<I', e.fn(n, 'v', 'p', 'r')))
def text(e, n, al=b'ab +-{}/\t'): return bytes(e.r.choice(al) for _ in range(n))
def vec23(e, *v): a = e.alloc(4 * len(v)); [e.f(a + 4 * i, x) if isinstance(x, float) else e.wu(a + 4 * i, x) for i, x in enumerate(v)]; return a
