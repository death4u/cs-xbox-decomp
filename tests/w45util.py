"""w45util: a call log without the w3lib record cap (agent w45).  big(s, addr, args) stubs addr like Stubs.add and also
appends (stub number, the logged argument bytes) to BIG; compare with bigout()."""
import struct
from difftest import SCRATCH
from w3lib import R
BIG = SCRATCH + 0x200000
BIGMAX = 0x40000
def bigreset(u): u.mem_write(BIG, b'\0' * 4)
def big(s, addr, args, eax=0):
    k = s.n
    def fn(uc, regs, esp):
        rec = struct.pack('<I', k + 1)
        for a in args:
            n = None
            if '*' in a: a, n = a.split('*'); n = int(n, 0)
            v = regs[a] if a in R else struct.unpack('<I', uc.mem_read(esp + 4 + 4 * int(a[1:]), 4))[0]
            rec += bytes(uc.mem_read(v, n)) if n else struct.pack('<I', v)
        pos = struct.unpack('<I', uc.mem_read(BIG, 4))[0]
        if pos + len(rec) <= BIGMAX - 4:
            uc.mem_write(BIG + 4 + pos, rec); uc.mem_write(BIG, struct.pack('<I', pos + len(rec)))
    s.add(addr, [], eax=eax, fn=fn)
def bigout(n=BIGMAX): return (BIG, n, 'bytes')
