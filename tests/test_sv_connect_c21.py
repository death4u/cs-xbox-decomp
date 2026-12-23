from sv21lib import *
from test_sv_send_c21 import usermsgs, rnd
NETFROM = 0x6BA5E0
def hc(e): return e.ru(HOSTCL)
def msgfrag(e):
    e.stub('Netchan_CreateFragments_', 0, lambda e, a: e.log.append(('msg', [('s', e.rd(e.ru(a[1] + 8), min(e.ru(a[1] + 16), 200))), ('i', e.ru(a[1] + 12)), ('i', e.ru(a[1] + 4) & 0xFFFF), ('s', e.cs(e.ru(a[1])))]))); e.stub('Netchan_FragSend')
def netmsg(e, data=b'', cur=None): sizebuf(e, 0x6BA580, 0x10000, 0x6BA600, len(data) if cur is None else cur); e.w(0x6BA600, data + b'\0')
def packets(e):
    e.stub('NET_SendPacket', 0, lambda e, a: e.log.append(('packet', [('s', e.rd(a[2], min(a[1], 3000)))])))
def refuse(e): e.stub('SV_RejectConnection'); variadic(e, 'SV_RejectConnection')
def _new(e):
    clients(e, 3); prints(e); D(e, REALTIME, 9.5); e.wu(0x748648, e.r.choice([0, 0, 0, 0, 1])); msgfrag(e); e.stub('Netchan_Clear'); e.stub('SV_SendServerinfo', 0, lambda e, a: e.u.mem_write(a[0] + 16, struct.pack('<I', 0))); e.wu(0x551F28, usermsgs(e, B(e))); e.wu(0x551F2C, usermsgs(e, B(e))); e.stub('SV_SendUserReg'); e.stub('SV_FullClientUpdate')
    e.wu(0x5EF1A0 + 0x40, e.fn('ClientDisconnect', 'v', 'p')); e.wu(hc(e) + C['edict'], e.r.choice([0, 0x1230, 0x1230])); netadr(e, hc(e) + 0x24); e.stub('NET_AdrToString', e.cstr('10.0.0.1:1')); S(e, 0x748420, '\\a\\b')
    e.wu(0x5EF1A0 + 0x3C, e.fn('ClientConnect', 'i', 'psss', val=B(e, 0.7), cb=lambda e, a: e.u.mem_write(a[3], b'no way\0'))); variadic(e, 'va', lambda a: e.late('va', 'formatted')); return []
def _sendres(e): clients(e, 3); e.wu(0x748648, e.r.choice([0, 0, 1])); msgfrag(e); e.stub('SV_SendResources', 0, lambda e, a: e.u.mem_write(a[0] + 16, struct.pack('<I', 0))); return []
def _spawnf(e):
    clients(e, 3); prints(e); e.wu(0x748648, e.r.choice([0, 0, 0, 1])); msgfrag(e); args(e, *['spawn', e.r.choice(['42', '42', '7']), e.r.choice(['-12345', '99', 'x'])][:e.r.choice([3, 3, 3, 3, 2])]); e.wu(SVS + 0x10, 42); e.wu(0x785458, B(e, 0.2)); e.stub('SV_New_f'); e.stub('SV_WriteSpawn')
    sizebuf(e, SV + 0x3E400, 32768, SV + 0x3E400 + 20, e.r.choice([0, 5, 60])); rnd(e, SV + 0x3E400 + 20, 60); return []
def _urate(e):
    r = e.alloc(8, 8); D(e, r, e.r.choice([0.0, 0.05, 0.01, 2.0, 1 / 60, e.r.uniform(0.001, 1)])); cvarf(e, 0x37963C, e.r.choice([60.0, 0.0, 0.0005, -1.0, 30.0, 0.001])); cvarf(e, 0x379650, e.r.choice([10.0, 0.0, 0.0005, 1.0, 3.0])); cv = e.alloc(20); e.stub('Cvar_FindVar', e.r.choice([0, cv, cv])); e.stub('Cvar_DirectSet'); return [r]
def auth(e): e.stub('Auth_FindSession', e.r.choice([-1, 0, 3, 127])); e.stub('Auth_ClearState')
def _reject(e): netmsg(e, b'old', e.r.choice([0, 9])); packets(e); auth(e); return [netadr(e), e.cstr(e.r.choice(['Server is full.\n', '', 'q' * 900]))]
def _rejpw(e): netmsg(e, b'old', 9); packets(e); auth(e); return [netadr(e)]
def _fragsize(e): clients(e, 1); c = e.cl[0]; e.wu(c, B(e, 0.9), B(e, 0.9), B(e, 0.9), B(e, 0.9)); S(e, c + C['userinfo'], e.r.choice(['', '\\cl_dlmax\\512', '\\cl_dlmax\\63', '\\cl_dlmax\\64', '\\cl_dlmax\\1024', '\\cl_dlmax\\1025', '\\cl_dlmax\\x'])); return [c]
def _fuser(e):
    n = e.r.choice([0, 1, 3, 6]); e.wu(0x551F38, n); D(e, REALTIME, 100.0); hit = e.r.choice([-1, 0, n - 1, 1])
    for i in range(n): e.wu(0x639C00 + 40 * i, 0, 0, i + 5); e.f(0x639C20 + 40 * i, e.r.choice([0.0, 50.0, 100.0, 150.0]), 7.0)
    e.stub('SV_CompareUserID', lambda a: int(e.rs.random() < 0.3)); cvarf(e, 0x379670 - 12, e.r.choice([0.0, 1.0, 2.0])); return [e.alloc(24)]
def _proto(e): syserror(e); refuse(e); e.wu(0x379628 + 4, e.cstr(e.r.choice(['', 'a@b.c']))); return [0 if B(e, 0.1) else netadr(e), e.r.choice([46, 45, 47, 0, -1])]
def _iprest(e): syserror(e); e.stub('COM_CheckParm', B(e, 0.2)); e.wu(0x551FCC, B(e)); cvarf(e, 0x3797B8, e.r.choice([0.0, 1.0])); e.stub('NET_CompareClassBAdr', B(e)); e.stub('NET_IsReservedAdr', B(e)); netadr(e, 0x6CA600); return [0 if B(e, 0.1) else netadr(e)]
def banlog(e, p): e.stub('SV_FilterUser', int(e.r.random() < p), lambda e, a: e.log.append(('id', [('i', e.ru(a[0])), ('i', e.ru(a[0] + 8))])))
def _cert(e):
    refuse(e); banlog(e, 0.4); r = e.r.choice([-1, 5, 5, 77])
    e.stub('Auth_CheckCertificate', B(e, 0.8), lambda e, a: e.u.mem_write(a[2], struct.pack('<i', r))); return [netadr(e), e.r.choice([1, 2, 3, 1, 3]), e.cstr('raw'), e.r.choice([5, 5, -1, 77])]
def _key(e):
    refuse(e); banlog(e, 0.2); h = 'a' * 32; ch = e.r.choice
    s = '\\prot\\%s\\unique\\%s\\raw\\%s\\cdkey\\%s' % (ch(['1', '2', '3', '2', '0', '4']), ch(['-1', '-1', '1234', '77']), ch([h, h, h[:31], 'x']), ch([h, h, 'short'])); s = ch([s, s, s, s, s.replace('unique', 'u'), s.replace('raw', 'r'), s.replace('prot', 'p')])
    return [netadr(e), e.cstr(s), e.alloc(4), e.alloc(4), e.alloc(4), e.alloc(512), e.alloc(64)]
def _won(e):
    clients(e, e.r.choice([1, 3, 5]), use=0.95)
    for c in e.cl: e.wu(c + C['network_userid'], e.r.choice([0, 0, 1]), 0, e.r.choice([5, 6]))
    if B(e, 0.05): e.wu(SVS + 8, 0)
    return [e.r.choice([5, 6, 7])]
from test_sv_init_c21 import names17, NAMES
def _dup(e): names17(e); variadic(e, 'Con_Printf'); b = e.alloc(256); S(e, b, '\\name\\' + e.r.choice(NAMES) + '\\rate\\1'); return [b, B(e), e.r.randrange(17)]
def _cui(e):
    refuse(e); variadic(e, 'Con_Printf'); e.stub('SV_RejectConnectionForPassword'); e.stub('NET_AdrToString', e.cstr('adr')); e.wu(0x3797A4 + 4, e.cstr(e.r.choice(['', 'none', 'NONE', 'pw', 'pw']))); cvarf(e, 0x3797E0, e.r.choice([0.0, 1.0, 2.0])); e.stub('SV_CountProxies', 0, lambda e, a: e.w(a[0], struct.pack('<I', 1)) if not STK0 <= a[0] < STK1 else e.u.mem_write(a[0], struct.pack('<I', 1)))
    b = e.alloc(256); d = '\\password\\%s' % e.r.choice(['pw', 'x', '']) + '\\name\\' + e.r.choice(NAMES + ['%n%s', 'a' * 32]) + e.r.choice(['', '\\*hltv\\1', '\\*hltv\\1', '\\*hltv\\3', '\\*hltv\\2', '\\*hltv\\0']); S(e, b, e.r.choice([d, d, '\\a\\b'])); e.stub('SV_CheckForDuplicateNames', B(e)); return [netadr(e), b, B(e, 0.3), 3, e.alloc(32)]
def _slot(e): clients(e, use=e.r.choice([0.7, 1.5])); refuse(e); [e.wu(c, 1) for c in e.cl if B(e)]; return [netadr(e), e.alloc(4), e.alloc(4)]
def _connect(e):
    n = e.r.choice([1, 3, 5]); clients(e, n); edicts(e, 8); refuse(e); prints(e); syserror(e); netadr(e, NETFROM, (1, 3)); args(e, *['connect', '46', '123', e.r.choice(['pinfo', 'p' * 1100]), e.r.choice(['\\name\\Bob', '\\name\\' + 'z' * 300, '\\name\\Eve', ''])][:e.r.choice([5] * 9 + [4])]); w = lambda e, a, v: e.u.mem_write(a, struct.pack('<i', v))
    for c in e.cl:
        netadr(e, c + 0x24, (1, 3)); S(e, c + C['name'], e.r.choice(['Bob', 'bob', 'Eve', 'q']), 32); rnd(e, c + C['datagram'], 40); rnd(e, c + C['lastcmd'], 0x34)
        if B(e, 0.2): e.wu(c + C['edict'], 0)
    e.stub('SV_CheckProtocol', B(e, 0.97)); e.stub('SV_CheckIPRestrictions', B(e, 0.97)); pr = e.r.choice([1, 1, 2, 3]); uid = e.r.choice([-1, 0, 5, 5, 5]); key = e.r.choice(['k' * 32, 'short', ''])
    def ck(e, a): e.u.mem_write(a[2], struct.pack('<H', 1000)); w(e, a[3], pr); w(e, a[4], uid); e.u.mem_write(a[5], b'raw\0'); e.u.mem_write(a[6], key.encode() + b'\0')
    e.stub('SV_CheckKeyInfo', B(e, 0.97), ck); e.stub('Host_IsServerLan', B(e, 0.2)); e.stub('SV_FindClientByWonID', e.r.choice([-1, 0, n - 1])); e.stub('SV_CheckUserInfo', B(e, 0.95), lambda e, a: e.u.mem_write(a[4], b'Bobby\0')); e.stub('SV_FinishCertificateCheck', B(e, 0.95)); e.wu(SV, B(e)); e.wu(0x7812E0, B(e)); k = e.r.randrange(n)
    e.stub('SV_FindEmptySlot', B(e, 0.95), lambda e, a: (w(e, a[1], k), w(e, a[2], e.cl[k]))); e.wu(0x5EF1A0 + 0x40, e.fn('ClientDisconnect', 'v', 'p')); e.stub('NET_AdrToString', e.cstr('adr')); e.stub('SV_ClearResourceLists'); e.stub('SV_ClearFrames'); e.stub('Mem_ZeroMalloc', 0x4440); e.wu(0x43EB6C, e.r.choice([0, e.fn('ConnectHook', 'v', 'i')])); e.stub('Netchan_Setup')
    D(e, REALTIME, 44.0); e.stub('GameSession_SetUserIdByAddress'); e.stub('SV_GetClientIDString', e.cstr('ID')); e.stub('SV_ExtractFromUserinfo'); e.wu(0x3791E8, 7); return []
def _ping(e): netadr(e, NETFROM); packets(e); return []
def challenges(e):
    netadr(e, NETFROM, (1, 3, 3, 3, 0)); D(e, REALTIME, 5000.7); k = e.r.choice([-1, 0, 5, 1023])
    for i in range(1024): e.wu(0x63B0C0 + 28 * i, 3); e.b(0x63B0C4 + 28 * i, 1, 2, i & 255, 250); e.wu(0x63B0C0 + 28 * i + 20, i, e.r.randrange(100, 9999))
    if k >= 0: e.w(0x63B0C0 + 28 * k, e.rd(NETFROM, 20))
    e.stub('RandomLong', [0x1234, 0x5678, 1]); packets(e)
def _getch(e): challenges(e); args(e, *['getchallenge', 'steam'][:e.r.choice([1, 2])]); e.wu(SV, B(e, 0.8)); e.wu(SVS + 8, e.r.choice([1, 2, 8])); cvarf(e, 0x3797B8, e.r.choice([0.0, 0.0, 1.0])); r = B(e); e.stub('Auth_Init', 0, lambda e, a: e.wu(0x551FCC, r)); return []
def _servch(e): challenges(e); args(e, *['challenge', e.r.choice(['rcon', 'rcon', 'RCON', 'x', ''])][:e.r.choice([1, 2, 2, 2, 2])]); return []
def modinfo(e): e.wu(0x5EF280, B(e)); S(e, 0x5EF284, e.r.choice(['', 'www.x.y'])); S(e, 0x5EF384, 'ftp.x.y'); S(e, 0x5EF484, e.r.choice(['', '1110'])); e.wu(0x5EF4A4, 3, 99999, 1, 0)
def _modinfo(e): modinfo(e); return [e.alloc(256), e.alloc(256), e.alloc(32), e.alloc(4), e.alloc(4), e.alloc(4), e.alloc(4)]
def status(e):
    clients(e, e.r.choice([1, 2, 5, 5])); packets(e); netadr(e, NETFROM); netadr(e, 0x6CA600); e.wu(0x551E1C, B(e, 0.1)); e.wu(SV, B(e, 0.9)); variadic(e, 'Con_Printf'); e.wu(0x3797A4 + 4, e.cstr(e.r.choice(['', 'none', 'pw']))); e.wu(0x551FCC, B(e)); e.stub('COM_CheckParm', B(e)); cvarf(e, 0x3797B8, e.r.choice([0.0, 1.0])); cvarf(e, 0x37995C, e.r.choice([-1.0, 0.0, 12.0]))
    S(e, 0x7481E0, 'cstrike'); e.wu(0x5EF1A0 + 0x70, e.fn('GetGameDescription', 's', '', val=e.r.choice([e.cstr('Counter-Strike'), e.cstr('CS')]))); cv = e.alloc(20); e.wu(cv, 0, e.cstr('My host')); e.stub('Cvar_FindVar', e.r.choice([cv, 0])); S(e, SV + 0x30, 'de_dust'); e.wu(0x7812E0, B(e)); e.wu(0x636DC8, B(e)); modinfo(e)
    e.w(0x5542F0, bytes([65, 66, 67, e.r.choice([0, 68]), 0, 1, 2, 3, 70, 71, 0, 0, 1, 1, 1, 1])); a = e.alloc(36); e.w(a, e.r.choice([b'\0', b'xyz\0'])); e.stub('GameSession_WaitForAddress', a)
def _infostring(e): status(e); return []
def _info(e):
    status(e)
    if B(e, 0.1): e.wu(0x372174, 0); e.stub('Cvar_FindVar', 0)
    if B(e, 0.1): e.wu(0x5EF1A0 + 0x70, e.fn('GetGameDescription', 's', '', val=0))
    return [B(e, 0.7)]
def _pinfo(e): status(e); edicts(e, 9); D(e, REALTIME, 1234.5); [(e.f(c + 0x40, e.r.uniform(0, 1234)), e.f(e.ru(c + C['edict']) + 0x80 + 0x160, 12.0)) for c in e.cl]; [e.f(x + 0x80 + o, e.r.uniform(-5, 50)) for x in e.ed for o in (0x160, 0x164, 0x15C, 0x168)]; return []
def _rules(e):
    status(e); p = 0
    for i in range(e.r.randrange(7)): a = e.alloc(20); e.wu(a, e.cstr('cv%d' % i), e.cstr(e.r.choice(['', 'none', 'None', 'val', '1'])), e.r.choice([0, 4, 0x24, 0x24, 0x20, 5]), 0, p); p = a
    e.wu(0x551924, p); return []
def _heart(e):
    netadr(e, NETFROM); p = 0
    for i in range(e.r.randrange(5)): a = e.alloc(0x30, 8); e.wu(a, 1, 2, 3); netadr(e, a + 0x18); e.wu(a + 0x2C, p); p = a
    e.wu(0x551D80, p); e.stub('MSG_ReadLong', 777); return []
def _dllq(e): status(e); k = e.r.choice([0, 5, 2044, 2045, -1]); e.wu(0x5EF1A0 + 0xB4, e.fn('ConnectionlessPacket', 'i', 'psoo', val=e.r.randrange(3), cb=lambda e, a: (e.log.append(('len', [('i', e.ru(a[3]))])), e.u.mem_write(a[2], b'answer'), e.u.mem_write(a[3], struct.pack('<i', k))))); return [e.cstr('query')]
def _flush(e): clients(e, 2); packets(e); e.wu(0x6391A4, e.r.randrange(4)); netadr(e, 0x636DE0); S(e, 0x637C20, e.r.choice(['', 'some text\n', 't' * 1300])); return []
def rcons(e, dens=None):
    n = e.r.choice([0, 3, 31, 32, 32]); D(e, REALTIME, 500.0)
    for i in range(n):
        a = 0x4DF588 + 0x74 * i; e.wu(a, 1, B(e)); e.wu(a + 8, 3); e.b(a + 12, 10, 0, 0, i + 2); e.wu(a + 0x10, 0, 0); e.h(a + 0x18, 0, 0x8769); e.wu(a + 0x1C, e.r.choice([0, 1, 4, 5, 10, 19])); e.f(a + 0x20, *[e.r.uniform(300, 500) for _ in range(21)])
def _addrcon(e):
    rcons(e); e.stub('Cvar_SetValue'); variadic(e, 'Con_Printf'); e.stub('NET_AdrToString', e.cstr('adr')); cvarf(e, 0x37997C, e.r.choice([5.0, 1.0, 0.5, 25.0, 3.7, 0.0])); cvarf(e, 0x379990, e.r.choice([10.0, 2.0, 0.5, 25.0, 1.0, 5.5])); cvarf(e, 0x3799A4, e.r.choice([30.0, 0.2, 100.0, 199.0])); a = netadr(e, None, (3,)); return [a]
def _chkrcon(e): rcons(e); return [netadr(e, None, (3,))]
def _valid(e):
    args(e, *['rcon', '1', e.r.choice(['pw', 'PW', 'x'])][:e.r.choice([3, 3, 3, 3, 2])]); e.wu(0x379604, e.cstr(e.r.choice(['pw', 'pw', 'pw', '']))); cvarf(e, 0x3799B8, e.r.choice([0.0, -5.0, 12.6])); e.stub('Cvar_SetValue'); e.stub('SV_CheckRconFailure', B(e, 0.3)); variadic(e, 'Con_Printf'); e.stub('NET_AdrToString', e.cstr('adr')); e.stub('NET_BaseAdrToString', e.cstr('1.2.3.4')); variadic(e, 'va', lambda a: e.late('va', 'fmt')); e.stub('Cbuf_AddText'); e.stub('SV_AddFailedRcon'); netadr(e, NETFROM); return []
def _rcon(e):
    prints(e); e.stub('NET_AdrToString', e.cstr('adr')); e.stub('SV_Rcon_Validate', e.r.choice([0, 0, 0, 1, 2, 3])); e.stub('SV_FlushRedirect'); e.stub('Cmd_ExecuteString'); t = e.r.choice(['rcon 123 "pw" status', 'rcon 1 pw say hello world', 'rcon', 'rcon 1 pw', 'rcon 1', 'rcon 1 pw ' + 'w' * 495, 'rcon 1 pw ' + 'w' * 600]); netmsg(e, t.encode(), e.r.choice([len(t), len(t) + 1, 4, 514, 515, 516])); e.wu(0x379604, e.cstr(e.r.choice(['pw', '']))); return [netadr(e)]
def _cless(e):
    prints(e); c = e.r.choice(['ping', 'i', 'i\n', 'ix', 'l', 'lx', 'log hello there', 'log ', 'LOG xyz', 'log', 'j', 'jx', 's', 'K', 'Kx', '3', '5abc', 'getchallenge', 'challenge rcon', 'info', 'INFO', 'details', 'infostring', 'players', 'rules', 'connect 1', 'pstat', 'rcon 1', 'foo', 'pingx', 'pin', '', 'sx'])
    netmsg(e, b'\xff\xff\xff\xff' + c.encode()); s = e.cstr(c); a0 = c.split()[0] if c.split() else ''; a0 = c if c in ('i\n',) else a0; e.stub('MSG_ReadStringLine', s if B(e, 0.95) or c.lower().startswith('log') is False else 0); e.stub('MSG_ReadLong', -1); e.stub('MSG_ReadByte', 108); e.stub('MSG_ReadString', e.cstr('text')); e.stub('Cmd_TokenizeString'); args(e, a0) if B(e, 0.98) else args(e)
    for f in ('SVC_Ping', 'SVC_HeartbeatChallenge', 'CL_Packet_N', 'Auth_ServerPacket', 'SVC_GetChallenge', 'SVC_ServiceChallenge', 'SVC_Info', 'SVC_InfoString', 'SVC_PlayerInfo', 'SVC_RuleInfo', 'SV_ConnectClient', 'SV_Rcon'): e.stub(f)
    e.stub('SVC_GameDllQuery', B(e)); e.stub('NET_AdrToString', e.cstr('adr')); cvarf(e, 0x3796A0, e.r.choice([0.0, 1.0, 1.0])); e.wu(0x43EB74, e.r.choice([0, e.fn('PstatHook', 'v', 'pi')])); return []
def _crate(e): clients(e, 1); D(e, e.cl[0] + 0x48, e.r.choice([2500.0, 20000.0, 1000.0, 500.0, 30000.0])); cvarf(e, 0x379678, e.r.choice([0.0, 500.0, 5000.0, -1.0, 2500.0])); cvarf(e, 0x37968C, e.r.choice([0.0, 500.0, 25000.0, 5000.0, 20000.0, -1.0])); return [e.cl[0]]
import hashlib
def _pfile(e):
    clients(e, 1); prints(e); c = e.cl[0]; size = e.r.choice([1023, 1024, 1500, 3000, 0x20001]); d = e.alloc(4000); e.w(d, bytes(range(200)) * 20); m = hashlib.md5(e.rd(d, min(size, 3000))).digest() if B(e, 0.7) else bytes(range(16)); head = c + C['resourcesneeded']; prev = head
    for i in range(e.r.randrange(4)):
        r = e.alloc(0x88); mm = m if B(e, 0.6) else bytes(16 * [i]); e.w(r + 0x4D, mm); e.wu(r + 0x48, size if B(e, 0.9) else 5); e.b(r + 0x4C, 6); e.wu(prev + 0x80, r); e.wu(r + 0x84, prev); prev = r
    e.wu(prev + 0x80, head); e.wu(head + 0x84, prev); e.wu(c + 0x2108, d if B(e, 0.9) else 0, size); p = 0
    for i in range(e.r.randrange(3)): a = e.alloc(0xA4); e.w(a + 0x51, e.r.choice([m, b'\7' * 16])); e.wu(a + 0xA0, p); p = a
    e.wu(c + C['customdata'] + 0xA0, p); e.stub('HPAK_AddToQueue'); e.stub('SV_MoveToOnHandList'); e.stub('COM_CreateCustomization', B(e)); return [c, e.cstr(e.r.choice(['!MD5' + m.hex(), '!MD5' + m.hex().upper(), '!MD5' + m.hex(), 'x.txt']))]
CASES = [case('SV_New_f', _new), case('SV_SendRes_f', _sendres, n=60), case('SV_Spawn_f', _spawnf), case('SV_CheckUpdateRate', _urate, n=400), case('SV_RejectConnection', _reject, n=60), case('SV_RejectConnectionForPassword', _rejpw, n=30), case('SV_GetFragmentSize', _fragsize),
    case('SV_FilterUser', _fuser, n=300), case('SV_CheckProtocol', _proto), case('SV_CheckIPRestrictions', _iprest), case('SV_FinishCertificateCheck', _cert), case('SV_CheckKeyInfo', _key, n=400), case('SV_FindClientByWonID', _won), case('SV_CheckForDuplicateNames', _dup), case('SV_CheckUserInfo', _cui, n=400),
    case('SV_FindEmptySlot', _slot), case('SV_ConnectClient', _connect, n=300), case('SVC_Ping', _ping, n=5), case('SVC_GetChallenge', _getch, n=60), case('SVC_ServiceChallenge', _servch, n=60), case('SV_GetModInfo', _modinfo, n=20), case('SVC_InfoString', _infostring), case('SVC_Info', _info, n=300), case('SVC_PlayerInfo', _pinfo),
    case('SVC_RuleInfo', _rules), case('SVC_HeartbeatChallenge', _heart), case('SVC_GameDllQuery', _dllq), case('SV_FlushRedirect', _flush), case('SV_AddFailedRcon', _addrcon, n=400), case('SV_CheckRconFailure', _chkrcon), case('SV_Rcon_Validate', _valid), case('SV_Rcon', _rcon, n=300), case('SV_ConnectionlessPacket', _cless, n=500),
    case('SV_CheckRate', _crate, n=300), case('SV_ProcessFile', _pfile, n=300)]
