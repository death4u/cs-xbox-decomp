"""d3dc22: Xbox Direct3D stand-in for the tests of the vertex-buffer model renderers: the device, stubs of the D3D functions that log
their data, GL function pointers, GPU memory behind the 80000000 mapping"""
import c2lib
c2lib.DATA0 = 0x314000                     # D3D's own data (device, shadow constants) is compared as well
from c22lib import *
GPU = c2lib.SCR | 0x80000000; GPUN = 0x10000; _gpu = []
DEV, PDEV, SEG = 0x314B40, 0x316FE8, 0x3181A4
def data(name, i, n):
    """after a logged call: n floats that its argument i points to"""
    def fn(e, a):
        k = n if isinstance(n, int) else a[n[0]]
        e.log.append((name + ' data', [('f', x) for x in e.rv(a[i], k)]))
    return fn
def d3d(e):
    """device with a push buffer, random matrices, all D3D functions stubbed"""
    mc = c2lib.machine()
    if not _gpu: c2lib.map_once(mc.u, GPU, GPUN); _gpu.append(1)
    mc.u.mem_write(GPU, b'\0' * GPUN); e.gpu = GPU; put = e.alloc(0x100); room = e.r.random() < .8
    e.wi(DEV, put, put + (0x80 if room else 0), e.r.choice([0, 0, 0x10])); e.wi(DEV + 0x2C, e.r.randrange(1, 999)); e.wi(PDEV, DEV); e.wi(SEG, 0x8000)
    e.randomize(DEV + 0xC60, 160, -3, 3)
    for s in (0, 1, 6): e.f(DEV + 0xC60 + 64 * s, *[e.r.uniform(-3, 3) for i in range(16)])
    e.wi(0x317E98, 0x01000000); e.stub('D3D_MakeRequestedSpace', e.alloc(0x100)); e.stub('D3D_BlockOnTime')
    for n in 'SetRenderState_ZBias SetPixelShader SetTexture SetStreamSource LoadVertexShaderProgram SelectVertexShaderDirect SetShaderConstantMode SetVertexShader DrawIndexedVertices'.split(): e.stub('D3DDevice_' + n)
    e.stub('D3DDevice_SetVertexShaderConstant1', fn=data('constant', 1, 4)); e.stub('D3DDevice_SetVertexShaderConstantNotInline', fn=data('constants', 1, (2,)))
    e.stub('D3D_DestroyResource'); e.stub('XGL_SetRenderState'); e.stub('XGL_ApplyTextureStages'); gl(e)
def gl(e):
    for a, n, t in ((0x5519AC, 'qglSelectTextureSGIS', 'i'), (0x6A8AA0, 'qglBindTexture', 'ii'), (0x6A89E8, 'qglEnable', 'i'), (0x6A862C, 'qglDisable', 'i'), (0x6A88D8, 'qglColorTableEXT', 'iiiiip')): e.wi(a, e.fn(n, 'v', t, 'r'))
    if chance(e, .2): e.wi(0x6A88D8, 0)
    e.wi(0x37778C, chance(e, .8)); e.wi(0x3729B8, 0x835E); e.wi(0x377630, 0); e.wi(0x741F30, 77); e.f(0x372954, e.r.choice([0.0, 0.0, 0.0, 1.0])); e.wi(0x551998, chance(e, .3)); e.wi(0x45281C, chance(e, .3))
def buffers(e, fail=.15):
    """XMemAlloc: headers and index buffers from the scratch memory, vertex data from the GPU memory"""
    bad = chance(e, 0); lock = e.r.choice([0, 0, 1, 2])
    def al(a):
        if a[1] == 0xB2800000: p = e.gpu; e.gpu += a[0] + 15 & ~15; return p & 0x7FFFFFFF
        p = e.alloc(a[0])
        if lock and a[1] == 0x64800000: e.wi(p + 8, 0x33 if lock == 1 else 0)
        return p
    e.stub('XMemAlloc', al); e.stub('XMemFree'); libc(e)
def gpu_after(e): e.w(e.alloc(e.gpu - GPU + 16), e.rd(GPU, e.gpu - GPU + 16))
def heapvec(e, a, items, size, cap=None):
    """a std::vector at a with the packed items"""
    n = len(items); cap = max(cap or n, n); p = e.alloc(max(cap * size, 4)) if cap else 0
    for i, x in enumerate(items): e.w(p + i * size, x)
    e.wi(a + 4, p, p + n * size, p + cap * size); return p
