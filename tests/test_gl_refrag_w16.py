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
