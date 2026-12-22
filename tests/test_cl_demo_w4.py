from difftest import SCRATCH
from w4util import patch_fs, FSOUT
import struct
def common(r, u):
    patch_fs(u, bytes(r.randrange(256) for _ in range(64)))
    u.mem_write(0x781320, bytes(r.randrange(256) for _ in range(28)))
    u.mem_write(0x78546C, struct.pack('<I', r.choice([0, 0x1234])))
    u.mem_write(0x785460, struct.pack('<f', r.uniform(0, 100))); u.mem_write(0x6CE040, struct.pack('<d', r.uniform(0, 1000)))
    u.mem_write(0x785464, struct.pack('<i', r.randrange(1000))); u.mem_write(0x6CE048, struct.pack('<i', r.randrange(100000)))
SEQ = [(0x781320, 28, 'bytes')]
CASES = [
    dict(orig=0x020090, new='CL_WriteDemoSequence', args=lambda r, u: (common(r, u), [0x777])[1], orig_regs={'esi': 0}, out=FSOUT, n=20),
    dict(orig=0x020120, new='CL_ReadDemoSequence', args=lambda r, u: (common(r, u), [])[1], out=FSOUT + SEQ, n=20),
    dict(orig=0x020490, new='CL_WriteDemoClientData', args=lambda r, u: (common(r, u), u.mem_write(SCRATCH, bytes(range(32))), [SCRATCH])[2], out=FSOUT, n=50),
    dict(orig=0x020530, new='CL_WriteDemoWeaponAnim', args=lambda r, u: (common(r, u), [r.randrange(10), r.randrange(10)])[1], out=FSOUT, n=50),
]
