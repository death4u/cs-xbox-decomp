"""the download of the security module: list of servers, packets, states"""
from eng23lib import *
S, MSG, HEAD = 0x4E50B0, 0x6BA580, 0x552008
def adr(e, a=None, p=None): t = e.r.choice([3, 3, 3, 3, 1, 2]) if p is None else p; return struct.pack('<I4s10sH', t, bytes([10, e.r.randrange(2), e.r.randrange(2), e.r.randrange(2)]), b'\0' * 10, e.r.choice([27012, 1]))
def masters(e, n=None, same=None):
    n = e.r.choice([0, 1, 2, 3, 5]) if n is None else n; p = HEAD
    for i in range(n): a = e.alloc(0x18); e.w(a, adr(e)); e.wu(p, a); p = a + 0x14
    e.wu(p, 0)
def heads(e): return e.ru(HEAD)
def _next(e): masters(e); return []
def _addm(e):
    masters(e); m = e.alloc(0x18); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], m); e.stub('Sys_Error'); a = e.alloc(0x14); h = heads(e)
    e.w(a, e.rd(e.r.choice([h, e.ru(h + 0x14) or h]), 20) if h and flip(e, .5) else adr(e)); return [a]
FILES = [b'Secure\n{\n 1.2.3.4 : 27010\n 5.6.7.8:0\n}\n', b'Auth { 9.9.9.9 : 5 } secure { a : 27012 b : 1 a : 27012 }', b'Secure { bad : 1 good : 2 } Secure { good2 : 3 }', b'', b'Secure', b'Secure x', b'Secure {', b'Secure { a', b'Secure { a :', b'Secure { a x 5 } Secure { b : 7 }', b'Secure { a : 5']
def args(e, *opts):
    L = ['cs'] + [x for o in opts if flip(e) for x in ([o, 'param%d' % len(o)] if flip(e, .8) else [o])]; e.r.random(); a = e.alloc(4 * len(L) + 4); e.wu(a, *[e.cstr(x) for x in L]); e.wu(0x748528, len(L)); e.wu(0x7482E4, a)
def resolve(e, ok=None):
    def f(e, a): s = e.cs(a[0]); e.u.mem_write(a[1], struct.pack('<I4s10sH', 3, bytes([1, len(s), s[0], 1]), b'\0' * 10, 5))
    e.stub('NET_StringToAdr', lambda a: int(b'bad' not in e.cs(a[0]) and (b'grid' not in e.cs(a[0]) or ok)), f)
def _load(e):
    libc(e); args(e, '-steam', '-comm'); masters(e, e.r.choice([0, 0, 0, 0, 1])); s = e.r.choice(FILES); fl = flip(e, .85); resolve(e, flip(e))
    filesystem(e, Open=(0x55 if fl else 0, None), Size=(len(s), None), Read=(len(s), lambda e, a: e.u.mem_write(a[1], s))); e.stub_addr(0xAC190, 'print', 'v', 'c', [('s', 's')]); return []
def _pick(e): masters(e, e.r.choice([0, 0, 1, 2, 3, 5])); e.stub('Secure_LoadMasters', fn=lambda e, a: masters(e, e.rs.choice([0, 1])) if 0 else None); e.stub('RandomLong', e.r.choice([0, 1, 7])); return []
def clock(e, s, dt=(0, 1.99, 2, 2.01, 3.99, 4, 4.01, 50)): t = e.r.uniform(1, 500); e.stub('Sys_FloatTime', t); e.w(s, struct.pack('<d', c2lib.i2f(c2lib.f2i(t)) - e.r.choice(dt)))
def rbytes(e, a, n): e.w(a, bytes(e.r.randrange(256) for _ in range(n)))
def secure(e, state=None):
    b = e.alloc(0x400); c = e.alloc(0x18); r = e.alloc(0x18); rbytes(e, S + 0x30, 16); e.wu(c, 0x99, 300); e.w(c + 8, e.rd(S + 0x30, 16))
    if flip(e, .3): e.b(c + 8 + e.r.randrange(16), 1)
    e.wu(S, c if flip(e, .8) else 0, b, e.r.randrange(0, 10) if state is None else state, r if flip(e, .8) else 0, 0x1234, e.cstr('dlls/mod.dll'), 300, e.r.choice([0, 8, 8, 9, 3]), e.r.randrange(100)); clock(e, S + 0x28); return c
def netmsg(e, data=b'', n=0x400): d = e.alloc(n); e.w(d, data); e.wu(MSG, e.cstr('net_message'), e.r.choice([0, 2, 1]), d, n, len(data)); return d
def send(e):
    def pay(e, a): e.log[-1][1].append(('s', e.rd(a[2], a[1])))
    a, rt, conv, at = SIGS['NET_SendPacket']; e.stub('NET_SendPacket', fn=pay)
def _verify(e): secure(e, e.r.choice([7, 7, 7, 3])); masters(e, e.r.choice([0, 1, 2])); send(e); e.stub('Secure_PickMaster'); e.stub('RandomLong', 0x5566); m = e.alloc(16); rbytes(e, m, 16); return [m if flip(e) else 0]
def _upd(e):
    b = [e.r.randrange(256) for _ in range(6)]; x = (((b[2] << 8 | b[0]) << 16) + (b[4] | b[5] << 8)) & 0xFFFFFFFF; chk = (x * x & 0xFFFFFFFF) >> 8 & 0xFFFF; bits = []
    for y in b:
        for i in range(8): bits += [e.r.randrange(2), y >> i & 1]
    d = bytes(sum(bits[8 * i + j] << j for j in range(8)) for i in range(12)) + struct.pack('<H', chk ^ (not flip(e, .7))); return d
def _read(e): k = e.r.choice([0, 3]); d = b'x' * k + _upd(e); netmsg(e, d[:e.r.choice([len(d)] * 6 + [5, len(d) - 1])]); e.wu(0x748404, k, ); e.wu(0x748524, 0); return [e.alloc(0x14)]
def _pkt(e):
    s = secure(e, e.r.choice([1, 2, 2, 2, 3, 3, 4, 7, 7, 0])); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], 0x77 if flip(e, .8) else 0); e.w(0x552000, struct.pack('<d', e.r.choice([0, 1.0])))
    st = e.ru(S + 8); w = {1: b'ACCEPT', 2: b'FILE', 3: e.r.choice([b'BLOCK', b'BLOCK', b'FINISH'])}.get(st, b'') if flip(e, .75) else e.r.choice([b'BLOCK', b'FINISH', b'ACCEPT', b'FILE', b'ABORT', b'ABORT', b'WHAT', b'BLOK', b''])
    if w == b'BLOCK': n = e.r.randrange(1, 60); body = struct.pack('<h', n) + bytes(e.r.randrange(256) for _ in range(n))
    elif w == b'FILE': body = struct.pack('<i', e.r.choice([300, 300, 300, 301])) + e.rd(S + 0x30, 16) + struct.pack('<i', e.r.randrange(100)) + _upd(e)
    else: body = struct.pack('<i', e.r.randrange(1 << 31))
    kind = e.r.choice([b'K'] * 10 + [b'N'] * 3 + [b'Z']) if st != 7 else b'N'; hdr = struct.pack('<i', -1 if flip(e, .95) else 5) + kind + e.r.choice([b'\0'] * 15 + [b'\1'])
    p = hdr + (w + b'\0' + body if kind != b'N' else struct.pack('<i', e.r.choice([0x1234] * 3 + [7])) + bytes([e.r.randrange(2)])); netmsg(e, p[:4 + e.r.randrange(2)] if flip(e, .05) else p); return []
def _isd(e): e.wu(S + 8, e.r.randrange(0, 10)); return []
def _fin(e):
    libc(e); secure(e, e.r.choice([6, 6, 6, 5, 0])); b = e.alloc(400); rbytes(e, b, 300); e.wu(S + 4, b if e.ru(S + 8) == 6 or flip(e) else 0); n = e.r.choice([0, 55, 56, 64, 300]); e.wu(S + 0x18, n)
    import hashlib
    if flip(e, .75): e.w(S + 0x30, hashlib.md5(e.rd(b, n)).digest())
    return []
def _req(e): secure(e, e.r.choice([1, 2, 2, 2, 3, 4, 0, 5])); masters(e, e.r.choice([0, 1, 1, 1])); netmsg(e); args(e, '-testmodule', '-x'); send(e); e.stub('RandomLong', [5, 6, 7, 8]); return []
def _down(e):
    libc(e); secure(e); masters(e, e.r.choice([0, 1, 2, 2])); h = heads(e); L = e.r.choice([[0, 1, 1, 0], [0], [1, 0]]); k = [e.r.randrange(1, 4)]
    def packet(e, a): e.w(0x6BA5E0, e.rd(h, 20) if e.rs.random() < .5 else adr(e))
    def step(e, a):
        k[0] -= 1
        if not k[0]: e.wu(S + 8, e.rs.choice([5, 6]))
    e.stub('NET_GetPacket', L, packet); e.stub('CL_Packet_N'); e.stub('Secure_SendRequest', fn=step); e.stub('Sleep_xb'); e.stub('COM_WriteFile')
    buf = e.r.choice([0, 0x4567]); e.stub('Secure_FinishDownload', fn=lambda e, a: e.wu(S + 4, buf)); filesystem(e, Open=(e.r.choice([0, 9]), None)); return [e.cstr(e.r.choice(['mod.dll', 'dlls/mod.dll', 'a\\b.dll'])), flip(e)]
def _begin(e): secure(e); r = e.alloc(0x18); rbytes(e, r, 24); return [e.cstr('x'), e.r.choice([0, 0x55]), r]
def _mod(e): secure(e); e.stub('Secure_DownloadFile', e.r.choice([0, 0x4444])); r = e.alloc(0x18); rbytes(e, r, 24); return [e.cstr('x'), r]
CASES = [case('Secure_NextMaster', _next, n=60), case('Secure_AddMaster', _addm), case('Secure_LoadMasters', _load, n=200), case('Secure_PickMaster', _pick, n=60), case('Secure_VerifyModule', _verify), case('Secure_ReadUpdateAddress', _read), case('CL_Packet_N', _pkt, n=500),
    case('Secure_IsDownloading', _isd, n=60), case('Secure_FinishDownload', _fin), case('Secure_SendRequest', _req, n=300), case('Secure_DownloadFile', _down), case('Secure_BeginDownload', _begin, n=60), case('Secure_DownloadModule', _mod, n=20)]
