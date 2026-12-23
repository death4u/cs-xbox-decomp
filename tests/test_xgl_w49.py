"""w49: the Xbox GL layer part 3 (glTexImage2D, the context creation, the qgl setup)"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i
CASES = []
TEX = 0x452DFC
PIX = SCRATCH + 0x8000; DATA = SCRATCH + 0x9000; OLD = SCRATCH + 0xA000; HDR = SCRATCH + 0x7000
TNAMES = [b'gfx/foo.bmp_3', b'sprites/x.spr', b'models/v_ak47', b'lightmaps', b'lightmaps2', b'model', b'xmodels', b'']
def _tex(r, u):
    s = Stubs(u)
    for i in range(8):
        wr(u, TEX + 0x2C * i, 'iiiii', *[r.randrange(5) for _ in range(5)])
        wr(u, TEX + 0x2C * i + 0x28, 'I', r.choice([0, OLD - 0x100 + 0x20 * i]))
    wr(u, 0x45280C, 'ii', r.randrange(8), r.randrange(8)); wr(u, 0x45281C, 'i', r.choice([0, 1]))
    wr(u, 0x4527EC, 'i', r.choice([0, 1])); wr(u, 0x452800, 'i', r.choice([0, 1])); wr(u, 0x4527F8, 'i', r.choice([0, 1, 1]))
    wr(u, 0x4527E4, 'i', 7); wr(u, 0x37A5D4, 'f', r.choice([0.0, 1.0, float('nan')]))
    u.mem_write(0x526BE8, r.choice(TNAMES) + b'\0')
    u.mem_write(PIX, bytes(r.getrandbits(8) for _ in range(0x800)))
    u.mem_write(OLD, bytes(r.getrandbits(8) for _ in range(0x800)))
    allocs = [r.choice([HDR, HDR, 0]), r.choice([0x83456780, 0x83456780, 0])]
    def alloc(uc, regs, esp):
        return allocs.pop(0) if allocs else 0
    s.add(0x202E9A, ['s0', 's1'], retn=8, fn=alloc); s.add(0x202F3A, ['s0', 's1'], retn=8)
    def enc(uc, regs, esp):
        a = struct.unpack('<8I', uc.mem_read(esp + 4, 32))
        uc.mem_write(a[6], struct.pack('<I', 0x12340000 | regs['eax'])); uc.mem_write(a[7], struct.pack('<I', regs['edx'] * 7))
        return regs['eax'] * regs['edx']
    s.add(0x30D310, ['eax', 'edx', 's0', 's1', 's2', 's3', 's4', 's5'], retn=0x20, fn=enc)
    def desc(uc, regs, esp):
        uc.mem_write(regs['esi'], struct.pack('<7I', 0xC, 3, 0, 0, 0, r.choice([8, 16, 32]), r.choice([4, 8, 16])))
    s.add(0x30CFA0, ['edi', 'ebx'], fn=desc)
    s.add(0x30A3E0, ['eax'])
    def lvl(uc, regs, esp):
        a = struct.unpack('<8I', uc.mem_read(esp + 4, 32))
        uc.mem_write(a[3], struct.pack('<I', OLD if a[0] != HDR else DATA + 0x100 * a[2]))
        uc.mem_write(a[4], struct.pack('<I', r.choice([16, 32, 64])))
        for k in (5, 6, 7): uc.mem_write(a[k], struct.pack('<I', 0x55))
    s.add(0x30D040, ['s0', 's1', 's2'], retn=0x20, fn=lvl)
    s.add(0x2D0D01, ['s%d' % i for i in range(8)], retn=0x20)
    s.add(0x2D198E, ['s%d' % i for i in range(9)] + ['eax'], retn=0x24)
    s.add(0x0B18B0, ['eax', 's0$', 's1']); s.add(0x0B1850, ['eax', 'ecx', 's0$', 's1']); s.add(0x0B17C0, ['eax', 's0$', 's1'])
    s.add(0x307FD0, ['s0'], retn=4)
    for a in (0x0C3650, 0x0C34F0, 0x0C35A0): s.add(a, ['s0', 's1', 's2'], retn=12)
    lv = r.choice([0, 0, 1, 1, 2, 3])
    return [0xDE1, lv, r.choice([3, 4, 9, 0x80E5, 1]), r.choice([8, 16, 64, 300, 512, 256, 257]), r.choice([4, 8, 16, 256, 300, 1024]), 0, 0x1908, 0x1401, PIX]
CASES.append(dict(orig=0x0728A0, new='glTexImage2D', args=_tex, out=[(TEX, 0x2C * 8, 'bytes'), (HDR, 0x14, 'bytes'), (DATA, 0x400, 'bytes'), (0x4527E4, 4, 'bytes'), logout(0x10)], n=1500))
from test_xgl_w44 import d3d_stubs, rnd_cache, STATE, DEV
def _ctx(r, u):
    s = d3d_stubs(u); rnd_cache(r, u); wr(u, 0x316FF0, 'I', r.getrandbits(32))
    for i in range(0x100): wr(u, 0x316FF8 + 4 * i, 'I', r.choice([0, 1, r.getrandbits(32)]))
    for i in range(0x40): wr(u, 0x314930 + 4 * i, 'I', r.choice([0, 1, r.getrandbits(32)]))
    for i in range(4096): wr(u, TEX + 0x2C * i + 0x14, 'iiiiiI', *[r.randrange(4) for _ in range(5)], r.getrandbits(32))
    u.mem_write(DEV + 0xC60, bytes(r.getrandbits(8) for _ in range(0x2A0)))
    wr(u, 0x553618, 'I', r.getrandbits(32))
    s.add(0x3060E0, ['eax', 'edx*64']); s.add(0x22D86A, ['s0'], eax=SCRATCH + 0x7800)
    return [r.getrandbits(32)]
CASES.append(dict(orig=0x0720E0, new='XGL_CreateContext', args=_ctx, orig_regs={'eax': 0}, ret='eax',
                  out=STATE + [(0x452790, 0x90, 'bytes'), (TEX, 0x2C000, 'bytes'), (DEV + 0xC60, 0x2A0, 'bytes'), (SCRATCH + 0x7800, 0x18, 'bytes'),
                               (0x49EDFC, 4, 'bytes'), (0x452DEC, 0x10, 'bytes'), logout(0x10)], n=40))
