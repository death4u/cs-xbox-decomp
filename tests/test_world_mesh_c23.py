"""the world mesh: buffers, batches, push buffer (src/cl_dll/world_mesh_c2.c)"""
from mesh23lib import *
D0, D1 = 0x314900, 0x3181B0                     # the Direct3D library's data: outside the part of memory that c2lib restores and compares
WC = 0x80000000
SETRS = 'FillMode ZEnable StencilEnable CullMode TextureFactor ZBias LogicOp ShadowFunc LineWidth YuvEnable'.split()
def flog(name, n, k=1):
    """log the n floats that argument k points to"""
    def f(e, a): m = n or a[2]; e.log.append((name + ' data', [('f', x) for x in struct.unpack('<%df' % m, e.u.mem_read(a[k], 4 * m))]))
    return f
def psdef(e, a):
    if a[0]: o, x, d = struct.unpack('<3I', e.u.mem_read(a[0], 12)); e.log.append(('psdef', [('i', o), ('i', x)] + [('i', v) for v in struct.unpack('<60I', e.u.mem_read(d, 0xF0))]))
def d3d(e):
    """a random but equal state of the library on both sides, a device in scratch memory, its functions stubbed"""
    r = e.r; e.u.mem_write(D0, IMG[D0 - IB:D1 - IB])
    pb = e.alloc(0x100); dev = e.dev = e.alloc(0x2800); e.wu(dev, pb, pb + r.choice([0, 0x80]), r.randrange(256)); e.wu(dev + 0x2C, r.randrange(1, 99))
    def put(a, *v): e.u.mem_write(a, struct.pack('<%dI' % len(v), *v))
    put(0x316FE8, dev); put(0x316FF0, r.getrandbits(24)); put(0x314B48, r.randrange(256)); put(0x3181A4, 0x80000); e.idx = e.alloc(0x4000); put(0x317E98, e.idx)
    put(0x316FF8, *[r.randrange(1000) for _ in range(166 if False else 60)])
    for i in range(6): put(0x314930 + 4 * r.randrange(128), r.randrange(100))
    for i in range(10 * 16): e.f(dev + 0xC60 + 4 * i, r.uniform(-3, 3))
    e.snap = e.alloc(D1 - D0)
    for n in SETRS: e.stub('D3DDevice_SetRenderState_' + n)
    for n in 'SetShaderConstantMode SetRenderState_Simple SetVertexShader SetTexture KickOff BeginPushBuffer EndPushBuffer RunPushBuffer LoadVertexShaderProgram SelectVertexShaderDirect SetStreamSource SetIndices DrawIndexedVertices'.split(): e.stub('D3DDevice_' + n)
    e.stub('D3DDevice_DrawVerticesUP', fn=lambda e, a: e.log.append(('up', [('i', v) for v in struct.unpack('<9I', e.u.mem_read(a[2], 36))])))
    e.stub('D3DDevice_SetPixelShader', fn=psdef); e.stub('D3DDevice_SetVertexShaderConstant1', fn=flog('c1', 4)); e.stub('D3DDevice_SetVertexShaderConstant4', fn=flog('c4', 16)); e.stub('D3DDevice_SetVertexShaderConstantNotInline', fn=flog('cn', 0))
    e.stub('D3D_BlockOnTime'); e.stub('D3D_MakeRequestedSpace', lambda a: pb + 0x40)
def after(e): e.w(e.snap, bytes(e.u.mem_read(D0, D1 - D0)))
def _draw(e): d3d(e); e.wu(0x552C04, 0x1234560); e.wu(0x552C0C, e.r.choice([0x35D280, 0x7654320])); return []

def _build(e):
    d3d(e); libc(e); r = e.r; mc = e.mc
    if not hasattr(mc, 'wc'): e.u.mem_map(WC | SCR, 0x01000000); mc.wc = []
    for a, n in mc.wc: e.u.mem_write(a, b'\0' * n)
    mc.wc = []; e.gpu = []
    def xalloc(a):
        p = e.alloc(max(a[0], 4))
        if a[1] == 0xB2800000: e.gpu.append((p, a[0])); mc.wc.append((p | WC, a[0]))
        elif a[1] == 0x64800000: e.wu(p, 0, 0, 0)
        return p
    busy = r.randrange(4)
    def vbbusy(a):                              # the library's memory comes back with a use count or a time of last use
        p = xalloc(a)
        if a[1] == 0x64800000: e.wu(p + 8, r2 if busy == 1 else 0)
        return p
    r2 = r.randrange(1, 1000)
    e.stub('XMemAlloc', vbbusy); e.stub('XMemFree')
    surfset(e, 0x5693C4); k = keys(e)
    Tree(e, k, 0x20, 0x1D, 0x569398, lambda e, p: lmtree(e, p, keys(e, n=e.r.choice([0, 1, 2, 4]))))
    e.wu(0x5693B4, 0, 0, 0, 0) if r.random() < .8 else vec(e, 24, 0x5693B4)
    e.wu(0x552C04, r.choice([0, 0, 0, 0x4440]))
    n = [0]; sizes = [r.randrange(0x100, 0x20000)] + [r.randrange(0x100, 0x30000) for _ in range(3)] + [0x100]
    e.stub('D3DDevice_CreatePushBuffer', lambda a: e.pb); e.stub('D3DResource_Release'); e.stub('WorldMesh_DrawBatches')
    def create(e, a): e.pb = e.alloc(0x18); e.pbs = e.pb
    def end(e, a): e.wu(e.pb + 12, sizes[min(n[0], 4)]); n[0] += 1
    e.stub('D3DDevice_CreatePushBuffer', lambda a: e.pb, create); e.stub('D3DDevice_EndPushBuffer', fn=end); return []
def abuild(e):
    after(e)
    for p, n in e.gpu:
        if n: e.w(p, bytes(e.u.mem_read(p | WC, n)))

def _batches(e):
    d3d(e); r = e.r
    e.wu(0x5519AC, e.fn('qglSelectTexture', 'v', 'i', 'r', cb=lambda e, a: e.wi(0x45281C, a[0] - 0x835E) if r1 else None)); r1 = r.random() < .9
    e.wu(0x6A89E8, e.fn('qglEnable', 'v', 'i', 'r')); e.wu(0x6A8AA0, e.fn('qglBindTexture', 'v', 'ii', 'r'))
    e.wu(0x6A88D8, e.fn('qglColorTable', 'v', 'iiiiip', 'r') if r.random() < .8 else 0)
    e.wi(0x37778C, r.random() < .85); e.wi(0x3729B8, r.choice([0x835E, 0x835F])); e.wi(0x372A24, r.randrange(1, 99)); e.wi(0x372A28, r.randrange(1, 99), r.randrange(1, 99)); e.wi(0x372A20, r.randrange(-1, 4))
    e.wi(0x45281C, r.randrange(2)); e.wi(0x4527E4, 1); e.f(0x372954, r.choice([0, 0, 0, 0, 1])); e.wi(0x741F30, 77); e.wi(0x377630, 0)
    e.f(0x37741C, r.choice([0, 1])); e.b(0x551810, r.randrange(2)); e.wi(0x371174, 5)
    for i in range(14): e.f(0x552BCC + 4 * i, r.uniform(-4000, 4000))
    e.wi(0x5437C4, 0x1110, 0, 0x2220)
    rbytes(e, 0x551E78, 0x34)
    e.b(0x5BDA6C, r.random() < .4); e.wu(0x552C0C, r.choice([0, 0x4560])); sb = e.alloc(12); e.wu(sb, 1, 0x7890); e.wu(0x552C08, 0)
    give = r.random() < .6
    e.stub('VertexShader_AssembleFile', fn=lambda e, a: e.wu(a[1], sb) if give else None)
    e.stub('XGL_ApplyTextureStages'); found = {t: r.choice([0, 0x9990, 0x8880]) for t in range(8)}
    def scales(e, a): e.u.mem_write(a[1], struct.pack('<f', 1.5 + (a[0] & 3))); e.u.mem_write(a[2], struct.pack('<f', 2.5 + (a[0] & 1)))
    e.stub('DetailTexture_Find', lambda a: found[a[0] & 7], scales)
    n = r.choice([0, 1, 2, 5, 9]); v = e.alloc(24 * n + 4)
    if n or r.random() < .5: e.wu(0x5693B8, v, v + 24 * n, v + 24 * n)
    for i in range(n): e.wi(v + 24 * i, r.choice([-1, 1, 1, 2, 3, 0x10004, 0x30005]), r.choice([-1, 40, 40, 41, 0x20042]), i, 4, r.randrange(0, 500), r.randrange(0, 60))
    return []

MSG = ['error 1\r\nerror 2\n\rx\ny\rz', 'one line', '', '\n\n', 'a\rb\rc', 'a\n\rb\r']
def _asm(e):
    r = e.r; libc(e); n = r.randrange(1, 300)
    e.stub_addr(0x22D56D, 'fopen', 'p', 'c', [('s', 's'), ('s', 's')], 0x5550); e.stub_addr(0x22F0F5, 'fseek', 'i', 'c', [('s', 'p'), ('s', 'i'), ('s', 'i')]); e.stub_addr(0x22F2A0, 'ftell', 'i', 'c', [('s', 'p')], n)
    e.stub_addr(0x22E0FF, 'fread', 'i', 'c', [('s', 'p'), ('s', 'i'), ('s', 'i'), ('s', 'p')], n); e.stub_addr(0x22D75E, 'fclose', 'i', 'c', [('s', 'p')]); e.stub('XMemFree')
    def buf(ref, data): b = e.alloc(12); e.wu(b, ref, data); return b
    fail = r.random() < .5; out = e.alloc(4); refs = lambda: r.choice([1, 1, 2, 3])
    e.wu(out, r.choice([0, buf(refs(), r.choice([0, 0x6660]))])); err = buf(refs(), e.cstr(r.choice(MSG))) if fail or r.random() < .4 else 0
    if err and not fail and r.random() < .4: e.wu(err + 4, 0)
    code = buf(1, 0x7770)
    def res(e, a): e.u.mem_write(a[6], struct.pack('<I', err)); fail or e.u.mem_write(a[5], struct.pack('<I', code))
    e.stub('XGAssembler_Assemble', 0x80004005 if fail else 0, res); return [e.cstr('D:\\x.vsh'), out]
CASES = [case('WorldMesh_Draw', _draw, n=50, setup_after=after), case('WorldMesh_DrawBatches', _batches, setup_after=after), case('VertexShader_AssembleFile', _asm),
  case('WorldMesh_Build', _build, setup_after=abuild, note='failed allocations are not tested: the original then writes through a NULL buffer')]
