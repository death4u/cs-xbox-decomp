"""agent w25: R_DrawSpriteModel (04C570)"""
import struct, os
from difftest import SCRATCH
from w3lib import Stubs, logout, wr
from w22env import qgl, rf, vec
HIST = SCRATCH + 0x300
ENT, MODEL, SPR, FRAMES = SCRATCH + 0x1000, SCRATCH + 0x2000, SCRATCH + 0x2400, SCRATCH + 0x2800
QGL = ['glTexEnvf', 'glColor4ub', 'glDisable', 'glAlphaFunc', 'glBlendFunc', 'glTexEnvi', 'glDepthMask', 'glEnable', 'glBegin',
       'glTexCoord2f', 'glVertex3fv', 'glEnd']
def _sprite(r, u):
    s = Stubs(u); qgl(s, u, QGL)
    def cp(uc, regs, esp):
        fmt = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
        if bytes(uc.mem_read(fmt, 10)).startswith(b'Sprite: no'): uc.mem_write(HIST, bytes(uc.mem_read(esp + 8, 4)))
    s.add(0x040790, ['s0$'], fn=cp); u.mem_write(HIST, b'\0' * 4); s.add(0x0AC090, ['s0$', 's1'])
    col = [r.randrange(256) for _ in range(3)]
    def colfn(uc, regs, esp): uc.mem_write(regs['esi'], struct.pack('<4I', *col, 9))
    s.add(0x03B670, ['ecx', 's0'], fn=colfn)
    axes = [[rf(r, -1, 1) for _ in range(3)] for _ in range(3)]
    def axfn(uc, regs, esp):
        for reg, v in zip(('edi', 'edx', 'esi'), axes): uc.mem_write(regs[reg], struct.pack('<3f', *v))
    s.add(0x03B3F0, ['ecx', 's0'], fn=axfn); s.add(0x046970, ['esi']); s.add(0x046900, ['ecx'])
    u.mem_write(ENT, bytes(r.randrange(256) for _ in range(0x74C)))
    wr(u, ENT + 0x70C, 'I', MODEL); wr(u, MODEL + 0x184, 'I', r.choice([SPR] * 20 + [0]))
    nf = r.randrange(1, 6)
    wr(u, SPR, 'hhiiiiIi', r.randrange(5), 0, 64, 64, nf, 0, 0, 0)
    for i in range(nf):
        wr(u, SPR + 0x1C + 8 * i, 'iI', r.choice([0] * 10 + [1]), r.choice([FRAMES + 0x20 * i] * 10 + [0]))
        wr(u, FRAMES + 0x20 * i, 'ii4fi', 32, 32, rf(r, -64, 0), rf(r, 0, 64), rf(r, -64, 0), rf(r, 0, 64), r.randrange(500))
    wr(u, ENT + 0x21E, 'f', r.choice([0.0, 1.0, 2.5, float(nf), -1.0, rf(r, 0, nf)]))
    wr(u, ENT + 0x222, 'f', r.choice([0.0, 1.0, -1.0, rf(r, 0, 4)]))
    wr(u, ENT + 0x226, 'i', r.choice([0, 0, 1, 2, 3, 4, 5, 6]))
    wr(u, 0x69DFA0, 'f', r.choice([1.0, 0.5, rf(r, 0, 1)])); wr(u, 0x3774F8, 'f', r.choice([0.0, 1.0]))
    wr(u, 0x377630, 'i', r.choice([0, 1])); wr(u, 0x377790, 'i', 0x835E)
    vec(u, 0x6E7FD0, *[rf(r) for _ in range(3)]); vec(u, 0x6E8770, *[rf(r) for _ in range(3)])
    return [ENT]
CASES = [dict(orig=0x04C570, new='R_DrawSpriteModel', args=_sprite, out=[(HIST, 4, 'bytes'), (0x69DFA0, 4, 'bytes'), (0x377630, 4, 'bytes'), logout(0x30)], n=1500)]
