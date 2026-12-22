import struct
from difftest import SCRATCH
ST0OUT = [(0x0C00F000, 10, 'bytes')]
THUNK = SCRATCH + 0xE000
def st0_thunk(u, target):
    """code at THUNK: calls target (no arguments), stores st0 (80 bits) at 0x0C00F000"""
    code = b''
    code += b'\xe8' + struct.pack('<i', target - (THUNK + len(code) + 5))
    code += b'\xdb\x3d' + struct.pack('<I', 0x0C00F000)                       # fstp tbyte [0x0C00F000]
    code += b'\xc3'
    u.mem_write(THUNK, code)
