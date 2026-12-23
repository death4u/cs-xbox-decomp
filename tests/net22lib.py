"""helpers of the network session tests: GameSession objects, messages, XNet stubs"""
from ui21lib import *
from meshlib_c24 import mal, junk
SES = 0x554208
O = dict(state=0xC, joinState=0x14, found=0x18, hosts=0x28, players=0x38, browse=0x48, connect=0x68, addrTimer=0x88, voiceTimer=0xA8, cable=0xC8, cableNeeded=0xCC, netStarted=0xD0,
    isHost=0xD4, keyReg=0xD8, haveAddr=0xDC, joinId=0xE0, sessionId=0xE8, key=0xF0, addr=0x100, hostAddr=0x124, joinAddr=0x128, addrText=0x12C, dedicated=0x13C, voting=0x13D, ranked=0x13E,
    joining=0x13F, bcast=0x140, direct=0x144, stream=0x148, joinSock=0x14C, receiver=0x150, conns=0x6A8, reserved=0x6B8, title=0x6C8, hostName=0x6E0, nonce=0x6F0, hostNonce=0x6F8,
    masked=0x700, voiceMsg=0x708, engine=0xC5C, talker=0xC60, chatMode=0xC64, secure=0xC6C, connectTo=0xC70, hasRes=0xC71, acceptOnly=0xC72, team=0xC78, local=0xC7C, interTime=0xC80,
    playerId=0xC88, dead=0xC8C, speakers=0xC90, mask=0xC94, volume=0xC98, live=0xCA0, openAll=0xCA1, output=0xCA4, muteTask=0xCA8, muteGet=0xCAC, recvCount=0xCB0, recv=0xCB4,
    muteCount=0x1C54, mutes=0x1C58, xuid=0x2BF8, pubOpen=0x2C04, pubFilled=0x2C05, privOpen=0x2C06, privFilled=0x2C07, headset=0x2C08, online=0x2C09, waitAddr=0x2C0A)
BYTES = {'dedicated', 'voting', 'ranked', 'joining', 'chatMode', 'connectTo', 'hasRes', 'acceptOnly', 'live', 'openAll', 'pubOpen', 'pubFilled', 'privOpen', 'privFilled', 'headset', 'online', 'waitAddr'}
def B(e, p=0.5): return int(e.r.random() < p)
def st(e, s, **kw):
    for k, v in kw.items():
        if k in BYTES: e.b(s + O[k], v)
        elif isinstance(v, (list, tuple)): e.wu(s + O[k], *v)
        else: e.wu(s + O[k], v)
def vec(e, at, size, n, cap=None, null=True):
    """a std::vector of n zeroed elements; returns their addresses"""
    cap = n + e.r.choice([0, 1, 2]) if cap is None else cap
    if cap == 0 and null: e.wu(at, 0, 0, 0, 0); return []
    b = e.alloc(size * max(cap, 1)); e.wu(at, 0, b, b + size * n, b + size * cap); return [b + size * i for i in range(n)]
XU = [(0x11, 0), (0x11, 1), (0x22, 0), (0x33, 5)]
def player(e, p, i, **kw):
    e.w(p, ('Player%d' % i).encode() + b'\0'); e.wu(p + 0x10, *[e.r.randrange(2) + i for _ in range(9)]); x = e.r.choice(XU); e.wu(p + 0x34, x[0], x[1], e.r.choice([0, 0, 0, 1, 0x10000]))
    e.wu(p + 0x40, 10 + i, 100 + e.r.randrange(5)); e.b(p + 0x48, e.r.randrange(256), e.r.choice([0, 1, 0x10, 0x11]), 0, 0); e.wu(p + 0x4C, 0x0A000001 + i); e.b(p + 0x58, B(e), B(e, .3), B(e, .3), B(e, .7), B(e))
def session(e, at=None, players=None, conns=None, reserved=None, hosts=None, found=None, live=None):
    """a GameSession; at = the global one by default"""
    s = SES if at is None else at; r = e.r; e.wu(s, 0x340654)
    st(e, s, state=r.randrange(12), isHost=B(e), bcast=0x51, direct=0x52, stream=r.choice([0x53, 0x53, 0x53, -1]), joinSock=r.choice([0x54, 0x54, -1]), live=B(e) if live is None else live, secure=B(e),
        joining=B(e, .3), hostAddr=0x0A000001, joinAddr=0x0A000002, nonce=[0x1234, 0x5678], hostNonce=[0x99, 0x98], sessionId=[0x31, 0x32], joinId=[0x41, 0x42], key=[1, 2, 3, 4], addr=list(range(50, 59)),
        engine=r.choice([0x7700, 0x7700, 0x7700, 0]), team=r.randrange(5), playerId=r.randrange(10, 14), dead=B(e), online=B(e), hasRes=B(e), pubOpen=r.randrange(3), privOpen=r.randrange(3), pubFilled=2, privFilled=3, xuid=[0x77, 0x78, r.choice([0, 0, 1, 0x10000])], output=r.randrange(3), speakers=B(e), volume=r.randrange(4))
    e.h(s + O['title'], *[ord(c) for c in 'Aztec'], 0); e.w(s + O['hostName'], b'HostName\0')
    ps = vec(e, s + 0x38, 0x60, r.randrange(5) if players is None else players); [player(e, p, i) for i, p in enumerate(ps)]
    cs = vec(e, s + 0x6A8, 0x57C, r.randrange(4) if conns is None else conns)
    for i, c in enumerate(cs): e.wu(c, 0x60 + i); e.h(c + 4, 2, 0x4F04); e.wu(c + 8, 0x0A000001 + i); e.wu(c + 0x14, B(e, .7)); e.b(c + 0x1E, 0); e.wu(c + 0x570, 0)
    for i, a in enumerate(vec(e, s + 0x6B8, 0x10, r.randrange(3) if reserved is None else reserved)): e.wu(a, 0x1234 + i, 0x5678, 1000 * i); e.b(a + 12, B(e))
    for v, n in ((0x18, found), (0x28, hosts)):
        for i, a in enumerate(vec(e, s + v, 0x7C, r.randrange(3) if n is None else n)): hostinfo(e, a, i)
    return s
def hostinfo(e, a, i=0):
    r = e.r; e.wu(a, 0x100 + i, 0x55, 0x200 + i, 7, 1, 2, 3, 4, *[r.randrange(9) for _ in range(9)]); e.h(a + 0x44, *[ord(c) for c in 'Dust 2'], 0); e.w(a + 0x5C, ('Box%d' % i).encode() + b'\0')
    e.b(a + 0x6C, *[r.randrange(17), 16, r.randrange(4), B(e), B(e), B(e), r.randrange(256)]); e.wu(a + 0x74, 90); e.b(a + 0x78, 1, 0)
SIZES = {0: 12, 1: 0x81, 2: 0x29, 3: 0x551, 4: 1, 5: 0x4E, 6: 9, 7: 1, 8: 9, 9: 10, 10: 3, 11: 2, 12: 1, 13: 1, 14: 2, 15: 0, 16: 0, 17: 0}
def content(e, m, undefined=()):
    """the bytes of a message; undefined: ranges of the payload that the original leaves unset"""
    t = e.rd(m, 3); n = SIZES.get(t[2], 0) + (10 * e.rd(m + 3, 1)[0] if t[2] == 7 else 0); d = bytearray(e.rd(m + 3, n)) if n else b''
    if t[2] == 15: d = e.cs(m + 3)
    for u in undefined:
        if len(u) == 3: d[u[0]] &= u[2]                    # (offset, 1, mask)
        else: d[u[0]:u[0] + u[1]] = b'?' * len(d[u[0]:u[0] + u[1]])
    return t.hex() + ':' + bytes(d).hex()
def sent(e, undefined=(), ret=0, by_type=None):
    """GameSession_Send as a stub that logs what is sent"""
    def f(e, a):
        t = e.rd(a[1] + 2, 1)[0]; e.log.append(('message', [('s', content(e, a[1], (by_type or {}).get(t, undefined)))]))
        e.log.append(('to', [('s', e.rd(a[0], 16).hex() if a[0] else '-')]))
    e.stub('GameSession_Send', ret, f)
def wire(e, undefined=(), ret=None):
    """the socket functions, logging what is sent"""
    n = ret if ret is not None else (lambda a: a[2])
    def f(e, a):
        e.log.append(('bytes', [('s', content(e, a[1], undefined)), ('i', a[2])]))
        if len(a) == 6: e.log.append(('address', [('s', e.rd(a[4], 16).hex())]))
    e.stub('send_xb', n, f); e.stub('sendto_xb', n, f); e.stub('htons_xb', lambda a: ((a[0] & 0xFF) << 8) | (a[0] >> 8 & 0xFF))
def clock(e, start=100000, step=0):
    t = [start]
    def tick(a): t[0] += step; return t[0]
    e.stub('GetTickCount', tick); e.stub('QueryPerformanceCounter', 1, lambda e, a: e.wu(a[0], 5000, 3)); return t
def names(e, live=True, user=True):
    n = e.cstr('Gamertag'); k = e.r.random()
    if user: e.stub('Live_FindSignedInUser', n if k < 0.85 else 0)
    e.stub('lstrcpyn_xb', fn=lambda e, a: put(e, a[0], (e.cs(a[1]) + b'\0'))); e.stub('WideCharToMultiByte_xb', 8, lambda e, a: put(e, a[4], b'Profile\0' + b'\0' * 8)); e.stub('lstrcpynW_xb', fn=lambda e, a: put(e, a[0], (e.rd(a[1], 22) + b'\0\0')[:2 * a[2]]))
    e.w(0x56191C, b''.join(b'Gamertag%d' % i + bytes(7) + bytes(24) for i in range(4)))
    for i in range(4): e.wu(0x561938 + 40 * i, B(e, .8) if live else 0, 0, B(e, .3))
def put(e, a, b): e.u.mem_write(a, bytes(b)) if a < 0x0C000000 or a >= 0x0CE00000 else e.w(a, b)
def cvarf(e, a, v): e.f(a + 12, float(v))
def match(e): e.wu(0x559008, B(e)); e.wu(0x561A98, B(e)); [e.wu(0x556E58 + 16 * i, e.r.choice([0, 0, 1, 1, 2]), e.r.choice([0, 0, 0, 1])) for i in range(17)]
def escape(e, name, calls, ret=0, nstk=0):
    """a loop without an end: the calls-th call of the stub `name` returns straight out of the tested function"""
    n = [calls]; sp0 = 0x0E000000 - 0x1000 - 4 * nstk - 4
    def f(e, a):
        n[0] -= 1
        if n[0] == 0:
            at = struct.unpack('<I', e.u.mem_read(e.u.reg_read(UC_X86_REG_ESP), 4))[0]
            def out(u): u.reg_write(UC_X86_REG_ESP, sp0 + 4); u.reg_write(UC_X86_REG_EIP, 0x0F000000)
            e.mc.hook(at, out)
    e.stub(name, ret, f)
def rows(e, t, n, cells=3):
    """a UITable with n rows; the labels are WStrings"""
    cap = n + e.r.randrange(2); a = e.alloc(0x20 * (cap + 1)); e.wu(t + 0x5C, 0, a if cap else 0, a + 0x20 * n if cap else 0, a + 0x20 * cap if cap else 0); out = []
    for i in range(n):
        c = e.alloc(0x78 * cells); r = a + 0x20 * i; e.wu(r, 0, e.r.randrange(8), 0, c, c + 0x78 * cells, c + 0x78 * cells); out.append(r)
        for k in range(cells): e.wu(c + 0x78 * k + 8, 0, *(3 * [wstr(e, 'Zelle%d_%d' % (i, k))])); e.wu(c + 0x78 * k + 0x10, e.ru(c + 0x78 * k + 0xC) + 28)
    return out
def wstr(e, s, a=None, big=None):
    a = a or e.alloc(28); big = len(s) > 7 if big is None else big; h = [ord(c) for c in s] + [0]
    if big: b = e.alloc(2 * len(s) + 10); e.h(b, *h); e.wu(a, 0, b, 0, 0, 0, len(s), len(s) + 4)
    else: e.h(a + 4, *h); e.wu(a + 20, len(s), 7)
    return a
def wread(e, a): p = e.ru(a + 4) if e.ru(a + 24) > 7 else a + 4; return e.rd(p, 2 * e.ru(a + 20)).hex()
def cells(e):
    """the functions that fill rows, logging the texts"""
    f = lambda e, a: e.log.append(('cell', [('s', wread(e, a[2]))]))
    e.stub('UIRow_AddCell', 0, f); e.stub('UIRow_AddCellNoGlow', 0, f); e.stub('UIRowVector_PushBack'); e.stub('UICellVector_Destroy'); e.stub('UITable_Clear')
def table(e, n=0):
    d = e.alloc(0x398); t = e.alloc(0x158); e.wu(d + 0x380, t); e.stub('UI_FindDialog', d); return t, rows(e, t, n)
def unstub(e, name):
    a = SIGS[name][0]; e.mc.act.pop(a, None); s = e.mc.sym.get(name); e.mc.act.pop(s, None)
