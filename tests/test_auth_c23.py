"""authentication by WON, W_CleanupName"""
from eng23lib import *
from test_secure_c23 import netmsg, send, adr
import test_engine_view_c23
CL, SV, RT = 0x5E13A0, 0x5E13E0, 0x6CE040; ACT = test_engine_view_c23.SYM['sv_active']
def state(e, a, st=None, act=1):
    t = e.rs.t; e.wu(a, act); e.w(a + 4, adr(e)); e.w(a + 0x18, struct.pack('<d', t + e.r.choice([-3, -1e-9, 0, 5]))); n = e.r.choice([0, 5, 31, 32, 40]); d = e.alloc(48); e.w(d, text(e, 40)); e.wu(a + 0x20, e.r.choice([-1, 0, 1, 3]), e.r.choice([0x33, 0x34, 0x35, 0x36, 0x37]) if st is None else st, n, d if flip(e, .8) else 0, flip(e, .9) * 0x66, 1234)
def setup(e, n=None, full=False):
    e.rs.t = e.r.uniform(1, 500); e.w(RT, struct.pack('<d', e.rs.t)); L = range(128) if full else range(n if n is not None else e.r.randrange(0, 7))
    for i in L: state(e, SV + 0x38 * i, act=full or flip(e, .8))
    e.wu(0x5EF138, e.fn('AuthFree', 'v', 'p') if flip(e, .8) else 0); printf(e, 'Con_Printf')
def pick(e): i = e.r.randrange(6); return e.rd(SV + 0x38 * i + 4, 20) if flip(e, .7) else adr(e)
def _is(e): return [e.r.randrange(0x30, 0x3A)]
def _find(e): setup(e, full=flip(e, .1)); a = e.alloc(20); e.w(a, pick(e)); return [flip(e, .7), a]
def _ticket(e):
    setup(e, 6); a = e.alloc(20); e.w(a, pick(e)); n = e.r.choice([0, 1, 8]); b = bytes(e.r.randrange(256) for _ in range(n)); h = b.hex(); h = h.upper() if flip(e) else h; h = h + '0' if flip(e, .1) else h; c = b if flip(e, .7) else b[:-1] + b'\1'; m = n if flip(e, .9) else n + 1
    e.wu(0x5EF134, e.fn('Decode', 'i', 'poo', val=int(flip(e, .9)), cb=lambda e, a: (e.u.mem_write(a[1], c + b'\0'), e.u.mem_write(a[2], struct.pack('<I', m))))); return [a, e.cstr(h), e.alloc(4)]
def lib(e, *at):
    for a in at: e.wu(a, e.fn('auth%X' % a, 'i', 'pip', val=e.r.choice([2, 2, 1, 0, 3])) if flip(e, .95) else 0)
def _srv(e): setup(e, 6); lib(e, 0x5EF144, 0x5EF14C); netmsg(e, b'\xff\xff\xff\xff3hello'); e.w(0x6BA5E0, pick(e)); [e.wu(SV + 0x38 * i + 0x24, 0x35) for i in range(6) if flip(e)]; return [e.r.choice([0x33, 0x33, 0x35, 0x35, 0x34, 0x36])]
def _cln(e): setup(e, 0); state(e, CL); flip(e) and e.wu(CL + 0x24, 0x36); lib(e, 0x5EF148, 0x5EF150); netmsg(e, b'\xff\xff\xff\xff4hello'); e.w(0x6BA5E0, adr(e)); return [e.r.choice([0x34, 0x36, 0x36, 0x33])]
def _clear(e): setup(e, 3); return [SV + 0x38 * e.r.randrange(3)]
def _sfr(e):
    setup(e); send(e)
    for i in range(6):
        if flip(e, .7): e.wu(SV + 0x38 * i + 0x20, 3); e.wu(SV + 0x38 * i + 0x2C, e.cstr('some data to be repeated, more than thirty-two'))
    return []
def _cfr(e): setup(e, 0); state(e, CL, act=flip(e, .95)); send(e); e.stub('CL_SendConnectPacket'); e.stub('CL_Disconnect'); e.stub('Host_ShutdownServer'); e.wu(ACT, flip(e)); return []
def _begin(e): setup(e, 0); state(e, CL); e.wu(0x5EF140, e.fn('start', 'i', 'pip', val=e.r.randrange(4)) if flip(e, .8) else 0); a = e.alloc(20); e.w(a, adr(e)); return [a]
def _name(e): s = e.r.choice([b'', b'Abc', b'CONCHARS', b'AbcdefghIjKlmnoPqrs', b'z@[`{\xc1', text(e, 15, b'AZaz@[')]); a = e.alloc(32); e.w(a, s + b'\0'); o = e.alloc(16); e.w(o, b'\x77' * 16); return [a, a if flip(e, .3) else o]
CASES = [case('W_CleanupName', _name, n=60), case('Auth_IsAuthPacket', _is, n=40), case('Auth_CheckTicket', _ticket), case('Auth_FindClient', _find), case('Auth_HandleClientPacket', _srv, n=300), case('Auth_HandlePacket', _cln), case('Auth_ClearState', _clear, n=20), case('Auth_ServerFrame', _sfr), case('Auth_ClientFrame', _cfr), case('Auth_Begin', _begin, n=60)]
