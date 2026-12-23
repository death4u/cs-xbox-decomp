from sv21lib import *
def info(e, d): return ''.join('\\%s\\%s' % (k, v) for k, v in d.items() if v is not None)
NAMES = ['Bob', 'bob', 'console', '', '  Bob  ', '(1)Bob', '(12)Bob', 'x' * 31, 'x' * 40, 'Al%ice', 'Eve', '(1)bob', 'unnamed', ' ']
def names17(e):
    clients(e, 17, use=0.95)
    for c in e.cl: S(e, c + C['name'], e.r.choice(['Bob', 'BOB', '(1)Bob', '(2)Bob', 'unnamed', '(1)unnamed', 'Eve', 'alice', 'x' * 31, '(1)' + 'x' * 28, '']), 32)
def _extract(e):
    names17(e); variadic(e, 'Con_Printf'); c = e.r.choice(e.cl); e.stub('SV_CheckUpdateRate'); e.stub('SV_CheckRate'); e.wu(0x5EF1A0 + 0x50, e.fn('ClientUserInfoChanged', 'v', 'ps')); ch = e.r.choice
    d = dict(name=ch(NAMES + [None]), rate=ch([None, '', '2500', '0', '999999', 'x']), topcolor=ch([None, '7']), bottomcolor=ch([None, '9']), cl_updaterate=ch([None, '5', '20', '33', '-3', '']), cl_lw=ch([None, '0', '1', '2', '']), cl_lc=ch([None, '0', '1', '']))
    d['*hltv'] = ch([None, None, '1', '0', '2']); S(e, c + C['userinfo'], info(e, d), 256); D(e, c + C['next_messageinterval'], 0.05); D(e, c + 0x48, 2500.0); return [c]
def _mi(e):
    n = e.r.choice([0, 2, 5, 512])
    for i in range(n): e.wu(SV + 0x30150 + 4 * i, e.late('mi%d' % (i % 5), ['', 'maps/a.bsp', '*1', 'models/x.mdl', 'Models/P.mdl'][i % 5]))
    cvarf(e, 0x37A5C8, e.r.choice([0.0, 1.0])); e.stub('ExportPrecacheList_AddModel'); return [e.r.choice([0, e.cstr(''), e.cstr('MODELS/x.mdl'), e.cstr('models/p.mdl'), e.cstr('no.mdl'), e.cstr('maps/a.bsp')])]
def _addres(e): syserror(e); e.wu(SV + 0x2A948, e.r.choice([0, 7, 1279, 1280, 1281])); return [e.r.randrange(6), e.cstr(e.r.choice(['', 'maps/x.bsp', 'a' * 63, 'b' * 64, 'c' * 80])), e.r.randrange(1 << 20), e.r.randrange(256), e.r.randrange(99)]
def _generic(e):
    prints(e); syserror(e); heap(e); S(e, SV + 0xF0, 'maps/de_x.bsp'); e.stub('PF_precache_generic_I'); e.wu(SV + 0x3BB54, 3); o = e.alloc(4); e.wu(o, e.vtable('IFileSystem')); e.wu(0x438C28, o)
    toks = [e.r.choice(['sound/a.wav', '../x', 'c:/a', 'a\\b', 'x.cfg', 'x.lst', 'x.exe', 'x.vbs', 'x.com', 'x.bat', 'x.dll', 'models/' + 'm' * 70 + '.mdl', 'ok.txt']) for _ in range(e.r.randrange(9))]; txt = '\n'.join(toks) + e.r.choice(['', '\n']); ok = B(e, 0.9)
    e.virtual(o, 'IFileSystem', 'Open', 0x77 if ok else 0); e.virtual(o, 'IFileSystem', 'Size', len(txt)); e.virtual(o, 'IFileSystem', 'Read', len(txt), lambda e, a: e.u.mem_write(a[1], txt.encode())); return []
def _reslist(e):
    o = e.alloc(4); e.wu(o, e.vtable('IFileSystem', real={8: e.fn('FileExists', 'b', 's', conv='t', val=lambda a: e.rs.randrange(2)), 9: e.fn('FileSize', 'i', 's', conv='t', val=lambda a: e.rs.choice([0, 0, 1234, -1]))})); e.wu(0x438C28, o); e.wu(SVS + 8, e.r.choice([1, 2, 8])); e.stub('SV_AddResource'); e.wu(SV + 0x2A948, 5)
    for base, names, n in ((0x33354, ['g.txt', 'h.txt'], 3), (0x32350, ['a.wav', '!HG_0', '!HG_1', 'b.wav'], 6), (0x30150, ['m.mdl', '*1'], 4)):
        for i in range(e.r.randrange(n) + 1): e.wu(SV + base + 4 * i, e.cstr(e.r.choice(names)))
    k = e.r.choice([0, 1, 4]); e.wu(0x551F24, k)
    for i in range(4): S(e, 0x635BE0 + 17 * i, '{decal%d' % i, 17)
    w = e.alloc(24); l = e.alloc(0x20 * 4); e.wu(w + 16, l, e.r.choice([0, 2, 4])); [e.wu(l + 0x20 * i + 8, 100 + i) for i in range(4)]; e.wu(0x551930, e.r.choice([0, w, w])); e.w(SV + 0x31150, bytes(range(16)))
    for i in range(1, e.r.choice([1, 2, 4, 256])): e.wu(SV + 0x31350 + 16 * i, i, e.late('ev', 'events/x.sc'), 10 * i, e.late('scr', '{}'))
    return []
def _propag(e):
    clients(e); e.wu(HOSTCL, e.r.choice(e.cl))
    for c in e.cl:
        p = 0
        for i in range(e.r.choice([0, 1, 2])): a = e.alloc(0xA4); e.wu(a, B(e, 0.8)); S(e, a + 4, e.r.choice(['tempdecal.wad', 'abc', ''])); e.wu(a + 0x44, 3, 77, 9000); e.b(a + 0x50, e.r.choice([0, 4, 6])); e.w(a + 0x51, bytes(range(16))); e.wu(a + 0xA0, p); p = a
        e.wu(c + C['customdata'] + 0xA0, p)
    return []
from test_sv_send_c21 import delta, deltas, rnd, usermsgs
def _baseline(e):
    k = e.r.choice([1, 1, 3]); clients(e, k); edicts(e, e.r.choice([1, 2, 4, 12])); deltas(e); e.stub('SV_FindModelNumbers'); e.wu(0x636DD8, 7); sizebuf(e, SV + 0x3E400, 32768, SV + 0x3E400 + 20, e.r.choice([0, 0, 5]))
    for x in e.ed: e.wu(x, B(e, 0.2)); e.wu(x + 0x134, e.r.choice([0, 1, 5])); e.wu(x + 0x224, e.r.choice([0, 1 << 29]))
    e.wu(0x5EF1A0 + 0xA0, e.fn('CreateBaseline', 'v', 'iippipp', cb=lambda e, a: (e.w(a[2], bytes(e.rs.choice([0, 1, 60]) for _ in range(4))), e.w(a[2] + 5, bytes(e.rs.choice([0, 1, 60]) for _ in range(5))), e.w(a[2] + 12, bytes(e.rs.choice([0, 1, 60]) for _ in range(0xEF)))))); n = e.r.choice([0, 1, 3])
    def inst(e, a): e.wu(0x4E04D8, n); e.w(0x4E05DC, bytes(e.rs.choice([0, 9]) for _ in range(0xFB * n)))
    e.wu(0x5EF1A0 + 0xBC, e.fn('CreateInstancedBaselines', 'v', '', cb=inst)); e.wu(0x379CA0, e.r.choice([0, e.cstr('voice_miles'), e.cstr('')])); return []
def _bcast(e): e.novar = ('SV_BroadcastCommand',); prints(e); variadic(e, 'Sys_Error'); clients(e); e.wu(SV, B(e, 0.9)); return [e.cstr(e.r.choice(['retry\n', '', 'y' * 125, 'z' * 126, 'w' * 127, 'v' * 300]))]
def _recon(e): clients(e, use=0.9); prints(e); e.stub('Netchan_Clear'); return []
def _activate(e):
    clients(e, use=0.9); edicts(e, 8); prints(e); heap(e); cv = e.alloc(20); e.stub('Cvar_FindVar', e.r.choice([0, cv])); e.stub('Cvar_DirectSet'); e.wu(0x5EF1A0 + 0x54, e.fn('ServerActivate', 'v', 'pii'))
    for n in ('SV_CreateGenericResources', 'SV_CreateBaseline', 'SV_CreateResourceList', 'Netchan_Clear', 'Netchan_Transmit', 'Netchan_FragSend', 'HPAK_FlushHostQueue', 'SV_SendUserReg'): e.stub(n)
    e.stub('SV_Physics', 0, lambda e, a: e.log.append(('ft', [('s', e.rd(0x6CE0E0, 8))]))); e.stub('SV_TransferConsistencyInfo', 9); e.stub('SV_SendServerinfo', 0, lambda e, a: e.u.mem_write(a[0] + 16, struct.pack('<I', 12)))
    e.stub('Netchan_CreateFragments_', 0, lambda e, a: e.log.append(('size', [('i', e.ru(a[1] + 16))]))); e.wu(0x551F28, usermsgs(e, B(e))); e.wu(0x551F2C, usermsgs(e, B(e))); S(e, 0x7481E0, e.r.choice(['cstrike', 'cstrik', 'valve', 'cstrikex'])); S(e, SV + 0x30, 'de_dust'); return [B(e)]
def _deact(e): D(e, SV + 0x10, 77.25); e.wu(SVS, B(e)); e.wu(SV, B(e)); e.wu(0x5EF1A0 + 0x58, e.fn('ServerDeactivate', 'v', '')); return []
def _spawn(e):
    n = e.r.choice([1, 1, 2, 4]); clients(e, n, e.r.choice([n, 4])); prints(e, 'NET_Config' if False else 'Con_Printf'); heap(e); edicts(e, 6); e.wu(SV, B(e))
    for x in e.ed: e.wu(x, B(e, 0.2)); e.wu(x + 0x7C, e.r.choice([0, 0x99, 0x99]))
    for c in e.cl:
        if B(e, 0.15): e.wu(c + C['edict'], 0)
    e.wu(SVS + 0x10, 41); e.wu(SVS + 0x14, e.r.choice([0, 3])); e.wu(SVS + 0x2C + 8, e.r.choice([0, 5]))
    for s in ('Log_Open', 'Log_PrintServerVars', 'NET_Config', 'Cvar_DirectSet', 'Cvar_SetValue', 'HPAK_CheckSize', 'Host_ClearMemory', 'SV_ClearFrames', 'SV_AllocClientFrames', 'SV_ReallocateDynamicData', 'XPR_LoadMapTextures', 'Sequence_PurgeEntries', 'Sequence_ParseFile', 'SV_InstallSecurityModules', 'CM_CalcPAS', 'SV_InitBoxHull', 'SV_CreateAreaNode', 'SV_SetMoveVars', 'X_AddBlockToListTail'): e.stub(s)
    cv = e.alloc(20); e.wu(cv, 0, e.cstr(e.r.choice(['', 'My Server']))); e.stub('Cvar_FindVar', e.r.choice([cv, cv, cv, 0])); e.wu(0x5EF1A0 + 0x40, e.fn('ClientDisconnect', 'v', 'p')); cvarf(e, 0x377E10, e.r.choice([0.0, 0.0, 1.0])); cvarf(e, 0x377DFC, 1.0); cvarf(e, 0x377DE8, e.r.choice([0.0, 1.0, 2.6, 5.0, -3.0]))
    S(e, SV + 0x30, e.r.choice(['', 'oldmap', 'o' * 63])); w = e.alloc(0x188); e.f(w + 0x54, 1, 2, 3, 4, 5, 6); e.wu(w + 0x78, e.r.choice([0, 1, 3, 9])); e.stub('Mod_FindName', 0x1000); ok = B(e, 0.9); st = {'k': 0}
    def lm(a): st['k'] += 1; return (w if ok else 0) if st['k'] == 1 else 0x2000 + st['k']
    e.stub('Mod_LoadModel', lm); e.wu(0x5EF7A8, e.r.choice([0, 0x500]), e.r.choice([0, 0x600])); e.b(SV + 0x31151, 0x80); e.wu(0x551910, 1); e.wu(0x638198, 1); e.wu(0x3791F0, e.strs)
    return [e.cstr(e.r.choice(['de_dust', 'c' * 70, ''])), e.r.choice([0, e.cstr(''), e.cstr('start'), e.cstr('s' * 80)])]
CASES = [case('SV_ExtractFromUserinfo', _extract, n=400), case('SV_ModelIndex', _mi), case('SV_AddResource', _addres), case('SV_CreateGenericResources', _generic), case('SV_CreateResourceList', _reslist, n=300), case('SV_PropagateCustomizations', _propag),
    case('SV_CreateBaseline', _baseline, n=100), case('SV_BroadcastCommand', _bcast), case('SV_ReconnectClients', _recon), case('SV_ActivateServer', _activate), case('SV_ServerDeactivate', _deact, n=20), case('SV_SpawnServer', _spawn, n=40)]
