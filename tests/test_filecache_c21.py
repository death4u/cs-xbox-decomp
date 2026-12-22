from test_filecache_containers_c21 import *
c2lib._fsize.update({0x114AD0: 0x62})
def sync(e):
    for i, n in enumerate(('EnterCriticalSection', 'LeaveCriticalSection', 'InitializeCriticalSection')): e.u.mem_write(0x3210C0 + 4 * i, struct.pack('<I', e.fn(n, 'v', 'p', 'r')))
    e.stub('CreateEvent_xb', 77); e.stub('SetEvent_xb', 1); e.stub('CloseHandle_xb', 1); e.stub('CreateThread_xb', 88); e.stub_addr(0x22DF0D, 'fprintf', 'i', 'c', [('s', 'p'), ('s', 's'), ('s', 'i')]); e.stub_addr(0x22D75E, 'fclose', 'i', 'c', [('s', 'p')])
def cput(e, a, src, n): e.w(a, bytes(e.u.mem_read(src, n)))
def cache(e):
    """a CFileCache whose entries are the symbols 0, 10, 20..; the symbol table is empty but full of numbers via `names`"""
    sync(e); c = e.alloc(0x168); l = lst(e); t = fnode(e, ck(e)); cput(e, c + 4, l, 0x24); cput(e, c + 0x28, t, 0x20); e.wu(c, e.vtable('CFileCacheV', 12)); ready(e); s, ws = table(e, icase=0); cput(e, 0x562118, s, 0x2C); els = gi(e, c + 0x2C); n = gi(e, c + 0x44)
    # let the names of the table be the symbols of the entries: sorted order = index order
    pos = sorted(range(n), key=lambda i: struct.unpack('<H', bytes(e.u.mem_read(els + 0x28 * i + 16, 2)))[0])
    for k, i in enumerate(pos): h(e, els + 0x28 * i + 16, k); e.wi(els + 0x28 * i + 0x14, e.r.choice([0, 1000, 1000])); e.wi(els + 0x28 * i + 0x18, 1010, 30, 5, B(e))
    f = fsys(e); e.wu(c + 0x54, f); e.virtual(f, 'IFileSystem', 'IsFileCacheEnabled', B(e, 0.9)); e.virtual(f, 'IFileSystem', 'GetLocalPath', 1); e.b(c + 0x50, 1, 1); e.b(c + 0x59, B(e), B(e, 0.8)); e.wi(c + 0x160, e.r.choice([0, 3]), 5000); e.wi(0x552960, 55); e.wi(0x527884, 66); return c
def v(e, c, slot, name, args='', ret='v', val=0): e.wu(e.ru(c) + 4 * slot, e.fn(name, ret, args, 't', val))
def path3(e, c): return e.cstr(('e:\\' if gi(e, c + 0x160) else '') + e.r.choice(WORDS + ['\\ab', 'new']))
def _cons(e): crt(e); sync(e); return [e.alloc(0x168)]
def _des(e): c = cache(e); e.wi(0x552960, e.r.choice([0, 55])); e.wi(c + 0x34, e.r.choice([0, -1])); e.wi(c + 12, e.r.choice([0, -1])); return c
def ent_(e, c): return e.r.randrange(max(gi(e, c + 0x44), 1))
def _seek(e): c = cache(e); return [c, ent_(e, c), e.r.randrange(0, 20), e.r.randrange(0, 4)]
def _read(e):
    c = cache(e); i = ent_(e, c); d = e.alloc(64); e.w(d, bytes(range(64))); a = gi(e, c + 0x2C) + 0x28 * i; e.wi(a + 0x14, d, d + e.r.randrange(0, 10), 30); return [c, i, e.alloc(64), e.r.choice([-1, 0, 1, 7, 30, 50])]
def _load(e): c = cache(e); return [c, e.cstr(e.r.choice(WORDS + ['neu']))]
def _pre(e):
    c = cache(e); f = e.ru(0x55295C); v(e, c, 1, 'LoadFile', 's'); k = e.r.randrange(0, 4); e.wi(c + 0x1C, e.r.choice([5, 512, 513])); e.virtual(f, 'IFileSystem', 'FS_fopen', e.r.choice([0, 9, 9, 9, 9])); e.virtual(f, 'IFileSystem', 'FS_fclose'); e.virtual(f, 'IFileSystem', 'FS_feof', [0] * k + [1] * 4)
    L = [e.r.choice([b'\0', b'maps/x.bsp,5\0', b'sound\0', b',\0']) for _ in range(4)]; it = iter(L); e.virtual(f, 'IFileSystem', 'FS_fgets', 1, lambda e, a: e.u.mem_write(a[1], next(it))); return [c, e.cstr('list.txt')]
def _en(e): c = cache(e); v(e, c, 5, 'Pause'); v(e, c, 6, 'Resume'); return [c, B(e)]
def _isl(e):
    c = cache(e); v(e, c, 8, 'IsLoaded', 'pi', 'b', B(e)); s = path3(e, c); e.virtual(e.ru(0x55295C), 'IFileSystem', 'GetLocalPath', 1, None); return [c, s if len(e.cs(s)) > 1 else e.cstr('ab'), B(e, 0.2)]
def _rel(e): c = cache(e); f = e.alloc(0x24); e.wi(f + 16, e.r.choice([-1, 0, 0])); return [c, e.r.choice([0, f, f, f])]
CASES = [case('CFileCache_Construct', _cons, n=20), case('CFileCache_Destruct', lambda e: [_des(e)]), case('CFileCache_DeletingDestructor', lambda e: [_des(e), B(e)]), case('CFileCache_FindEntry', lambda e: (lambda c: [c, path3(e, c)])(cache(e)), n=150), case('CFileCache_Seek', _seek), case('CFileCache_Read', _read), case('CFileCache_LoadFile', _load, n=150), case('CFileCache_LoadPreloadList', _pre, n=150),
    case('CFileCache_RemoveUsed', lambda e: [cache(e)], n=150), case('CFileCache_RemoveAll', lambda e: [cache(e)]), case('CFileCache_Pause', lambda e: [cache(e)], n=20), case('CFileCache_Resume', lambda e: [cache(e)], n=20), case('CFileCache_Enable', _en), case('CFileCache_IsLoaded', _isl, n=150), case('CFileCache_ReleaseFile', _rel), case('CAutoLock_Destruct', lambda e: (sync(e), (lambda a: (e.wu(a, 0x52784C), [a])[1])(e.alloc(4)))[1], n=5)]
