"""w53: PF_GetAimVector"""
import struct, zlib
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i
CASES = []
EDS = SCRATCH + 0x10000; OUT = SCRATCH + 0x100
def _aim(r, u):
    s = Stubs(u); n = r.randrange(0, 8); wr(u, 0x62B418, 'i', n); wr(u, 0x62B420, 'I', EDS)
    mode = r.choice([0, 1, 2])
    def mv(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]; e = bytes(uc.mem_read(rg['edx'], 12))
        k = zlib.crc32(e) % (n + 2) if mode else 0
        uc.mem_write(p, bytes(0x30) + struct.pack('<II', EDS + 0x318 * k if k < n else 0, 0)); return p
    s.add(0x0B8EF0, ['edx*12', 's1*12'], fn=mv)
    u.mem_write(EDS, bytes(0x318 * 8))
    for i in range(n):
        e = EDS + 0x318 * i
        wr(u, e + 0x88, 'fff', *[r.uniform(-500, 500) for _ in range(3)])
        wr(u, e + 0x15C, 'ffffff', *[r.uniform(-30, 0) for _ in range(3)], *[r.uniform(0, 30) for _ in range(3)])
        wr(u, e + 0x1F4, 'fff', 0.0, 0.0, r.choice([0.0, 17.0]))
        wr(u, e + 0x1EC, 'f', r.choice([2.0, 2.0, 1.0, 0.0])); wr(u, e + 0x224, 'i', r.choice([0, 0, 0x2000]))
        wr(u, e + 0x22C, 'i', r.choice([0, 1, 2]))
    f = [r.uniform(-1, 1) for _ in range(3)]; l = sum(x * x for x in f) ** 0.5 or 1; wr(u, 0x63B028, 'fff', *[x / l for x in f])
    wr(u, 0x379738, 'f', r.choice([0.0, 0.5, 0.9, 0.99, -1.0]))
    u.mem_write(OUT, b'\x55' * 12)
    ent = r.choice([0] + [EDS + 0x318 * i for i in range(n)]) if n else r.choice([0, EDS])
    if ent == EDS and not n: wr(u, EDS + 0x224, 'i', r.choice([0, 0x2000]))
    return [ent, f2i(1.0), OUT]
CASES.append(dict(orig=0x0795F0, new='PF_GetAimVector', args=_aim, out=[(OUT, 12, 'bytes'), logout(16)], n=1000))
