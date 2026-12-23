"""w50: NewWater.cpp - water state block, texture stages, R_DrawSurfaceVerticesUP"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i
S = SCRATCH
DEV = S + 0x20000; PB = S + 0x30000; PB2 = S + 0x31000; RES = S + 0x32000; SURF = S + 0x33000; POLY = S + 0x34000; VERT = S + 0x36000
RS1 = [0x304260, 0x303980, 0x304190, 0x3041E0, 0x304200, 0x303AB0, 0x303B00, 0x303BA0, 0x303C30, 0x303A60, 0x3039E0, 0x303CB0, 0x303FA0,
       0x304130, 0x303900, 0x3040B0, 0x3040F0, 0x304050, 0x304080, 0x303940, 0x303D20, 0x304110, 0x303D90, 0x303E20, 0x303E60, 0x303ED0,
       0x303F40, 0x303F60, 0x303F80]
CASES = []
def stubs(u):
    s = Stubs(u)
    s.add(0x3042E0, ['ecx', 'edx'])
    for a in RS1: s.add(a, ['s0'], retn=4)
    s.add(0x304310, ['esi', 's0'], retn=4); s.add(0x304420, ['eax', 's0', 's1'], retn=8); s.add(0x306460, ['eax', 's0'], retn=4)
    s.add(0x307F90, ['s0'], retn=4, eax=7); s.add(0x307FD0, ['s0'], retn=4, eax=3); s.add(0x307E80, ['edi'])
    s.add(0x307AD0, ['s0'], retn=4); s.add(0x304F70, ['eax'])
    s.add(0x30A170, ['eax', 's0'], retn=4, eax=PB2)
    s.add(0x307C40, ['ecx', 'edx*16']); s.add(0x307CA0, ['ecx', 'edx*64'])
    s.add(0x305180, ['ecx', 'eax', 's0*16'], retn=4)
    s.add(0x308200, ['s0', 's1', 's2*0x64', 's3'], retn=16)
    wr(u, 0x316FE8, 'I', DEV); wr(u, 0x3181A4, 'I', 0x4000); wr(u, DEV, 'II', PB, PB + 0x800)
    return s
def rnd(r, n): return bytes(r.getrandbits(8) for _ in range(n))
def rnd_state(r, u):
    u.mem_write(0x314930, rnd(r, 0x200)); u.mem_write(0x316FF0, rnd(r, 0x2A0)); u.mem_write(DEV + 0x784, rnd(r, 0x18))
    u.mem_write(0x3791B8, rnd(r, 8)); u.mem_write(0x4DF170, rnd(r, 0x18)); u.mem_write(0x551814, rnd(r, 0x20))
def textures(r, u):
    for st in range(4):
        t = RES + 0x40 * st
        wr(u, DEV + 0xF88 + 4 * st, 'I', r.choice([0, t, t]))
        wr(u, t, 'I', r.choice([0x50000, 0x50001, 0x40001, 0x50002, 0x10050001, 0x50000 | (r.getrandbits(13) << 19), 0x00050001 | (r.getrandbits(4) << 19)]))
        u.mem_write(t + 4, rnd(r, 0x10)); wr(u, t + 0x14, 'I', r.choice([0, 0x1234]))
STATE = [(0x314930, 0x200, 'bytes'), (0x316FF0, 0x2A0, 'bytes'), (DEV, 8, 'bytes'), (DEV + 0x784, 0x18, 'bytes'), (PB, 0x40, 'bytes'), (PB2, 0x40, 'bytes'),
         (0x3791B8, 8, 'bytes'), (0x4DF170, 0x18, 'bytes'), (0x551814, 0x20, 'bytes'), (RES, 0x100, 'bytes'), (0x3A981C, 0x2C + 0x80, 'bytes'), logout(0x40)]
def lists(r, u):
    nrs = r.randrange(3); nts = r.randrange(9)
    for i in range(nrs): wr(u, 0x3711C0 + 4 * i, 'I', r.choice([r.randrange(0x5C), r.randrange(0x5C, 0x88), 0x88, r.randrange(0x89, 0xA6), r.randrange(0xA6, 0xB0)]))
    for i in range(nts): wr(u, 0x3711A0 + 4 * i, 'I', r.choice([r.randrange(0x0C), r.randrange(0x0C, 0x16), r.randrange(0x16, 0x1C), 0x1C, 0x1D, 0x1E, 0x1F]))
    wr(u, 0x3711C8, 'II', nts, nrs)
def _save(r, u): stubs(u); rnd_state(r, u); textures(r, u); lists(r, u); return []
CASES.append(dict(orig=0x015400, new='Water_SaveState', args=_save, out=STATE, n=400))
def _restore(r, u):
    stubs(u); rnd_state(r, u); lists(r, u)
    for a in (0x3791B8, 0x3791BC): wr(u, a, 'I', r.choice([0xFFFFFFFF, r.getrandbits(32)]))
    for i in range(2 + 32): wr(u, 0x3A981C + 4 * i, 'I', r.choice([0xFFFFFFFF, r.getrandbits(32), 1]))
    wr(u, DEV, 'II', PB, r.choice([PB, PB + 0x800]))
    return []
CASES.append(dict(orig=0x015540, new='Water_RestoreState', args=_restore, out=STATE, n=600))
def _stages(r, u):
    stubs(u); rnd_state(r, u)
    wr(u, 0x4DF174, 'I', r.choice([1, 3])); wr(u, 0x4DF184, 'I', r.choice([2, 4])); wr(u, 0x55182C, 'I', r.randrange(17))
    u.mem_write(0x3A97D8, rnd(r, 17 * 4)); u.mem_write(0x3A9840, rnd(r, 4)); u.mem_write(0x551824, rnd(r, 8))
    return []
CASES.append(dict(orig=0x0159F0, new='Water_SetTextureStages', args=_stages, out=STATE, n=50))
def _draw(r, u):
    stubs(u); rnd_state(r, u); textures(r, u); lists(r, u)
    wr(u, 0x4DF174, 'I', r.choice([1, 3])); wr(u, 0x4DF184, 'I', r.choice([2, 4])); wr(u, 0x55182C, 'I', r.randrange(17))
    u.mem_write(0x553160, b''.join(struct.pack('<f', r.uniform(-2, 2)) for _ in range(16)))
    wr(u, 0x6E7A90, 'fff', *[r.uniform(-4000, 4000) for _ in range(3)])
    for a in (0x3711D8, 0x371208, 0x371218, 0x3711E8, 0x3711F8): wr(u, a, 'ffff', *[r.uniform(-2, 2) for _ in range(4)])
    wr(u, 0x371198, 'f', r.choice([64.0, 128.0, r.uniform(1, 500)]))
    wr(u, 0x3A9838, 'II', r.choice([64, 128, 256, 0x80000000, 0xFFFFFFFF]), r.choice([64, 256, 3]))
    wr(u, 0x3A98DC, 'II', r.choice([512, 1, 0x90000000]), r.choice([512, 7]))
    np = r.choice([1, 1, 2, 3]); nv = 0
    for i in range(np):
        k = r.choice([3, 4, 5, 8, 14])
        wr(u, POLY + 0x20 * i, 'IIIII', POLY + 0x20 * (i + 1) if i + 1 < np else 0, 0, k, 0, VERT + 4 * nv)
        for j in range(k * 7): wr(u, VERT + 4 * (nv + j), 'f', r.uniform(-3000, 3000))
        nv += k * 7
    wr(u, SURF + 0x24, 'I', POLY)
    return [SURF, r.choice([0, 1])]
CASES.append(dict(orig=0x015BC0, new='R_DrawSurfaceVerticesUP', args=_draw, orig_regs={'eax': 0, 'edi': 1},
                  out=STATE + [(0x3A98E8, 14 * 20, 'bytes')], n=300))
