"""w44: the Xbox GL layer (XGL_*, gl* implementations over D3D8)"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr
CASES = []
DEV = SCRATCH + 0x20000
RS1 = [0x304260, 0x303980, 0x304190, 0x3041E0, 0x304200, 0x303AB0, 0x303B00, 0x303BA0, 0x303C30, 0x303A60, 0x3039E0, 0x303CB0, 0x303FA0,
       0x304130, 0x303900, 0x3040B0, 0x3040F0, 0x304050, 0x304080, 0x303940, 0x303D20, 0x304110, 0x303D90, 0x303E20, 0x303E60, 0x303ED0,
       0x303F40, 0x303F60, 0x303F80]
def d3d_stubs(u):
    s = Stubs(u)
    s.add(0x3042E0, ['ecx', 'edx'])
    for a in RS1: s.add(a, ['s0'], retn=4)
    s.add(0x304310, ['esi', 's0'], retn=4); s.add(0x304490, ['eax', 'ebx']); s.add(0x3044E0, ['eax', 'ebx'])
    s.add(0x304420, ['eax', 's0', 's1'], retn=8); s.add(0x306460, ['eax', 's0'], retn=4)
    wr(u, 0x316FE8, 'I', DEV)
    return s
def rnd_cache(r, u):
    for i in range(8): wr(u, 0x551E78 + 4 * i, 'I', r.getrandbits(32))
    for i in range(5): wr(u, 0x551E98 + 4 * i, 'I', r.getrandbits(32))
    for i in range(256): wr(u, 0x45286C + 4 * i, 'I', r.choice([0, 1, 2]))
    for i in range(96): wr(u, 0x452C6C + 4 * i, 'I', r.choice([0, 1, 2]))
    for i in range(4): wr(u, 0x452DEC + 4 * i, 'I', r.choice([0, 0x1000]))
STATE = [(0x551E78, 0x34, 'bytes'), (0x45286C, 0x400, 'bytes'), (0x452C6C, 0x1A0, 'bytes'), (0x316FF0, 0x2A0, 'bytes'), (0x314930, 0x200, 'bytes'), (DEV + 0x790, 4, 'bytes')]
def _rs(r, u):
    d3d_stubs(u); rnd_cache(r, u); wr(u, 0x316FF0, 'I', r.getrandbits(32))
    return [r.choice([r.randrange(0, 0x5C), r.randrange(0x5C, 0x88), r.randrange(0x88, 0xA8), 0x3B, 0x88]), r.choice([0, 1, 2, 0x12345])]
CASES.append(dict(orig=0x06ECA0, new='XGL_SetRenderState', args=_rs, orig_regs={'esi': 0, 'edi': 1}, out=STATE + [logout(2)], n=600))
def _tss(r, u):
    d3d_stubs(u); rnd_cache(r, u); wr(u, 0x316FF0, 'I', r.getrandbits(32))
    return [r.randrange(4), r.randrange(0, 24), r.choice([0, 1, 2, 0x12345])]
CASES.append(dict(orig=0x06EF60, new='XGL_SetTextureStageState', args=_tss, orig_regs={'ecx': 0, 'edi': 1, 'eax': 2}, out=STATE + [logout(2)], n=600))
def _tex(r, u):
    d3d_stubs(u); rnd_cache(r, u); return [r.randrange(4), r.choice([0, 0x1000, 0x2000])]
CASES.append(dict(orig=0x06F040, new='XGL_SetTexture', args=_tex, orig_regs={'esi': 0, 'eax': 1}, out=STATE + [logout(2)], n=200))
def _inv(r, u):
    rnd_cache(r, u); return []
CASES.append(dict(orig=0x06EC50, new='XGL_InvalidateState', args=_inv, out=STATE, n=5))
CASES.append(dict(orig=0x06EBC0, new='glAreTexturesResident', args=lambda r, u: [1, 2, 3], ret='eax_lo8', n=2))
CASES.append(dict(orig=0x06EC40, new='XGL_Unsupported1', args=lambda r, u: [1], ret='eax', n=2))
for a, n, k in ((0x06EBE0, 'XGL_Unsupported4', 4), (0x06EBF0, 'XGL_Unsupported8', 8), (0x06EC00, 'XGL_Unsupported5', 5)):
    CASES.append(dict(orig=a, new=n, args=lambda r, u, k=k: list(range(k)), n=2))
