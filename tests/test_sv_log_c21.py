from sv21lib import *
def tm(e): 
    t = e.alloc(36); e.wu(t, e.r.randrange(60), e.r.randrange(60), e.r.randrange(24), e.r.randrange(1, 29), e.r.randrange(12), e.r.randrange(100, 140)); e.stub_addr(0x22D890, 'time', 'i', 'c', [('s', 'o')], 5); e.stub_addr(0x22D9D3, 'localtime', 'p', 'c', [('s', 'o')], t)
def logaddrs(e):
    n = e.r.choice([0, 1, 1, 2, 3]); p = 0; l = []
    for i in range(n): a = e.alloc(0x24); netadr(e, a + 8); e.wu(a + 0x20, p); p = a; l.append(a)
    e.wu(0x551EF8, p); return l
def log(e): e.wu(SVS + 0x18, B(e, 0.8), B(e)); netadr(e, SVS + 0x20); e.wu(SVS + 0x34, e.r.choice([0, 0x1234])); cvarf(e, 0x3791C0, e.r.choice([0.0, 1.0, 1.0])); cvarf(e, 0x3791D4, e.r.choice([0.0, 1.0]))
def _printf(e): log(e); tm(e); logaddrs(e); e.novar = ('Log_Printf',); prints(e); variadic(e, 'FS_FPrintf'); return [e.cstr(e.r.choice(['hello\n', '']))]
def _vars(e):
    log(e); prints(e); p = 0
    for i in range(e.r.randrange(5)): a = e.alloc(20); e.wu(a, e.cstr('cv%d' % i), e.cstr(str(i)), e.r.choice([0, 4, 5, 0x24, 1]), 0, p); p = a
    e.wu(0x551924, p); return []
def fs(e):
    o = e.alloc(4); e.wu(o, e.vtable('IFileSystem')); e.wu(0x438C28, o); return o
def _close(e): log(e); prints(e); fs(e); return []
def _open(e):
    log(e); prints(e); o = fs(e); tm(e); e.stub('Log_Close'); e.stub('COM_CreatePath'); n = e.r.choice([0, 0, 1, 3, 1000, 1005]) if e.r.random() < 0.9 else 0
    st = {'n': n}; e.wfail = B(e, 0.2)
    def opn(a):
        if e.cs(a[2]) == b'wt': return 0 if e.wfail else 0x77
        st['n'] -= 1; return 0x55 if st['n'] >= 0 else 0
    e.virtual(o, 'IFileSystem', 'Open', opn); v = e.r.choice([None, '', 'logs', 'my/dir', 'c:/x', '../up', 'a/b/c'])
    if v is not None: cv = e.alloc(20); e.wu(cv, 0, e.cstr(v))
    e.stub('Cvar_FindVar', 0 if v is None else cv); e.stub('build_number', 4321); e.stub('Info_ValueForKey', e.cstr('cstrike')); return []
def _addr(e):
    log(e); prints(e); l = logaddrs(e); args(e, *['x', e.r.choice(['', '10.0.0.1', '10.0.0.2']), e.r.choice(['0', '27015', 'x'])][:e.r.choice([3, 3, 3, 3, 3, 3, 2])]); e.stub('NET_AdrToString', e.cstr('adr'))
    e.res = B(e, 0.9)
    def res(e, a): e.wu(a[1], 3); e.b(a[1] + 4, 10, 0, 0, e.rs.choice([1, 2, 3])); e.w(a[1] + 8, b'\1' * 10); e.h(a[1] + 0x12, e.rs.choice([0x8769, 0x1234]))
    e.stub('NET_StringToAdr', e.res, res); heap(e, 0.15); return []
def _slog(e): log(e); prints(e); e.stub('Log_Close'); e.stub('Log_Open'); args(e, *['log', e.r.choice(['on', 'off', 'OFF', 'On', 'of', 'maybe'])][:e.r.choice([2, 2, 2, 1])]); return []
CASES = [case('Log_Printf', _printf), case('Log_PrintServerVars', _vars), case('Log_Close', _close), case('Log_Open', _open, n=60), case('SV_SetLogAddress_f', _addr), case('SV_AddLogAddress_f', _addr, n=300),
    case('SV_DelLogAddress_f', _addr, n=300), case('SV_ServerLog_f', _slog)]
