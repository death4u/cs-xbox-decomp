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
from w4util import sym, patch_log, CALLLOG, patch_heap, jmp
FSLOG, FSIN = 0x0C007000, 0x0C009000
FSOUT5 = [(0x0C006FFC, 4, 'bytes'), (FSLOG, 0x1000, 'bytes')]
def patch_fs5(u, data=b'', handles=(0x1234, 0x5678, 0x9ABC, 0xDEF0)):
    """g_pFileSystem -> the fake file system with Open/Seek; data: the input file; handles: what Open returns in turn"""
    u.mem_write(0x438C28, struct.pack('<I', sym('w5_test_fs')))
    u.mem_write(FSIN, data); u.mem_write(0x0C006FF8, struct.pack('<I', FSIN)); u.mem_write(0x0C006FEC, struct.pack('<I', len(data)))
    u.mem_write(0x0C006FD0, struct.pack('<4I', *handles))
STR = SCRATCH + 0xC000
def set_args(u, args):
    """the console command's arguments: cmd_argc 4253E8, cmd_argv 4251A8 (strings at SCRATCH+0xC000)"""
    p = STR
    u.mem_write(0x4253E8, struct.pack('<I', len(args)))
    for i, a in enumerate(args):
        u.mem_write(p, a.encode() + b'\0'); u.mem_write(0x4251A8 + 4 * i, struct.pack('<I', p)); p += len(a) + 1
PRINTOUT = [(0x0C00CFFC, 4, 'bytes'), (0x0C00D000, 0x1000, 'bytes')]
def patch_printf(u, *addrs):
    """printf-like originals (Con_Printf 040790 by default) -> a transcript of their expanded text"""
    for a in addrs or (0x040790,): jmp(u, a, sym('w5_printf_log'))
def printout(u):
    n = struct.unpack('<I', bytes(u.mem_read(0x0C00CFFC, 4)))[0]; return bytes(u.mem_read(0x0C00D000, n)).decode('latin1')
