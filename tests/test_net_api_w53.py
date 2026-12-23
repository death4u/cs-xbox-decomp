"""w53: net_api.c - NetAPI_FindRequest, NetAPI_SendRequest and friends"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, post
CASES = []
REQ = SCRATCH + 0x1000; ADR = SCRATCH + 0x200; BLK = SCRATCH + 0x3000; MSGB = SCRATCH + 0x400; PKT = SCRATCH + 0x5000
def adr(r):
    t = r.choice([0, 1, 2, 3, 3, 3, 4, 5])
    return struct.pack('<I4s10sH', t, bytes(r.choice([[1, 2, 3, 4], [1, 2, 3, 5], [9, 2, 3, 4]])), bytes(r.getrandbits(8) for _ in range(10)), r.choice([27015, 27016, 5]))
def reqs(r, u):
    n = r.randrange(0, 6); first = 0
    for i in range(n):
        p = REQ + 0x40 * i
        u.mem_write(p, struct.pack('<IiiI', REQ + 0x40 * (i + 1) if i + 1 < n else 0, r.randrange(5), r.randrange(6), 0) + bytes(16) + adr(r) + b'\0' * 4)
    wr(u, 0x551E0C, 'I', REQ if n else 0)
def _find(r, u):
    reqs(r, u); u.mem_write(ADR, adr(r))
    return [r.randrange(6), ADR]
CASES.append(dict(orig=0x067CA0, new='NetAPI_FindRequest', args=_find, ret='eax', n=1000))
def _gsb(r, u):
    s = Stubs(u)
    wr(u, MSGB, 'IIIii', 0, 1, SCRATCH + 0x800, 64, r.randrange(0, 70)); u.mem_write(SCRATCH + 0x800, bytes(80))
    return [r.getrandbits(32), MSGB]
CASES.append(dict(orig=0x067EB0, new='NetAPI_WriteGetServersBatch', args=_gsb, orig_regs={'eax': 0, 'esi': 1}, out=[(MSGB, 20, 'bytes'), (SCRATCH + 0x800, 80, 'bytes')], n=200))
def _send(r, u):
    s = Stubs(u); reqs(r, u); u.mem_write(ADR, adr(r))
    s.add(0x22D86A, ['s0'], eax=BLK); u.mem_write(BLK, b'\x77' * 0x40)
    s.add(0x22C609, ['s0']); wr(u, 0x551E10, 'I', r.choice([0, REQ + 0x40, REQ]))
    def pkt(uc, rg, esp):
        n = struct.unpack('<i', uc.mem_read(esp + 4, 4))[0]; uc.mem_write(PKT, bytes(uc.mem_read(rg['ecx'], n)) if 0 < n < 64 else b'')
    u.mem_write(PKT, bytes(64)); s.add(0x06CC70, ['ebx', 's0', 's1', 's2', 's3', 's4', 's5'], fn=pkt)
    s.add(0x040790, ['s0$', 's1'])
    wr(u, 0x6CE040, 'd', r.uniform(0, 1000))
    return [r.randrange(-5, 5), r.choice([0, 1, 2, 3, 4, 5, -1]), r.randrange(3)] + list(struct.unpack('<II', struct.pack('<d', r.uniform(0, 10)))) + [ADR, r.getrandbits(32)]
CASES.append(dict(orig=0x067EF0, new='NetAPI_SendRequest', args=_send, out=[(BLK, 0x40, 'bytes'), (0x551E0C, 8, 'bytes'), (PKT, 64, 'bytes'), logout(8)], n=300))
def _cancel(r, u):
    s = Stubs(u); reqs(r, u); s.add(0x22C609, ['s0']); return []
CASES.append(dict(orig=0x069380, new='NetAPI_CancelAllRequests_api', args=_cancel, out=[(0x551E0C, 4, 'bytes'), logout(8)], n=50))
from w26util import snprintf_stub
INFO = SCRATCH + 0x6000; NETBUF = SCRATCH + 0x8000
def rs(r): return bytes(r.choice(b'abcXYZ_ 09\\*') for _ in range(r.choice([0, 1, 3, 8, 70, 200]))) + b'\0'
def net(r, u, body):
    pkt = b'\xff\xff\xff\xff' + body
    if r.random() < 0.3: pkt = pkt[:r.randrange(len(pkt) + 1)]
    u.mem_write(NETBUF, pkt + bytes(64)); wr(u, 0x6BA580, 'IIIii', 0, 0, NETBUF, 0x4000, len(pkt))
    wr(u, 0x748404, 'i', 77); wr(u, 0x748524, 'i', 5)
    s = Stubs(u); s.add(0x040790, ['s0$']); snprintf_stub(s, u)
    u.mem_write(INFO, b'\x55' * 2048)
PARSEOUT = [(INFO, 2048, 'bytes'), (0x748404, 4, 'bytes'), (0x748524, 4, 'bytes'), logout(8)]
def _players(r, u):
    n = r.choice([0, 1, 3, 6, 255]); b = b'D' + bytes([n])
    for i in range(min(n, 8)): b += bytes([r.choice([0, 1, 5, 31, 255])]) + rs(r) + struct.pack('<if', r.randrange(-50, 500), r.uniform(0, 5000))
    net(r, u, b); return [INFO]
def _rules(r, u):
    n = r.choice([0, 1, 4, 12, -1, 300]); b = b'E' + struct.pack('<h', n)
    for i in range(min(max(n, 0), 14)): b += r.choice([b'*x\0', b'\0', rs(r), b'mp_' + rs(r)]) + rs(r)
    net(r, u, b); return [INFO]
def _details(r, u):
    b = b'm' + rs(r) + rs(r) + b'de_dust\0' + b'cstrike\0' + rs(r) + struct.pack('<iiB', r.randrange(32), 32, 47) + bytes([r.choice(b'dlp'), r.choice(b'wlx'), r.randrange(2), r.randrange(2), r.choice([0, 1, 7])])
    b += rs(r) + rs(r) + rs(r) + struct.pack('<ii', r.randrange(1000), r.randrange(1 << 20)) + bytes([r.randrange(2), r.randrange(2)])
    net(r, u, b); return [INFO]
CASES += [dict(orig=0x0680F0, new='NetAPI_ParsePlayers', args=_players, out=PARSEOUT, n=300),
          dict(orig=0x068380, new='NetAPI_ParseRules', args=_rules, out=PARSEOUT, n=300),
          dict(orig=0x068510, new='NetAPI_ParseDetails', args=_details, orig_regs={'esi': 0}, out=PARSEOUT, n=300)]
RESP = SCRATCH + 0x9000; HEAP = SCRATCH + 0x20000
def bump(s, u):
    st = [HEAP]
    def fn(uc, rg, esp):
        n = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]; a = st[0]; st[0] += (n + 15) & ~15; return a
    s.add(0x22D86A, ['s0'], fn=fn); u.mem_write(HEAP, b'\x66' * 0x2000)
def srvlist(r, u, more=None):
    n = r.choice([0, 1, 3, 7]); b = b'f\n' + struct.pack('<i', r.choice([0, 0, 1234, -7]) if more is None else more)
    for i in range(n): b += bytes([r.choice([10, 192, 1, 255]), r.randrange(256), r.randrange(256), r.randrange(256)]) + struct.pack('>H', r.choice([27015, 1, 65535]))
    b += bytes(r.randrange(6))
    net(r, u, b); s = Stubs(u); s.add(0x040790, ['s0$']); snprintf_stub(s, u); bump(s, u); s.add(0x22C609, ['s0'])
    pk = SCRATCH + 0x5000
    def pkt(uc, rg, esp):
        m = struct.unpack('<i', uc.mem_read(esp + 4, 4))[0]; uc.mem_write(pk, bytes(uc.mem_read(rg['ecx'], m)) if 0 < m < 64 else b'')
    u.mem_write(pk, bytes(64)); s.add(0x06CC70, ['ebx', 's0', 's1', 's2', 's3', 's4', 's5'], fn=pkt)
    wr(u, 0x6BA5E0, 'I4s10sH', 3, b'\1\2\3\4', bytes(10), 27015); wr(u, 0x551E10, 'I', 0)
    return s
SLOUT = [(0x551E10, 4, 'bytes'), (HEAP, 0x200, 'bytes'), (SCRATCH + 0x5000, 64, 'bytes'), (0x748404, 8, 'bytes'), logout(16)]
def canon_heap(u):
    # the server nodes' ipx bytes are whatever the uninitialised local netadr held
    for a in range(HEAP, HEAP + 0x2000, 0x20): u.mem_write(a + 0xC, bytes(10))
CASES.append(dict(orig=0x068930, new='NetAPI_ParseServerList', args=lambda r, u: (srvlist(r, u), post(canon_heap), [])[2], ret='eax', out=SLOUT, n=300))
def _proc(r, u):
    post(canon_heap); k = r.choice(b'fjDEmfx')
    if k == ord('f'): s = srvlist(r, u)
    else:
        if k == ord('D'): _players(r, u)
        elif k == ord('E'): _rules(r, u)
        elif k == ord('m'): _details(r, u)
        else: net(r, u, b'j')
        u.mem_write(NETBUF + 4, bytes([k])); s = Stubs(u); s.add(0x040790, ['s0$']); snprintf_stub(s, u); bump(s, u); s.add(0x22C609, ['s0'])
        wr(u, 0x551E10, 'I', 0)
    reqs(r, u); wr(u, 0x6BA5E0, 'I4s10sH', r.choice([1, 2, 3]), b'\1\2\3\4', bytes(10), 27015)
    for i in range(6): wr(u, REQ + 0x40 * i + 0x10, 'dd', r.uniform(0, 100), 5.0); wr(u, REQ + 0x40 * i + 0x34, 'I', r.choice([0, CB, CB])); wr(u, REQ + 0x40 * i + 0xC, 'I', r.randrange(3))
    wr(u, 0x6CE040, 'd', r.uniform(100, 200))
    def cb(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]; q = struct.unpack('<I', uc.mem_read(p + 0x28, 4))[0]
        t = bytes(uc.mem_read(q, 0x100)); t = t[:t.index(0) + 1] if 0 in t else t
        uc.mem_write(RESP, bytes(uc.mem_read(p, 0x28)) + t)
    u.mem_write(RESP, bytes(0x128)); s.add(CB, [], fn=cb)
    return []
CB = SCRATCH + 0xA0F00
PROCOUT = [(RESP, 0x128, 'bytes'), (0x551E0C, 8, 'bytes'), (REQ, 0x180, 'bytes'), (0x748404, 8, 'bytes'), logout(16)]
CASES.append(dict(orig=0x068D60, new='Net_APIProcess', args=_proc, ret='eax', out=PROCOUT, n=600))
