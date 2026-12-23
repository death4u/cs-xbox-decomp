"""w53: PM_ParticleLine, PM_DrawBBox, PF_Time"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i, ftramp, FT_O, OUTF
CASES = []
V = SCRATCH + 0x100
def v3(r, u, a, k=200.0): wr(u, a, 'fff', *[r.uniform(-k, k) for _ in range(3)])
def _line(r, u):
    s = Stubs(u); s.add(0x024A90, ['s0*12', 's1', 's2', 's3', 's4'])
    v3(r, u, V); v3(r, u, V + 0x10, r.choice([0.5, 3.0, 40.0]))
    for i in range(3): wr(u, V + 0x10 + 4 * i, 'f', struct.unpack('<f', u.mem_read(V + 4 * i, 4))[0] + struct.unpack('<f', u.mem_read(V + 0x10 + 4 * i, 4))[0] * r.choice([1, 0, 0.01]))
    return [V, V + 0x10, r.randrange(-5, 70000), f2i(r.uniform(0, 10)), f2i(r.choice([0.0, 1.0, 2.7, -3.5, 40.2]))]
CASES.append(dict(orig=0x074A70, new='PM_ParticleLine', args=_line, orig_regs={'esi': 0, 'eax': 1}, out=[logout(0x60)], n=300))
def _bbox(r, u):
    s = Stubs(u); s.add(0x024A90, ['s0*12', 's1', 's2', 's3', 's4'])
    k = r.choice([1.0, 3.0, 8.0]); wr(u, V, 'fff', *[-r.uniform(0, k) for _ in range(3)]); wr(u, V + 0x10, 'fff', *[r.uniform(0, k) for _ in range(3)]); v3(r, u, V + 0x20, 1000.0)
    return [V, V + 0x10, V + 0x20, r.randrange(0, 255), f2i(r.uniform(0, 10))]
CASES.append(dict(orig=0x074B30, new='PM_DrawBBox', args=_bbox, orig_regs={'edx': 0, 'ecx': 1, 'eax': 2}, out=[logout(0x60)], n=200))
def _time(r, u):
    s = Stubs(u); s.add(0x0AC240, [], st0=r.uniform(0, 1e5)); ftramp(u, 0x0766B0, 'PF_Time'); return []
CASES.append(dict(orig=FT_O, new='w3_ftramp', args=_time, out=[(OUTF, 4, 'f32')], n=20))
