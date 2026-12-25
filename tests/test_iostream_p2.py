"""test_iostream_p2.py (p2, round 8): the MSVC 7.1 iostream instantiation (src/xfile/iostream_p2.c), original vs C.
A basic_stringbuf<char> in scratch memory: its six pointer cells point into a 0x200-byte buffer (or are null), the
seek high-water mark and the state are random; the vtable's virtual slots (overflow 04, underflow 10, uflow 14) are
logged stubs returning a character or EOF. malloc / free are the test heap (w9util)."""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr
from w9util import heap, HEAPOUT
S = SCRATCH + 0x32000
SB, CELLS, RES, VT, DST = S, S + 0x100, S + 0x200, S + 0x300, S + 0x400
BUF = 0x0C340000
STATE = {'k': 0}
def vstubs(u, r, s=None):
    s = s or Stubs(u)
    seq = [r.choice([-1, r.randrange(256)]) for _ in range(8)] + [-1]
    STATE['k'] = 0
    def nxt(uc, regs, sp):
        k = STATE['k']; STATE['k'] = min(k + 1, len(seq) - 1); return seq[k] & 0xFFFFFFFF
    for slot, a, retn in ((0x04, 0x0C3F8100, 4), (0x10, 0x0C3F8200, 0), (0x14, 0x0C3F8300, 0)):
        s.add(a, ['ecx', 's0'] if retn else ['ecx'], retn=retn, fn=nxt)
        wr(u, VT + slot, 'I', a)
    return s
def sb(r, u):
    heap(u); vstubs(u, r)
    u.mem_write(SB, bytes(r.getrandbits(8) for _ in range(0x44))); wr(u, SB, 'I', VT)
    u.mem_write(BUF, bytes(r.getrandbits(8) for _ in range(0x200)))
    u.mem_write(DST, bytes(r.getrandbits(8) for _ in range(0x100)))
    first = BUF + r.randrange(0x40)
    def ptr(): return r.choice([0, first + r.randrange(0x80), first + r.randrange(0x80)])
    g, p = ptr(), ptr()
    vals = [first, r.choice([first, first + r.randrange(0x10)]), g, p, r.choice([0, 1, r.randrange(-4, 0x80)]) & 0xFFFFFFFF, r.choice([0, 1, r.randrange(-4, 0x80)]) & 0xFFFFFFFF]
    for i, (o, v) in enumerate(zip((0x10, 0x14, 0x20, 0x24, 0x30, 0x34), vals)):
        wr(u, CELLS + 4 * i, 'I', v); wr(u, SB + o, 'I', CELLS + 4 * i)
    high = first + r.randrange(0x100)
    wr(u, SB + 0x3C, 'I', high); wr(u, SB + 0x40, 'I', r.getrandbits(4))
    u.mem_write(RES, bytes(r.getrandbits(8) for _ in range(0x18)))
    if r.random() < 0.1: wr(u, 0x3A6368, 'II', r.getrandbits(32), r.getrandbits(32))
    return first, high
def off_of(r, first, high):
    return r.choice([0xFFFFFFFF, 0, 1, (high - first) & 0xFFFFFFFF, (high - first + 1) & 0xFFFFFFFF, r.randrange(-8, 0x110) & 0xFFFFFFFF, r.getrandbits(32)])
OUT = [(SB, 0x44, 'bytes'), (CELLS, 0x18, 'bytes'), (RES, 0x18, 'bytes'), (BUF, 0x200, 'bytes'), (DST, 0x100, 'bytes'), logout(12)] + HEAPOUT
def _this(r, u): sb(r, u); return [SB]
def _meta(r, u): sb(r, u); return [SB, r.choice([0xFFFFFFFF, r.randrange(256), r.randrange(256), r.getrandbits(32)])]
def _io(r, u): sb(r, u); return [SB, r.choice([DST, BUF + r.randrange(0x100)]), r.choice([0, 1, r.randrange(-2, 0x90)]) & 0xFFFFFFFF]
def _seekoff(r, u):
    first, high = sb(r, u)
    return [SB, RES, off_of(r, first, high), r.choice([0, 1, 2, 3]), r.choice([0, 1, 2, 3, 3, 7])]
def _seekpos(r, u):
    first, high = sb(r, u)
    off = off_of(r, first, high); lo = r.choice([0, 0, r.randrange(-0x40, 0x40) & 0xFFFFFFFF])
    if r.random() < 0.1: off, lo = 0xFFFFFFFF, 0
    return [SB, RES, (off - lo) & 0xFFFFFFFF, r.getrandbits(32), lo, r.getrandbits(32), r.getrandbits(32), r.getrandbits(32), r.choice([0, 1, 2, 3, 3, 1, 2, 7])]
def _setbuf(r, u): sb(r, u); return [SB, r.getrandbits(32), r.getrandbits(32)]
C = dict(orig_regs={'ecx': 0}, ret='eax', out=OUT)
CASES = [
    dict(orig=0x016540, new='Streambuf_Uflow', args=_this, n=300, **C),
    dict(orig=0x016570, new='Streambuf_Xsgetn', args=_io, n=600, **C),
    dict(orig=0x016610, new='Streambuf_Xsputn', args=_io, n=600, **C),
    dict(orig=0x0166C0, new='Streambuf_Seekoff', args=_seekoff, n=50, **C),
    dict(orig=0x0166F0, new='Streambuf_Seekpos', args=_seekpos, n=50, **C),
    dict(orig=0x016720, new='Streambuf_Setbuf', args=_setbuf, n=20, **C),
    dict(orig=0x0168B0, new='Stringbuf_Overflow', args=_meta, n=1500, **C),
    dict(orig=0x016AA0, new='Stringbuf_Pbackfail', args=_meta, n=800, **C),
    dict(orig=0x016B00, new='Stringbuf_Underflow', args=_this, n=800, **C),
    dict(orig=0x016B70, new='Stringbuf_Seekoff', args=_seekoff, n=2000, **C),
    dict(orig=0x016CE0, new='Stringbuf_Seekpos', args=_seekpos, n=2000, **C),
]

# ---- round 8, part 2: constructors, destructors, sentry, str(), widen, use_facet<ctype<char>> ----
# The runtime calls (_Mutex, _Lockit, locale(), locale::_Getfacet, facet registration, ios_base::_Init / clear /
# ~ios_base, bad_cast, uncaught_exception) are logged stubs. A basic_ostringstream OSS: +0 vbtable {0, 4C},
# +4 a stringbuf (its cells as above), +4C the basic_ios (locale cell LOCP -> facet FAC, whose vtable has a logged
# deleting destructor and widen (slot 18h)); the stringbuf's vtable has sync (2Ch).
GF0 = {'on': False}
OSS, VBT, LOCP, FAC, FVT, SENT, OSS2 = S + 0x600, S + 0x6C0, S + 0x6D0, S + 0x6E0, S + 0x700, S + 0x740, S + 0x780
def crt(u, r, s):
    for a, args, retn in ((0x22BC6B, ['s0'], 4), (0x22BC8C, [], 0), (0x22BC9E, ['ecx'], 0), (0x22BCB6, ['ecx'], 0),
                          (0x22BCCB, ['ecx'], 0), (0x22BCD4, ['ecx'], 0), (0x22B94C, ['ecx'], 0), (0x22B815, ['ecx'], 0),
                          (0x22B6F4, ['ecx', 's0', 's1'], 8), (0x22C3F7, ['s0$'], 4), (0x22B60A, ['ecx'], 0)):
        s.add(a, args, retn=retn)
    s.add(0x22BBFC, ['ecx'], fn=lambda uc, regs, sp: uc.reg_read(UC_X86_REG_ECX))
    gf = r.choice([0, FAC]) if not GF0['on'] else 0
    s.add(0x22B8D4, ['ecx*4', 's0'], retn=4, eax=gf)
    s.add(0x22BCDD, [], eax=r.choice([0, 0, 1]))
    s.add(0x0C3F8400, ['ecx', 's0'], retn=4, fn=lambda uc, regs, sp: uc.reg_read(UC_X86_REG_ECX))   # facet deleting dtor
    s.add(0x0C3F8500, ['ecx', 's0'], retn=4, fn=lambda uc, regs, sp: (struct.unpack('<I', uc.mem_read(sp + 4, 4))[0] + 3) & 0xFF)  # widen
    s.add(0x0C3F8600, ['ecx'], eax=r.choice([0, 0xFFFFFFFF]))          # sync
    wr(u, FVT, 'I', 0x0C3F8400); wr(u, FVT + 0x18, 'I', 0x0C3F8500); wr(u, VT + 0x2C, 'I', 0x0C3F8600)
    wr(u, FAC, 'II', FVT, r.choice([0, 1, 1, 2, 5, 0xFFFFFFFF]))
def oss(r, u):
    first, high = None, None
    heap(u); crt(u, r, vstubs(u, r))
    u.mem_write(OSS, bytes(r.getrandbits(8) for _ in range(0x80)))
    wr(u, VBT, 'II', 0, 0x4C); wr(u, OSS, 'I', VBT)
    u.mem_write(BUF, bytes(r.getrandbits(8) for _ in range(0x200)))
    sbp = OSS + 4; wr(u, sbp, 'I', VT)
    first = BUF + r.randrange(0x40)
    def ptr(): return r.choice([0, first + r.randrange(0x80), first + r.randrange(0x80)])
    vals = [first, first, ptr(), ptr(), r.choice([0, 1, r.randrange(0, 0x80)]), r.choice([0, 1, r.randrange(0, 0x80)])]
    for i, (o, v) in enumerate(zip((0x10, 0x14, 0x20, 0x24, 0x30, 0x34), vals)):
        wr(u, CELLS + 4 * i, 'I', v); wr(u, sbp + o, 'I', CELLS + 4 * i)
    wr(u, sbp + 0x3C, 'I', first + r.randrange(0x100)); wr(u, sbp + 0x40, 'I', r.getrandbits(4))
    wr(u, LOCP, 'I', r.choice([0, FAC, FAC]))
    wr(u, sbp + 0x38, 'I', r.choice([0, LOCP, LOCP]))
    ios = OSS + 0x4C
    wr(u, ios + 8, 'I', r.choice([0, 0, 0, 2, 4, 6, 1])); wr(u, ios + 0x10, 'I', r.choice([0, 2, 0x201]))
    wr(u, ios + 0x24, 'I', LOCP); wr(u, ios + 0x28, 'I', sbp)
    u.mem_write(OSS2, bytes(u.mem_read(OSS, 0x80)))         # a tied stream: a copy, untied
    wr(u, OSS2 + 0x4C + 0x2C, 'I', 0); wr(u, OSS2 + 0x4C + 8, 'I', r.choice([0, 4]))
    wr(u, ios + 0x2C, 'I', r.choice([0, 0, OSS2]))
    u.mem_write(RES, bytes(r.getrandbits(8) for _ in range(0x20)))
    wr(u, SENT, 'II', OSS, r.getrandbits(32))
OUT2 = [(OSS, 0x80, 'bytes'), (OSS2, 0x80, 'bytes'), (CELLS, 0x18, 'bytes'), (RES, 0x20, 'bytes'), (BUF, 0x200, 'bytes'), (FAC, 8, 'bytes'),
        (LOCP, 4, 'bytes'), (SENT, 8, 'bytes'), logout(16)] + HEAPOUT
from unicorn.x86_const import UC_X86_REG_ECX
def a(fn): return lambda r, u: (oss(r, u), fn(r))[1]
def C2(orig, new, args, regs, n=200, ret='eax'):
    d = dict(orig=orig, new=new, args=args, out=OUT2, n=n)
    if regs: d['orig_regs'] = regs
    if ret: d['ret'] = ret
    return d
FL = lambda r: r.choice([0, 1, 1, 3])
CASES += [
    C2(0x0162D0, 'Ostringstream_Destroy', a(lambda r: [OSS]), {'eax': 0}, ret=None),
    C2(0x0162F0, 'Ostream_Destruct', a(lambda r: [OSS + 4]), {'ecx': 0}, n=20, ret=None),
    C2(0x016470, 'Ostream_Flush', a(lambda r: [OSS]), {'esi': 0}),
    C2(0x0164C0, 'BasicIos_Destruct', a(lambda r: [OSS + 0x4C]), {'ecx': 0}, n=20, ret=None),
    C2(0x0164D0, 'Streambuf_Destruct', a(lambda r: [OSS + 4]), {'ecx': 0}, ret=None),
    C2(0x016730, 'Ostringstream_Construct', a(lambda r: [OSS, r.choice([0, 1, 2, 3, 8, 9, 0x1F]), r.choice([0, 1])]), {'ecx': 2}, n=300),
    C2(0x016800, 'Ostringstream_Destruct', a(lambda r: [OSS + 0x4C]), {'ecx': 0}, ret=None),
    C2(0x016870, 'Ostringstream_Str', a(lambda r: [OSS, RES]), {'eax': 0, 'ecx': 1}, n=400),
    C2(0x016890, 'Stringbuf_Destruct', a(lambda r: [OSS + 4]), {'ecx': 0}, ret=None),
    C2(0x016DD0, 'Ostream_DeletingDestruct', a(lambda r: [OSS + 4, FL(r)]), {'ecx': 0}, n=50),
    C2(0x016E10, 'BasicIos_DeletingDestruct', a(lambda r: [OSS + 0x4C, FL(r)]), {'ecx': 0}, n=50),
    C2(0x016E40, 'Streambuf_DeletingDestruct', a(lambda r: [OSS + 4, FL(r)]), {'ecx': 0}, n=100),
    C2(0x016E70, 'Ostringstream_DeletingDestruct', a(lambda r: [OSS + 0x4C, FL(r)]), {'ecx': 0}, n=100),
    C2(0x016EB0, 'Stringbuf_DeletingDestruct', a(lambda r: [OSS + 4, FL(r)]), {'ecx': 0}, n=100),
    C2(0x016EE0, 'Stringbuf_Construct', a(lambda r: [OSS + 4, r.choice([0, 1, 2, 3, 8, 9, 0xB, 0x1F])]), {'esi': 0}, n=100),
    C2(0x016F50, 'Stringbuf_Str', a(lambda r: [RES, OSS + 4]), {'esi': 0}, n=600),
    C2(0x017080, 'Stringbuf_Tidy', a(lambda r: [OSS + 4]), {'esi': 0}, ret=None),
    C2(0x0170E0, 'OstreamSentry_Construct', a(lambda r: [OSS, SENT]), {'edi': 0}, n=300),
    C2(0x017160, 'OstreamSentry_Destruct', a(lambda r: [SENT]), None, n=300, ret=None),
    C2(0x018840, 'BasicIos_Widen', a(lambda r: [OSS + 0x4C, r.randrange(256)]), None, n=200, ret='eax_lo8'),
    C2(0x0188F0, 'Streambuf_InitPtrs', a(lambda r: [OSS + 4]), {'eax': 0}, n=20, ret=None),
    C2(0x018A10, 'UseFacet_CtypeChar', a(lambda r: [LOCP]), None, n=200),
]

# ---- round 8, part 3: numpunct<char>, num_put<char> construction, use_facet<num_put / numpunct> ----
# _Locinfo's constructor / destructor and _Getcvt are logged stubs (_Getcvt returns a random pair in edx:eax).
NP, PPF, STRS = S + 0x800, S + 0x840, S + 0x880
from unicorn.x86_const import UC_X86_REG_EDX
def np_env(r, u):
    oss(r, u)
    s = Stubs.__new__(Stubs); s.u = u; s.n = 40           # more stubs after oss()'s (separate trampolines, same log)
    s.add(0x22BAD0, ['s0$'], retn=4); s.add(0x22BA0D, [])
    cv = (r.getrandbits(32), r.getrandbits(32))
    def gcv(uc, regs, sp): uc.reg_write(UC_X86_REG_EDX, cv[1]); return cv[0]
    s.add(0x22B56D, [], fn=gcv)
    u.mem_write(STRS, b'3\x00false\x00true\x00' + bytes(0x30))
    u.mem_write(NP, bytes(r.getrandbits(8) for _ in range(0x18)))
    wr(u, NP + 8, 'I', r.choice([0, STRS])); wr(u, NP + 0x10, 'I', r.choice([0, STRS + 2])); wr(u, NP + 0x14, 'I', r.choice([0, STRS + 8]))
    for a in (0x5D45C4, 0x5D45C0, 0x3A63BC): wr(u, a, 'I', r.choice([0, 0, 3, 7]))
    for a in (0x5BD968, 0x5BD964): wr(u, a, 'I', r.choice([0, 0, FAC]))
    wr(u, 0x3A63B4, 'I', r.randrange(10))
    wr(u, PPF, 'I', r.choice([0, FAC]))
OUT3 = OUT2 + [(NP, 0x18, 'bytes'), (PPF, 4, 'bytes'), (0x5D45C0, 8, 'bytes'), (0x5BD964, 8, 'bytes'), (0x3A63B4, 0xC, 'bytes')]
def b(fn): return lambda r, u: (np_env(r, u), fn(r))[1]
def C3(orig, new, args, regs, n=200, ret='eax'):
    d = C2(orig, new, args, regs, n, ret); d['out'] = OUT3; return d
CASES += [
    C3(0x0179C0, 'OstreamSentry_Unlock', b(lambda r: [SENT]), {'eax': 0}, n=50, ret=None),
    C3(0x017990, 'NumPut_DeletingDestruct', b(lambda r: [NP, FL(r)]), {'ecx': 0}, n=50),
    C3(0x0183D0, 'Numpunct_Destruct', b(lambda r: [NP]), {'ecx': 0}, n=100, ret=None),
    C3(0x018420, 'Numpunct_DoDecimalPoint', b(lambda r: [NP]), {'ecx': 0}, n=20, ret='eax_lo8'),
    C3(0x018430, 'Numpunct_DoThousandsSep', b(lambda r: [NP]), {'ecx': 0}, n=20, ret='eax_lo8'),
    C3(0x018440, 'Numpunct_DoGrouping', b(lambda r: [NP, RES]), {'ecx': 0}, n=50),
    C3(0x018490, 'Numpunct_DoFalsename', b(lambda r: [NP, RES]), {'ecx': 0}, n=50),
    C3(0x0184E0, 'Numpunct_DoTruename', b(lambda r: [NP, RES]), {'ecx': 0}, n=50),
    C3(0x018530, 'Numpunct_DeletingDestruct', b(lambda r: [NP, FL(r)]), {'ecx': 0}, n=100),
    C3(0x018D20, 'UseFacet_NumPut', b(lambda r: [LOCP]), None, n=300),
    C3(0x018E20, 'UseFacet_Numpunct', b(lambda r: [LOCP]), None, n=300),
    C3(0x018A10, 'UseFacet_CtypeChar', b(lambda r: [LOCP]), None, n=300),
    C3(0x018F20, 'NumPut_Getcat', b(lambda r: [r.choice([0, PPF, PPF])]), {'esi': 0}, n=100),
    C3(0x018F80, 'Numpunct_Getcat', b(lambda r: [r.choice([0, PPF, PPF])]), {'esi': 0}, n=100),
    C3(0x018FE0, 'NumPut_Construct', b(lambda r: [NP, r.choice([0, 1, 5])]), None, n=50),
    C3(0x019060, 'Numpunct_Construct', b(lambda r: [NP, r.choice([0, 1, 5])]), None, n=50),
    C3(0x0190F0, 'Numpunct_Init', b(lambda r: [NP]), None, n=50, ret=None),
]

# ---- round 8, part 4: num_put<char> integer output (_Ifmt, _Put, _Rep, _Iput, _Putgrouped, do_put) ----
# The stream's numpunct is NP (the original's numpunct vtable, a random grouping / separator), reached through the
# cached facet (locale::_Getfacet answers 0); the characters go to OSS's stringbuf (or its overflow stub).
GRP = S + 0x8C0; SPEC = S + 0x8E0; OBUF = S + 0x900; RES2 = S + 0x9A0
def iput_env(r, u):
    GF0['on'] = True
    try: np_env(r, u)
    finally: GF0['on'] = False
    u.mem_write(GRP, r.choice([b'\x03', b'\x03', b'\x02\x01', b'\x7f', b'', b'\x01', b'\x03\x7f', b'\x04\x00', b'\xfe']) + b'\0')
    wr(u, NP, 'II', 0x3286F0, 1); wr(u, NP + 8, 'I', GRP); u.mem_write(NP + 0xC, bytes([r.choice([0x2E, 0x2C]), r.choice([0, 0x2C, 0x27, 0x20])]))
    wr(u, 0x5BD964, 'I', NP)
    ios = OSS + 0x4C
    wr(u, ios + 0x10, 'I', r.choice([0, 0x20, 8, 0x28, 0x200, 0x400, 0x800, 0x804, 0x808, 0x40, 0x100, 0x80, 0x140, 0x900, 0x1C0]) | r.choice([0, 0, 0x40, 0x100]))
    wr(u, ios + 0x18, 'I', r.choice([0, 0, 1, 5, 12, 20, 0xFFFFFFFF]))
    u.mem_write(RES2, bytes(r.getrandbits(8) for _ in range(8)))
    u.mem_write(OBUF, bytes(r.getrandbits(8) for _ in range(0x60)))
def numtext(r):
    t = r.choice(['', '-', '+', '0x', '0X', '0']) + ''.join(r.choice('0123456789abcdef') for _ in range(r.randrange(0, 14)))
    return t.encode()
OUT4 = OUT3 + [(RES2, 8, 'bytes'), (OBUF, 0x60, 'bytes')]
def c(fn): return lambda r, u: (iput_env(r, u), fn(r, u))[1]
def C4(orig, new, args, regs, n=300, ret='eax'):
    d = C2(orig, new, args, regs, n, ret); d['out'] = OUT4; return d
def _ifmt(r, u):
    u.mem_write(SPEC, r.choice([b'ld', b'lu', b'Ld', b'Lu', b'hx']) + b'\0')
    return [OBUF, SPEC, r.getrandbits(16) & 0xFFF | r.choice([0, 0x10000, 0x80000000])]
def _put(r, u):
    t = numtext(r); u.mem_write(OBUF, t + b'\0')
    return [RES2, r.getrandbits(32), r.choice([OSS + 4, OSS + 4, 0]), OBUF, r.randrange(0, len(t) + 2)]
def _rep(r, u): return [RES2, r.getrandbits(32), r.choice([OSS + 4, OSS + 4, 0]), r.getrandbits(32), r.choice([0, 1, 2, 7, 30])]
def _iput(r, u):
    t = numtext(r); u.mem_write(OBUF, t + b'\0')
    return [NP, RES2, r.getrandbits(32), OSS + 4, OSS + 0x4C, r.getrandbits(32), OBUF, len(t)]
def _pg(r, u):
    t = bytes(r.choice(b'0123,,') for _ in range(r.randrange(1, 16))); u.mem_write(OBUF, t + b'\0')
    return [NP, RES2, r.getrandbits(32), OSS + 4, len(t), r.choice([0, 0x2C, 0x2E, 0xFFFFFF2E]), OBUF]
def _dp(nv):
    def f(r, u):
        v = [r.choice([0, 1, 7, 0xFFFFFFFF, 0x80000000, r.getrandbits(32), r.getrandbits(16)]) for _ in range(nv)]
        return [NP, RES2, r.getrandbits(32), OSS + 4, OSS + 0x4C, r.getrandbits(32)] + v
    return f
CASES += [
    C4(0x017F80, 'NumPut_Ifmt', c(_ifmt), {'eax': 0, 'edi': 1, 'ecx': 2}, n=500),
    C4(0x0182A0, 'NumPut_Put', c(_put), {'ecx': 3, 'eax': 4}, n=500),
    C4(0x018320, 'NumPut_Rep', c(_rep), {'ebx': 3, 'eax': 4}, n=500),
    C4(0x018390, 'Numpunct_Falsename', c(lambda r, u: [NP, RES]), {'ecx': 0, 'esi': 1}, n=30),
    C4(0x0183B0, 'Numpunct_Truename', c(lambda r, u: [NP, RES]), {'ecx': 0, 'esi': 1}, n=30),
    C4(0x0189F0, 'Numpunct_Grouping', c(lambda r, u: [NP, RES]), {'ecx': 0, 'esi': 1}, n=30),
    C4(0x018950, 'NumPut_Putgrouped', c(_pg), {'eax': 6}, n=600),
    C4(0x018000, 'NumPut_Iput', c(_iput), None, n=1500),
    C4(0x0173D0, 'NumPut_DoPutLong', c(_dp(1)), {'ecx': 0}, n=800),
    C4(0x017450, 'NumPut_DoPutULong', c(_dp(1)), {'ecx': 0}, n=800),
    C4(0x0174D0, 'NumPut_DoPutInt64', c(_dp(2)), {'ecx': 0}, n=800),
    C4(0x017550, 'NumPut_DoPutUInt64', c(_dp(2)), {'ecx': 0}, n=800),
    C4(0x017930, 'NumPut_DoPutPtr', c(_dp(1)), {'ecx': 0}, n=300),
]

# ---- part 5: do_put(bool), operator<<(int), operator<<(const char *) ----
NPUT, CSTR = S + 0x9C0, S + 0x9E0
def put_env(r, u):
    iput_env(r, u)
    wr(u, VT + 0x1C, 'I', 0x016610)                        # xsputn: the original's
    wr(u, NPUT, 'IIII', 0x328708, 1, 0, 0)
    wr(u, NP + 0x10, 'II', STRS + 2, STRS + 8)                # false / true names (never null in a real facet)
    wr(u, 0x5BD968, 'I', r.choice([0, NPUT, NPUT]))
    wr(u, OSS + 0x4C + 0x10, 'I', r.choice([0, 0x4000, 0x4040, 0x4100, 0x40, 0x800, 0x400, 0x28, 0x2]) | r.choice([0, 0x4000]))
    wr(u, OSS + 0x4C + 0x30, 'I', r.getrandbits(32))
    u.mem_write(CSTR, bytes(r.choice(b'abc12') for _ in range(r.randrange(0, 12))) + b'\0')
def d(fn): return lambda r, u: (put_env(r, u), fn(r, u))[1]
OUT5 = OUT4 + [(NPUT, 0x10, 'bytes'), (0x5BD968, 4, 'bytes')]
def C5(orig, new, args, regs, n=600, ret='eax'):
    dd = C2(orig, new, args, regs, n, ret); dd['out'] = OUT5; return dd
CASES += [
    C5(0x0171E0, 'NumPut_DoPutBool', d(lambda r, u: [NPUT, RES2, r.getrandbits(32), OSS + 4, OSS + 0x4C, r.getrandbits(32), r.choice([0, 1, 0x100, 0xFFFFFF01, r.getrandbits(32)])]), {'ecx': 0}),
    C5(0x016300, 'Ostream_PutInt', d(lambda r, u: [OSS, r.choice([0, 7, -1, 123456, r.getrandbits(32)])]), None),
    C5(0x018B10, 'Ostream_PutCStr', d(lambda r, u: [OSS, CSTR]), None),
]

# ---- part 6: floating-point output (do_put double / long double, _Fput) ----
def fp_env(r, u):
    put_env(r, u)
    # _cfltcvt_init (22E9C8, run by the CRT's start-up on the Xbox): the floating-point conversion table of printf
    wr(u, 0x370670, 'IIIIII', 0x23523C, 0x234EE9, 0x234F4E, 0x234E91, 0x234F34, 0x23523C)
    ios = OSS + 0x4C
    wr(u, ios + 0x10, 'I', r.choice([0, 0x2000, 0x1000, 0x3000, 0x2010, 0x1004, 0x2020, 0x10]) | r.choice([0, 0, 0x40, 0x100, 0x80]) | r.choice([0, 0x20, 0x4]))
    wr(u, ios + 0x14, 'I', r.choice([0, 6, 2, 17, 36, 37, 50, 0xFFFFFFFF]))
def dbl(r):
    v = r.choice([0.0, -0.0, 1.5, -2.25, 123456.789, 1e10, 1e35, 1e36, -3e40, 1e300, 1e-30, 1e-35, 1e-36, 2.5e-300, float('inf'), float('nan'), 1e15, 9.99999e34])
    if r.random() < 0.3: v = r.uniform(-1e6, 1e6) * 10 ** r.randrange(-60, 60)
    return list(struct.unpack('<II', struct.pack('<d', v)))
def ftext(r):
    t = r.choice(['', '-', '+']) + ''.join(r.choice('0123456789') for _ in range(r.randrange(1, 12)))
    if r.random() < 0.7: t += '.' + ''.join(r.choice('0123456789') for _ in range(r.randrange(0, 8)))
    if r.random() < 0.4: t += r.choice('eE') + r.choice('+-') + '0' + str(r.randrange(10, 99))
    return t.encode()
def _fput(r, u):
    t = ftext(r); u.mem_write(OBUF, t + b'\0')
    return [NP, RES2, r.getrandbits(32), OSS + 4, OSS + 0x4C, r.getrandbits(32), OBUF, r.choice([0, 0, 10, 20]), r.choice([0, 0, 10]), r.choice([0, 0, 3, 14]), len(t)]
def e(fn): return lambda r, u: (fp_env(r, u), fn(r, u))[1]
CASES += [
    C5(0x0179E0, 'NumPut_Fput', e(_fput), None, n=1500),
    C5(0x0175D0, 'NumPut_DoPutDouble', e(lambda r, u: [NPUT, RES2, r.getrandbits(32), OSS + 4, OSS + 0x4C, r.getrandbits(32)] + dbl(r)), {'ecx': 0}, n=1500),
    C5(0x017780, 'NumPut_DoPutLongDouble', e(lambda r, u: [NPUT, RES2, r.getrandbits(32), OSS + 4, OSS + 0x4C, r.getrandbits(32)] + dbl(r)), {'ecx': 0}, n=800),
]
