"""the messages of the clients (src/engine/sv_user_c2.c)"""
from eng22lib import *
from sv21lib import *
from sv21lib import C, NC, B
sizes(F0AC000=0x20, F0AC020=0x37, F0AC060=0x29)
PL, NRES, RES, NCONS, CONS, NETMSG, RC, BAD = 0x5EF7A4, SV + 0x2A948, SV + 0x148, SV + 0x3014C, SV + 0x2A94C, 0x6BA580, 0x748404, 0x748524
SRC = 0x748648
def msg(e, data, pos=None, cut=0):
    """net_message with the read position at the data"""
    pos = e.r.choice([0, 1, 5]) if pos is None else pos; b = e.alloc(pos + len(data) + 0x200); e.w(b + pos, data); sizebuf(e, NETMSG, 0x1000, b, pos + len(data) - cut); e.wu(RC, pos); e.wu(BAD, 0); return b + pos
NAMES = ['models/player.mdl', 'models/Tent.mdl', 'sprites/flash.spr', 'weapons/ak47.wav', 'player/step.wav', 'x']
def bounds(e): return [e.r.choice([-16.0, -10.0, 5.0]) for _ in range(3)] + [e.r.choice([16.0, 10.0, 40.0]) for _ in range(3)]
def cons(e):
    n = e.r.randrange(5); e.wu(NCONS, n)
    for i, s in enumerate(e.r.sample(NAMES, n)): e.wu(CONS + 0x2C * i, e.cstr(s.upper() if B(e, .3) else s), 0, 0, 0, e.r.choice([0, 1, 1, 2, 3, 4])); e.f(CONS + 0x2C * i + 0x14, *bounds(e))
def res(e, n, flags=0.3):
    e.wu(NRES, n)
    for i in range(n): r = RES + 0x88 * i; S(e, r, e.r.choice(NAMES)); e.wu(r + 0x40, e.r.choice([0, 2, 2, 3])); e.b(r + 0x4C, 0x80 * B(e, flags) | 1); e.w(r + 0x4D, bytes(e.r.randrange(256) for _ in range(16)))
def _incons(e): cons(e); return [e.cstr(e.r.choice(NAMES + ['models/PLAYER.mdl', 'models/player.md'])), e.alloc(4) * B(e, .8)]
def _transfer(e):
    cons(e); res(e, e.r.randrange(9), .1); e.wu(SVS + 0x10, 77); variadic(e, 'Host_Error'); e.stub('MD5_Hash_File', 1, lambda e, a: e.w(a[0], b'0123456789abcdef')); e.stub('COM_Munge'); b = bounds(e)
    e.stub('R_GetStudioBounds', e.r.choice([1, 1, 1, 0]), lambda e, a: (e.u.mem_write(a[1], struct.pack('<3f', *b[:3])), e.u.mem_write(a[2], struct.pack('<3f', *b[3:])))); return []
def _sendc(e): clients(e, e.r.choice([1, 3, 3, 3])); n = e.r.choice([0, 3, 60, 100]); res(e, n, e.r.choice([.02, .3])); e.wu(NCONS, B(e, .9)); cvarf(e, 0x379BC0, float(B(e, .9))); e.wu(e.ru(HOSTCL) + C['proxy'], B(e, .1)); e.stub('MSG_WriteBits'); return []
class Bits:
    def __init__(s): s.v = 0; s.n = 0
    def put(s, x, n): s.v |= (x & (1 << n) - 1) << s.n; s.n += n
    def bytes(s): return s.v.to_bytes((s.n + 7) // 8 + 1, 'little')
def _resp(e):
    clients(e, 2, names=True); edicts(e, 4); prints(e, 'SV_ClientPrintf'); h = e.ru(HOSTCL); netadr(e, h + 0x24); e.stub('NET_AdrToString', e.cstr('1.2.3.4')); n = e.r.randrange(1, 8); res(e, n, .9); e.wu(SVS + 0x10, 77); e.stub('COM_UnMunge'); e.wu(h + C['has_force_unmodified'], 1)
    w = Bits(); k = 0
    for i in range(e.r.randrange(5)):
        w.put(1, 1); x = e.r.randrange(n + (B(e, .05) * 3)); w.put(x, 12); r = RES + 0x88 * min(x, n - 1); t = e.r.choice([0, 1, 1, 2, 2, 3, 3, 9]) if B(e, .97) else 0; b = bounds(e); k += 1
        if e.rd(r + 0x5E, 32) == bytes(32) and t: e.b(r + 0x5E, t); e.f(r + 0x5F, *b)
        if e.rd(r + 0x5E, 32) == bytes(32): w.put(e.ru(r + 0x4D) + B(e, .1), 32)
        else:
            c = list(struct.unpack('<6f', e.rd(r + 0x5F, 24)))
            if B(e, .25): c = [-1.0] * 6
            if B(e, .2): c[e.r.randrange(6)] += e.r.choice([-1, 1])
            for f in c: w.put(f2i(f), 32)
    w.put(0, 1); e.wu(NCONS, k + B(e, .1)); d = w.bytes(); msg(e, struct.pack('<h', len(d)) + d, cut=(len(d) + 1) * B(e, .05)); e.wu(0x5EF260, e.fn('InconsistentFile', 'i', 'psp', val=B(e, .8), cb=lambda e, a: e.u.mem_write(a[2], e.rs.choice([b'\0', b'changed\0'])))); return [h]
def _force(e):
    clients(e); [e.stub(n) for n in ('Netchan_FragSend',)]; e.stub('Netchan_CreateFragments_', 0, lambda e, a: e.log.append(('sizebuf', [('s', e.cs(e.ru(a[1]))), ('i', e.ru(a[1] + 12)), ('i', e.ru(a[1] + 16))]))); e.stub('SV_FullClientUpdate', 0, lambda e, a: e.u.mem_write(a[1] + 16, struct.pack('<I', e.ru(a[1] + 16) + 5))); return []
CMDS = ['status', 'GOD', 'say hi', 'fullupdate', 'setheadnumber 1', '', 'statu', 'buy', 'name bob', 'unpause']
def _valid(e): return [e.cstr(e.r.choice(CMDS))]
def frames(e, c, k=None):
    k = e.r.choice([1, 2, 8, 16, 32]) if k is None else k; e.wu(0x379970, k); f = e.alloc(0x828 * k); e.wu(c + C['frames'], f); e.wu(c + 0x5C, e.r.randrange(200)); close = B(e)
    for i in range(k): D(e, f + 0x828 * i, e.r.choice([0.0, 99.0, 98.5])); e.f(f + 0x828 * i + 8, e.r.choice([0.0, -1.0, 0.1, 0.12, 0.1 + e.r.random() * (.1 if close else 2)]))
    return f
def _lat(e): clients(e, 1); frames(e, e.cl[0]); cvarf(e, 0x379C88, e.r.choice([0.0, 1.0, 2.0, 4.0, 5.0, 7.5, 16.0, 99.0])); return [e.cl[0]]
def _str(e):
    clients(e, 2); edicts(e, 4); s = e.r.choice(CMDS + ['say ' + 'z' * 200]); e.stub('MSG_ReadString', e.cstr(s)); [e.stub(n) for n in ('Cmd_ExecuteString', 'Cbuf_InsertText', 'Cmd_TokenizeString')]; e.wu(0x5EF1EC, e.fn('ClientCommand', 'v', 'p')); 
    if B(e, .3): e.stub('SV_ValidateClientCommand', e.r.choice([0, 1, 2]))
    return [e.cl[0]]
def _delta(e): clients(e, 2); msg(e, bytes([200]), cut=B(e, .2)); return [e.cl[0]]
def _base(e): clients(e, 1); c = e.alloc(0x34 * 60); [e.b(c + 0x34 * i + 2, e.r.randrange(256)) for i in range(60)]; e.b(e.cl[0] + C['lastcmd'] + 2, e.r.randrange(256)); D(e, 0x6CE0E0, .03125); D(e, SV + 0x10, 50 + e.r.random()); return [e.cl[0], c, e.r.choice([-3, 0, 1, 2, 5, 9, 17, 23, 24, 30]), e.r.randrange(8), e.r.randrange(0, 14)]
def _pmove(e):
    clients(e, e.r.choice([1, 3, 3, 3])); edicts(e, 5); prints(e); e.stub('NET_AdrToString', e.cstr('1.2.3.4')); h = e.ru(HOSTCL); netadr(e, h + 0x24); frames(e, h); e.wu(PL, e.ed[1]); e.wu(0x551F90, B(e, .05)); e.wu(SV, B(e, .95), B(e, .1)); e.wu(0x551DF0, B(e)); e.wu(e.ed[1] + 0x224, e.r.choice([8, 8, 0x1008])); e.f(e.ed[1] + 0x1B4, e.r.choice([1.0, 200.0])); D(e, 0x6CE0E0, .03); D(e, SV + 0x10, 100.0)
    e.f(e.ed[1] + 0xF4, 5.0, 6.0, 7.0); nb, nc = e.r.choice([(2, 1), (2, 1), (0, 3), (2, 26), (2, 27), (20, 20), (1, 5), (255, 255), (2, 0)]); ck = e.r.randrange(256); d = bytes([e.r.randrange(256), ck, e.r.randrange(256), nb, nc]) + bytes(20); msg(e, d, cut=e.r.choice([0] * 9 + [25, 24, 23, 22, 21, 20])); e.wu(0x6CA720, e.r.choice([-1, 0, 0, 1, 2, 5, 12, 23, 24, 30]))
    e.stub('COM_UnMunge'); e.stub('COM_BlockSequenceCRCByte', ck ^ B(e, .1))
    def rd(e, a): e.u.mem_write(a[0], struct.pack('<hBB6fBBHBB', e.rs.randrange(99), e.rs.randrange(1, 60), 0, *[e.rs.uniform(-9, 9) for _ in range(6)], e.rs.randrange(256), 0, e.rs.randrange(65536), e.rs.randrange(9), 0) + bytes(18)); e.wu(RC, e.ru(RC) + 3); e.rs.random() < .01 and e.wu(BAD, 1); e.log.append(('from', [('s', e.rd(a[1], 0x34).hex())]))
    e.stub('MSG_ReadUsercmd', 0, rd); e.stub('SV_RunCmd', 0, lambda e, a: e.log.append(('cmd', [('s', e.rd(a[0], 0x22).hex())]))); return [e.r.choice(e.cl)]
def _voice(e):
    a = clients(e, 17, 17); variadic(e, 'Host_Error'); c = e.r.choice(e.cl); e.wu(c + 0x5004, B(e), e.r.randrange(1 << 17)); n = e.r.choice([0, 5, 60, 300, 300, 0x1001, 0x8000, 4096]); d = bytes(e.r.randrange(256) for _ in range(min(n, 300))); cvarf(e, 0x379CBC - 12, float(B(e, .9)))
    for x in e.cl: e.wu(x + C['datagram'] + 16, e.r.choice([0, 0, 3690, 3694, 3695, 3950]))
    msg(e, struct.pack('<H', n) + (d if n <= 300 else bytes(n if n <= 4096 else 0)), cut=e.r.choice([0, 0, 0, 0, 0, 0, 0, len(d) + 1]) if n < 9 else 0); return [c]
def _exec(e):
    clients(e, 2); edicts(e, 4); prints(e); c = e.cl[0]; frames(e, c); D(e, REALTIME, 100.0); D(e, c + C['connection_started'], e.r.choice([0.0, 99.0, 98.0])); D(e, c + C['next_messageinterval'], e.r.choice([0.05, 2.0])); e.stub('SV_CalcLatency', .25)
    n = [0]
    def eat(e, a): n[0] += 1; e.wu(RC, e.ru(RC) + 1); n[0] == 3 and e.rs.random() < .5 and e.wu(BAD, 1)
    for f in ('SV_ParseMove', 'SV_ParseStringCommand', 'SV_ParseDelta', 'SV_ParseResourceList', 'SV_ParseConsistencyResponse', 'SV_ParseVoiceData'): e.stub(f, 0, eat)
    msg(e, bytes(e.r.choice([0, 1, 2, 3, 4, 5, 6, 7, 8, e.r.choice([9, 10, 200, 8])]) for _ in range(e.r.randrange(12)))); return [c]
def _f(e): clients(e, 2); edicts(e, 4); e.wu(SRC, B(e)); e.stub('Cmd_ForwardToServerInternal', 1); e.stub('Info_Print'); e.stub('SV_ForceFullClientsUpdate'); e.wu(PL, e.ed[1]); e.wu(0x5EF1EC, e.fn('ClientCommand', 'v', 'p')); return []
def _get(e): clients(e, e.r.choice([2, 8, 32])); [e.wu(c + 0x5008, e.r.choice([0, 1, e.r.randrange(1 << 32)])) for c in e.cl]; return [e.r.randrange(-1, len(e.cl) + 3), e.r.randrange(-1, len(e.cl) + 3)]
def _set(e): return _get(e) + [B(e)]
CASES = [case('SV_FileInConsistencyList', _incons), case('SV_TransferConsistencyInfo', _transfer, n=300), case('SV_SendConsistencyList', _sendc, n=100), case('SV_ParseConsistencyResponse', _resp, n=600), case('SV_ForceFullClientsUpdate', _force, n=40), case('SV_ValidateClientCommand', _valid, n=60), case('SV_CalcLatency', _lat, n=600), case('SV_ParseStringCommand', _str, n=100), case('SV_ParseDelta', _delta, n=30), case('SV_EstablishTimeBase', _base, n=400),
         case('SV_ParseMove', _pmove, n=600), case('SV_ParseVoiceData', _voice, n=300), case('SV_ExecuteClientMessage', _exec, n=400), case('SV_ShowServerinfo_f', _f, n=8), case('SV_SendEnts_f', _f, n=40), case('SV_FullUpdate_f', _f, n=8), case('Voice_GetClientListening', _get), case('Voice_SetClientListening', _set)]
