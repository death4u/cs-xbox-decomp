from difftest import SCRATCH
from w5util import patch_printf, PRINTOUT, sym
from w4util import patch_log, CALLLOG
import struct
F = lambda *v: struct.pack('<%df' % len(v), *v)
fl = lambda r: struct.unpack('<I', F(r.uniform(-10, 300)))[0]
def _hook(r, u, a):
    u.mem_write(a, struct.pack('<I', r.choice([0x1141E0, sym('w5_hook_log')]))); patch_printf(u)
def _crossdraw(r, u):
    patch_log(u, 0x022E40, 4); patch_log(u, 0x022FF0, 4)
    u.mem_write(0x7D6164, struct.pack('<4i', *[r.randrange(256) for _ in range(4)]))
    u.mem_write(0x7D6170, struct.pack('<i', r.choice([0, 7, 3, 12])))
    u.mem_write(0x7D6180, struct.pack('<4i', *[r.randrange(-50, 50) for _ in range(4)]))
    return [r.randrange(640), r.randrange(480)]
CASES = [
    dict(orig=0x0229C0, new='pfnSetFilterMode', args=lambda r, u: (_hook(r, u, 0x378654), [r.randrange(10)])[1], out=PRINTOUT + [(0x551994, 4, 'bytes')], n=20),
    dict(orig=0x0229E0, new='pfnSetFilterColor', args=lambda r, u: (_hook(r, u, 0x378658), [fl(r), fl(r), fl(r)])[1], out=PRINTOUT + [(0x3775E0, 12, 'bytes')], n=20),
    dict(orig=0x022A20, new='pfnSetFilterBrightness', args=lambda r, u: (_hook(r, u, 0x37865C), [fl(r)])[1], out=PRINTOUT + [(0x3775EC, 4, 'bytes')], n=20),
    dict(orig=0x022A40, new='pfnSetCrosshair', args=lambda r, u: (_hook(r, u, 0x3784F4), [r.randrange(100) for _ in range(8)])[1], out=PRINTOUT + [(0x7D6160, 0x30, 'bytes')], n=20),
    dict(orig=0x022AB0, new='DrawCrosshair', args=_crossdraw, orig_regs={'ecx': 0, 'eax': 1}, out=CALLLOG, n=100),
]
from w4util import patch_heap
from w5util import jmp
SPR = SCRATCH + 0x4000
NAMES = [b'sprites/a.spr', b'sprites/B.spr', b'sprites/c.spr', b'x']
def _sprites(r, u):
    patch_heap(u); patch_printf(u, 0x0AC090)
    for a, n in ((0x048E40, 1), (0x048F30, 2), (0x08BF20, 0)): patch_log(u, a, n, ret=r.choice([0, 0x7777, 0x7777]))
    n = r.choice([0, 1, 3, 4]); u.mem_write(0x551870, struct.pack('<Ii', r.choice([0, SPR, SPR, SPR]), n))
    for i in range(n):
        used = r.random() < 0.6
        u.mem_write(SCRATCH + 0x5000 + 0x20 * i, NAMES[i] + b'\0')
        u.mem_write(SPR + 12 * i, struct.pack('<III', 0x1000 + i if used else 0, SCRATCH + 0x5000 + 0x20 * i if used else 0, 0))
    u.mem_write(SCRATCH + 0x6000, r.choice(NAMES + [b'sprites/b.SPR', b'zz']) + b'\0')
    return [r.choice([0, SCRATCH + 0x6000, SCRATCH + 0x6000])]
CASES += [dict(orig=0x022B20, new='SPR_Load', args=_sprites, ret='eax', out=PRINTOUT + CALLLOG + [(SPR, 0x30, 'bytes'), (0x371930, 4, 'bytes'), (0x0C00C000, 0x60, 'bytes')], n=300)]
