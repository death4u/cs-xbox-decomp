import struct
from difftest import SCRATCH
from w11util import *
I = lambda *v: struct.pack('<%di' % len(v), *v)
V = SCRATCH + 0x2000          # int slots for pointer arguments
def rbytes(r, n): return bytes(r.randrange(256) for _ in range(n))
def deltaheader(r, u):
    set_msg(u, rbytes(r, 16))
    u.mem_write(V, rbytes(r, 32)); u.mem_write(V, I(r.randrange(600)))
    u.mem_write(0x77F7BC, I(r.randrange(2)))
    return [V, V + 4, V + 8, V + 12, V + 16, r.randrange(2), V + 20]
def flush(r, u):
    # a stream of entity headers ending in a 0 word (random bits otherwise)
    data = bytearray(rbytes(r, r.randrange(4, 60)))
    if r.random() < 0.8: data += b'\0\0'
    set_msg(u, bytes(data), bitreading=r.random() < 0.5)
    u.mem_write(0x77F7BC, I(r.randrange(2))); u.mem_write(0x778A5C, I(r.randrange(1, 33)))
    u.mem_write(0x74A064, I(r.randrange(16)))
    clear_log(u)
    ret_ecx(u, 0x046070); stub(u, 0x0448F0, 'w11_ParseDelta'); stub(u, 0x040CE0, 'w11_nxprintf'); stub(u, 0x05BC40, 'w11_printf')
    return [r.randrange(2)]
CASES = [
    dict(orig=0x023400, new='CL_ParseDeltaHeader', args=deltaheader, orig_regs={'eax': 0, 'ebx': 1}, ret='eax',
         out=[(V, 24, 'bytes')] + MSGOUT, n=500),
    dict(orig=0x023510, new='CL_FlushEntityPacket', args=flush, ret=None,
         out=[(0x74A2A0, 0x1B60 * 16, 'bytes'), (0x74A05C, 4, 'bytes')] + MSGOUT + LOGOUT, n=300),
]
