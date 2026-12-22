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
STR = SCRATCH + 0x11000
def set_args(u, args):
    """the console command's arguments: cmd_argc 4253E8, cmd_argv 4251A8 (strings at SCRATCH+0x11000)"""
    p = STR
    u.mem_write(0x4253E8, struct.pack('<I', len(args)))
    for i, a in enumerate(args):
        u.mem_write(p, a.encode() + b'\0'); u.mem_write(0x4251A8 + 4 * i, struct.pack('<I', p)); p += len(a) + 1
PRINTOUT = [(0x0C010FFC, 4, 'bytes'), (0x0C010000, 0x1000, 'bytes')]
def patch_printf(u, *addrs):
    """printf-like originals (Con_Printf 040790 by default) -> a transcript of their expanded text"""
    u.mem_write(0x0C010000, b'\0' * 0x1000); u.mem_write(0x0C010FFC, b'\0' * 4)
    for a in addrs or (0x040790,): jmp(u, a, sym('w5_printf_log'))
def patch_strlog(u, addr, nargs):
    """an original cdecl function whose arguments are all strings (remove, rename, ...) -> the transcript"""
    jmp(u, addr, sym('w5_strlog%d' % nargs))
def printout(u):
    n = struct.unpack('<I', bytes(u.mem_read(0x0C010FFC, 4)))[0]; return bytes(u.mem_read(0x0C010000, n)).decode('latin1')
_tramp = {}
REGBIT = {'eax': 1, 'ecx': 2, 'edx': 4, 'ebx': 8, 'esi': 16, 'edi': 32}
def patch_reglog(u, addr, nargs, regs='', ret=0):
    """an original function -> a stub that writes the registers named in regs (e.g. 'ecx,eax') and nargs stack
    arguments to the transcript, and returns ret"""
    k = _tramp.setdefault(addr, len(_tramp)); t = 0x0C00F800 + 16 * k
    mask = sum(REGBIT[x] for x in regs.split(',') if x)
    code = b'\x68' + struct.pack('<I', mask) + b'\x68' + struct.pack('<I', nargs)
    code += b'\xe9' + struct.pack('<i', sym('w5_reglog_gen') - (t + len(code) + 5))
    u.mem_write(t, code); jmp(u, addr, t); u.mem_write(0x0C005FF8, struct.pack('<I', ret & 0xFFFFFFFF))
