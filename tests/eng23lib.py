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
GL = dict(Enable=(0x6A89E8, 'i'), Disable=(0x6A862C, 'i'), BlendFunc=(0x6A86D8, 'ii'), BindTexture=(0x6A8AA0, 'ii'), Color4f=(0x6A8DE0, 'ffff'), TexEnvf=(0x6A8608, 'iif'), Color4ub=(0x6A8670, 'bbbb'), Color3f=(0x6A8A84, 'fff'), Begin=(0x6A8C6C, 'i'), End=(0x6A8990, ''),
    Vertex2f=(0x6A8B28, 'ff'), TexCoord2f=(0x6A8870, 'ff'), EnableClientState=(0x6A85B4, 'i'), TexCoordPointer=(0x6A85F8, 'iiip'), VertexPointer=(0x6A8D88, 'iiip'), DrawArrays=(0x6A8A6C, 'iii'), MatrixMode=(0x6A889C, 'i'), PushMatrix=(0x6A88C0, ''), PopMatrix=(0x6A8CA8, ''),
    LoadIdentity=(0x6A84CC, ''), LoadMatrixf=(0x6A8854, 'p'), GetFloatv=(0x6A8F08, 'ip'), Ortho=(0x6A86C0, 'dddddd'), Translatef=(0x6A8BC4, 'fff'), TexParameterf=(0x6A8F30, 'iif'), TexImage2D=(0x6A882C, 'iiiiiiiio'), TexSubImage2D=(0x6A8924, 'iiiiiiiip'))
def gl(e, **cb):
    """every OpenGL function of the game's layer logs its calls; cb: Name=callback(e, arguments)"""
    for n, (p, at) in GL.items(): e.wu(p, e.fn('gl' + n, 'v', at, 'r', 0, cb.get(n)))
