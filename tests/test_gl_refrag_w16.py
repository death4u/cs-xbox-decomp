"""agent w16: gl_refrag.c / light styles (from 0x04B4D0)"""
from difftest import SCRATCH
from w3lib import Stubs, logout, wr
from w10env import run
EF, ENT, MODS, HEAD = SCRATCH + 0x1000, SCRATCH + 0x20000, SCRATCH + 0x400, SCRATCH + 0x100
def _store(r, u):
    s = Stubs(u); s.add(0x01C910, ['edi', 'esi'], eax=r.choice([0, 1, 1])); s.add(0x0AC090, ['s0$', 's1'])
    for m in range(3): wr(u, MODS + 0x188 * m + 0x44, 'i', m)
    n = r.randrange(0, 12); wr(u, 0x6E7FA0, 'i', 7); wr(u, 0x749D20, 'i', r.choice([0, 511, 512]))
    for i in range(6): wr(u, ENT + 0x74C * i + 0x70C, 'I', MODS + 0x188 * r.randrange(3)); wr(u, ENT + 0x74C * i + 0x71C, 'i', r.choice([7, 6, 0]))
    for i in range(n): wr(u, EF + 16 * i, 'IIII', 0, EF + 16 * (i + 1) if i + 1 < n else 0, ENT + 0x74C * r.randrange(6), 0)
    wr(u, HEAD, 'I', EF if n else 0)
    return [HEAD]
def _light(r, u):
    wr(u, 0x74A290, 'd', r.choice([0.0, r.uniform(0, 5000), 1e6 + 0.05]))
    for j in range(64):
        n = r.choice([0, 1, 5, 20, 63]); wr(u, 0x7863E0 + 0x44 * j, 'i', n); u.mem_write(0x7863E0 + 0x44 * j + 4, bytes(r.choice(b'abmz') for _ in range(64)))
    return []
CASES = [
    dict(orig=0x04B4D0, new='R_StoreEfrags', args=_store, orig_regs={'eax': 0}, out=[(ENT, 0x74C * 6, 'bytes'), logout(16)], n=300, run=run),
    dict(orig=0x04B550, new='R_AnimateLight', args=_light, out=[(0x6E7BA0, 256, 'bytes')], n=100, run=run),
]
import struct as _st
def fi(x): return _st.unpack('<I', _st.pack('<f', x))[0]
def _blend(r, u):
    wr(u, 0x5E4320, '4f', *[r.choice([0.0, 1.0, r.random()]) for _ in range(4)])
    return [fi(r.random()) for _ in range(3)] + [fi(r.choice([0.1, 0.5, r.random(), 1.0]))]
WM, NODES, LEAF, PLANES, SURFS, TI, DL = SCRATCH + 0x400, SCRATCH + 0x20000, SCRATCH + 0x22000, SCRATCH + 0x23000, SCRATCH + 0x24000, SCRATCH + 0x28000, SCRATCH + 0x600
def _mark(r, u):
    wr(u, 0x778A68, 'I', WM); wr(u, WM + 0xB0, 'iI', 40, SURFS); wr(u, 0x6E88AC, 'i', 9)
    for i in range(8):
        n = [r.uniform(-1, 1) for _ in range(3)]; l = sum(x * x for x in n) ** 0.5; wr(u, PLANES + 0x14 * i, '4f', *[x / l for x in n], r.uniform(-200, 200))
    for i in range(6): wr(u, TI + 0x2C * i, '8f', *[r.uniform(-1, 1) for _ in range(3)], r.uniform(-50, 50), *[r.uniform(-1, 1) for _ in range(3)], r.uniform(-50, 50))
    for i in range(40):
        u.mem_write(SURFS + 0x5C * i, b'\0' * 0x5C); wr(u, SURFS + 0x5C * i + 0x14, '4h', r.randrange(-300, 300), r.randrange(-300, 300), r.randrange(0, 256), r.randrange(0, 256))
        wr(u, SURFS + 0x5C * i + 0x2C, 'Iii', TI + 0x2C * r.randrange(6), r.choice([9, 3]), r.choice([0, 1, 6]))
    wr(u, LEAF, 'i', -1); nn = 12
    for i in range(nn):
        ch = [NODES + 0x34 * r.randrange(i + 1, nn) if i + 1 < nn and r.random() < 0.6 else LEAF for _ in range(2)]
        u.mem_write(NODES + 0x34 * i, _st.pack('<ii6fIIIIHH', 0, 0, *[0.0] * 6, 0, PLANES + 0x14 * r.randrange(8), *ch, r.randrange(0, 30), r.randrange(0, 10)))
    wr(u, DL, '3f', *[r.uniform(-300, 300) for _ in range(3)]); wr(u, DL + 0xC, 'f', r.choice([50.0, 200.0, 400.0])); wr(u, DL + 0x1C, 'f', r.choice([0.0, 20.0, 300.0]))
    return [DL, 1 << r.randrange(32), NODES]
CASES += [
    dict(orig=0x04B5B0, new='AddLightBlend', args=_blend, out=[(0x5E4320, 16, 'bytes')], n=300, run=run),
    dict(orig=0x04B870, new='R_MarkLights', args=_mark, out=[(SURFS, 0x5C * 40, 'bytes')], n=400, run=run),
]
