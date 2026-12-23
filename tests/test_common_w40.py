"""w40: common.c COM_Munge / COM_UnMunge 1-3"""
from difftest import SCRATCH
from w3lib import wr
CASES = []
O = SCRATCH + 0x5000
def _m(r, u):
    n = r.choice([0, 1, 3, 4, 7, 8, 16, 33, 64, 255, 300])
    off = r.randrange(4)
    u.mem_write(O, bytes(r.randrange(256) for _ in range(320)))
    return [O + off, n, r.choice([0, 1, 255, r.randrange(1 << 32), -1 & 0xFFFFFFFF, r.randrange(256)])]
for a, n in [(0x040050, 'COM_Munge'), (0x040140, 'COM_UnMunge'), (0x040240, 'COM_Munge2'), (0x040330, 'COM_UnMunge2'),
             (0x040430, 'COM_Munge3'), (0x040520, 'COM_UnMunge3')]:
    CASES.append(dict(orig=a, new=n, args=_m, orig_regs={'eax': 1}, out=[(O, 320, 'bytes')], n=200))
