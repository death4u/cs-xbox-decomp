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
