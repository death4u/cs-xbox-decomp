from difftest import SCRATCH
from test_world import make_hull, H
import struct
MODEL, P = SCRATCH + 0xA000, SCRATCH + 0x9800
F = lambda *v: struct.pack('<%df' % len(v), *v)
def world(r, u):
    make_hull(r, u)
    u.mem_write(MODEL + 0xD0, bytes(u.mem_read(H, 40))); u.mem_write(0x778A68, struct.pack('<I', MODEL))
def _trace(r, u):
    world(r, u); u.mem_write(P, F(*[r.uniform(-400, 400) for _ in range(6)])); return [P, P + 12, P + 24]
def _chase(r, u):
    world(r, u)
    u.mem_write(0x74A120, F(r.uniform(-89, 89), r.uniform(-180, 180), r.uniform(-10, 10)))
    u.mem_write(0x6E7A90, F(*[r.uniform(-300, 300) for _ in range(3)]))
    for a in (0x3718A8, 0x3718BC, 0x3718D0): u.mem_write(a, F(r.uniform(-100, 100)))
    return []
CASES = [
    dict(orig=0x01DB60, new='TraceLine', args=_trace, orig_regs={'esi': 2}, out=[(P + 24, 12, 'f32')], n=300),
    dict(orig=0x01DC00, new='Chase_Update', args=_chase, out=[(0x6E7A90, 16, 'f32'), (0x7D6C90, 12, 'f32')], n=400),
]
