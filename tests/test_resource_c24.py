"""packed resources (src/engine/resource_c2.c)"""
import c2lib
c2lib.DATA0 = 0x314000                     # the data of Direct3D is compared as well
from eng24lib import *
from test_resource_containers_c24 import tree
def tagtable(e, names):
    b = e.alloc(8 * len(names) + 8)
    for i, n in enumerate(sorted(names, key=str.lower)): e.wu(b + 8 * i, e.cstr(n), 0x20 * i)
    return b
NAMES = ['alpha', 'Beta_x', 'gamma', 'de_dust', 'loadscreen', 'weapons_1']
def resource(e, r=None):
    r = r or e.alloc(0x1C); n = e.r.sample(NAMES, e.r.randrange(6)); m = e.alloc(0x20 * len(n) + 32)
    for i in range(len(n)): e.wu(m + 0x20 * i, e.r.choice([1, 1, 2, 0x40001, 0x20001, 0x1040001]), 0x100 * i, 0)
    e.wu(r, m, 100, e.r.choice([0, 0x80400000]), 5000); e.b(r + 16, B(e)); e.wu(r + 20, tagtable(e, n) if n or B(e) else 0, len(n)); return r
def _get(e): r = resource(e); return [r, 0 if B(e, .1) else e.cstr(e.r.choice(NAMES + ['zz', '']))]
def quiet(e): libc(e); syserr(e); e.stub('GL_AttachXboxTexture'); e.stub('GL_DetachXboxTexture'); e.stub('X_GpuMemAlloc'); e.stub('X_GpuMemFree'); e.stub('XMemFree'); e.stub('LogCacheTree'); e.stub('CloseHandle_xb')
def xpr(e):
    """a file of names and headers: the archive of the language or the disc"""
    n = e.r.sample(NAMES, e.r.randrange(1, 6)); magic = e.r.choice([0x30525058, 0x31525058, 0x31525058, 0x31525058, 7]); base = 4 + 8 * len(n) + 8; s = b''; t = b''
    for i, x in enumerate(n): t += struct.pack('<II', base + len(s), 64 * i); s += x.encode() + b'\0'
    body = struct.pack('<I', len(n)) + t + bytes(8) + s; vid = e.r.choice([100, 1000]); e.vid = vid
    data = struct.pack('<III', magic, 12 + len(body) + vid, 12 + len(body)) + body + bytes(i & 255 for i in range(vid)); pos = [0]
    def rd(e, a, buf, n): b = data[pos[0]:pos[0] + n]; pos[0] += n; e.u.mem_write(buf, b)
    arch = B(e); f = e.alloc(0x124); p = e.alloc(4); e.wu(p, f); e.wu(0x552744, p if B(e, .7) else 0); e.stub('CLangArchive_OpenFile', arch); e.stub('CLangFile_Close')
    e.stub('CLangArchive_Read', 1, fn=lambda e, a: rd(e, a, a[1], a[2])); e.stub_addr(0x1FE8E5, 'CreateFileA', 'p', 'r', [('s', 's')] + [('s', 'i')] * 6, -1 if B(e, .15) else 0x44)
    e.stub_addr(0x1FED71, 'ReadFile', 'i', 'r', [('s', 'p'), ('s', 'p'), ('s', 'i'), ('s', 'o'), ('s', 'p')], 1, fn=lambda e, a: rd(e, a, a[1], a[2])); e.stub('XMemAlloc', lambda a: e.alloc(a[0])); return n
def _create(e): quiet(e); n = xpr(e); g = B(e, .2); return [e.alloc(0x1C), e.r.choice([0, 0, e.vid, e.vid - 1, e.vid + 1]), e.cstr('d:\\x.xpr'), e.alloc(1000), len(NAMES) if g else 0, tagtable(e, NAMES) if g else 0]
def _create0(e):
    """XPR0 without tags would sort through garbage: give every such file a table"""
    a = _create(e)
    if not a[5]: e.wu(a[0] + 0x14, 0, 0)
    return a
def _destroy(e): quiet(e); return [resource(e)]
LIST = 0x553E78
def plist(e, a=None):
    a = a or e.alloc(0x58); files = sorted(e.cstr(x) for x in e.r.sample(['d:\\a.xpr', 'D:\\A.xpr', 'd:\\b.xpr', 'd:\\c.xpr'], e.r.randrange(5))); e.res = [resource(e) for _ in files]
    for o in (8, 0x14, 0x2C): tree(e, None if B(e, .3) else [], a + o)
    t = tree(e, files, a + 0x20)
    for f, r in zip(files, e.res): e.wu(t.nodes[f] + 16, r)
    [vector(e, a + o, 4, e.r.randrange(4), lambda e, p, k: e.wu(p, e.cstr(['x', 'models/a.mdl', 'weapon_ak47', ''][k]))) for o in (0x38, 0x48)]; return a
def _cons(e): quiet(e); a = e.alloc(0x58); e.w(a, b'\x5a' * 0x58); return [a]
def _dest(e): quiet(e); return [plist(e)]
def _find(e): return [plist(e), e.cstr(e.r.choice(NAMES + ['Beta x', 'weapons 1', 'none', 'a b c', '']))]
def device(e):
    d = e.alloc(0x2500); e.u.mem_write(0x316FE8, struct.pack('<I', d)); p = e.alloc(0x100); e.wu(d, p, p + e.r.choice([0, 8, 16, 0x100])); e.wu(d + 0x2C, 0x777); e.u.mem_write(0x3181A4, struct.pack('<I', 0x8000))
    e.stub('D3D_MakeRequestedSpace', lambda a: e.alloc(16)); e.stub('D3D_DestroyResource')
    for i in range(4):
        if B(e): t = e.alloc(12); e.wu(t, e.r.choice([0x80000, 0x80001, 0x100000, 0x180002])); e.wu(d + 0xF88 + 4 * i, t)
def _free(e): quiet(e); device(e); a = plist(e); return [a, e.r.choice(e.res + [5])]
def _unload(e): quiet(e); device(e); return [plist(e), e.cstr(e.r.choice(['d:\\a.xpr', 'd:\\B.xpr', 'd:\\c.xpr', 'x']))]
def _load(e): quiet(e); e.stub('CXBPackedResource_Create', e.r.choice([0, 0, 0, -5]), fn=lambda e, a: resource(e, a[0])); return [plist(e), e.cstr(e.r.choice(['d:\\a.xpr', 'd:\\B.xpr', 'd:\\c.xpr', 'x'])), 0x5000, e.r.choice([0, 100])]
def _add(e): quiet(e); return [plist(e), e.cstr(e.r.choice(['x', 'models/a.mdl', 'weapon_ak47', '', 'new', 'X']))]
CASES = [case('CXBPackedResource_GetData', _get), case('CXBPackedResource_Create', _create0, n=400), case('CXBPackedResource_Destroy', _destroy), case('CXBPackedResource_Destruct', _destroy), case('ExportPrecacheList_Construct', _cons), case('ExportPrecacheList_Destruct', _dest),
    case('ExportPrecacheList_Find', _find), case('ExportPrecacheList_Free', _free), case('ExportPrecacheList_Unload', _unload), case('ExportPrecacheList_Load', _load), case('ExportPrecacheList_AddModel', _add), case('ExportPrecacheList_Add', _add)]
