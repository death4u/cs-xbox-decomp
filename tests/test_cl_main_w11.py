import struct
from difftest import SCRATCH
from w11util import *
I = lambda *v: struct.pack('<%di' % len(v), *v)
F = lambda *v: struct.pack('<%df' % len(v), *v)
def fragsize(r, u):
    u.mem_write(SCRATCH + 0x100, I(r.choice([5, 5, 4, 3])))
    u.mem_write(0x371C78, F(r.choice([r.uniform(0, 2000), 16.0, 1024.0, 15.9, float('nan'), r.uniform(16, 1100)])))
    return [SCRATCH + 0x100]
CASES = [
    dict(orig=0x027280, new='w11c_CL_GetFragmentSize', args=fragsize, ret='eax', n=300),
]
