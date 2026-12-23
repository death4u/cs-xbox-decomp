"""the controllers; copying files"""
from eng23lib import *
import mesh23lib
IN = 0x384E70
def xpp(e):
    for a, n, at in ((0x3193C9, 'XGetDeviceChanges', 'poo'), (0x319436, 'XInputOpen', 'piip'), (0x319498, 'XInputGetCapabilities', 'pp'), (0x319670, 'XInputGetState', 'pp')): pass
def pads(e):
    for i in range(4):
        g = IN + 0x108 + 0xE0 * i; e.randomize(g, 0x38); e.h(g + 0x24, e.r.choice([0, 1, 0x30])); [e.wi(g + 0x28 + 4 * k, flip(e)) for k in range(8)]; e.wi(g + 0xD4, flip(e, .8) * (0x70 + i))
def state(e, a):
    p = lambda: e.rs.choice([0, 0, -32768, 32767, 1000, 7863, 7864, 8000, -9000, 10000, -10000]); z = e.rs.random() < .4
    e.u.mem_write(a[1], struct.pack('<IH8B4h', 5, 0 if z else e.rs.choice([0, 1, 0x30]), *[0 if z else e.rs.choice([0, 30, 31, 255]) for _ in range(8)], p(), p(), p(), p()))
def _get(e): pads(e); e.stub('XBInput_UpdateDevices'); e.stub_addr(0x319670, 'XInputGetState', 'i', 'r', [('s', 'p'), ('s', 'p')], fn=state); e.b(0x5619E4, flip(e)); e.b(0x5BD984, flip(e), flip(e)); return [IN]
def _upd(e):
    pads(e); e.stub('XGetDeviceChanges_xb', 1, lambda e, a: (e.u.mem_write(a[1], struct.pack('<I', e.rs.randrange(16))), e.u.mem_write(a[2], struct.pack('<I', e.rs.randrange(16))))); e.stub('XInputClose_xb'); e.stub_addr(0x319670, 'XInputGetState', 'i', 'r', [('s', 'p'), ('s', 'p')], fn=state)
    e.stub_addr(0x319436, 'XInputOpen', 'p', 'r', [('s', 'p'), ('s', 'i'), ('s', 'i'), ('s', 'p')], lambda a: e.rs.choice([0, 0x99])); e.stub_addr(0x319498, 'XInputGetCapabilities', 'i', 'r', [('s', 'p'), ('s', 'p')]); return [IN]
def _copy(e):
    mesh23lib.libc(e); e.wu(0x37A1F4, 0x400, 0x200); bs = 0x400; high = 0; size = e.r.choice([0, 1, 512, 513, 1024, 1025, 2048, 3000, 5000]); e.wu(0x55204C, 0 if flip(e) else e.alloc(0x800)); bad = e.r.choice([0] * 8 + [1, 2, 3, 4, 5]); n = [0]; left = [size]; req = {}
    def create(a): n[0] += 1; return -1 if (bad == 1 and n[0] == 1) or (bad == 2 and n[0] == 2) or (bad == 5 and n[0] == 3) else 0x100 + n[0]
    e.stub('CreateFileA', create); e.stub('GetFileTime', int(bad != 3), lambda e, a: e.u.mem_write(a[1], struct.pack('<2I', 7, 8))); e.stub('GetFileSize', size, lambda e, a: e.u.mem_write(a[1], struct.pack('<I', high))); e.stub('SetEndOfFile_xb', int(bad != 4)); e.stub('GetLastError', 5)
    for x in ('CloseHandle_xb', 'SetFilePointerEx', 'DeleteFile_xb', 'SetFileTime', 'Sleep_xb'): e.stub(x)
    ovl = lambda e, a: e.log[-1][1].append(('i', struct.unpack('<q', e.rd(a[4] + 8, 8))[0]))
    e.stub('ReadFile', 1, lambda e, a: (ovl(e, a), req.__setitem__(a[0], min(a[2], left[0])), left.__setitem__(0, left[0] - req[a[0]]))); e.stub('WriteFile_xb', 1, lambda e, a: (ovl(e, a), req.__setitem__(a[0], a[2])))
    e.stub('GetOverlappedResult', lambda a: int(e.on['ok']), lambda e, a: (e.on.__setitem__('ok', e.rs.random() < .6), e.u.mem_write(a[2], struct.pack('<I', req[a[0]]))))
    return [e.cstr('d:\\a'), e.cstr('z:\\a')]
def _dir(e):
    e.stub('CreateDirectoryA'); e.stub('CopyFileOverlapped', 1); e.stub('CloseHandle_xb'); e.stub('GetLastError', e.r.choice([2, 5])); depth = [0]; e.stub('Sleep_xb')
    def entry(e, a):
        t = e.rs.choice([5, 6]); e.u.mem_write(a[1], struct.pack('<11I', e.rs.choice([0x80, 0x80, 0x10]) if depth[0] < 3 else 0x80, t, 1, 2, 2, 3, 3, e.rs.choice([0, 0, 0, 1]), 100, 0, 0) + e.rs.choice([b'a.txt', b'maps', b'c']) + b'\0')
    def first(a): return 0x55 if e.rs.random() < .85 else -1
    def ff(e, a): depth[0] += 1; entry(e, a)
    e.stub('FindFirstFile_xb', first, ff); e.stub('FindNextFile_xb', lambda a: int(e.rs.random() < .6), entry); e.stub('GetFileAttributesExA', lambda a: int(e.rs.random() < .85), lambda e, a: e.u.mem_write(a[2], struct.pack('<9I', 0x80, e.rs.choice([5, 6]), 1, 2, 2, 3, 3, 0, e.rs.choice([100, 100, 99]))))
    return [e.cstr('d:\\x\\'), e.cstr('z:\\'), flip(e, .8), flip(e, .7)]
def _cdir(e): mesh23lib.libc(e); e.wu(0x55204C, flip(e) and e.alloc(16)); e.stub('CopyDirectoryFiles', 1); return [e.cstr('d:\\x\\'), e.cstr('z:\\'), 1, 1]
CASES = [case('XBInput_GetInput', _get, n=400), case('XBInput_UpdateDevices', _upd), case('CopyFileOverlapped', _copy, n=400), case('CopyDirectoryFiles', _dir, n=300), case('CopyDirectory', _cdir, n=20)]
