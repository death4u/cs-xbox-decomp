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
from w14util import Strs
from w34util import FakeFS, Heap, HEAP_OUT
RES = SCRATCH + 0x5000
def _create(r, u):
    st = W8Stubs(u); Heap(st, u); FakeFS(st, u, files={'logo.wad': b'L' * 0x500})
    u.mem_write(HEAD, b'\0' * 0xA4); wr(u, HEAD + 0xA0, 'I', r.choice([0, 0x9999]))
    u.mem_write(RES, b'\0' * 0x88); u.mem_write(RES, r.choice([b'logo.wad', b'missing.wad']) + b'\0')
    wr(u, RES + 0x40, 'iii', r.choice([3, 3, 1]), 7, r.choice([0, 0x200, 0x500, 0x500, 0x5000]))
    u.mem_write(RES + 0x4C, bytes([r.choice([4, 4, 0])]))
    def hp(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 12, 4))[0]; wr(uc, p, 'I', SCRATCH + 0x6800); return r.choice([0, 1, 1])
    st.add(0x0590B0, ['s0$', 's1', 's2'], fn=hp)
    st.own(0x043560, ['s0', 'ebx'], 'CustomDecal_Validate', ['s0', 's1'], eax=r.choice([0, 1, 1, 1]))
    nl = r.choice([0, 1, 3])
    def ci(uc, rg, esp, cdecl):
        w = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0] if cdecl else rg['eax']; wr(uc, w + 0x14, 'i', nl); return r.choice([0, 1, 1])
    k = st.n
    st.add(0x0435E0, ['eax', 'edx', 'ecx', 's0'], fn=lambda uc, rg, esp: ci(uc, rg, esp, False), rid=k)
    from w3lib import sym
    st.add(sym('CustomDecal_Init'), ['s0', 's1', 's2', 's3'], fn=lambda uc, rg, esp: ci(uc, rg, esp, True), rid=k)
    u.mem_write(SCRATCH + 0x6900, b'\0' * 0x24); st.add(0x0C9170, ['eax'], eax=SCRATCH + 0x6900)
    wr(u, SCRATCH + 0x6A00, 'II', 0x5555, 0x5555)
    return [HEAD, RES, r.randrange(32), r.choice([0, 1, 2, 4, 6]), r.choice([0, SCRATCH + 0x6A00]), r.choice([0, SCRATCH + 0x6A04])]
CASES.append(dict(orig=0x03D620, new='COM_CreateCustomization', args=_create, ret='eax',
                  out=[(HEAD, 0xA4, 'bytes'), (SCRATCH + 0x6A00, 8, 'bytes'), (SCRATCH + 0x6900, 0x24, 'bytes'), HEAP_OUT(0x200), logout(0x20)], n=200))
