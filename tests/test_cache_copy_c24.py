"""copying the "CacheTree" to the hard disk (src/engine/cache_copy_c2.c)"""
from eng24lib import *
from test_xbox_util_c24 import clock
sizes({0xC5F60: 0x3AA, 0xC6310: 0x174})
def _done(e): clock(e); e.b(0x552D68, B(e, .3), B(e, .7)); e.wu(0x552D6C, e.r.choice([0, 7, 7])); e.stub_addr(0x200C04, 'GetExitCodeThread', 'i', 'r', [('s', 'p'), ('s', 'o')], 1, fn=lambda e, a: e.u.mem_write(a[1], struct.pack('<I', e.rs.choice([0, 1, 1, 259])))); e.wi(0x552D88, 1); return []
def language(e):
    """g_LangNames[language], std::string temporaries for real"""
    libc(e); e.stub('GetLanguage_xb', e.r.randrange(9)); n = cstring(e, e.alloc(28), e.r.choice(['English', 'A language with a long name'])); e.stub('LanguageMap_Get', n)
def rec(e, k): return lambda e_, a: e.log[-1][1].append(('s', e.rd(a[k], 8)))
def _path(e): e.stub('CreateDirectoryA'); return [e.cstr(e.r.choice(['', 'a', 'Z:\\maps\\de_dust.xpr', '\\', 'Z:\\a\\b\\c\\d.x', 'x\\']))]
def _fatal(e): escape(e, 0x200B04, 'Sleep', 1, after=e.r.randrange(1, 4)); return [0, 0]
def files(e):
    e.stub('GetFileAttributes_xb', lambda a: e.rs.choice([0x20, -1, 0x20])); e.stub('CloseHandle_xb')
def ft(e, t): return struct.pack('<Q', t & (1 << 64) - 1)
def _extract(e):
    language(e); n = e.r.randrange(4); ar = e.alloc(0x2C4); e.wi(ar + 0x120, -1 if B(e, .1) else 0x33)
    names = ['maps\\de_dust.sxwad', 'x.txt', 'media\\textures\\english\\loading.xpr', '']; vector(e, ar + 4 - 4, 28, n, lambda e, p, k: cstring(e, p, e.r.choice(names)))
    e.stub('SXWad_New', lambda a: a[0], fn=lambda e, a: e.u.mem_write(a[0], struct.pack('<I', ar))); e.stub('SXWad_Open'); e.stub('CLangArchive_Destruct'); e.stub('XQueryDriveD'); e.stub('CLangFile_Close')
    st = {}
    def op(e, a): ok = e.rs.random() < .85; e.b(ar + 0x244, ok); st['size'] = e.rs.choice([0, 100, 0x10000, 0x18000, 0x28001]); st['left'] = st['size']; e.wi(ar + 0x238, st['size'])
    e.stub('CLangArchive_OpenFile', 1, fn=op); bad = e.r.random() < .3
    def rd(a):
        k = min(a[2], st['left'], e.rs.choice([0x10000, 0x9000, 0x7000])); st['left'] -= k
        if bad and e.rs.random() < .2: k = 0; st['left'] = 0
        e.w(a[1], bytes([(st['left'] + i) & 0xFF for i in range(8)]) if k >= 8 else b''); return k
    e.stub('CLangArchive_Read', rd); e.stub('CreatePath'); e.stub_addr(0x1FE8E5, 'CreateFileA', 'p', 'r', [('s', 's')] + [('s', 'i')] * 6, lambda a: -1 if e.rs.random() < .1 else 0x44)
    e.stub('SetFilePointerEx'); e.stub('SetEndOfFile_xb', lambda a: e.rs.random() < .95)
    def wr(e, a): e.log[-1][1].append(('s', e.rd(a[1], min(a[2], 32)))); e._w = a[2] if e.rs.random() < .6 else max(1, a[2] - e.rs.choice([1, 100, 0x3000])); e.u.mem_write(a[3], struct.pack('<I', e._w))
    e.stub('WriteFile_xb', lambda a: e.rs.random() < .97, fn=wr); e.stub('CloseHandle_xb'); e.stub('GetFileAttributesExA', 1, fn=lambda e, a: e.u.mem_write(a[2], bytes(range(32))))
    e.stub('SetFileTime', 1, fn=rec(e, 3)); escape(e, 0xC5F40, 'CacheCopy_Fatal', 0, sym='CacheCopy_Fatal'); return [e.cstr('D:\\CacheTree-English.SXWad')]
def _thread(e):
    language(e); e.stub('CacheCopy_ExtractArchive', B(e)); e.stub('CopyDirectory', 1); escape(e, 0x200BF2, 'ExitThread', 1, pop=4); return [0]
def _start(e): clock(e); e.stub('CreateThread_xb', e.r.choice([0, 0x77])); return [e.alloc(0x28)]
def _folder(e):
    data = {}
    def find(e, p):
        d = e.rs.random() < .3; at = 0x10 if d else 0x20; t = e.rs.randrange(1 << 60); z = e.rs.choice([0, 1000]); nm = e.rs.choice(['maps', 'a.xpr', 'x'])
        data['last'] = (t, z); b = struct.pack('<IQQQII', at, t, 0, 0, 0, z) + bytes(8) + nm.encode() + b'\0'; e.u.mem_write(p, b)
    depth = [0]
    def first(a): depth[0] += 1; return -1 if e.rs.random() < .15 or depth[0] > 4 else 0x50 + depth[0]
    e.stub('FindFirstFile_xb', first, fn=lambda e, a: find(e, a[1])); e.stub('FindNextFile_xb', lambda a: e.rs.random() < .6, fn=lambda e, a: find(e, a[1])); e.stub('CloseHandle_xb')
    def at(e, a): t, z = data['last']; w = e.rs.choice([0, 0, 0, 0, 0, 1, 2, 3]); e.u.mem_write(a[2], struct.pack('<IQQQII', 0x20, t + (w == 1), 0, 0, w == 2, z + (w == 3)))
    e.stub('GetFileAttributesExA', lambda a: e.rs.random() < .9, fn=at)
    e.stub_addr(0x20056F, 'CompareFileTime', 'i', 'r', [('s', 'o'), ('s', 'o')], lambda a: 0 if e.rs.random() < .2 else 1, fn=lambda e, a: e.log[-1][1].extend([('s', e.rd(a[0], 8)), ('s', e.rd(a[1], 8))]))
    return [e.alloc(0x28), e.cstr('D:\\Cache\\'), e.cstr('Z:\\')]
def _need(e):
    language(e); files(e); e.stub('CacheCopy_IsFolderOutdated', B(e)); t = e.r.choice([5, 40000005, 0xFFFFFFFF, 1 << 40]); d = e.r.choice([0, 1, 39999999, 40000000, 40000001, -40000000, -40000001, 1 << 33, -(1 << 33)]); ts = [t, t + d]
    e.stub('GetFileAttributesExA', 1, fn=lambda e, a: e.u.mem_write(a[2] + 0x14, ft(e, ts.pop(0)))); return [e.alloc(0x28)]
CASES = [case('CacheCopy_CheckDone', _done), case('CreatePath', _path), case('CacheCopy_Fatal', _fatal), case('CacheCopy_ExtractArchive', _extract), case('CacheCopy_Thread', _thread), case('CacheCopy_Start', _start),
    case('CacheCopy_IsFolderOutdated', _folder), case('CacheCopy_IsNeeded', _need, n=300)]
