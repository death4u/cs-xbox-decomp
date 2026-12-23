"""w50: locale::facet and ctype<char> members (the runtime's _Lockit, _Locinfo, _Tolower ... stubbed and logged)"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, cstr
from w9util import heap, HEAPOUT
S = SCRATCH
F = S + 0x31000; PF = S + 0x31100; BUF = S + 0x31200; DST = S + 0x31400; VT = S + 0x31600; IOS = S + 0x31700; RES = S + 0x31800
def rnd(r, n): return bytes(r.getrandbits(8) for _ in range(n))
def stubs(u, r):
    s = Stubs(u)
    s.add(0x22BC6B, ['s0'], retn=4); s.add(0x22BC8C, [])
    s.add(0x22BAD0, ['s0$'], retn=4); s.add(0x22BA0D, [])
    gc = [r.getrandbits(32) for _ in range(4)]
    def getc(uc, regs, sp):
        p = struct.unpack('<I', uc.mem_read(sp + 4, 4))[0]; uc.mem_write(p, struct.pack('<4I', *gc)); return p
    s.add(0x22BD1E, [], fn=getc)
    def lo(uc, regs, sp):
        ch = struct.unpack('<I', uc.mem_read(sp + 4, 4))[0]; return (ch ^ 0x20) + 0x100
    s.add(0x22BCE2, ['s0', 's1'], fn=lo); s.add(0x22BD8F, ['s0', 's1'], fn=lambda uc, regs, sp: struct.unpack('<I', uc.mem_read(sp + 4, 4))[0] + 7)
    s.add(0x22B60A, [])
    # a facet vtable whose slot 0 is a logged stub (thiscall, ret 4)
    wr(u, VT, 'I', 0x0C3F8000); s.add(0x0C3F8000, ['ecx', 's0'], retn=4, eax=0x99)
    return s
def setup(r, u):
    heap(u); stubs(u, r); u.mem_write(F, rnd(r, 0x18)); u.mem_write(BUF, rnd(r, 0x40)); u.mem_write(DST, rnd(r, 0x40))
    wr(u, F + 4, 'I', r.choice([0, 1, 2, 5, 0xFFFFFFFF, 0xFFFFFFFE]))
OUT = [(F, 0x18, 'bytes'), (PF, 8, 'bytes'), (BUF, 0x40, 'bytes'), (DST, 0x40, 'bytes'), (IOS, 0x30, 'bytes'), (RES, 0x10, 'bytes'), logout(8)] + HEAPOUT
CASES = []
def _f(r, u): setup(r, u); return [F]
CASES.append(dict(orig=0x014F00, new='Facet_Incref', args=_f, orig_regs={'ecx': 0}, out=OUT, n=50))
CASES.append(dict(orig=0x014F30, new='Facet_Decref', args=_f, orig_regs={'ecx': 0}, ret='eax', out=OUT, n=50))
CASES.append(dict(orig=0x014F70, new='Facet_Destruct', args=_f, orig_regs={'ecx': 0}, out=OUT, n=5))
CASES.append(dict(orig=0x014FC0, new='Facet_DestructEax', args=_f, orig_regs={'eax': 0}, out=OUT, n=5))
def _rel(r, u):
    setup(r, u); wr(u, F, 'I', VT); wr(u, PF, 'I', r.choice([0, F, F])); return [PF]
CASES.append(dict(orig=0x014F80, new='Facet_Release', args=_rel, orig_regs={'ecx': 0}, out=OUT, n=60))
def _fl(r, u): setup(r, u); return [F, r.choice([0, 1, 2, 3])]
CASES.append(dict(orig=0x014FA0, new='Facet_DeletingDestruct', args=_fl, orig_regs={'ecx': 0}, ret='eax', out=OUT, n=20))
def _gc(r, u):
    setup(r, u); wr(u, PF, 'I', r.choice([0, 0, F])); return [r.choice([PF, PF, 0])]
CASES.append(dict(orig=0x014FD0, new='CtypeChar_Getcat', args=_gc, orig_regs={'ebx': 0}, ret='eax', out=OUT, n=50))
def _ct(r, u):
    setup(r, u); wr(u, F + 0x10, 'Ii', r.choice([0, BUF]), r.choice([-1, 0, 1])); return [F]
CASES.append(dict(orig=0x015090, new='CtypeChar_Destruct', args=_ct, orig_regs={'ecx': 0}, out=OUT, n=40))
def _ctd(r, u): a = _ct(r, u); return a + [r.choice([0, 1])]
CASES.append(dict(orig=0x0151F0, new='CtypeChar_DeletingDestruct', args=_ctd, orig_regs={'ecx': 0}, ret='eax', out=OUT, n=40))
def _ch(r, u): setup(r, u); return [F, r.getrandbits(32)]
for a, n in ((0x0150D0, 'CtypeChar_DoTolower'), (0x015120, 'CtypeChar_DoToupper'), (0x015170, 'CtypeChar_DoWiden')):
    CASES.append(dict(orig=a, new=n, args=_ch, orig_regs={'ecx': 0}, ret='eax_lo8', out=OUT, n=30))
CASES.append(dict(orig=0x0151B0, new='CtypeChar_DoNarrow', args=lambda r, u: _ch(r, u) + [r.getrandbits(32)], orig_regs={'ecx': 0}, ret='eax_lo8', out=OUT, n=30))
def _rg(r, u): setup(r, u); k = r.randrange(0x30); return [F, BUF, BUF + k]
for a, n in ((0x0150F0, 'CtypeChar_DoTolowerRange'), (0x015140, 'CtypeChar_DoToupperRange')):
    CASES.append(dict(orig=a, new=n, args=_rg, orig_regs={'ecx': 0}, ret='eax', out=OUT, n=50))
CASES.append(dict(orig=0x015180, new='CtypeChar_DoWidenRange', args=lambda r, u: _rg(r, u) + [DST], orig_regs={'ecx': 0}, ret='eax', out=OUT, n=50))
CASES.append(dict(orig=0x0151C0, new='CtypeChar_DoNarrowRange', args=lambda r, u: _rg(r, u) + [r.getrandbits(8), DST], orig_regs={'ecx': 0}, ret='eax', out=OUT, n=50))
def _gl(r, u):
    setup(r, u); u.mem_write(IOS, rnd(r, 0x30)); wr(u, IOS + 0x24, 'I', PF); wr(u, PF, 'I', F); return [IOS, RES]
CASES.append(dict(orig=0x015220, new='IosBase_GetLoc', args=_gl, orig_regs={'eax': 0, 'edi': 1}, ret='eax', out=OUT, n=50))
CASES.append(dict(orig=0x015260, new='IosBase_DeletingDestruct', args=_fl, orig_regs={'ecx': 0}, ret='eax', out=OUT, n=20))
