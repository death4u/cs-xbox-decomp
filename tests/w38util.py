"""w38util: helpers for w38's tests (builds on w34util).  Heap38: w34's bump allocator, but malloc returns NULL
for sizes above `fail` (the out-of-memory paths)."""
import struct
from w34util import HEAP, zero
from difftest import SCRATCH
class Heap38:
    def __init__(self, st, u, clear=0x10000, fail=0x100000):
        self.p = HEAP; zero(u, HEAP, clear); zero(u, SCRATCH + 0xBF00, 0x100)
        def m(uc, rg, esp):
            n = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
            if n > fail: return 0
            p = self.p; self.p = (p + n + 15) & ~15
            uc.mem_write(p, b'\xCD' * min(n, 0x100)); return p
        st.add(0x22D86A, ['s0'], fn=m); st.add(0x22C609, ['s0'])
