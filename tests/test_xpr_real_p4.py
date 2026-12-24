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

# ExportPrecacheList_Load on the real bundle, with the registration: GL_AttachXboxTexture (072490, the original on both
# sides) runs for every tag and registers each texture some gltextures[] entry names - the header's Data becomes the
# texels' address in the bundle's video-memory part, Common counts the reference, xgl_textures[].d3dTexture points at it
import struct as _s
def _tagnames():
    n = _s.unpack_from('<I', XPR, 12)[0]
    return [XPR[12 + _s.unpack_from('<I', XPR, 16 + 8 * i)[0]:][:64].split(b'\0')[0] for i in range(n)]
def _load_real(e):
    libc(e); syserr(e); e.stub('X_GpuMemAlloc'); e.stub('X_GpuMemFree'); e.stub('XMemFree'); e.stub('LogCacheTree'); e.stub('CloseHandle_xb')
    xpr_real(e)
    names = _tagnames(); k = e.r.choice([5, 20, 60])
    e.wi(0x723268, k)
    for i in range(k):
        nm = e.r.choice(names) if e.r.random() < 0.8 else b'not_there'
        e.w(0x723280 + 0x54 * i, _s.pack('<ihhiii', i + 3, 0, 0, 0, 0, 0) + nm.ljust(64, b'\0'))
    return [RC.plist(e) if e.r.random() < 0.0 else _empty_list(e), e.cstr('d:\\media\\textures\\de_aztec.xpr'), 0, 0]
def _empty_list(e):
    a = e.alloc(0x58)
    for o in (8, 0x14, 0x20, 0x2C): RC.tree(e, [], a + o)
    for o in (0x38, 0x48): vector(e, a + o, 4, 0, lambda e, p, k: None)
    return a
if XPR: CASES.append(case('ExportPrecacheList_Load', _load_real, n=6, mincov=50, note='an empty list: the already-loaded return is test_resource_c24.py.s'))
