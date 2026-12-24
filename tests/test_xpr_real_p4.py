"""test_xpr_real_p4.py (p4): the packed-resource loader (test_resource_c24's harness) on the real d:\\media\\textures\\
de_aztec.xpr from the disc (XPR1, 160 textures, 2.7 MB; through tools/sxwad_extract.py, never committed), read
through the disc path (CreateFile/ReadFile) and through the language archive, original vs C; c2lib compares all the
memory either side wrote (headers, the sorted tag table, the 2.7 MB of texels)."""
import c2lib
c2lib.DATA0 = 0x314000
from eng24lib import *
import test_resource_c24 as RC
import test_model_real_p4 as R
import os
DEBUG = os.environ.get("XPRDBG")
XPR = R.real('de_aztec.SXWad', 'd:\\media\\textures\\de_aztec.xpr') if R.BSP else None
def xpr_real(e):
    data = XPR; pos = [0]
    def rd(e, a, buf, n):
        b = data[pos[0]:pos[0] + n]; pos[0] += n; e.u.mem_write(buf, b)
        if DEBUG: print("read", n, "at", pos[0] - n)
    arch = B(e); f = e.alloc(0x124); p = e.alloc(4); e.wu(p, f); e.wu(0x552744, p if B(e, .5) else 0)
    e.stub('CLangArchive_OpenFile', arch); e.stub('CLangFile_Close')
    e.stub('CLangArchive_Read', 1, fn=lambda e, a: rd(e, a, a[1], a[2]))
    e.stub_addr(0x1FE8E5, 'CreateFileA', 'p', 'r', [('s', 's')] + [('s', 'i')] * 6, 0x44)
    e.stub_addr(0x1FED71, 'ReadFile', 'i', 'r', [('s', 'p'), ('s', 'p'), ('s', 'i'), ('s', 'o'), ('s', 'p')], 1, fn=lambda e, a: rd(e, a, a[1], a[2]))
    e.stub('XMemAlloc', lambda a: e.alloc(a[0]))
def _create(e):
    RC.quiet(e); xpr_real(e)
    return [e.alloc(0x1C), 0, e.cstr('d:\\media\\textures\\de_aztec.xpr'), 0, 0, 0]
CASES = [case('CXBPackedResource_Create', _create, n=4)] if XPR else []
