"""helpers of the server tests (engine, round 3): clients, sv/svs state, buffers, variadic stubs, malloc"""
from c2lib import *
import c2lib as _c2
_c2.fsize(0); _c2._fsize.update({0x094530: 0x208, 0x094740: 0x291, 0x0949E0: 0x240, 0x094C20: 0x126, 0x095740: 0x11B, 0x095860: 0xCE, 0x095930: 0x130, 0x095A60: 0xAF, 0x098B20: 0x61})
SV, SVS, HOSTCL, REALTIME = 0x5EF7C0, 0x636CE0, 0x6CDFEC, 0x6CE040
CL = 0x5010
# client_t offsets
C = dict(active=0, spawned=4, fully_connected=8, connected=0xC, uploading=0x10, hasusrmsgs=0x14, has_force_unmodified=0x18, netchan=0x20, chokecount=0x2540, delta_sequence=0x2544,
    fakeclient=0x2548, proxy=0x254C, lastcmd=0x2550, connecttime=0x2588, cmdtime=0x2590, ignorecmdtime=0x2598, latency=0x25A0, packet_loss=0x25A4, localtime=0x25A8, nextping=0x25B0,
    datagram=0x25C0, connection_started=0x3578, next_messagetime=0x3580, next_messageinterval=0x3588, send_message=0x3590, skip_message=0x3594, frames=0x3598, events=0x359C, edict=0x4B9C,
    pViewEntity=0x4BA0, userid=0x4BA4, network_userid=0x4BA8, userinfo=0x4BC8, sendinfo=0x4CC8, sendinfo_time=0x4CCC, hashedcdkey=0x4CD0, name=0x4D10, topcolor=0x4D30, bottomcolor=0x4D34,
    entityId=0x4D38, resourcesonhand=0x4D3C, resourcesneeded=0x4DC4, customdata=0x4E54, crcValue=0x4EF8, lw=0x4EFC, lc=0x4F00, physinfo=0x4F04)
NC = dict(sock=0, remote_address=4, last_received=0x1C, rate=0x28, cleartime=0x30, incoming_acknowledged=0x3C, outgoing_sequence=0x48, message=0x5C, message_buf=0x70, fragbufs=0x1FBC, incomingready=0x1FDC,
    incomingfilename=0x1FE4, tempbuffer=0x20E8, tempbuffersize=0x20EC)
def B(e, p=0.5): return int(e.r.random() < p)
def D(e, a, *v): e.w(a, struct.pack('<%dd' % len(v), *v))
def S(e, a, s, n=None): s = s.encode('latin1') if isinstance(s, str) else s; e.w(a, s + b'\0' * ((n - len(s)) if n else 1))
def cvarf(e, addr, v): e.f(addr + 12, v)
def variadic(e, name, ret=0, fn=None):
    """a stub that also logs the arguments its format string asks for"""
    a = SIGS[name][3]; fixed = sum(1 for l, t in a if l == 's') if e.side == 'orig' else len(a)
    def f(e, raw):
        sp = e.u.reg_read(UC_X86_REG_ESP); rec = e.log[-1][1]; j = 0
        for m in re.finditer(rb'%[-+0 #.]*(?:\d+|\*)?(?:\.(?:\d+|\*))?([a-zA-Z%])', e.cs(raw[-1])):
            c = m.group(1)
            if c == b'%': continue
            p = sp + 4 * fixed + 4 + 4 * j
            for _ in range(m.group(0).count(b'*')): rec.append(('i', e.ru(p))); p += 4; j += 1
            if c in b'fgeE': rec.append(('d', struct.unpack('<d', e.rd(p, 8))[0])); j += 2
            else:
                x = e.ru(p); j += 1
                rec.append((('s', e.cs(x)) if x else ('s', None)) if c == b's' else ('i', x))
        if fn: fn(e, raw)
    e.stub(name, ret, f)
def prints(e, *names):
    for n in ('Con_Printf', 'Log_Printf', 'SV_BroadcastPrintf', 'SV_BroadcastCommand', 'SV_DropClient', 'Netchan_OutOfBandPrint') + names:
        if n not in getattr(e, 'novar', ()): variadic(e, n)
def syserror(e): 
    e.stub('Sys_Error')
def heap(e, fail=0.0):
    e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: 0 if fail and e.rs.random() < fail else e.alloc(a[0] + 4)); e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')])
def clients(e, n=None, limit=None, frames=False, use=0.7, names=True):
    """svs.clients with random states; returns the address of the array"""
    n = e.r.choice([1, 2, 3, 5]) if n is None else n; a = e.alloc(CL * max(n, limit or 0) + 16, 16)
    e.wu(SVS + 4, a, n, limit or n); e.cl = [a + CL * i for i in range(n)]
    for i, c in enumerate(e.cl):
        k = e.r.choice([0, 1, 2, 3, 4, 5, 6, 7]) if e.r.random() < use else 0
        e.wu(c, k & 1, k >> 1 & 1, B(e), k >> 2 & 1)
        e.wu(c + C['fakeclient'], B(e, 0.2), B(e, 0.25)); e.wu(c + C['userid'], 10 + i)
        if names: S(e, c + C['name'], e.r.choice(['', 'Bob', 'alice', '(1)Eve', 'Player %d' % i]))
        sizebuf(e, c + C['netchan'] + NC['message'], 3990, c + C['netchan'] + NC['message_buf'], e.r.choice([0, 0, 5, 17])); sizebuf(e, c + C['datagram'], 4000, c + C['datagram'] + 0x14, e.r.choice([0, 0, 9]))
        if frames:
            k = e.ru(0x379970) or 8; e.wu(c + C['frames'], e.alloc(0x828 * k))
    e.wu(HOSTCL, e.r.choice(e.cl)); return a
def edicts(e, n, maxn=None):
    """sv.edicts; the clients' edicts are 1..n"""
    m = maxn or n; a = e.alloc(0x318 * max(m, n)); e.wu(SV + 0x3BC58, n, m, a); e.wu(SV + 0x3BC64, e.alloc(0xFB * max(m, n))); e.ed = [a + 0x318 * i for i in range(n)]
    for i, c in enumerate(getattr(e, 'cl', [])):
        if i + 1 < n: e.wu(c + C['edict'], e.ed[i + 1], e.ed[i + 1])
    return a
def sizebuf(e, a, size, data=None, cur=0, flags=1):
    e.wu(a, e.late('sbname', 'test buffer'), flags, data if data is not None else e.alloc(size + 8), size, cur); return a
def newbuf(e, size=2000, cur=None): return sizebuf(e, e.alloc(20), size, cur=e.r.choice([0, 0, 1, 2, 3, 7, 30]) if cur is None else cur)
def netadr(e, a=None, types=(1, 3, 3, 3)):
    """netadr_t; few different addresses, so that equal ones occur"""
    a = a or e.alloc(0x14); t = e.r.choice(types); e.wu(a, t); e.b(a + 4, 10, 0, 0, e.r.choice([1, 2, 3])); e.w(a + 8, b'\0' * 10); e.h(a + 0x12, e.r.choice([0x8769, 0x8769, 0x1234])); return a
def args(e, *a):
    """Cmd_Argc / Cmd_Argv"""
    e.wu(0x4253E8, len(a))
    for i, s in enumerate(a): e.wu(0x4251A8 + 4 * i, e.cstr(s))
