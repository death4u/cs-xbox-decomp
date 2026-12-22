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
