"""errors, clock and the game DLL's tables (src/engine/sys_dll_c2.c)"""
from eng22lib import *
PRINT, DED = 0x551FB8, 0x5EF670
def con(e):
    def cb(e, a): e.log.append(('console arg', [('s', e.cs(e.ru(e.u.reg_read(UC_X86_REG_ESP) + 8)) if b'%' in e.cs(a[0]) else b'')]))
    return e.fn('console', 'v', 's', cb=cb)
def _err(e):
    pr(e, 'Con_SafePrintf', 'Log_Printf'); e.wu(DED, B(e)); e.wu(PRINT, con(e) * B(e, .8)); e.wu(0x636CE0, B(e)); e.wu(0x5EF224, e.fn('pfnSys_Error', 'v', 's') * B(e, .8)); e.stub_addr(0x200B04, 'Sleep', 'v', 'r', [('s', 'i')])
    return [e.cstr(e.r.choice(['bad %s %i', 'bad %s %i\n', '%s\n%i', ''])), e.cstr(e.r.choice(['thing', 'x\ny'])), e.r.randrange(99)]
def _safe(e):
    argv(e, *e.r.choice([['x'], ['x', '-steam']])); e.wu(DED, B(e, .8)); e.wu(PRINT, con(e) * B(e, .8)); e.wu(0x551FB0, B(e))
    return [e.cstr(e.r.choice(['.', 'line %s\n', '%s', ''])), e.cstr(e.r.choice(['abc', '.dot']))]
def _time(e):
    e.wu(0x551FC0, B(e, .95)); imp(e, 0x3210C0, 'Enter', 'v', 'p'); imp(e, 0x3210C4, 'Leave', 'v', 'p'); s = e.r.choice([0, 0, 3, 9]); e.wu(0x5EF108, s); e.w(0x5EF100, struct.pack('<d', e.r.choice([1e-6, 1.7e-6, 0.0, 0.5])))
    e.wu(0x379D44, B(e, .1)); old = e.r.randrange(1 << 32); e.wu(0x4E4C98, old); d = e.r.choice([0, 1, -1, 5000, -5000, e.r.randrange(1 << 32), 0x7FFFFFFF, 0x80000001, 0xF0000000, 0xF0000001, 0xEFFFFFFF])
    now = ((old + d) & 0xFFFFFFFF | e.r.randrange(1 << s) << 32) << s | e.r.randrange(1 << s); e.stub_addr(0x200E2C, 'QPC', 'i', 'r', [('s', 'o')], 1, lambda e, a: e.u.mem_write(a[0], struct.pack('<Q', now)))
    t = e.r.choice([0.0, 12.5, e.r.uniform(0, 1e5)]); e.w(0x551FA0, struct.pack('<dd', t, e.r.choice([t, t, 1.0]))); e.wu(0x4E4C9C, e.r.choice([0, 5, 99999, 100000, 200000])); return []
def table(e, a, names, nf=None):
    t = e.alloc(8 * len(names) + 8); [e.wu(t + 8 * i, e.r.choice([0, 0x5000 + 16 * e.r.randrange(99)]) if B(e, .2) else 0x5000 + 16 * i, e.cstr(n)) for i, n in enumerate(names)]; e.wu(a, B(e), t, len(names)); return a
NAMES = ['Think', 'Touch', 'Use', 'ThinkFast', '', 'Thi']
def names(e): return e.r.sample(NAMES, e.r.randrange(6))
def _find(e): return [table(e, e.alloc(12), names(e)), e.cstr(e.r.choice(NAMES))]
def _func(e): n = e.r.randrange(4); [table(e, 0x5EEEA0 + 12 * i, names(e)) for i in range(4)]; e.wu(0x551FD0, n); pr(e); return [e.cstr(e.r.choice(NAMES))]
KEYS = ['url_info', 'url_dl', 'version', 'size', 'svonly', 'cldll', 'secure', 'hlversion', 'fallback_dir', 'other', 'SIZE', '']
VALUES = ['0', '1', '17', 'http://x', 'v' * 300, 'w' * 31, 'w' * 32, 'u' * 255, '']
def _info(e): m = e.alloc(0x240); e.randomize(m, 0x8E); e.stub('FileSystem_AddFallbackGameDir'); return [e.cstr(e.r.choice(KEYS)), e.cstr(e.r.choice(VALUES)), m]
def text(e): return '\n'.join('%s "%s"' % (e.r.choice(KEYS[:10] + ['gamedll', 'GameDll', 'gamedll_linux', 'k' * 70]), e.r.choice(VALUES + ['dlls\\mp.dll', 'dlls\\mp.so', 'a.dll'])) for _ in range(e.r.randrange(1, 8)))
def _dlls(e):
    libc(e); pr(e); pr(e, 'Sys_Error'); e.stub('GiveFnptrsToDll'); e.stub('ParseGenericGameInfo', 0, lambda e, a: e.log.append(('key', [('s', e.cs(a[0]))]))); game = e.r.choice(['cstrike', 'valve', 'g' * 80]); argv(e, *e.r.choice([['x'], ['x', '-game'], ['x', '-game', game], ['x', '-game', '', 'y'], ['x', '-game', 'VALVE', 'y'], ['x', '-game', game, 'y']]))
    w = e.r.randrange(8); data = {0: b'', 1: b' ' * 0x40001}.get(w, text(e).encode()); fs(e, {} if w > 5 else {'liblist.gam': data})
    if w == 2: e.wu(e.fst + 84, e.fn('Read', 'i', 'pip', 't', 3))
    if w == 3: e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], 0, None) if B(e, .0) else None
    n = [e.r.randrange(4) if B(e, .8) else 60]; dll = e.cstr('mp.dll')
    def nxt(a): n[0] -= 1; return dll if n[0] >= 0 else 0
    e.wu(e.fst + 4 * 27, e.fn('FindFirst', 'p', 'sp', 't', nxt, lambda e, a: e.wu(a[2], 5))); e.wu(e.fst + 4 * 28, e.fn('FindNext', 'p', 'i', 't', nxt)); e.wu(0x379D40, e.r.choice([-1, -1, 3])); return [e.cstr('d:')]
def _release(e): e.wu(0x636CE0, B(e, .9)); e.stub('FreeAllEntPrivateData'); e.wu(0x5EF4C4, e.fn('shutdown') * B(e)); libc(e); [e.wu(0x5EEEA0 + 12 * i, 7, e.alloc(16) * B(e), 3) for i in range(5)]; e.wu(0x551FD0, e.r.randrange(5)); return []
def _alert(e):
    pr(e, 'Con_Printf', 'Log_Printf'); e.wu(0x636CE8, e.r.choice([1, 2, 32])); cvarv(e, 0x377DC0, e.r.choice([0.0, 1.0, 1.5, 2.0, 3.0])); e.w(0x4E4CA0, e.r.choice([b'', b'last', b'L' * 1000]) + b'\0')
    return [e.r.randrange(8), e.cstr(e.r.choice(['%s hits %i\n', 'text %s', ''])), e.cstr('player'), e.r.randrange(99)]
def _efp(e): e.stub('eng_AlertMessage'); return [0, e.cstr('x')]
def _cache(e): argv(e, *e.r.choice([['x'], ['x'], ['x', '-surfcachesize', '777']])); return [e.r.choice([160, 320, 640]), e.r.choice([100, 200, 480])]
def _legacy(e): e.wu(0x551FD4, vt(e, 2, Sys_Printf=(1, 'v', 's', 0)) * B(e, .8)); return [e.cstr('%s=%i'), e.cstr('a'), 5]
def _warn(e): pr(e, 'Con_SafePrintf'); argv(e, *e.r.choice([['x'], ['x', '-steam'], ['x', '-steam']])); e.wu(0x5BD974, e.r.randrange(20)); e.wu(DED, B(e)); e.wu(0x551DA0, B(e)); e.wi(0x37A5B8, e.r.randrange(-2, 3)); return [e.cstr('fs')]
def _down(e): e.wu(DED, B(e)); e.wu(0x55184C, B(e, .8)); e.wu(0x7D6CC8, e.fn('mouse off') * B(e, .8)); [e.stub(n) for n in ('CInitTracker_Shutdown', 'Host_Shutdown', 'NET_Config')]; e.wu(0x551FC0, 1); e.wu(0x6CE0D0, 1, 2); e.w(0x551FA0, struct.pack('<dd', 1.0, 2.0)); return []
def exports(e):
    from meshlib_c24 import Tree, mal, SIZES
    SIZES['Names'] = 0x18
    class T(Tree):
        def value(self, a, key): e = self.e; e.wu(a, e.cstr('fn%d' % key) * (e.r.random() < .9), 0x5000 + 16 * (key % 12))
    mal(e); return T(e, 'Names').at
def _name(e):
    n = e.r.randrange(4); [table(e, 0x5EEEA0 + 12 * i, names(e)) for i in range(4)]; e.wu(0x551FD0, n * B(e)); pr(e); e.stub('ExportTable_Get', exports(e)); return [0x5000 + 16 * e.r.randrange(14)]
def _init(e): e.wu(0x551FD0, e.r.randrange(4)); e.stub('GetDispatch', [0, e.r.choice([0, 9]), 8]); return [e.cstr('func_wall')]
CASES = [case('NameForFunction', _name, n=300), case('GetEntityInit', _init, n=30), case('Sys_Error', _err), case('Con_SafePrintf', _safe), case('Sys_FloatTime', _time, n=600), case('FindNameInTable', _find), case('FunctionFromName', _func), case('ParseGenericGameInfo', _info, n=300), case('LoadEntityDLLs', _dlls, n=300), case('ReleaseEntityDlls', _release, n=60), case('eng_AlertMessage', _alert, n=300), case('EngineFprintf', _efp, n=2),
         case('Sys_GetSurfaceCacheSize', _cache, n=60), case('Legacy_Sys_Printf', _legacy, n=20), case('Sys_FSWarning', _warn), case('Sys_ShutdownGame', _down, n=60)]
