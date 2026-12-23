"""banned players and addresses (src/engine/sv_filter_c2.c)"""
from eng22lib import *
from sv21lib import *
from sv21lib import C, NC, B
sizes(F0A09D0=0x5BE, F0A0890=0x133, F0A0F90=0x227 + 9, F0A11C0=0xE6, F0A12B0=0x9E, F0A17A0=0xFF)
UF, NUF, IPF, NIPF, FROM = 0x639C00, 0x551F38, 0x6391C0, 0x6391A0, 0x6BA5E0
def uid(e, a, k=None):
    k = e.r.choice([0, 0, 1, 1, 1, 2, 5]) if k is None else k; e.wu(a, k, 0)
    if k == 1: v = e.r.choice([(0, 0), (0, 12345), (0, 12345), (1, 2**33 + 7), (3, 5)]); e.w(a + 8, struct.pack('<IIQII', v[0], 0, v[1], 0, 0))
    else: e.w(a + 8, struct.pack('<IIQII', e.r.choice([0, 77, 78, 4000000000]), 0, 0, 0, 0))
    return a
def _id(e): return [uid(e, e.alloc(0x20)) * B(e, .95)]
def _cid(e): clients(e, 1); c = e.cl[0]; uid(e, c + C['network_userid']); netadr(e, c + 0x24); return [c * B(e, .95)]
def _cmp(e): return [uid(e, e.alloc(0x20)) * B(e, .95), uid(e, e.alloc(0x20)) * B(e, .95)]
def atoi64(e):
    """the C library's takes locks and reads its thread data"""
    def cb(u):
        sp = u.reg_read(UC_X86_REG_ESP); ra, p = struct.unpack('<II', u.mem_read(sp, 8)); m = re.match(rb'\s*-?\d+', e.cs(p)); v = int(m.group()) if m else 0
        u.reg_write(UC_X86_REG_EAX, v & 0xFFFFFFFF); u.reg_write(UC_X86_REG_EDX, v >> 32 & 0xFFFFFFFF); u.reg_write(UC_X86_REG_ESP, sp + 4); u.reg_write(UC_X86_REG_EIP, ra)
    e.mc.hook(0x22C9BB, cb)
def tok(e): atoi64(e); crtfloat(e); heap(e); e.wu(0x378558, e.fn('argc hook')); e.wu(0x37855C, e.fn('argv hook', 'v', 'o'))
def _s2u(e): tok(e); return [e.cstr(e.r.choice(['', '77', 'STEAM_0:12345', 'steam_1:8589934599', 'STEAM_', 'x', 'STEAM_0:' + '0' * 150 + '7', '4000000000', 'STEAM_3'])) * B(e, .95)]
def filt(e, n=None):
    n = e.r.choice([0, 1, 2, 5, 127, 128]) if n is None else n; e.wu(NUF, n)
    for i in range(min(n, 128)): uid(e, UF + 0x28 * i); e.f(UF + 0x28 * i + 0x20, 9.0, e.r.choice([0.0, 0.0, 5.0, 2.5]))
IDS = ['77', '78', '5', '4000000000', 'STEAM_', '#', '#10', '#11', '#99', 'x']
def argl(e, name, vals, mx=5):
    tok(e); v = e.r.choice(vals); a = [name] + v; args(e, *a); return a
def _ban(e):
    prints(e, 'SV_ClientPrintf'); e.novar = ('SV_DropClient',); clients(e); [(uid(e, c + C['network_userid']), netadr(e, c + 0x24)) for c in e.cl]; filt(e, e.r.choice([0, 1, 2, 5, 127, 128])); D(e, REALTIME, 100.5); cvarf(e, 0x3798A8, float(B(e))); e.wu(0x748648, B(e)); e.wu(0x7812E0, B(e)); e.wu(0x371B94, e.cstr('Joe'))
    t = e.r.choice(['0', '5', '2.5', '0.005', '-1', '60']); u = e.r.choice([['77'], ['78'], ['5'], ['STEAM_0', ':', '12345'], ['steam_1', ':', '8589934599'], ['#10'], ['#11'], ['#', '10'], ['#12'], ['#', '99'], ['4000000000'], ['#']]); k = e.r.choice([[], ['kick'], ['KICK'], ['kick'], ['x']]); a = ['banid', t] + u + k
    tok(e); args(e, *e.r.choice([a] * 9 + [['banid'], ['banid', '5'], a + ['1', '2', '3']])); return []
def _rem(e): prints(e); filt(e); argl(e, 'removeid', [[], ['77'], ['78'], ['#1'], ['#2'], ['#5'], ['#128'], ['#0'], ['#9'], [''], ['STEAM_0', ':', '12345'], ['STEAM_1', ':', '8589934599'], ['a', 'b'], ['nobody']]); return []
def openfs(e): fs(e, {}); e.wu(e.fst + 44, e.fn('Open', 'p', 'sss', 't', 0x99 * B(e, .85))); variadic2(e, 'FS_FPrintf')
def variadic2(e, n): e.stub(n, 0, lambda e, a: fmtlog(e, a, n))
def _wid(e): prints(e); openfs(e); filt(e); return []
def _lid(e): prints(e); filt(e); return []
def _str(e): prints(e); return [e.cstr(e.r.choice(['10.0.0.1', '10.0.0', '10', '10.0.0.', '256.1.2.3', '1.2.3.4.5', 'abc', '1.x.2.3', '', '0.0.0.0', '192-168-1-77', '10..1'])), e.alloc(16)]
def ips(e, n=None):
    n = e.r.choice([0, 1, 3, 5, 127, 128]) if n is None else n; e.wu(NIPF, n)
    for i in range(min(n, 128)): e.b(IPF + 16 * i, *e.r.choice([(255, 0, 0, 255, 10, 0, 0, 1), (255, 0, 0, 255, 10, 0, 0, 2), (255, 255, 0, 0, 1, 2, 0, 0)])); e.f(IPF + 16 * i + 8, 7.0, e.r.choice([0.0, 0.0, 5.0]))
IPS = [['10.0.0.1'], ['10.0.0.2'], ['1.2'], ['x'], ['10.0.0.3'], ['10']]
def _aip(e):
    prints(e, 'SV_ClientPrintf'); clients(e); [netadr(e, c + 0x24) for c in e.cl]; ips(e); D(e, REALTIME, 100.5); argl(e, 'addip', [[t] + v for t in ('0', '5', '0.005', '0.01', '2.5') for v in IPS] + [[], ['1']]); e.stub('SV_FilterPacket', lambda a: e.rd(FROM + 4, 1)[0] == 10 and e.rd(FROM + 7, 1)[0] == 2); return []
def _rip(e): prints(e); ips(e); argl(e, 'removeip', IPS + [[]]); return []
def _lip(e): prints(e); ips(e); return []
def _wip(e): prints(e); openfs(e); ips(e); return []
CASES = [case('SV_GetIDString', _id, n=100), case('SV_GetClientIDString', _cid, n=100), case('SV_CompareUserID', _cmp, n=400), case('SV_StringToUserID', _s2u, n=100), case('SV_BanId_f', _ban, n=500), case('SV_RemoveId_f', _rem, n=400), case('SV_WriteId_f', _wid, n=60), case('SV_ListId_f', _lid, n=60),
         case('StringToFilter', _str, n=100), case('SV_AddIP_f', _aip, n=400), case('SV_RemoveIP_f', _rip, n=300), case('SV_ListIP_f', _lip, n=40), case('SV_WriteIP_f', _wip, n=60)]
