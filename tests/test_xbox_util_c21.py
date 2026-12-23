"""src/cl_dll/xbox_util_c2.c, soundtrack_vector_c2.c, and two leftovers of the file system"""
from ui21lib import *
def item(e, n=1): a = e.alloc(76 * max(n, 1)); e.w(a, bytes(e.r.randrange(256) for _ in range(76 * n))); return a
def sv(e, room=None):
    libc(e); n = e.r.randrange(0, 7); cap = n + (e.r.choice([0, 0, 1, 3, 5]) if room is None else room); a = item(e, cap) if cap else 0; v = e.alloc(16); e.wu(v, 9, a, a + 76 * n, a + 76 * cap); return v, a, n
def val(e, a, n): return a + 76 * e.r.randrange(n) if n and B(e) else item(e)
def _ins(e): v, a, n = sv(e); return [v, a + 76 * e.r.randrange(n + 1) if a else 0, e.r.choice([0, 1, 1, 2, 3, 5]), val(e, a, n)]
def _in1(e): v, a, n = sv(e); return [v, e.alloc(4), a + 76 * e.r.randrange(n + 1) if a else 0, val(e, a, n)]
def _rng(e): n = e.r.randrange(0, 5); a = item(e, n + 3); return a, n
def _pp(e): v = e.alloc(16); n = e.r.randrange(4); c = n + e.r.randrange(3); a = e.alloc(4 * c + 4) if c else 0; e.wu(v, 9, a, a + 4 * n, a + 4 * c); e.stub('CareerTaskVector_InsertN'); x = e.alloc(4); e.wu(x, 0x1234); return [v, x]
def _swz(e): libc(e); d = e.alloc(28); w, h, b = e.r.choice([1, 4, 8]), e.r.choice([1, 2, 8]), e.r.choice([1, 2, 4]); e.wi(d, 6, 0, 0, 0, 0, w, h); s = e.alloc(w * h * b); e.w(s, bytes(e.r.randrange(256) for _ in range(w * h * b))); l = e.alloc(8); e.wu(l, 4, s); e.stub('XGBytesPerPixelFromFormat', b); e.stub('XGSwizzleRect', fn=lambda e, a: e.log[-1][1].append(('b', bytes(e.u.mem_read(a[0], w * h * b))))); return [d, l]
def _cube(e):
    libc(e); n = e.r.choice([2, 3, 8, 1 + 16]); f = e.r.choice([0, 0, 0, 1, 2]); k = [0]
    def xm(a): k[0] += 1; return 0 if k[0] == f else e.alloc(a[0]) | (0x80000000 if k[0] == 2 else 0)
    def info(e, a): e.u.mem_write(a[3], struct.pack('<I', 0x700)); [e.u.mem_write(p, struct.pack('<I', 0x800 + i)) for i, p in enumerate(a[4:])]
    e.stub('XMemAlloc', xm); e.stub('XMemFree'); e.stub('D3D_EncodeFormat', 4096, lambda e, a: (e.u.mem_write(a[8], b'\x11\0\0\0'), e.u.mem_write(a[9], b'\x22\0\0\0'))); e.stub('D3D_GetLevelInfo', fn=info)
    com = e.r.choice([0x50001, 0x50002, 0x40001, 0xD0001, 0x50001]); s = e.alloc(24); par = B(e) * 0x99
    e.stub('D3D_CreateLevelSurface', s, lambda e, a: e.u.mem_write(s, struct.pack('<6I', com, 1, 2, 3, 4, par))); e.stub('D3D_BlockOnResource'); e.stub('D3DResource_Release'); e.stub('D3D_DestroyResource'); e.stub('XGSwizzleRect', fn=lambda e, a: e.log[-1][1].append(('b', bytes(e.u.mem_read(a[0], n * n * 4))))); return [e.alloc(4), n]
def _load(e):
    f = e.r.choice([0, 0, 0, 1, 2, 3, 4, 5]); libc(e); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: 0 if f == 3 else e.alloc(64)); e.stub('CreateFileA', -1 if f == 1 else 0x55); e.stub('GetFileSize', -1 if f == 2 else e.r.choice([0, 1, 2048, 5000])); e.stub('CloseHandle_xb', 1); r = f in (4, 5) or B(e)
    e.stub('ReadFile', 0 if f == 4 or B(e) else 1, lambda e, a: e.log[-1][1].append(('b', bytes(e.u.mem_read(a[4], 20))))); e.stub('GetLastError', 5 if f == 4 else 997); e.stub('GetOverlappedResult', f != 5, lambda e, a: e.u.mem_write(a[2], struct.pack('<I', 1234))); return [e.cstr('d:\\x.xwb'), e.alloc(4), e.alloc(4)]
def _dd(e):
    e.b(0x55272C, e.r.random() < .1); e.stub('GetLanguage_xb', e.r.randrange(0, 9)); e.stub('XMemAlloc', lambda a: e.alloc(a[0]) + 0x0); e.stub('XFreeSection'); hs = 0x100; w = [b'XPR0', struct.pack('<II', hs + 90, hs)]
    for i in range(9): w.append(struct.pack('<5I', e.r.choice([0x40001, 0x20001]), 10 * i, 0, 6, 7))
    d = b''.join(w); e.w(0x7DF580, d + b'\0' * (hs - len(d)) + bytes(e.r.randrange(256) for _ in range(90))); return []
def _log(e): e.b(0x552748, B(e, .9)); e.w(0x552750, b'old.txt\0'); e.stub_addr(0x238F72, 'unlink', 'i', 'c', [('s', 's')]); return [e.r.choice([0, e.cstr('d:\\maps\\de_dust'), e.cstr('q' * 300)])]
CASES = [case('PtrVector_PushBack', _pp, n=60), case('SoundtrackVector_Size', lambda e: [sv(e)[0]], n=20), case('SoundtrackVector_PushBack', lambda e: (lambda t: [t[0], val(e, t[1], t[2])])(sv(e)), n=60), case('SoundtrackVector_Insert', _in1, n=80), case('SoundtrackVector_InsertN', _ins, n=300),
    case('Soundtrack_Fill', lambda e: (lambda t: [t[0], t[0] + 76 * t[1], item(e)])(_rng(e)), n=20), case('Soundtrack_CopyBackward', lambda e: (lambda t: [t[0], t[0] + 76 * t[1], t[0] + 76 * (t[1] + e.r.randrange(3))])(_rng(e)), n=30), case('Soundtrack_UninitializedFill', lambda e: (lambda t: [B(e, .9) and t[0], t[1] if 0 else 1, item(e), 0])(_rng(e)), n=20), case('Soundtrack_UninitializedCopy', lambda e: (lambda t: [t[0], t[0] + 76 * t[1], item(e, 5), 0])(_rng(e)), n=20),
    case('SwizzleLevel', _swz, n=30), case('XBUtil_CreateNormalizationCubeMap', _cube, n=30), case('LoadFileToMemory', _load, n=100), case('DirtyDisc_LoadTexture', _dd, n=60), case('LogCacheTree_Begin', _log, n=20), case('CFileHandle_Construct', lambda e: [item(e)], n=2)]
