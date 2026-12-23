"""w18util.py: a call tracer for w18's tests.  stub(u, addr, id, logs, rets, pops, fpu) replaces the original function
at addr with machine code that appends id and the logged values (dwords) to a transcript and returns the next value
of rets (the last one repeats).  logs: 'eax'..'edi' = a register at entry, 's0', 's1'.. = a stack argument, 'z0'.. = 16 bytes at the pointer in a stack argument,
'm:0xADDR' = the dword at ADDR, 'd:0xADDR' = the double at ADDR (two dwords).  fpu: None, 'fld1' or 'fldz' (st0 result).
The transcript is cleared by clear_trace (call it first in a test's setup)."""
import struct
from w4util import jmp, sym
TBASE = 0x0C0E0000; TSIZE = 0x8000; TLEN = 0x0C0C0FFC; CODE = 0x0C0D0000; CNT = 0x0C0C5000; TAB = 0x0C0C6000
TRACEOUT = [(TBASE, TSIZE, 'bytes'), (TLEN, 4, 'bytes')]
REGS = dict(eax=0, ecx=1, edx=2, ebx=3, esp=4, ebp=5, esi=6, edi=7)
_slots = {}
P = lambda v: struct.pack('<I', v & 0xFFFFFFFF)
_saved = {}
def _flush(u, a):
    # Unicorn keeps translated blocks of patched code: drop them, or a restored function still runs as its stub
    try: u.ctl_remove_cache(a & ~0xFFF, (a & ~0xFFF) + 0x2000)
    except Exception: pass
def clear_trace(u):
    """clears the transcript and undoes every stub (code patches outlive difftest's reset: a stubbed C function
    would stay a stub in later cases).  Call it first in every w18 test setup."""
    for a, b in _saved.items(): u.mem_write(a, b); _flush(u, a)
    u.mem_write(TBASE, b'\0' * TSIZE); u.mem_write(TLEN, b'\0' * 4); u.mem_write(CNT, b'\0' * 0x1000)
    _slots.clear()   # every stub is undone: its slot can be reused (several test files in one process exceed 64)
def _put():   # [TBASE + len] = eax; len += 4 (ecx preserved)
    return b'\x51\x8b\x0d' + P(TLEN) + b'\x89\x81' + P(TBASE) + b'\x83\x05' + P(TLEN) + b'\x04\x59'
def stub(u, addr, id, logs=(), rets=(0,), pops=0, fpu=None):
    k = _slots.setdefault(addr, len(_slots)); assert k < 64
    c = b'\x50'                                   # push eax (the entry value, for 'eax' logs)
    c += b'\xb8' + P(id) + _put()
    for l in logs:
        if l in REGS:
            c += b'\x8b\x04\x24' if l == 'eax' else b'\x89' + bytes([0xC0 | (REGS[l] << 3)])
        elif l[0] == 's': c += b'\x8b\x44\x24' + bytes([8 + 4 * int(l[1:])])
        elif l.startswith('r:'):   # 'r:edi': the string a register points to (16 bytes, zero after its NUL)
            c += b'\x56\x51\x52' + b'\x89' + bytes([0xC0 | (REGS[l[2:]] << 3) | 6]) + b'\x8b\x0d' + P(TLEN) + b'\xb2\xff'
            for j in range(16):
                c += b'\x8a\x46' + bytes([j]) + b'\x20\xd0\x88\x81' + P(TBASE + j) + b'\xf6\xd8\x18\xe4\x20\xe2'
            c += b'\x83\x05' + P(TLEN) + b'\x10\x5a\x59\x5e'
            continue
        elif l[0] == 'z':     # 'zN': the string the pointer in stack argument N points to (16 bytes, zero after its NUL)
            c += b'\x56\x51\x52\x8b\x74\x24' + bytes([20 + 4 * int(l[1:])]) + b'\x8b\x0d' + P(TLEN) + b'\xb2\xff'
            for j in range(16):
                c += b'\x8a\x46' + bytes([j]) + b'\x20\xd0\x88\x81' + P(TBASE + j) + b'\xf6\xd8\x18\xe4\x20\xe2'
            c += b'\x83\x05' + P(TLEN) + b'\x10\x5a\x59\x5e'
            continue
        elif l[0] == 'm': c += b'\xa1' + P(int(l[2:], 16))
        elif l[0] == 'd':
            a = int(l[2:], 16); c += b'\xa1' + P(a) + _put() + b'\xa1' + P(a + 4)
        c += _put()
    c += b'\x58'                                  # pop eax
    c += b'\xa1' + P(CNT + 4 * k) + b'\xff\x05' + P(CNT + 4 * k) + b'\x8b\x04\x85' + P(TAB + 0x100 * k)
    if fpu == 'fld1': c += b'\xd9\xe8'
    elif fpu == 'fldz': c += b'\xd9\xee'
    c += (b'\xc2' + struct.pack('<H', pops)) if pops else b'\xc3'
    assert len(c) <= 0x400
    rets = list(rets) + [rets[-1]] * (64 - len(rets))
    u.mem_write(TAB + 0x100 * k, b''.join(P(v) for v in rets[:64]))
    if addr not in _saved: _saved[addr] = bytes(u.mem_read(addr, 5))
    u.mem_write(CODE + 0x400 * k, c); jmp(u, addr, CODE + 0x400 * k); _flush(u, addr); _flush(u, CODE + 0x400 * k)
def fld1(u, addr):
    """a st0-returning original -> fld1; ret (Sys_FloatTime)"""
    u.mem_write(addr, b'\xd9\xe8\xc3')
def stubc(u, addr, name, id, logs=(), rets=(0,), pops=0, fpu=None, clogs=None):
    """stub the original at addr and w18's C of it (symbol name), for callers whose C calls w18's own function"""
    stub(u, addr, id, logs, rets, pops, fpu)
    try: s = sym(name)
    except KeyError: return
    stub(u, s, id, logs if clogs is None else clogs, rets, 0, fpu)   # clogs: the C's (cdecl) view of register arguments
