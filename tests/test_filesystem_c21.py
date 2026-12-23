from test_filecache_c21 import *
C = lambda e, a, n, r, *args, val=0, fn=None: e.stub_addr(a, n, r, 'c', [('s', t) for t in args], val, fn)
NAMES = WORDS + ['sub/x.nav', 'pak.wad', 'a/b.bsp', 'foo.txt', 'Maps/De.BSP']
def files_(e):
    crt(e); sync(e); C(e, 0x22D56D, 'fopen', 'p', 's', 's', val=lambda a: e.rs.choice([0, 9, 9])); C(e, 0x22D431, 'printf', 'i', 's'); C(e, 0x22F984, 'mkdir', 'i', 's'); C(e, 0x238F72, 'unlink', 'i', 's')
    e.stub('LogCacheTree') ; e.stub('LogCacheTree_Begin')
    for n, r in (('CLangArchive_FileExists', B(e, 0.7)), ('CLangArchive_FindFile', e.r.choice([-1, 5, 5])), ('CLangArchive_OpenFile', B(e, 0.8)), ('CLangArchive_Read', 6), ('CLangArchive_Seek', B(e)), ('CLangFile_Close', 0), ('CLangArchive_Destruct', 0)): e.stub(n, r)
def lang(e): a = e.alloc(0x300); e.wi(a + 0x120, 3); e.wi(a + 0x238, e.r.choice([-1, 40, 40, 40]), 0, e.r.choice([0, 20, 40])); e.b(a + 0x244, B(e, 0.2)); p = e.alloc(4); e.wu(p, a); return p
def handle(e, null=True):
    """an open file of any kind"""
    if null and B(e, 0.05): return 0
    h_ = e.alloc(0x24); k = e.r.choice(['cache', 'lang', 'langbuf', 'file', 'file', 'pack', 'none']); e.wi(h_ + 8, e.r.choice([0, 10, 40]), 0, -1); e.b(h_ + 0x14, 0); e.wi(h_ + 0x18, e.r.choice([0, 100]) if k == 'pack' else 0, 40, 77)
    if k == 'cache': e.wi(h_ + 0x10, 0)
    if k.startswith('lang'): e.wu(h_, lang(e))
    if k == 'langbuf': b = e.alloc(64); e.w(b, bytes(range(64))); e.wu(h_ + 4, b)
    if k in ('file', 'pack'): e.wi(h_ + 12, e.r.choice([4, 5, 9, 20])); e.b(h_ + 0x14, k == 'pack')
    return h_
def gcache(e):
    c = cache(e); cput(e, 0x562148, c, 0x168)
    if gi(e, 0x562148 + 0x44): d = e.alloc(64); e.w(d, bytes(range(64))); a = gi(e, 0x562174); e.wi(a + 0x14, d, d + e.r.choice([0, 10, 30, 31]), 30, 88, 2)
    e.wi(0x562148 + 0x160, 0)
def fsm(e, npk=None):
    """a file system with a few search paths, some of them packs"""
    files_(e); gcache(e); s, ws = table(e, e.r.randrange(4, 9), icase=0); e.wu(0x552964, s); e.b(0x5BDA3C, 1); f = fsys(e); n = e.r.randrange(0, 5) if npk is None else npk; mem = e.alloc(0x38 * 8)
    for i in range(n):
        a = mem + 0x38 * i; e.w(a, bytes(0x38)); h(e, a, e.r.choice(list(range(len(ws))) + [0xFFFF]) if B(e, 0.3) else e.r.randrange(len(ws)), e.r.randrange(len(ws))); pk_ = B(e, 0.35); e.b(a + 4, B(e, 0.2), pk_); e.wi(a + 8, 99); t = itree(e, e.r.randrange(0, 9), 0x1C, 0x114880, 0x5C9638); els = gi(e, t + 4); m = gi(e, t + 0x1C)
        for j, k in enumerate(sorted(range(m), key=lambda i: struct.unpack('<H', bytes(e.u.mem_read(els + 0x1C * i + 16, 2)))[0])): h(e, els + 0x1C * k + 16, j if j < len(ws) else 0xFFFF)
        cput(e, a + 0x18, t, 0x20); hp = e.alloc(0x24); e.wi(hp + 12, 20 + i); e.wu(a + 12, hp)
    e.wu(f + 0x40, mem if n else 0, 8 if n else 0, 0, n); o = files(e); cput(e, f + 4, o, 16); p = ptrs(e); cput(e, f + 0x18, p, 16); d = finds2(e); cput(e, f + 0x2C, d, 16); e.wi(f + 0x54, e.r.choice([-1, 1, 1, 3]), 0, 2)
    for v_, r in (('Close', 0), ('Seek', 0), ('Read', 0), ('Size', 55), ('GetFileTime', 66), ('FS_fopen', lambda a: e.rs.choice([0, 9, 9])), ('FS_fclose', 0), ('FS_fseek', 0), ('FS_ftell', e.r.choice([50, 100, 140, 200])), ('FS_feof', B(e)), ('FS_fread', 5), ('FS_fwrite', 6), ('FS_vfprintf', 7), ('FS_ferror', B(e)), ('FS_fflush', 0), ('FS_fgets', 1), ('FS_FindFirstFile', lambda a: e.rs.choice([-1, 5])), ('FS_FindNextFile', B(e)), ('FS_FindClose', 1)): e.virtual(f, 'IFileSystem', v_, r)
    e.virtual(f, 'IFileSystem', 'FS_stat', lambda a: e.rs.choice([-1, 0, 0]), lambda e, a: (e.u.mem_write if STK0 <= a[2] < STK1 else e.w)(a[2], struct.pack('<IHH4I2II', 1, 2, e.rs.choice([0x4000, 0x8000]), 3, 4, 5, 1234, 6, 7, 8) if False else struct.pack('<IHHIIIIII', 1, 2, e.rs.choice([0x4000, 0x8000]), 3, 4, 5, 1234, 6, 777)))
    return f
def fin(e, a, i):
    w = e.alloc(0x20); e.w(a, bytes([i + 1]) * 0x2C + b'old' + bytes(0x111)); s = e.r.choice([b'*.*', b'm*', b'*', b'zz', b'?']); e.w(w, s + b'\0'); e.wi(a, e.r.choice([0, 0x10, 0x30])); e.wi(a + 0x140, i); e.wi(a + 0x144, w, 0x20, 0, len(s) + 1); e.wi(a + 0x158, e.r.choice([-1, 5, 6]))
finds2 = gv(0x15C, fin)
def nm(e): return e.cstr(e.r.choice(NAMES))
def _log(e):
    crt(e); C(e, 0x22D56D, 'fopen', 'p', 's', 's', val=e.r.choice([0, 9, 9, 9])); C(e, 0x22DF0D, 'fprintf', 'i', 'p', 's', 'S') if False else e.stub_addr(0x22DF0D, 'fprintf', 'i', 'c', [('s', 'p'), ('s', 's')]); e.stub_addr(0x22D75E, 'fclose', 'i', 'c', [('s', 'p')]); e.w(0x552750, e.r.choice([b'log\0', b'log\0', b'log\0', b'\0']))
    return [e.r.choice([0, e.cstr('')] + [e.cstr(x) for x in ('d:/a/b', 'D:/a', 'e:/a', '/x/y', '\\x', 'x/y.z')]), e.cstr(e.r.choice(['listenserver.cfg', 'maps/a.bsp', 'CacheTree-x', 'z']))]
def _lan(e):
    files_(e); e.w(0x552858, b'zip.bin\0'); e.wu(0x552744, e.r.choice([0, lang(e)])); (e.wu(e.ru(0x552744), 0) if e.ru(0x552744) and B(e, 0.2) else 0); e.stub('GetLanguage_xb', e.r.randrange(0, 9)); e.stub('GetFileAttributes_xb', [e.r.choice([-1, 3]), e.r.choice([-1, 3])]); e.stub('lstrcpyn_xb', 0, lambda e, a: e.w(a[0], bytes(e.u.mem_read(a[1], 12))))
    a = e.alloc(0x300); e.wi(a + 0x120, e.r.choice([-1, 4])); e.stub('CLangFile_Construct', lambda a: a[0], lambda e, x: e.wu(x[0], a)); return [e.cstr(e.r.choice(['zip.bin', 'new.bin', 'new.bin', 'new.bin']))]
def _con(e): e.f(0x37BACC, 0.5); return [e.alloc(0x60)]
def _dst(e): f = fsm(e); (e.wi(f + e.r.choice([12, 0x20, 0x34, 0x48]), -1) if B(e, 0.3) else 0); return f
def F(g, n=None, **kw): return lambda e: g(e, fsm(e, n))
def nz(e): return e.r.randrange(1, 5)
def FZ(g): return lambda e: g(e, fsm(e, nz(e)))
def _dirh(e, f): return [f, nm(e), e.r.choice([0, nm(e), nm(e)])]
def _addsp(e, f): e.stub('CBaseFileSystem_AddPackFiles'); e.virtual(f, 'IFileSystem', 'GetCurrentDirectory', 1, lambda e, a: e.u.mem_write(a[1], b'e:/xbox_cz\0')); return [f, e.cstr(e.r.choice(NAMES + ['e:/New', 'maps/x.bsp'])), nm(e)]
def _open(e, f):
    e.wu(0x552744, e.r.choice([0, 0, lang(e)])); e.stub('CBaseFileSystem_FindFile', lambda a: e.rs.choice([0, 0, 0x7777])) if B(e) else 0; return [f, nm(e), e.cstr(e.r.choice(['r', 'rb', 'rb', 'rb', 'wb', 'r+', 'a'])), e.r.choice([0, 0, nm(e), e.cstr('m')])]
def _lz(e, f): e.wu(0x552744, e.r.choice([0, 0, lang(e)])); return [f, nm(e)]
def H(g): return lambda e: (lambda f: g(e, f, handle(e)))(fsm(e))
def _cls(e, f, h_): return [f, h_]
def _warn(e): f = fsys(e); C(e, 0x22D431, 'printf', 'i', 's'); e.wi(f + 0x54, 1, e.r.choice([0, e.fn('warn', 'v', 's')])); return [f, e.r.choice([-1, 1, 2]), e.cstr('a %d %x %i\n'), 5, 6, 7]
def _prep(e, f):
    n = e.r.choice([0, 1, 3, 3, 3, 40000]); bad = e.r.choice([None] * 6 + [0, 1, 2, 3]); hd = bytearray(b'PACK'); 
    if bad is not None: hd[bad] = 0x41
    hdr = bytes(hd) + struct.pack('<ii', 12, 64 * n + e.r.choice([0, 5])); body = b''.join((e.r.choice(NAMES).encode()).ljust(56, b'\0') + struct.pack('<ii', 100 * i, 7 + i) for i in range(min(n, 3))); it = iter([hdr, body])
    e.virtual(f, 'IFileSystem', 'Read', 1, lambda e, a: (e.u.mem_write if STK0 <= a[1] < STK1 else e.w)(a[1], next(it)))
    nomem = B(e, 0.1)
    if nomem: e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], 0)
    if nomem or n == 40000: e.wi(f + 0x54, -2)       # these two warnings print the bytes of the CSearchPath (bug of the original, not copied)
    p = e.alloc(0x38); h(e, p, 0, 1); hp = e.alloc(0x24); e.wu(p + 12, hp); e.wi(hp + 12, 20); t = itree(e, 0, 0x1C, 0x114880, 0x5C9638); cput(e, p + 0x18, t, 0x20); return [f, p, e.r.choice([0, 1000])]
def _apf(e, f):
    k = e.r.randrange(0, 4); e.virtual(f, 'IFileSystem', 'FS_stat', [0] * k + [-1] + [e.r.choice([0, 0, 0, -1]) for _ in range(4)]); e.stub('CBaseFileSystem_Prepare', lambda a: e.rs.random() < 0.6); return [f, e.cstr('e:/game\\')]
def _tr(e, f): return [f, e.r.choice([0, 4, 5, 6, 77])]
def _find(e, f): e.wi(e.ru(f + 0x2C) + 12, 0) if 0 else 0; return [f, e.cstr(e.r.choice(['*.*', 'm*', 'maps/*', 'zz', 'a', '?'])), e.alloc(4)]
def _fn(e, f): e.wi(e.ru(f + 0x40) + 0x14, e.r.randrange(0, 4)); w = e.ru(finds2(e, 1)); return [f, w]
def pakn(f):
    """names in packs have a directory, as strrchr is not checked"""
    def g(e):
        global WORDS
        import test_utlsymbol_c21 as t
        old = list(t.WORDS); t.WORDS[:] = [w if '\\' in w else 'd\\' + w for w in old]
        try: return f(e)
        finally: t.WORDS[:] = old
    return g
def _wild(e): C(e, 0x22DCCE, 'toupper_', 'i', 'i', val=lambda a: ord(chr(a[0] & 0xFF).upper())) if 0 else 0; return [e.cstr(e.r.choice(['.', '..', 'a', 'maps', 'Maps.bsp', 'abcabd', ''])), e.cstr(e.r.choice(['*.*', '*', 'm*', '*.bsp', 'M?ps', 'a', '?', 'maps', '*abd', 'mapsx', '*x', 'a*', '']))]
def _parse(e):
    e.b(0x5BDA20, B(e), B(e)); (e.w(0x527630, bytes(0x200)) if e.u.mem_read(0x5BDA21, 1)[0] == 0 or B(e, 0.2) else e.w(0x527630, bytes(int(chr(i % 256) in ('{}()\':' if i < 256 else '{}()\'')) for i in range(512))))
    t = e.r.choice(['', '  ', 'abc def', '"quoted text" x', '"open', '// c\nabc', '// c', '/x y', '{ a }', 'a:b', "it's", '  \n\tfoo{', ':x', '//']); return [0, e.r.choice([0] + [e.cstr(t)] * 9), e.alloc(64), e.r.choice([0, e.alloc(4)])]
def _dirc(e): return [0, e.alloc(64), 64]
def _time(e): C(e, 0x22F9AE, 'ctime', 'p', 'p', val=lambda a: e.late('ct', 'Mon Dec 22 17:00:00 2003\n')); return [0, e.alloc(64), e.r.choice([5, 20, 40]), 5]
def _sl(e): b = e.alloc(64); e.w(b, e.r.choice([b'a/b\0', b'a/b/\0', b'c\\\0', b'x\0'])); return [b]
sm = lambda e: [fsys(e)]
def crtf(a, n, r, *t):
    def f(e, args): C(e, a, n, r, *t, val=e.r.choice([0, 7])); return args
    return f
def W(a, n, r, t, args): return lambda e: (C(e, a, n, r, *t, val=e.r.choice([0, 7])), [0] + [x(e) if callable(x) else x for x in args])[1]
S_ = lambda e: e.cstr('nam')
def _flag(e): f = e.alloc(16); e.wi(f + 12, e.r.randrange(0, 64)); return [0, f]
P = 'CBaseFileSystem_'; Q = 'CFileSystem_Stdio_'
CASES = [case('LogCacheTree', _log), case('FileSystem_SetLanguageFile', _lan), case(P + 'Construct', _con, n=20), case(P + 'Destruct', lambda e: [_dst(e)]), case(P + 'DeletingDestructor', lambda e: [_dst(e), B(e)]), case(P + 'CreateDirHierarchy', FZ(_dirh)), case(P + 'PrintOpenedFiles', F(lambda e, f: [f])), case(P + 'PrintOpenedFilesFn', F(lambda e, f: [f])), case(P + 'GetCurrentDirectory', _dirc, n=5),
    case(P + 'AddSearchPath', F(_addsp)), case(P + 'RemoveSearchPath', F(lambda e, f: [f, nm(e)])), case(P + 'RemoveAllSearchPaths', F(lambda e, f: [f])), case(P + 'GetWritePath', F(lambda e, f: [f, e.r.choice([0, nm(e), nm(e)])])), case(P + 'IsDirectory', F(lambda e, f: [f, nm(e)])), case(P + 'FindFile', FZ(lambda e, f: [e.r.choice([0] + [e.ru(f + 0x40)] * 5), f, nm(e), e.cstr('rb')]), n=400), case(P + 'FileExists', F(_lz)), case(P + 'SizeByName', F(_lz)), case(P + 'GetFileTime', F(lambda e, f: [f, nm(e)])),
    case(P + 'Open', FZ(_open), n=500), case(P + 'Close', H(_cls)), case(P + 'Seek', H(lambda e, f, x: [f, x, e.r.choice([-50, -5, 0, 5, 10, 60]), e.r.randrange(0, 4)]), n=400), case(P + 'Tell', H(_cls)), case(P + 'Size', H(_cls)), case(P + 'EndOfFile', H(_cls)), case(P + 'Read', H(lambda e, f, x: [f, e.alloc(64), e.r.choice([0, 7, 13, 50]), x])), case(P + 'Write', H(lambda e, f, x: [f, 0x555, 7, x])), case(P + 'FPrintf', H(lambda e, f, x: [f, x, e.cstr('f%d'), 5, 6])), case(P + 'GetReadBuffer', H(lambda e, f, x: [f, x, e.alloc(4), 0])), case(P + 'IsOk', H(_cls)), case(P + 'Flush', H(_cls)), case(P + 'ReadLine', H(lambda e, f, x: [f, e.alloc(8), 8, x])),
    case(P + 'RemoveFile', FZ(_dirh)), case(P + 'GetLocalPath', F(lambda e, f: [f, nm(e), e.alloc(64), e.r.choice([8, 64])]), n=300), case(P + 'Trace_FOpen', F(lambda e, f: [f, nm(e), e.cstr('rb')])), case(P + 'Trace_FClose', F(_tr)), case(P + 'Prepare', F(_prep)), case(P + 'AddPackFiles', F(_apf)), case(P + 'Warning', _warn), case(P + 'FullPathToRelativePath', F(lambda e, f: [f, e.cstr(e.r.choice(['', 'E:/Game/x', 'mapsab', 'maps/x', 'abc', 'zzz', 'q'])), e.alloc(64)])),
    case('IsWildcardMatch', _wild, n=400), case(P + 'SearchPakFile', FZ(lambda e, f: (lambda i: [f, i, B(e), e.cstr(e.r.choice(['*.*', 'm*', '*', 'zz', 'none', '?']))])(e.r.randrange(gi(e, f + 0x4C))))), case(P + 'FindFirst', F(_find), n=300), case(P + 'FindNextFileHelper', pakn(FZ(_fn)), n=300), case(P + 'FindNext', pakn(FZ(lambda e, f: [f, e.r.randrange(0, 3)])), n=300), case(P + 'FindIsDirectory', lambda e: (lambda f: (cput(e, f + 0x2C, finds2(e, 3), 16), [f, e.r.randrange(3)])[1])(fsm(e))), case(P + 'FindClose', F(lambda e, f: [f, e.r.randrange(0, 5)])),
    case('InitBreakSets', lambda e: (e.b(0x5BDA21, B(e)), [])[1], n=10), case(P + 'ParseFile', _parse, n=300), case(P + 'FileTimeToString', _time), case(P + 'SetWarningFunc', lambda e: [fsys(e), 5], n=5), case(P + 'SetWarningLevel', lambda e: [fsys(e), 5], n=5), case('AppendSlash', _sl),
    case(Q + 'Construct', _con, n=5), case(Q + 'Destruct', lambda e: [_dst(e)]), case(Q + 'DeletingDestructor', lambda e: [_dst(e), B(e)]), case('GetFileSystem_Stdio', lambda e: [], n=2), case('GetFileCache', lambda e: [], n=2),
    case(Q + 'FS_fopen', W(0x22D56D, 'fopen', 'p', 'ss', [S_, S_]), n=9), case(Q + 'FS_fclose', W(0x22D75E, 'fclose', 'i', 'p', [5]), n=9), case(Q + 'FS_fseek', W(0x22F0F5, 'fseek', 'i', 'pii', [5, 6, 1]), n=9), case(Q + 'FS_ftell', W(0x22F2A0, 'ftell', 'i', 'p', [5]), n=9), case(Q + 'FS_feof', _flag), case(Q + 'FS_ferror', _flag), case(Q + 'FS_fread', W(0x22E0FF, 'fread', 'i', 'piip', [5, 1, 6, 7]), n=9), case(Q + 'FS_fwrite', W(0x22D6C6, 'fwrite', 'i', 'piip', [5, 1, 6, 7]), n=9), case(Q + 'FS_vfprintf', W(0x22FFD0, 'vfprintf', 'i', 'psp', [5, S_, 6]), n=9),
    case(Q + 'FS_fflush', W(0x22FE15, 'fflush', 'i', 'p', [5]), n=9), case(Q + 'FS_fgets', W(0x22FE6E, 'fgets', 'p', 'pip', [5, 6, 7]), n=9), case(Q + 'FS_stat', W(0x22FA84, 'stat', 'i', 'sp', [S_, 7]), n=9)] + \
    [case(Q + n, lambda e, a=a, s=s: ((e.stub(s, e.r.choice([0, 1, 9])) if s else 0), [0] + a(e))[1], n=9) for n, a, s in (('FS_FindFirstFile', lambda e: [S_(e), 5], 'FindFirstFile_xb'), ('FS_FindNextFile', lambda e: [5, 6], 'FindNextFile_xb'), ('FS_FindClose', lambda e: [5], 'CloseHandle_xb'), ('IsFileCacheEnabled', lambda e: [], 0), ('IsFileImmediatelyAvailable', lambda e: [5], 0), ('HintResourceNeed', lambda e: [5, 6], 0), ('ReleaseReadBuffer', lambda e: [5, 6], 0), ('Mount', lambda e: [], 0))] + \
    [case(Q + 'SetVBuf', H(lambda e, f, x: (C(e, 0x22FEF4, 'setvbuf', 'i', 'p', 'p', 'i', 'i', val=3), [f, x, 5, 6, 7])[1])), case(Q + 'GetInterfaceVersion', lambda e: [0, e.alloc(16), e.r.choice([3, 6, 16])])]
