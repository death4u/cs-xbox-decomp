from difftest import SCRATCH
from w5util import st0_thunk, THUNK, ST0OUT
import struct
F = lambda *v: struct.pack('<%df' % len(v), *v)
def _ring(r, u):
    size = r.choice([8, 13, 64, 100])
    cnt = r.randrange(size + 1); w = r.randrange(size)
    rb = SCRATCH + 0x1000
    u.mem_write(rb, struct.pack('<4i', cnt, r.randrange(size), w, size) + bytes(r.randrange(256) for _ in range(size)))
    n = r.choice([0, 1, 3, r.randrange(size + 1), r.randrange(3 * size)])
    u.mem_write(SCRATCH, bytes(r.randrange(256) for _ in range(n)))
    return [SCRATCH, rb, n]
def _dtime(r, u):
    u.mem_write(0x3718EC, F(r.choice([1.0, 0.5, r.uniform(0.1, 4)]))); u.mem_write(0x6CE040, struct.pack('<d', r.uniform(0, 5000)))
    st0_thunk(u, 0x01DE10); return []
HIST = 0x3AAD48
def _interp(r, u):
    rt = r.uniform(10, 1000); u.mem_write(0x6CE040, struct.pack('<d', rt)); u.mem_write(0x3718EC, F(1.0))
    st = r.uniform(0, 5); u.mem_write(0x785460, F(st))
    u.mem_write(0x78545C, struct.pack('<I', r.choice([0, 0, 0, 1])))
    now = rt - st - 0.02
    t0 = now + r.uniform(-0.05, 0.1); step = r.choice([0.01, 0.02, 0.03, 0.0])
    nz = r.choice([31, 32, r.randrange(1, 32)])
    for i in range(32):
        b = bytearray(r.randrange(256) for _ in range(0x1B4))
        tm = 0.0 if i >= nz else t0 - i * step * r.uniform(0.5, 1.5)
        b[0:4] = F(tm)
        for off in (4, 0x5C, 0x68, 0x74, 0x1A4): b[off:off + 12] = F(*[r.uniform(-1000, 1000) for _ in range(3)])
        b[0x10:0x1C] = F(*[r.uniform(-180, 360) for _ in range(3)])
        u.mem_write(HIST + i * 0x1B4, bytes(b))
    u.mem_write(SCRATCH, bytes(r.randrange(256) for _ in range(0x100)))
    return [SCRATCH, SCRATCH + 0x200, SCRATCH + 0x210]
CASES = [
    dict(orig=0x01DD60, new='RingBuffer_Write', args=_ring, orig_regs={'ecx': 0}, out=[(SCRATCH + 0x1000, 0x80, 'bytes')], n=300),
    dict(orig=THUNK, new='w5_st0_CL_DemoTime', args=_dtime, out=ST0OUT, n=100),
    dict(orig=0x01DEB0, new='CL_DemoInterpolateView', args=_interp, out=[(SCRATCH, 0x100, 'bytes'), (SCRATCH + 0x200, 0x14, 'bytes'), (HIST, 0x1B4 * 32, 'bytes')], n=300),
]
