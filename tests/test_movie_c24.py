"""the .xmv player (src/engine/movie_c2.c)"""
import c2lib
c2lib.DATA0 = 0x314000                     # the data of Direct3D is compared as well
from eng24lib import *
from test_xbox_util_c24 import launcher
sizes({0xC6CB0: 0x67, 0xC6D20: 0x20, 0xC7310: 0x17})
M, F = 0x5522EC, 0x526CF0
def xmv(e):
    libc(e)
    for n in ('XMVDecoder_CloseDecoder', 'D3DDevice_EnableOverlay', 'XPhysicalFree', 'XMVDecoder_TerminatePlayback', 'Sleep_xb', 'CloseHandle_xb', 'D3DResource_Release', 'D3D_DestroyResource', 'IN_Commands', 'Controller_Update', 'GLimp_LogNewFrame', 'D3DDevice_UpdateOverlay', 'XMemFree'): e.stub(n)
    escape(e, 0x108470, 'DirtyDisc_ShowScreen', sym='DirtyDisc_ShowScreen')       # restarts the console
    e.wu(0x5EF674, e.fn('GL_EndRendering')); e.wu(0x6A8D3C, e.fn('qglViewport', args='iiii', conv='r')); l, t = e.r.randrange(50), e.r.randrange(50); e.wi(0x6CE210, l, t, l + 640, t + 480)
def tex(e): p = e.alloc(24); e.wu(p, e.r.choice([1, 2, 0x50001, 0x50002, 0x1040001, 0x80001, 0xD0001, 0x10001]), 0x1000, 0, 5, e.r.choice([0, 0x777])); return p
def movie(e):
    e.wu(M, e.r.choice([0, 0x99])); [e.wu(M + 4 + 4 * i, tex(e) if B(e, .8) else 0) for i in range(2)]; e.wu(M + 0x18, e.r.choice([0, 0x5000])); e.wu(F, *[e.r.randrange(1, 999) for _ in range(16)]); e.wu(F + 0x1C, e.r.choice([0, e.alloc(16)]))
def _clean(e): xmv(e); movie(e); return []
def _next(e):
    p = e.alloc(28); f = e.alloc(400); e.w(f, bytes(e.r.randrange(256) for _ in range(400))); n = e.r.randrange(300, 400)
    e.wu(p, 200, e.alloc(200), e.alloc(200), f, n, e.r.choice([0, 100, n, n - 7]), e.r.choice([0, 7, 6, 150, 200])); return [p if B(e, .9) else 0, e.alloc(4), e.alloc(4)]
def _rel(e): p = e.alloc(28); e.wu(p, 200); return [p if B(e, .9) else 0, 1, 2, e.r.choice([0, 199, 200, 201, 0xFFFFFFFF])]
def levels(e):
    e.stub('D3D_GetLevelInfo', fn=lambda e, a: [e.u.mem_write(p, struct.pack('<I', 0x100 + k)) for k, p in enumerate(a[3:])]); e.stub('D3D_CreateLevelSurface', 0x4440)
def frame(e, end=None):
    levels(e); st = {'n': 0}
    def nx(e, a): st['n'] += 1; r = 2 if end and st['n'] >= end else e.rs.choice([0, 1, 1, 2, 3] if end is None else [0, 1, 1]); e.u.mem_write(a[2], struct.pack('<I', r))
    e.stub('XMVDecoder_GetNextFrame', 0, fn=nx); d = e.alloc(0x2500); e.wu(0x316FE8, d); e.wi(d + 0x2410, B(e)); e.wi(d + 0x1DE8, B(e))
def _frame(e): xmv(e); movie(e); frame(e); e.wu(M + 0xC, *[tex(e) if B(e) else 0 for _ in range(3)]); return []
def fileio(e, size=None):
    e.stub_addr(0x1FE8E5, 'CreateFileA', 'p', 'r', [('s', 's')] + [('s', 'i')] * 6, -1 if B(e, .1) else 0x44); n = e.r.choice([-1, 0, 1, 0x7FF, 0x800, 0x801, 5000]) if size is None else size
    e.stub('GetFileSize', n)
    e.stub_addr(0x1FED71, 'ReadFile', 'i', 'r', [('s', 'p'), ('s', 'p'), ('s', 'i'), ('s', 'p'), ('s', 'o')], 0 if size is None and B(e, .4) else 1, fn=lambda e, a: e.log[-1][1].append(('s', e.rd(a[4], 20))))
    e.stub('GetLastError', e.r.choice([5, 997])); e.stub('GetOverlappedResult', 0 if size is None and B(e, .2) else 1, fn=lambda e, a: e.u.mem_write(a[2], struct.pack('<i', n)))
def _load(e):
    xmv(e); fileio(e)
    if B(e, .1): e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], 0)
    return [0 if B(e, .05) else e.cstr('d:\\x.xmv'), 0 if B(e, .05) else e.alloc(4), e.r.choice([0, e.alloc(4), e.alloc(4)])]
def pads(e):
    """buttons change from frame to frame: Controller_Update is where the real program reads them"""
    def rnd(r):
        for i in range(4): e.u.mem_write(0x384F78 + 0xE0 * i, struct.pack('<H8B', r.choice([0] * 12 + [16, 1]), *[r.choice([0] * 40 + [30, 31, 255]) for _ in range(8)]))
    rnd(e.r); e.mc.dirty.update((0x384000, 0x385000)); e.stub('Controller_Update', fn=lambda e, a: rnd(e.rs)); e.wi(0x3852F8, e.r.randrange(4))
def desc(e, streams): e.stub('XMVDecoder_GetVideoDescriptor', fn=lambda e, a: e.u.mem_write(a[1], struct.pack('<4I', 320, 240, 30, streams)))
def _mem(e):
    xmv(e); movie(e); pads(e); fileio(e, e.r.choice([0xFFF, 0x1000, 0x1800, 0x1800, 0x1800, 0x1800, 0x1800])); h = [0, e.r.choice([100, 0x1000, 0x1000, 0x1001]), 0x1000]
    def rd(e, a): e.w(a[1], struct.pack('<3I', *h))
    e.stub_addr(0x1FED71, 'ReadFile', 'i', 'r', [('s', 'p'), ('s', 'p'), ('s', 'i'), ('s', 'p'), ('s', 'o')], 1, fn=rd); e.stub('GetFileAttributes_xb', e.r.choice([-1, 0x20]))
    e.stub('XMVDecoder_CreateDecoderForPackets', e.r.choice([0, 0, 0, 0, 0, 0, -5]), fn=lambda e, a: e.w(a[5], b'\x99\0\0\0')); e.stub('XPhysicalAlloc', 0x80100000 - 0); desc(e, e.r.randrange(3)); e.stub('XMVDecoder_GetAudioDescriptor', fn=lambda e, a: e.w(a[2], bytes(range(1, 17))))
    e.stub('XMVDecoder_EnableAudioStream', lambda a: -1 if e.rs.random() < .05 else 0); e.stub('D3D_EncodeFormat', 0x25800, fn=lambda e, a: [e.u.mem_write(p, struct.pack('<I', 7 + k)) for k, p in enumerate(a[8:])]); e.stub('XMemAlloc', lambda a: 0 if e.rs.random() < .04 else e.alloc(32))
    frame(e, e.r.randrange(1, 12)); e.wu(0x553650, 0x1234); return [e.cstr('d:\\x.xmv'), B(e, .8), e.r.choice([0, 0, e.fn('idle', 'b', val=lambda a: e.rs.random() < .7)])]
def _thread(e): e.stub('XMVDecoder_Play', 0); return [e.r.choice([0, 5])]
def _play(e):
    xmv(e); pads(e); e.stub('XMVDecoder_CreateDecoderForFile', e.r.choice([0, 0, 0, 0, -5]), fn=lambda e, a: e.u.mem_write(a[2], b'\x99\0\0\0')); e.stub('GetFileAttributes_xb', -1); desc(e, e.r.randrange(3)); e.stub('XMVDecoder_EnableAudioStream'); e.stub('CreateThread_xb', 0x55)
    e.stub('WaitForSingleObject_xb', [258] * e.r.randrange(12) + [0]); return [e.cstr('d:\\x.xmv'), B(e, .8), B(e)]
CASES = [case('Movie_Cleanup', _clean), case('Movie_GetNextPacket', _next), case('Movie_ReleasePacket', _rel), case('Movie_GetFrame', _frame), case('Movie_LoadFile', _load, n=300), case('Movie_PlayFromMemory', _mem, n=300), case('Movie_Thread', _thread), case('Movie_Play', _play, n=300)]
