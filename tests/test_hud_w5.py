from difftest import SCRATCH
from w5util import patch_printf, PRINTOUT, sym
from w4util import patch_log, CALLLOG
from w5util import patch_reglog
MOD = SCRATCH + 0x7000
def sprites(r, u):
    """four HUD sprites (handles 1-4) with up to 3 frames; GL and the draw functions logged"""
    patch_printf(u); u.mem_write(0x6A8DE0, struct.pack('<I', sym('w5_color4f')))
    for a, n, g in ((0x047470, 2, 'ecx,eax'), (0x047600, 4, ''), (0x047670, 5, 'esi,eax,ecx'), (0x0472B0, 0, 'eax,esi,edi,ebx'), (0x04B140, 0, 'ebx')): patch_reglog(u, a, n, g)
    n = r.choice([0, 4, 4, 4]); u.mem_write(0x551870, struct.pack('<Ii', SPR, n))
    for i in range(4):
        m = MOD + 0x400 * i; ps = m + 0x200
        u.mem_write(SPR + 12 * i, struct.pack('<III', r.choice([0, m, m, m]), SCRATCH + 0x5000 + 0x20 * i, r.randrange(5)))
        u.mem_write(m + 0x184, struct.pack('<I', r.choice([0, ps, ps, ps])))
        nf = r.randrange(4); u.mem_write(ps + 0xC, struct.pack('<i', nf))
        for f in range(4): u.mem_write(ps + 0x1C + 8 * f, struct.pack('<II', r.choice([0, 0, 1]), r.choice([0, ps + 0x100 + 0x10 * f])))
        for f in range(4): u.mem_write(ps + 0x100 + 0x10 * f, struct.pack('<ii', r.randrange(1, 64), r.randrange(1, 64)))
    u.mem_write(0x551878, struct.pack('<I', r.choice([0, MOD + 0x200, MOD + 0x600])))
    u.mem_write(0x6CE2BC, struct.pack('<ii', 640, 480)); u.mem_write(0x551D7C, struct.pack('<I', r.choice([0, 1, 1])))
    u.mem_write(0x551964, struct.pack('<5I', 1, 2, 3, 4, 5))
import struct
F = lambda *v: struct.pack('<%df' % len(v), *v)
fl = lambda r: struct.unpack('<I', F(r.uniform(-10, 300)))[0]
def _hook(r, u, a):
    u.mem_write(a, struct.pack('<I', r.choice([0x1141E0, sym('w5_hook_log')]))); patch_printf(u)
def _crossdraw(r, u):
    sprites(r, u)
    u.mem_write(0x7D6164, struct.pack('<4i', *[r.randrange(256) for _ in range(4)]))
    u.mem_write(0x7D6170, struct.pack('<i', r.choice([0, 7, 3, 12])))
    u.mem_write(0x7D6180, struct.pack('<4i', *[r.randrange(-50, 50) for _ in range(4)]))
    return [r.randrange(640), r.randrange(480)]
CASES = [
    dict(orig=0x0229C0, new='pfnSetFilterMode', args=lambda r, u: (_hook(r, u, 0x378654), [r.randrange(10)])[1], out=PRINTOUT + [(0x551994, 4, 'bytes')], n=20),
    dict(orig=0x0229E0, new='pfnSetFilterColor', args=lambda r, u: (_hook(r, u, 0x378658), [fl(r), fl(r), fl(r)])[1], out=PRINTOUT + [(0x3775E0, 12, 'bytes')], n=20),
    dict(orig=0x022A20, new='pfnSetFilterBrightness', args=lambda r, u: (_hook(r, u, 0x37865C), [fl(r)])[1], out=PRINTOUT + [(0x3775EC, 4, 'bytes')], n=20),
    dict(orig=0x022A40, new='pfnSetCrosshair', args=lambda r, u: (_hook(r, u, 0x3784F4), [r.randrange(100) for _ in range(8)])[1], out=PRINTOUT + [(0x7D6160, 0x30, 'bytes')], n=20),
    dict(orig=0x022AB0, new='DrawCrosshair', args=_crossdraw, orig_regs={'ecx': 0, 'eax': 1}, out=PRINTOUT + [(0x551878, 4, 'bytes')], n=100),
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
def _sp(k):
    def f(r, u):
        sprites(r, u)
        for a in range(0x3784C0, 0x3784E8, 4): u.mem_write(a, struct.pack('<I', r.choice([0x1141E0, sym('w5_hook_log')])))
        u.mem_write(0x378664, struct.pack('<I', r.choice([0x1141E0, sym('w5_hook_log')])))
        u.mem_write(0x3784E4, struct.pack('<I', r.choice([0x1141E0, sym('w5_hook0_log')])))
        return [r.choice([-1, 0, 1, 2, 3, 4, 5]), r.choice([-1, 0, 1, 2, 3, 7])] + [r.choice([0, 100, 639, 640, 700]) for _ in range(k)] + [r.randrange(256) for _ in range(6)]
    return f
SPOUT = PRINTOUT + [(0x551870, 12, 'bytes'), (0x551964, 20, 'bytes'), (0x0C00B000, 0x40, 'bytes')]
CASES += [dict(orig=a, new=n, args=_sp(k), ret=ret, out=SPOUT, n=200) for a, n, k, ret in (
    (0x022CE0, 'SPR_Frames', 0, 'eax'), (0x022D20, 'SPR_Width', 0, 'eax'), (0x022DB0, 'SPR_Height', 0, 'eax'),
    (0x022E40, 'SPR_Set', 0, None), (0x022ED0, 'SPR_SetRGBA', 0, None), (0x022F70, 'SPR_Draw', 2, None),
    (0x022FF0, 'SPR_DrawHoles', 2, None), (0x023070, 'SPR_DrawAdditive', 2, None), (0x0230F0, 'pfnSPR_DrawGeneric', 2, None),
    (0x023190, 'SPR_EnableScissor', 2, None), (0x0231D0, 'SPR_DisableScissor', 0, None))]
def _shut(r, u): patch_heap(u); return _sp(0)(r, u)
CASES += [dict(orig=0x022C50, new='SPR_Shutdown', args=_shut, out=SPOUT, n=100)]
