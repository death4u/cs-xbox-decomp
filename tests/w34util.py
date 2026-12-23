"""w34util: helpers for w34's save game tests.
FakeFS(st, u, files): a fake IFileSystem (thiscall slots) over a dict name -> bytes; written data goes to WBUF
(records: handle, size, data) and every call is logged by the W8Stubs.  Heap(st, u): a bump allocator for the
original malloc / free (22D86A / 22C609; the decompiled C calls the same addresses) far from the scratch log."""
import struct
from difftest import SCRATCH
from w3lib import wr, cstr, fake
WBUF = SCRATCH + 0x40000         # FakeFS writes: dword cursor, then records
WBUF_OUT = (WBUF, 0x8000, 'bytes')
FSOBJ, FSVT, NAMES = SCRATCH + 0x2F00, SCRATCH + 0x3000, SCRATCH + 0x48000
HEAP = SCRATCH + 0x200000
HEAP_OUT = lambda n=0x1000: (HEAP, n, 'bytes')
def zero(u, a, n): u.mem_write(a, b'\0' * n)
class FakeFS:
    def __init__(self, st, u, files=None, times=None, find=None, base=40):
        self.u = u; self.files = dict(files or {}); self.times = times or {}; self.find = list(find or [])
        self.h = {}; self.nh = 0; self.fi = 0; self.nowrite = False
        zero(u, WBUF, 0x8000); zero(u, NAMES, 0x4000); wr(u, WBUF, 'I', 4)
        wr(u, FSOBJ, 'I', FSVT)
        for k in range(0x40): wr(u, FSVT + 4 * k, 'I', fake(base + k))
        wr(u, 0x438C28, 'I', FSOBJ)
        def slot(off, args, n, fn):
            st.add(fake(base + off // 4), ['ecx'] + args, retn=4 * n, fn=fn)
        slot(0x18, ['s0$', 's1'], 2, None)
        slot(0x1C, ['s0$', 's1'], 2, None)
        slot(0x2C, ['s0$', 's1$', 's2'], 3, self.open)
        slot(0x30, ['s0'], 1, None)
        slot(0x34, ['s0', 's1', 's2'], 3, self.seek)
        slot(0x38, ['s0'], 1, self.tell)
        slot(0x3C, ['s0'], 1, lambda uc, rg, esp: len(self.files[self.h[self.arg(esp, 0)][0]]) if self.arg(esp, 0) in self.h else 0)
        slot(0x40, ['s0$'], 1, lambda uc, rg, esp: self.times.get(cstr(uc, self.arg(esp, 0)).decode('latin-1'), 0))
        slot(0x54, ['s1', 's2'], 3, self.read)
        slot(0x58, ['s1', 's2'], 3, self.write)
        slot(0x6C, ['s0$'], 2, self.findfirst)
        slot(0x70, ['s0'], 1, self.findnext)
    def arg(self, esp, i): return struct.unpack('<I', self.u.mem_read(esp + 4 + 4 * i, 4))[0]
    def open(self, uc, rg, esp):
        name = cstr(uc, self.arg(esp, 0)).decode('latin-1'); mode = cstr(uc, self.arg(esp, 1))
        if b'w' in mode or b'a' in mode:
            if self.nowrite: return 0
            if b'w' in mode or name not in self.files: self.files[name] = b''
        elif name not in self.files: return 0
        self.nh += 1; hd = 0x100 + self.nh; self.h[hd] = [name, 0]; return hd
    def seek(self, uc, rg, esp):
        hd, pos, t = self.arg(esp, 0), struct.unpack('<i', uc.mem_read(esp + 8, 4))[0], self.arg(esp, 2)
        if hd in self.h: self.h[hd][1] = pos if t == 0 else self.h[hd][1] + pos if t == 1 else len(self.files[self.h[hd][0]]) + pos
    def tell(self, uc, rg, esp):
        hd = self.arg(esp, 0); return self.h[hd][1] if hd in self.h else 0
    def read(self, uc, rg, esp):
        buf, n, hd = self.arg(esp, 0), self.arg(esp, 1), self.arg(esp, 2)
        if hd not in self.h or n > 0x100000: return 0
        nm, p = self.h[hd]; d = self.files[nm][p:p + n]; uc.mem_write(buf, d); self.h[hd][1] += len(d); return len(d)
    def write(self, uc, rg, esp):
        buf, n, hd = self.arg(esp, 0), self.arg(esp, 1), self.arg(esp, 2)
        d = bytes(uc.mem_read(buf, min(n, 0x4000))) if n else b''
        if hd in self.h:
            nm, p = self.h[hd]; f = self.files[nm]; self.files[nm] = f[:p] + d + f[p + len(d):]; self.h[hd][1] += len(d)
        cur = struct.unpack('<I', uc.mem_read(WBUF, 4))[0]
        rec = struct.pack('<II', hd, n) + d
        if cur + len(rec) < 0x8000: uc.mem_write(WBUF + cur, rec); wr(uc, WBUF, 'I', cur + len(rec))
        return n
    def name(self, uc):
        if self.fi >= len(self.find): return 0
        p = NAMES + 0x200 * (self.fi % 32); uc.mem_write(p, self.find[self.fi].encode('latin-1') + b'\0'); self.fi += 1; return p
    def findfirst(self, uc, rg, esp):
        wr(uc, self.arg(esp, 1), 'i', 0x55); self.fi = 0; return self.name(uc)
    def findnext(self, uc, rg, esp): return self.name(uc)
class Heap:
    def __init__(self, st, u, clear=0x10000):
        self.p = HEAP; zero(u, HEAP, clear); zero(u, SCRATCH + 0xBF00, 0x100)
        def m(uc, rg, esp):
            n = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]; p = self.p; self.p = (p + n + 15) & ~15
            uc.mem_write(p, b'\xCD' * min(n, 0x100)); return p
        st.add(0x22D86A, ['s0'], fn=m); st.add(0x22C609, ['s0'])
