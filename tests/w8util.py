"""w8util: helpers for the w8 tests (start-up chain).  W8Stubs is w3lib's Stubs with `rid` (the log record id):
own(addr, args, name, cargs) stubs an original AND w8's own C version of it (by symbol, cdecl arguments) under one
record id, so a caller's test sees the same log whichever of the two its code calls."""
import struct, zlib
from unicorn.x86_const import *
from unicorn import UC_HOOK_CODE
import w3lib
from w3lib import Stubs, TRAMP, LOG, LOGSZ, R, cstr, flush, _hooks, _patched, sym, wr, logout, fake
from difftest import SCRATCH
class W8Stubs(Stubs):
    def add(self, addr, args=(), retn=0, eax=0, st0=None, fn=None, rid=None):
        u = self.u; slot = self.n; self.n += 1
        k = slot if rid is None else rid
        t = TRAMP + 0x20 * slot
        code = b'\xa1' + struct.pack('<I', t + 0x1C)
        if st0 is not None: code += b'\xd9\x05' + struct.pack('<I', t + 0x18)
        code += (b'\xc2' + struct.pack('<H', retn)) if retn else b'\xc3'
        u.mem_write(t, code); u.mem_write(t + 0x18, struct.pack('<fI', st0 or 0.0, eax & 0xFFFFFFFF)); flush(u, t, 0x20)
        if addr not in _patched: _patched[addr] = bytes(u.mem_read(addr, 5))
        u.mem_write(addr, b'\xe9' + struct.pack('<i', t - (addr + 5))); flush(u, addr, 5)
        def cb(uc, address, size, ud):
            esp = uc.reg_read(UC_X86_REG_ESP)
            rec = struct.pack('<I', k + 1)
            for a in args:
                if a.startswith('f:'): continue
                n = None; st = a.endswith('$'); a = a.rstrip('$')
                if '*' in a: a, n = a.split('*'); n = int(n, 0)
                off = 0
                if '+' in a: a, off = a.split('+'); off = int(off, 0)
                v = uc.reg_read(R[a]) if a in R else struct.unpack('<I', uc.mem_read(esp + 4 + 4 * int(a[1:]), 4))[0]
                v = (v + off) & 0xFFFFFFFF
                rec += struct.pack('<I', zlib.crc32(cstr(uc, v))) if st else bytes(uc.mem_read(v, n)) if n else struct.pack('<I', v)
            cnt = struct.unpack('<I', uc.mem_read(LOG, 4))[0]
            if cnt < 0x60: uc.mem_write(LOG + 4 + LOGSZ * cnt, rec[:LOGSZ].ljust(LOGSZ, b'\0'))
            uc.mem_write(LOG, struct.pack('<I', cnt + 1))
            if fn:
                e = fn(uc, {r: uc.reg_read(R[r]) for r in R}, esp)
                if e is not None: uc.mem_write(t + 0x1C, struct.pack('<I', e & 0xFFFFFFFF))
        _hooks.append(u.hook_add(UC_HOOK_CODE, cb, begin=t, end=t))
        return self
    def own(self, addr, args, name, cargs=None, retn=0, eax=0, fn=None):
        """stub the original (args in its convention, callee pops retn) and w8's C `name` (cdecl, cargs)"""
        k = self.n
        self.add(addr, args, retn=retn, eax=eax, fn=fn, rid=k)
        self.add(sym(name), cargs if cargs is not None else args if all(a.startswith('s') for a in args) else ['s%d' % i for i in range(len(args))], eax=eax, fn=fn, rid=k)
        return self
