"""w14util: helpers for the w14 tests (engine subsystems).  dtramp(u, orig, new): test a function returning st0 with
orig=DT_O, new='w14_dtramp', out=[DT_OUT] (the 80-bit result)."""
import struct
from w3lib import wr, flush, sym
from difftest import SCRATCH
SAVE, TGT, OUT80 = SCRATCH + 0xF918, SCRATCH + 0xF91C, SCRATCH + 0xF920
DT_O = SCRATCH + 0xF940
DT_OUT = (OUT80, 10, 'bytes')
def dtramp(u, orig, new):
    rel = orig - (DT_O + 6 + 5)
    code = b'\x8f\x05' + struct.pack('<I', SAVE) + b'\xe8' + struct.pack('<i', rel) + b'\xdb\x3d' + struct.pack('<I', OUT80) \
        + b'\xff\x35' + struct.pack('<I', SAVE) + b'\xc3'
    u.mem_write(DT_O, code); flush(u, DT_O, len(code)); wr(u, TGT, 'I', sym(new))
class Strs:
    def __init__(self, u, base=SCRATCH + 0x10000): self.u = u; self.p = base
    def add(self, s):
        if isinstance(s, str): s = s.encode()
        a = self.p; self.u.mem_write(a, s + b'\0'); self.p += (len(s) + 4) & ~3; return a
