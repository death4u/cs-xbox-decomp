"""w9: the SXWad archive reader (0x1FB9F0-0x1FCC40)"""
import struct
from difftest import SCRATCH
from w9util import *
from w3lib import wr, Stubs, fake
S = SCRATCH
def _fix(r, u):
    s = ''.join(r.choice('abcXYZ/\\.019_') for _ in range(r.randrange(0, 80)))
    u.mem_write(S, s.encode() + b'\0'); u.mem_write(S + 0x200, bytes(r.randrange(256) for _ in range(0x100)))
    return [S, S + 0x200]
def _construct(r, u):
    heap(u); u.mem_write(OBJ, bytes(r.randrange(256) for _ in range(0x2C4))); return [OBJ]
def _copen(r, u):
    heap(u); u.mem_write(OBJ, bytes(r.randrange(256) for _ in range(0x2C4)))
    ln = r.random() < 0.3
    data, ents = sxwad(r, longnames=ln, big=r.random() < 0.3)
    xapi(u, data, handle=r.choice([0x4400] * 5 + [0xFFFFFFFF]), fail=0 if ln else r.choice([0, 0, 0, 1, 2]), lasterr=r.choice([997, 997, 5]))
    u.mem_write(PATH, b'D:\\maps\\de_dust.sxwad\0')
    return [OBJ, PATH]
def _copen_split(r, u):
    heap(u)
    data, ents = sxwad(r, n=r.randrange(680, 760), longnames=True)
    xapi(u, data)
    u.mem_write(PATH, b'D:\\FrontEnd.sxwad\0')
    return [OBJ, PATH]
OPENOUT = OBJOUT + HEAPOUT + XOUT
CASES = [
    dict(orig=0x1FC4B0, new='SXWad_FixName', args=_fix, orig_regs={'eax': 0, 'ecx': 1}, out=[(S + 0x200, 0x100, 'bytes')], n=200),
    dict(orig=0x1FB9F0, new='SXWad_Construct', args=_construct, ret='eax', out=OBJOUT + HEAPOUT, n=20),
    dict(orig=0x1FBB10, new='SXWad_ConstructOpen', args=_copen, ret='eax', out=OPENOUT, n=60),
    dict(orig=0x1FBB10, new='SXWad_ConstructOpen', args=_copen_split, ret='eax', out=OPENOUT, n=12),
]
NAME = SCRATCH + 0x22000
BUF = SCRATCH + 0x100000 - 0x0     # (FILE is at 0x0C100000: output buffer below it)
BUF = SCRATCH + 0x60000
def _name(r, u, ents):
    if ents and r.random() < 0.8:
        nm = r.choice(ents)[0]
        nm = ''.join(c.upper() if r.random() < 0.3 else c for c in nm)
        nm = ''.join('/' if c == '\\' and r.random() < 0.5 else c for c in nm)
    else:
        nm = r.choice(['', 'nothere', 'a\\b', 'zzz'])
    u.mem_write(NAME, nm.encode()[:250] + b'\0')
    return nm
def _closed(r, u):
    if r.random() < 0.1: wr(u, OBJ + 0x120, 'I', 0xFFFFFFFF)
def _exists(r, u):
    ents = opened(r, u); _name(r, u, ents); _closed(r, u); return [OBJ, NAME]
def _openent(r, u):
    ents = opened(r, u, big=r.random() < 0.5, flags=r.choice([0, 0, 1]))
    if r.random() < 0.3:
        _name(r, u, ents); call(u, 0x1FC6B0, [NAME], {'edi': OBJ})
    _name(r, u, ents); _closed(r, u)
    if r.random() < 0.2: u.mem_write(NAME, bytes(u.mem_read(OBJ + 0x12A, 0x100))); return [OBJ, OBJ + 0x12A]
    return [OBJ, NAME]
ENTOUT = OBJOUT + HEAPOUT + XOUT
def _reading(r, u):
    ents = opened(r, u, big=r.random() < 0.7, flags=r.choice([0, 0, 0, 1]))
    nm = _name(r, u, ents); call(u, 0x1FC6B0, [NAME], {'edi': OBJ})
    for i in range(r.choice([0, 0, 1, 3])): call(u, 0x1FC970, [BUF, r.choice([1, 100, 5000, 70000])], {'esi': OBJ})
    u.mem_write(BUF, b'\0' * 0x40000); u.mem_write(LOG, b'\0' * 4)
    return ents
def _read(r, u):
    _reading(r, u); return [OBJ, BUF, r.choice([0, 1, 7, 100, 4096, 30000, 0x3FFFF])]
def _seek(r, u):
    _reading(r, u)
    cur = struct.unpack('<I', u.mem_read(OBJ + 0x240, 4))[0]
    size = struct.unpack('<I', u.mem_read(OBJ + 0x238, 4))[0]   # past the end the original loops for ever
    if u.mem_read(OBJ + 0x128, 1)[0] == 0: return [OBJ, cur]   # nothing to inflate: any other position loops for ever
    return [OBJ, min(size, r.choice([0, cur, cur + 1, cur + 5000, cur + r.randrange(200000), max(0, cur - 10)]))]
READOUT = OBJOUT + HEAPOUT + XOUT + [(BUF, 0x40000, 'bytes'), (0x5CFDF8, 0x1000, 'bytes')]
def _destruct(r, u):
    _reading(r, u); _closed(r, u); return [OBJ]
def _ptr(r, u):
    _reading(r, u); wr(u, S, 'I', OBJ if r.random() < 0.9 else 0); return [S]
def _new(r, u):
    heap(u); return [S]
def _newopen(r, u):
    a = _copen(r, u); return [S, PATH]
CASES += [
    dict(orig=0x1FC4F0, new='SXWad_Exists', args=_exists, orig_regs={'edi': 0}, ret='eax_lo8', out=HEAPOUT, n=100),
    dict(orig=0x1FC5D0, new='SXWad_EntrySize', args=_exists, orig_regs={'edi': 0}, ret='eax', out=HEAPOUT, n=100),
    dict(orig=0x1FC6B0, new='SXWad_OpenEntry', args=_openent, orig_regs={'edi': 0}, ret='eax_lo8', out=ENTOUT, n=100),
    dict(orig=0x1FC970, new='SXWad_Read', args=_read, orig_regs={'esi': 0}, ret='eax', out=READOUT, n=100),
    dict(orig=0x1FCAB0, new='SXWad_Seek', args=_seek, orig_regs={'ecx': 0}, ret='eax', out=READOUT, n=50),
    dict(orig=0x1FC930, new='SXWad_CloseEntry', args=_destruct, orig_regs={'esi': 0}, out=ENTOUT, n=30),
    dict(orig=0x1FC020, new='SXWad_Destruct', args=_destruct, out=ENTOUT, n=60),
    dict(orig=0x1FCC20, new='SXWad_Delete', args=_ptr, orig_regs={'eax': 0}, out=ENTOUT, n=30),
    dict(orig=0x1FCC40, new='SXWad_CloseEntryP', args=_ptr, orig_regs={'eax': 0}, out=ENTOUT, n=20),
    dict(orig=0x1FCB50, new='SXWad_New', args=_new, orig_regs={'esi': 0}, ret='eax', out=[(S, 4, 'bytes')] + HEAPOUT, n=10),
    dict(orig=0x1FCBB0, new='SXWad_NewOpen', args=_newopen, orig_regs={'esi': 0}, ret='eax', out=[(S, 4, 'bytes')] + HEAPOUT + XOUT, n=30),
]
from w3lib import fake
def _cb(r, u, s, off, glob, args):
    """the archive's callback at off (or the default at glob) -> a logging stub"""
    k = r.randrange(3)
    if k == 0: wr(u, OBJ + off, 'II', fake(1), 0x1111)
    elif k == 1: wr(u, glob, 'II', fake(1), 0x2222)
    s.add(fake(1), args)
def _fatal(r, u):
    _reading(r, u); s = Stubs.__new__(Stubs); s.u = u; s.n = 20
    _cb(r, u, s, 0x2AC, 0x552CEC, ['s0', 's1$']); return [OBJ]
def _warn(r, u):
    _reading(r, u); s = Stubs.__new__(Stubs); s.u = u; s.n = 20
    _cb(r, u, s, 0x2B4, 0x552CF4, ['s0', 's1$'])
    u.mem_write(S, b'x %d y %s z %x\n\0'); u.mem_write(S + 0x40, b'hello\0')
    return [OBJ, S, r.randrange(-1000, 1000), S + 0x40, r.randrange(1 << 32)]
def _wait(r, u):
    _reading(r, u); s = Stubs.__new__(Stubs); s.u = u; s.n = 20
    _cb(r, u, s, 0x2BC, 0x552CFC, ['s0'])
    cnt = [r.randrange(4)]
    def w(uc, regs, sp):
        cnt[0] -= 1; return 0x102 if cnt[0] >= 0 else 0
    s.add(0x200AF2, ['s0', 's1'], retn=8, fn=w)
    return [OBJ, OBJ + 0x298, S + 0x80]
def _next(r, u):
    _reading(r, u)
    if r.random() < 0.3: wr(u, ST + 0xC, 'I', 1 << rd(u, ST + 0x10))   # the next read fails
    wr(u, ST + 8, 'I', r.choice([997, 5]))
    return [OBJ]
def _readat(r, u):
    a = _next(r, u); return [OBJ, r.choice([0, 0x800, 0x20000, r.randrange(0x200000) & ~0x7FF])]
CASES += [
    dict(orig=0x1FC160, new='SXWad_Fatal', args=_fatal, orig_regs={'eax': 0}, out=XOUT, n=30),
    dict(orig=0x1FC410, new='SXWad_Warning', args=_warn, orig_regs={'esi': 0}, out=XOUT, n=30),
    dict(orig=0x1FC1B0, new='SXWad_WaitIO', args=_wait, orig_regs={'esi': 0, 'edi': 1}, out=XOUT + OBJOUT + [(S + 0x80, 4, 'bytes')], n=40),
    dict(orig=0x1FC230, new='SXWad_NextBuffer', args=_next, orig_regs={'eax': 0}, out=READOUT, n=40),
    dict(orig=0x1FC2E0, new='SXWad_ReadAt', args=_readat, orig_regs={'eax': 0, 'ebx': 1}, out=READOUT, n=40),
]
