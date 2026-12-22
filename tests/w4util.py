import struct, subprocess, os
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
_sym = {}
def sym(name):
    if not _sym:
        for l in subprocess.run(['nm', ROOT + '/build/decomp.elf'], capture_output=True, text=True).stdout.split('\n'):
            p = l.split()
            if len(p) == 3: _sym[p[2]] = int(p[0], 16)
    return _sym[name]
def jmp(u, frm, to): u.mem_write(frm, b'\xe9' + struct.pack('<i', to - (frm + 5)))
def patch_heap(u):
    """original malloc/free -> the test bump allocator (both the original and the decompiled code call these)"""
    jmp(u, 0x22D86A, sym('w4_test_malloc')); jmp(u, 0x22C609, sym('w4_test_free'))
FSLOG, FSIN = 0x0C007000, 0x0C009000
def patch_fs(u, data=b''):
    """g_pFileSystem -> the fake file system; data: what Read returns"""
    u.mem_write(0x438C28, struct.pack('<I', sym('w4_test_fs')))
    u.mem_write(FSIN, data); u.mem_write(0x0C006FF8, struct.pack('<I', FSIN))
FSOUT = [(0x0C006FF8, 8, 'bytes'), (FSLOG, 0x400, 'bytes')]
CALLLOG = [(0x0C005000, 0x200, 'bytes'), (0x0C005FFC, 4, 'bytes')]
def patch_log(u, addr, nargs, ret=0, regs=False):
    """the original function at addr -> a stub that logs its register and nargs stack arguments and returns ret"""
    jmp(u, addr, sym('w4_log%d' % nargs)); u.mem_write(0x0C005FF8, struct.pack('<I', ret & 0xFFFFFFFF))
    if regs: u.mem_write(0x0C005FF4, struct.pack('<I', 1))
