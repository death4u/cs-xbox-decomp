"""w9util: test helpers for the SXWad reader (agent w9): a fake disc file behind the original XAPI calls, a large
test heap, SXWad archive builder, and running original functions during a case's setup."""
import struct, zlib
from unicorn.x86_const import *
from difftest import SCRATCH, STACK_TOP, RET
from w3lib import Stubs, sym, flush, wr, LOG, logout
from w4util import jmp
HEAP = 0x0C400000; HEAPSZ = 0x100000; FREELOG = 0x0C3F0000
FILE = 0x0C100000           # the disc file's bytes
ST = SCRATCH + 0xE800        # fake XAPI state: [0] file size, [4] next event handle, [8] GetLastError value, [C] fail mask
def heap(u):
    jmp(u, 0x22D86A, sym('w9_test_malloc')); jmp(u, 0x22C609, sym('w9_test_free'))
    jmp(u, 0x202E9A, sym('w9_test_xmemalloc@8') if 0 else sym('w9_test_xmemalloc')); jmp(u, 0x202F3A, sym('w9_test_xmemfree'))
    for a in (0x22D86A, 0x22C609, 0x202E9A, 0x202F3A): flush(u, a, 5)
    u.mem_write(HEAP, b'\0' * HEAPSZ); u.mem_write(FREELOG, b'\0' * 0x1000)
HEAPOUT = [(HEAP, HEAPSZ, 'bytes'), (FREELOG, 0x1000, 'bytes')]
def rd(u, a, n=4): return struct.unpack('<I', u.mem_read(a, 4))[0]
def xapi(u, data, handle=0x4400, fail=0, lasterr=997):
    """the original XAPI file calls -> a fake file holding data; fail: bit i makes the i-th ReadFile fail (returning 0,
    GetLastError -> lasterr)"""
    u.mem_write(FILE, data); wr(u, ST, 'IIII', len(data), 0x5500, lasterr, fail)
    s = Stubs(u)
    s.add(0x1FE8E5, ['s0$', 's1', 's2', 's4', 's5'], retn=28, eax=handle)
    s.add(0x1FF2B7, ['s0', 's1'], retn=8, fn=lambda uc, r, sp: rd(uc, ST))
    def ev(uc, r, sp):
        h = rd(uc, ST + 4); wr(uc, ST + 4, 'I', h + 1); return h
    s.add(0x2009BD, ['s0', 's1', 's2', 's3'], retn=16, fn=ev)
    def read(uc, r, sp):
        h, buf, n, got, ov = [rd(uc, sp + 4 + 4 * i) for i in range(5)]
        k = rd(uc, ST + 0x10); wr(uc, ST + 0x10, 'I', k + 1)
        off = rd(uc, ov + 8) if ov else 0
        size = rd(uc, ST)
        c = max(0, min(n, size - off))
        if c: uc.mem_write(buf, bytes(uc.mem_read(FILE + off, c)))
        if (rd(uc, ST + 0xC) >> k) & 1:
            if ov: wr(uc, ov, 'II', 0x103, c)
            return 0
        if got: wr(uc, got, 'I', c)
        if ov: wr(uc, ov, 'II', 0, c)
        return 1
    s.add(0x1FED71, ['s0', 's1', 's2', 's4*20'], retn=20, fn=read)
    def gor(uc, r, sp):
        h, ov, got, w = [rd(uc, sp + 4 + 4 * i) for i in range(4)]
        if rd(uc, ov) == 0x103: wr(uc, ov, 'I', 0)
        wr(uc, got, 'I', rd(uc, ov + 4)); return 1
    s.add(0x2019E9, ['s0', 's1*20', 's3'], retn=16, fn=gor)
    s.add(0x20197C, [], retn=0, fn=lambda uc, r, sp: rd(uc, ST + 8))
    s.add(0x200A1E, ['s0'], retn=4, eax=1)
    s.add(0x200A3E, ['s0'], retn=4, eax=1)
    s.add(0x1FF2F2, ['s0'], retn=4, eax=1)
    s.add(0x200AF2, ['s0', 's1'], retn=8, eax=0)
    s.add(0x200B04, ['s0'], retn=4, fn=lambda uc, r, sp: uc.emu_stop())
    return s
XOUT = [logout(0x60)]
def sxwad(r, n=None, longnames=False, flags=None, big=False):
    """a random .SXWad archive: (bytes, [(name, data, size_field)])"""
    n = n if n is not None else r.choice([0, 1, 2, 5, 20, 60])
    ents = []; names = set()
    for i in range(n):
        while True:
            ln = r.randrange(100, 250) if longnames else r.randrange(1, 30)
            nm = ''.join(r.choice('abcxyz019_.\\') for _ in range(ln))
            if nm not in names: break
        names.add(nm)
        sz = r.choice([0, 1, 100, 3000, r.randrange(70000), r.randrange(300000)] if big else [0, 1, 100, 3000, r.randrange(20000)])
        data = bytes(r.choice(b'aaaabcd\0\1') for _ in range(min(sz, 4000))) * (sz // 4000 + 1)
        data = data[:sz] if r.random() < 0.7 else bytes(r.randrange(256) for _ in range(min(sz, 5000)))
        ents.append([nm, data, len(data) if r.random() > 0.05 else 0xFFFFFFFF])
    table = b''
    for nm, data, sf in ents:
        nb = nm.encode(); table += struct.pack('<4I', sf, 0, 0, len(nb)) + nb.ljust((len(nb) + 4) & ~3, b'\0')
    off = 16 + len(table); off = (off + 0x7FF) & ~0x7FF if r.random() < 0.5 else off
    blob = bytearray(); recs = []
    for nm, data, sf in ents:
        c = zlib.compress(data, r.choice([1, 6, 9]))
        if r.random() < 0.5: pad = (-(off + len(blob))) & 0x7FF; blob += bytes(pad)
        recs.append((sf, len(c), off + len(blob))); blob += c
    table = b''
    for (nm, data, sf), (s2, cs, o) in zip(ents, recs):
        nb = nm.encode(); table += struct.pack('<4I', sf, cs, o, len(nb)) + nb.ljust((len(nb) + 4) & ~3, b'\0')
    fl = flags if flags is not None else r.choice([0, 0, 0, 1, 2, 3])
    hdr = struct.pack('<4I', 1, n, 16 + len(table), fl)
    data = hdr + table
    data = data + bytes(off - len(data)) + bytes(blob)
    return data, ents
OBJ = SCRATCH + 0x20000
PATH = SCRATCH + 0x21000
def call(u, addr, args, regs=None):
    """runs an original function during setup (stack below the one difftest uses)"""
    sp = STACK_TOP - 0x8000
    for a in reversed(args): sp -= 4; u.mem_write(sp, struct.pack('<I', a & 0xFFFFFFFF))
    sp -= 4; u.mem_write(sp, struct.pack('<I', RET))
    R = {'eax': UC_X86_REG_EAX, 'ecx': UC_X86_REG_ECX, 'edx': UC_X86_REG_EDX, 'ebx': UC_X86_REG_EBX, 'esi': UC_X86_REG_ESI, 'edi': UC_X86_REG_EDI}
    for k, v in (regs or {}).items(): u.reg_write(R[k], v & 0xFFFFFFFF)
    u.reg_write(UC_X86_REG_ESP, sp)
    u._p4_stopped = False
    u.emu_start(addr, RET, timeout=20_000_000, count=200_000_000)
    import os
    if os.environ.get('DIFFTEST_STRICT', '1') != '0' and u.reg_read(UC_X86_REG_EIP) != RET and not u._p4_stopped:
        raise RuntimeError('setup call %06X stopped at %08X before returning' % (addr, u.reg_read(UC_X86_REG_EIP)))
    return u.reg_read(UC_X86_REG_EAX)
def opened(r, u, **kw):
    """the original constructs and opens a random archive at OBJ; returns its entries"""
    heap(u)
    data, ents = sxwad(r, **kw)
    xapi(u, data)
    u.mem_write(PATH, b'D:\\maps\\de_dust.sxwad\0')
    call(u, 0x1FBB10, [OBJ, PATH])
    u.mem_write(LOG, b'\0' * 4)
    return ents
OBJOUT = [(OBJ, 0x2C4, 'bytes')]
