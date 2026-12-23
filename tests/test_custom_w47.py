"""w47: 03D470 SV_HeadnodeVisible, 03D500 COM_ClearCustomizationList"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout
from w8util import W8Stubs
CASES = []
WM, LEAFS, NODES, VIS = SCRATCH + 0x5000, SCRATCH + 0x6000, SCRATCH + 0x8000, SCRATCH + 0x5800
def _headnode(r, u):
    wr(u, 0x5EF8F0, 'I', WM); wr(u, WM + 0x8C, 'I', LEAFS)
    for k in range(32): wr(u, LEAFS + 0x3C * k, 'i', r.choice([-1, -1, -2, -3]))
    nn = 15
    for k in range(nn):
        def child(): return r.choice([0, LEAFS + 0x3C * r.randrange(1, 32)] + ([NODES + 0x40 * r.randrange(k + 1, nn)] * 2 if k + 1 < nn else []))
        wr(u, NODES + 0x40 * k, 'i', r.choice([0, 1, 2]))
        wr(u, NODES + 0x40 * k + 0x28, 'II', child(), child())
    u.mem_write(VIS, bytes(r.randrange(256) if r.random() < 0.5 else 0 for _ in range(8)))
    wr(u, SCRATCH + 0x5900, 'i', 0x55)
    return [r.choice([NODES, NODES, LEAFS + 0x3C * 3, 0]), VIS, r.choice([0, SCRATCH + 0x5900])]
CASES.append(dict(orig=0x03D470, new='SV_HeadnodeVisible', args=_headnode, ret='eax', out=[(SCRATCH + 0x5900, 4, 'bytes')], n=300))
HEAD = SCRATCH + 0x7000
def _clear(r, u):
    st = W8Stubs(u); st.add(0x22C609, ['s0']); st.add(0x0C9080, ['s0'], eax=r.choice([0, 1])).add(0x0C9020, ['eax']).add(0x053160, ['esi'])
    wr(u, 0x7812E0, 'i', r.choice([0, 5, 5])); u.mem_write(HEAD, b'\0' * 0xA4)
    n = r.choice([0, 1, 3]); prev = HEAD
    for i in range(n):
        c = SCRATCH + 0x7100 + 0x100 * i; u.mem_write(c, b'\0' * 0xA4)
        wr(u, prev + 0xA0, 'I', c); prev = c
        wr(u, c, 'i', r.choice([0, 1, 1])); wr(u, c + 0x44, 'i', r.choice([3, 3, 0])); u.mem_write(c + 0x61, bytes([r.randrange(32)]))
        wr(u, c + 0x9C, 'I', r.choice([0, 0x1111 + i]))
        if r.random() < 0.8:
            w = SCRATCH + 0x7800 + 0x100 * i; wr(u, c + 0x98, 'I', w)
            wr(u, w, 'IIiiI', 0x2222 + i, w + 0x40, r.choice([0, 1, 2]), 4, 0x3333 + i)
    return [HEAD, r.choice([0, 1])]
CASES.append(dict(orig=0x03D500, new='COM_ClearCustomizationList', args=_clear, out=[(HEAD, 0xA4, 'bytes'), logout(0x30)], n=200))
