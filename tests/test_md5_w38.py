"""w38: md5.c"""
from difftest import SCRATCH
CASES = []
C = SCRATCH + 0x5000
def _init(r, u):
    u.mem_write(C, bytes(r.randrange(256) for _ in range(0x60)))
    return [C]
CASES.append(dict(orig=0x0411F0, new='MD5Init', args=_init, orig_regs={'eax': 0}, out=[(C, 0x60, 'bytes')], n=20))
