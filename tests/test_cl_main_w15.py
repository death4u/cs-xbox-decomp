import struct
from difftest import SCRATCH
from w11util import *
from w5util import patch_printf, PRINTOUT
I = lambda *v: struct.pack('<%di' % len(v), *v)
NODES = SCRATCH + 0x1000
def rbytes(r, n): return bytes(r.randrange(256) for _ in range(n))
def adr(r):
    t = r.choice([1, 3, 3, 3, 2, 0])
    return I(t) + bytes(r.choice([10, 20, 30]) for _ in range(4)) + rbytes(r, 12)
def masters(r, u, n=None):
    """the master server list (551D80): n nodes; net_from equal to one of them or not"""
    n = r.randrange(0, 5) if n is None else n
    adrs = [adr(r) for _ in range(n)]
    for i in range(n):
        u.mem_write(NODES + 0x40 * i, rbytes(r, 0x18) + adrs[i] + I(NODES + 0x40 * (i + 1) if i + 1 < n else 0))
    u.mem_write(0x551D80, I(NODES if n else 0))
    u.mem_write(0x6BA5E0, r.choice(adrs) if adrs and r.random() < 0.7 else adr(r))
def text(r):
    return bytes(r.choice(b'ab\r\n\r\n x') for _ in range(r.randrange(0, 40)))
def motd(r, u):
    masters(r, u)
    data = b''.join(text(r) + b'\0' for _ in range(r.randrange(0, 5)))
    if r.random() < 0.7: data += b'\0'
    set_msg(u, data, bitreading=False)
    patch_printf(u)
    return []
CASES = [
    dict(orig=0x026AB0, new='CL_ParseMOTD', args=motd, out=PRINTOUT + [(0x748404, 8, 'bytes'), (0x748524, 4, 'bytes')], n=300),
]
def svlist(r, u):
    masters(r, u, 1)
    data = bytes([r.randrange(256)])
    for _ in range(r.randrange(0, 5)):
        data += ('%d.%d.%d.%d:%d' % (r.randrange(256), 1, 2, 3, r.randrange(65536))).encode() * r.choice([1, 1, 20]) + b'\0'
        data += str(r.randrange(-5, 1000)).encode() + b'\0' + str(r.randrange(100)).encode() + b'\0'
    data += r.choice([b'end-of-list\0', b'MORE-in-list\0', b'more-in-list\0', b'', b'x\0', b'\0'])
    set_msg(u, data[:r.choice([len(data), len(data), r.randrange(len(data) + 1)])], bitreading=False)
    patch_printf(u); clear_log(u); stub(u, 0x06CC70, 'w15_sendpacket')
    return []
CASES += [
    dict(orig=0x026BF0, new='CL_ParseServerList', args=svlist, out=PRINTOUT + LOGOUT + [(0x748404, 8, 'bytes'), (0x748524, 4, 'bytes')], n=300),
]
def userlist(r, u):
    masters(r, u, 1)
    data = bytes([r.randrange(256)]) + I(r.choice([0, r.randrange(1 << 31)]), r.choice([0, r.randrange(1 << 31)]))
    data += bytes(r.randrange(256) for _ in range(r.choice([0, 6, 12, 30, r.randrange(40)])))
    set_msg(u, data[:r.choice([len(data), len(data), r.randrange(len(data) + 1)])], bitreading=False)
    u.mem_write(0x371CE4, I(r.randrange(100)))
    patch_printf(u); clear_log(u); stub(u, 0x06CC70, 'w15_sendpacket')
    return []
CASES += [
    dict(orig=0x026EB0, new='CL_ParseUserList', args=userlist, out=PRINTOUT + LOGOUT + [(0x748404, 8, 'bytes'), (0x748524, 4, 'bytes'), (0x371CE4, 4, 'bytes')], n=300),
]
from w5util import set_args, patch_reglog
def accepted(r, u):
    u.mem_write(0x7812E0, I(r.choice([3, 1, 2, 4, 5])))
    u.mem_write(0x6BA5E0, r.choice([I(1) + bytes(16), adr(r)]))
    set_args(u, r.choice([['B', str(r.randrange(-9, 999)), str(r.randrange(99)), 'x' * r.randrange(0, 50)], ['B'], ['B', '1', '2', '', '4'], ['B', '7', '8', '']]))
    u.mem_write(0x551E14, I(r.randrange(2), 0)); u.mem_write(0x371CDC, struct.pack('<f', r.choice([0.0, 1.0])))
    u.mem_write(0x37A5B8, I(r.randrange(-3, 3)))
    u.mem_write(0x781344, I(0, 0, SCRATCH + 0x6000, 64, r.randrange(70)))
    u.mem_write(0x6CE040, struct.pack('<d', r.uniform(0, 1000)))
    u.mem_write(0x0AC240, b'\xd9\xe8\xc3')        # Sys_FloatTime: fld1
    patch_printf(u)
    patch_reglog(u, 0x0B6ED0, 0, 'ebx'); patch_reglog(u, 0x0696A0, 9, 'ebx'); patch_reglog(u, 0x06BC20, 0, 'ebx')
    return []
CASES += [
    dict(orig=0x0272D0, new='CL_ParseConnectionAccepted', args=accepted, out=PRINTOUT + [(0x7847C0, 0x40, 'bytes'), (0x7812E0, 4, 'bytes'), (0x781344, 20, 'bytes'), (SCRATCH + 0x6000, 80, 'bytes'), (0x785248, 12, 'bytes'), (0x784800, 4, 'bytes'), (0x74A05C, 4, 'bytes'), (0x771220, 4, 'bytes'), (0x37A5B8, 4, 'bytes')], n=300),
]
ARGS = SCRATCH + 0x5000
def cdllconn(r, u):
    u.mem_write(0x5EF7C0, I(r.choice([0, 1, 1]))); u.mem_write(0x636CE8, I(r.choice([1, 2, 32])))
    u.mem_write(0x7D6D1C, I(r.choice([0, sym('w15_connectionless'), sym('w15_connectionless')])))
    u.mem_write(0x0C0AF000, bytes(r.randrange(256) for _ in range(64)))
    u.mem_write(0x0C0AF800, I(r.choice([0, 1, 10, 0x7FC, 0x7FD, -1, r.randrange(64)]), r.randrange(-5, 5)))
    u.mem_write(ARGS, b'hello there\0')
    clear_log(u); stub(u, 0x06CC70, 'w15_sendpacket')
    return [ARGS]
CASES += [
    dict(orig=0x0275C0, new='CL_ClientDllConnectionless', args=cdllconn, ret='eax', out=LOGOUT, n=200),
]
FROM = SCRATCH + 0x5800
def rcon_setup(r, u):
    a = adr(r)
    u.mem_write(0x3AEB88, r.choice([a, adr(r)]))
    u.mem_write(0x3AE680, r.choice([b'\0', b'status\0', b'kick "bob" now\0']))
    u.mem_write(SCRATCH + 0x5900, b'secret\0'); u.mem_write(0x379604, I(SCRATCH + 0x5900))
    patch_printf(u); clear_log(u); stub(u, 0x0694C0, 'w15_oobprint')
    return a
def sendrcon(r, u):
    u.mem_write(FROM, rcon_setup(r, u))
    return [FROM, r.randrange(1 << 32)]
def rconchal(r, u):
    u.mem_write(0x6BA5E0, rcon_setup(r, u))
    set_args(u, r.choice([['challenge', 'rcon', str(r.randrange(1 << 32))], ['challenge', 'RCON', '-5'], ['challenge', '', '1'], ['challenge', 'x', '1'], ['challenge', 'rcon']]))
    return []
CASES += [
    dict(orig=0x0276C0, new='CL_SendRcon', args=sendrcon, orig_regs={'esi': 0}, out=PRINTOUT + LOGOUT, n=200),
    dict(orig=0x0277F0, new='CL_ParseRconChallenge', args=rconchal, out=PRINTOUT + LOGOUT, n=200),
]
def cvarval(r, u):
    u.mem_write(FROM, adr(r)); u.mem_write(SCRATCH + 0x5900, b'sv_gravity\0'); u.mem_write(SCRATCH + 0x5980, b'800 x\0')
    clear_log(u); stub(u, 0x06CC70, 'w15_sendpacket')
    return [FROM, SCRATCH + 0x5900, r.choice([0, SCRATCH + 0x5980])]
CV = SCRATCH + 0x5A00
def cvarquery(r, u):
    u.mem_write(0x6BA5E0, r.choice([I(3) + bytes([127, 0, 0, 1]) + bytes(12)] * 4 + [I(3) + bytes([127, 0, 1, 1]) + bytes(12), adr(r)]))
    set_args(u, r.choice([['q', n] for n in ['clientaddress', 'SERVERADDRESS', 'wonid', 'userid', 'sv_gravity', 'nothing', '']] + [['q']]))
    u.mem_write(0x7847D4, I(r.randrange(-100, 100), r.randrange(-100, 100)) + b'10.0.0.1:27005\0')
    u.mem_write(0x7812EC, adr(r))
    u.mem_write(CV, b'800\0'); u.mem_write(CV + 0x10, I(0, CV))
    u.mem_write(0x0C005FF8 - 0, I(0))
    from w5util import patch_strlog
    u.mem_write(0x041F20, b'\xb8' + I(r.choice([0, CV + 0x10])) + b'\xc3')
    clear_log(u); stub(u, 0x06CC70, 'w15_sendpacket')
    return []
CASES += [
    dict(orig=0x027870, new='CL_SendCvarValue', args=cvarval, orig_regs={'esi': 0, 'ecx': 1}, out=LOGOUT, n=50),
    dict(orig=0x027950, new='CL_ParseCvarQuery', args=cvarquery, out=LOGOUT, n=300),
]
ADRS = SCRATCH + 0x5B00
def mcast_state(r, u):
    u.mem_write(0x785458, I(r.randrange(2))); u.mem_write(0x551E14, I(r.randrange(2), 0))
    u.mem_write(0x6CE040, struct.pack('<d', r.uniform(0, 1000)))
    u.mem_write(0x7492E0, b'\x55' * 256); u.mem_write(0x749B20, b'\x66' * 256)
    patch_printf(u)
    patch_reglog(u, 0x020C70, 0); patch_reglog(u, 0x028F20, 0); patch_reglog(u, 0x06BC20, 0, 'ebx')
    s = r.choice(['224.1.2.3', '239.255.0.1:27015', '10.0.0.1', '240.0.0.0', '223.9.9.9'])
    u.mem_write(ADRS, s.encode() + b'\0')
MOUT = PRINTOUT + [(0x7847C0, 0x10, 'bytes'), (0x7812E0, 4, 'bytes'), (0x785248, 12, 'bytes'), (0x784800, 4, 'bytes'), (0x74A05C, 4, 'bytes'), (0x771220, 4, 'bytes'),
    (0x785774, 20, 'bytes'), (0x7492E0, 256, 'bytes'), (0x749B20, 256, 'bytes'), (0x551F9C, 4, 'bytes')]
def mcast(r, u):
    mcast_state(r, u)
    return [r.choice([ADRS, ADRS, 0])]
def listen(r, u):
    mcast_state(r, u)
    u.mem_write(0x5518E0, I(r.choice([ADRS, 0])))
    set_args(u, r.choice([['listen'], ['listen', 'x']]))
    return []
def commentator(r, u):
    u.mem_write(0x785148, r.choice([b'\\name\\bob\0', b'\\*hltv\\3\\name\\x\0', b'\\*hltv\\1\0', b'\\*hltv\\\0']) + bytes(30))
    u.mem_write(ADRS, r.choice([b'0\0', b'1\0', b'2\0', b'x\0']))
    u.mem_write(0x5518E0, I(ADRS))
    set_args(u, r.choice([['commentator'], ['commentator', 'x']]))
    patch_printf(u)
    return []
CASES += [
    dict(orig=0x027AE0, new='CL_ConnectMulticast', args=mcast, orig_regs={'esi': 0}, out=MOUT, n=200),
    dict(orig=0x027BF0, new='CL_Listen_f', args=listen, out=MOUT + [(0x7847CC, 4, 'bytes')], n=100),
    dict(orig=0x027C30, new='CL_Commentator_f', args=commentator, out=PRINTOUT + [(0x785148, 256, 'bytes')], n=100),
]
from w4util import sym
OWN = [(0x0277F0, 'CL_ParseRconChallenge', 0, ''), (0x027950, 'CL_ParseCvarQuery', 0, ''), (0x0272D0, 'CL_ParseConnectionAccepted', 0, ''),
       (0x0290D0, 'CL_Disconnect_f', 0, ''), (0x026AB0, 'CL_ParseMOTD', 0, ''), (0x026BF0, 'CL_ParseServerList', 0, ''),
       (0x026EB0, 'CL_ParseUserList', 0, ''), (0x0275C0, 'CL_ClientDllConnectionless', 1, '')]
def connless(r, u):
    toks = r.choice([['challenge', 'rcon', '5'], ['GET', 'x'], ['B', '1', '2', '3'], ['G', '7', r.choice(['-1', '2', '3']), '224.0.0.1'], ['G', '1'],
                     ['A', '9', r.choice(['-1', '1', '2']), 'x'], ['A', '9', '1', 'x', 'y'], ['A', '9', '1'], ['A'], ['3'], ['5x'], ['7'],
                     ['l', 'hi'], ['8BADPASSWORD', 'go', 'away'], ['8hello'], ['Lsome.host:27015'], ['9rejected'], ['i'], ['j'], ['D'], ['E'], ['f'],
                     ['h'], ['y'], ['N'], ['requests'], ['zzz', 'a'], ['Q']])
    line = ' '.join(toks).encode()
    set_msg(u, I(-1) + line + r.choice([b'\0', b'\n', b'\0more\0\0']), bitreading=False)
    set_args(u, toks)
    u.mem_write(0x7812E0, I(r.choice([2, 2, 3, 1])))
    u.mem_write(0x551FCC, I(r.randrange(2)))
    u.mem_write(0x0C005FF8, I(r.randrange(2)))
    ret_imm(u, 0x03F160, r.randrange(2))
    patch_printf(u); clear_log(u); stub(u, 0x06CC70, 'w15_sendpacket')
    from w5util import jmp
    jmp(u, 0x03B970, sym('w5_cbuf_log')); stub(u, 0x03DF70, 'w15_explain')
    for a, n, regs in [(0x03C620, 0, 'eax'), (0x028F20, 0, ''), (0x0B6ED0, 0, 'ebx'), (0x03FF60, 0, ''), (0x0B7220, 0, 'esi'),
                       (0x0B6D00, 0, 'eax'), (0x068D60, 0, ''), (0x0B2890, 0, ''), (0x029310, 0, ''), (0x027AE0, 0, 'esi')]:
        patch_reglog(u, a, n, regs, r.randrange(2))
    patch_reglog(u, sym('CL_ConnectMulticast'), 1, '')
    for a, name, n, regs in OWN:
        patch_reglog(u, a, n, regs); patch_reglog(u, sym(name), n, regs)
    return []
CASES += [
    dict(orig=0x027CE0, new='CL_ConnectionlessPacket', args=connless, out=PRINTOUT + LOGOUT + [(0x748404, 8, 'bytes'), (0x748524, 4, 'bytes'), (0x7847CC, 8, 'bytes'), (0x785B9C, 4, 'bytes')], n=600),
]
def disconnect_f(r, u):
    u.mem_write(0x5EF7C0, I(r.randrange(2)))
    patch_printf(u); patch_reglog(u, 0x028F20, 0); patch_reglog(u, 0x05C9D0, 1)
    return []
CASES += [dict(orig=0x0290D0, new='CL_Disconnect_f', args=disconnect_f, out=PRINTOUT, n=20)]
RES = SCRATCH + 0x6000
def precache(r, u):
    n = r.randrange(0, 8)
    names = [b'sound/a.wav', b'models/player.mdl', b'MAPS/de_dust.bsp', b'*3', b'models/x.mdl', b'decal1', b'events/ak47.sc']
    nodes = [RES + 0x100 * i for i in range(n)]
    for i, a in enumerate(nodes):
        nm = r.choice(names)
        nxt = nodes[i + 1] if i + 1 < n else (0x749D44 if r.random() < 0.8 else 0)
        u.mem_write(a, nm + bytes(64 - len(nm)) + I(r.choice([0, 1, 2, 3, 4, 5, 6, -1]), r.randrange(16), 0) + bytes([r.choice([0, 1, 2, 4, 0x10, 3, 5])]) + bytes(0x33) + I(nxt, 0))
    u.mem_write(0x749D44 + 0x80, I(nodes[0] if n else r.choice([0, 0x749D44])))
    u.mem_write(0x772A28, I(r.choice([0, 5, 20, 512, 600])))
    u.mem_write(0x371CA0, struct.pack('<f', r.choice([0.0, 1.0])))
    u.mem_write(0x37A5B8, I(r.randrange(-3, 3)))
    u.mem_write(0x0AC240, b'\xd9\xe8\xc3')
    ret = r.choice([0, 0x1234])
    patch_printf(u); clear_log(u); stub(u, 0x03DF70, 'w15_explain')
    for a, k, regs in [(0x100EE0, 0, 'ecx'), (0x048E40, 1, 'eax'), (0x048F30, 2, 'eax'), (0x0430C0, 0, 'eax,ecx'), (0x0C91D0, 0, 'eax'), (0x028F20, 0, '')]:
        patch_reglog(u, a, k, regs, ret)
    return []
CASES += [dict(orig=0x0282E0, new='CL_PrecacheResources', args=precache, ret='eax', n=400,
    out=PRINTOUT + LOGOUT + [(RES, 0x800, 'bytes'), (0x772A2C, 64, 'bytes'), (0x772A28, 4, 'bytes'), (0x772228, 64, 'bytes'), (0x785BA8, 4, 'bytes'),
         (0x526AE8, 64, 'bytes'), (0x37A5B8, 4, 'bytes')] + [(0x771228 + 16 * i + 4, 4, 'bytes') for i in range(16)])]
def movetoonhand(r, u):
    patch_printf(u); patch_reglog(u, 0x02D500, 0, 'esi'); patch_reglog(u, 0x02D490, 0, 'eax,ecx')
    return [r.choice([0, RES])]
def addcustom(r, u):
    pn = r.randrange(32); md5s = [bytes(r.randrange(256) for _ in range(16)) for _ in range(3)]
    mine = r.choice(md5s)
    u.mem_write(RES, bytes(0x4D) + mine + bytes([pn]) + bytes(0x30))
    n = r.randrange(4); nodes = [RES + 0x200 + 0x100 * i for i in range(n)]
    for i, a in enumerate(nodes):
        m = r.choice(md5s); m = m[:15] + bytes([m[15] ^ r.choice([0, 0, 1])]) if r.random() < 0.3 else m
        m = bytes([m[0] ^ r.choice([0, 0, 0x80])]) + m[1:]
        u.mem_write(a, bytes(0x51) + m + bytes(0x3F) + I(nodes[i + 1] if i + 1 < n else 0))
    u.mem_write(0x779384 + 0x24C * pn + 0xA0, I(nodes[0] if n else 0))
    patch_printf(u); patch_reglog(u, 0x03D620, 6, '', r.randrange(2))
    return [RES]
CASES += [dict(orig=0x028550, new='CL_MoveToOnHandList', args=movetoonhand, orig_regs={'eax': 0}, out=PRINTOUT, n=20),
          dict(orig=0x028570, new='CL_AddCustomization', args=addcustom, orig_regs={'esi': 0}, out=PRINTOUT, n=300)]
def evclear(r, u):
    n = r.randrange(0, 6)
    for i in range(1, 8):
        u.mem_write(0x771228 + 16 * i, I(i, SCRATCH + 0x100 * i, 7, 0x32BBFC if i <= n else 0))
    patch_printf(u); patch_reglog(u, 0x22C609, 1)
    return []
def lists(r, u):
    for head, base in ((0x749DCC, RES), (0x749D44, RES + 0x800)):
        n = r.randrange(0, 4); nodes = [base + 0x100 * i for i in range(n)]
        for i, a in enumerate(nodes): u.mem_write(a + 0x80, I(nodes[i + 1] if i + 1 < n else r.choice([head, head, 0]), 0))
        u.mem_write(head + 0x80, I(nodes[0] if n else r.choice([head, 0]), 0))
    u.mem_write(0x371CF0, I(r.choice([0, 4, 16, 64])))
    for i in range(64): u.mem_write(0x74A2A0 + 0x1B60 * i + 0x1B20, I(r.randrange(10)) + bytes(32) + I(r.choice([0, SCRATCH + 0x50 * i])))
    evclear(r, u)
    patch_reglog(u, 0x02D500, 0, 'esi'); patch_reglog(u, 0x03D500, 2)
CLOUT = [(0x749D40, 0x37088, 'bytes'), (0x0C010000, 0x1000, 'bytes'), (0x0C010FFC, 4, 'bytes')]
def clearclient(r, u):
    lists(r, u); return []
def clearstate(r, u):
    lists(r, u)
    u.mem_write(0x5EF7C0, I(r.randrange(2))); u.mem_write(0x785BA0, I(r.choice([0, SCRATCH + 0x7000]), 5))
    u.mem_write(0x781344, I(0, 0xFF, 0, 0, 77))
    patch_reglog(u, 0x05CC60, 0); patch_reglog(u, 0x03A8A0, 0)
    return []
CASES += [dict(orig=0x028D00, new='CL_ClearEventPrecache', args=evclear, out=PRINTOUT + [(0x771228, 0x100, 'bytes')], n=30),
          dict(orig=0x028D50, new='CL_ClearClientState', args=clearclient, out=CLOUT, n=100),
          dict(orig=0x028E60, new='CL_ClearState', args=clearstate, out=CLOUT + [(0x781344, 20, 'bytes'), (0x787EE0, 0x2800, 'bytes'), (0x778A6C, 4, 'bytes'), (0x780DE0, 0x500, 'bytes'), (0x7874E0, 0xA00, 'bytes'), (0x7863E0, 0x1100, 'bytes'), (0x785BA0, 8, 'bytes')], n=100)]
def disconnect(r, u):
    u.mem_write(0x785458, I(r.choice([0, 0, 1]))); u.mem_write(0x7812E0, I(r.choice([0, 1, 2, 3, 4, 5, 6])))
    u.mem_write(0x785454, I(r.randrange(2))); u.mem_write(0x785788, I(r.randrange(2)))
    u.mem_write(0x7812EC, I(r.choice([0, 3]))); u.mem_write(0x5EF7C0, I(r.randrange(2)))
    u.mem_write(0x551890, I(r.choice([0, SCRATCH + 0x7000]))); u.mem_write(0x551EF0, I(5, r.choice([0, SCRATCH + 0x7100])))
    u.mem_write(0x438C28, I(sym('w15_test_fs')))
    patch_printf(u); clear_log(u); stub(u, 0x0698D0, 'w15_transmit')
    for a, n, regs in [(0x106380, 0, 'ebx'), (0x020C70, 0, ''), (0x020E30, 0, ''), (0x05C9D0, 1, ''), (0x028E60, 0, ''), (sym('CL_ClearState'), 0, ''),
                       (0x069630, 0, 'esi'), (0x22C609, 1, ''), (0x0B6ED0, 0, 'ebx'), (0x0E9320, 0, '')]:
        patch_reglog(u, a, n, regs)
    return []
CASES += [dict(orig=0x028F20, new='w15c_CL_Disconnect', args=disconnect, n=300,
    out=PRINTOUT + LOGOUT + [(0x7847C0, 16, 'bytes'), (0x7812E0, 4, 'bytes'), (0x785454, 12, 'bytes'), (0x784800, 4, 'bytes'), (0x551890, 4, 'bytes'), (0x551EF0, 8, 'bytes'), (0x3776DC, 4, 'bytes'), (0x377D00, 4, 'bytes')])]
def clearframes(r, u):
    u.mem_write(0x371CF0, I(r.choice([0, 4, 16, 64])))
    for i in range(64): u.mem_write(0x74A2A0 + 0x1B60 * i + 0x1B20, I(r.randrange(10)) + bytes(32) + I(r.choice([0, SCRATCH + 0x50 * i])) + b'\x77' * 16)
    u.mem_write(0x74A2A0 + 0x1B60 * 3 + 0x100, b'\x55' * 64)
    patch_printf(u); patch_reglog(u, 0x22C609, 1)
    return []
def retry(r, u):
    u.mem_write(0x784804, r.choice([b'\0', b'10.0.0.1:27015\0', b'239.1.1.1\0']))
    u.mem_write(0x785788, I(r.randrange(2)))
    patch_printf(u); jmp(u, 0x03B970, sym('w5_cbuf_log'))
    return []
from w4util import jmp
CASES += [dict(orig=0x0290F0, new='CL_ClearFrames', args=clearframes, out=PRINTOUT + [(0x74A2A0, 0x1B60 * 64, 'bytes')], n=50),
          dict(orig=0x029170, new='CL_Retry_f', args=retry, out=PRINTOUT, n=30)]
def signon(r, u):
    u.mem_write(0x784800, I(r.choice([0, 1, 2, 2, 3])))
    u.mem_write(0x778A34, r.choice([b'maps/de_dust.bsp\0', b'maps/x.bsp\0', b'maps/a.bs\0', b'maps/cs_italy.bspx\0']))   # (a name sscanf does not match leaves the buffer uninitialized)
    u.mem_write(0x6CE240, I(1)); u.mem_write(0x6CE278, I(2)); u.mem_write(0x6CE288, I(3))
    u.mem_write(0x781344, I(0, 0, SCRATCH + 0x6000, 64, r.randrange(50)))
    u.mem_write(0x438C28, I(sym('w15_test_fs2'), sym('w15_test_fs2')))
    ret_imm(u, 0x03F160, r.randrange(2))
    clear_log(u); stub(u, 0x0BEE90, 'w15_strlog')
    return []
CASES += [dict(orig=0x029F20, new='CL_SignonReply', args=signon, out=LOGOUT + [(0x6CE240, 0x50, 'bytes'), (0x781344, 20, 'bytes'), (SCRATCH + 0x6000, 64, 'bytes')], n=100)]
# Patches of code (jumps to stubs) outlive difftest's reset (it restores only 0x36C000.. and SCRATCH): restore the original
# code and the test image's text before each case, number patch_reglog's trampolines per case (after 128 they would
# run into the transcript at 0x0C010000) and flush unicorn's translated blocks (stale after code is rewritten).
import w5util, os
from w4util import sym as _sym
_snap = {}
def _fresh(f):
    def g(r, u):
        if id(u) not in _snap:
            _snap[id(u)] = (bytes(u.mem_read(0x10000, 0x36C000 - 0x10000)), bytes(u.mem_read(0x10000000, __import__("w3lib").sym("_end") - 0x10000000)))  # the whole C image (code, rodata, data): it outgrew 2 MB
        a, b = _snap[id(u)]
        u.mem_write(0x10000, a); u.mem_write(0x10000000, b)
        w5util._tramp.clear()
        res = f(r, u)
        u.ctl_flush_tb()                  # unicorn would keep running its translation of the code patched before
        return res
    return g
for _c in CASES: _c['args'] = _fresh(_c['args'])
