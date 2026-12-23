"""w29: net_ws.c (fake lag, split packets, sockets, address strings).  Run with python3 -B."""
import struct, os as _os
from difftest import SCRATCH, REG
from w18util import stub, stubc, clear_trace, TRACEOUT, _flush, TBASE, TLEN
from w5util import patch_printf, PRINTOUT
from w4util import jmp, sym
I = lambda *v: struct.pack('<%di' % len(v), *v)
U = lambda *v: struct.pack('<%dI' % len(v), *v)
F = lambda *v: struct.pack('<%df' % len(v), *v)
D = lambda *v: struct.pack('<%dd' % len(v), *v)
P = lambda v: struct.pack('<I', v & 0xFFFFFFFF)
def cvar(u, addr, v): u.mem_write(addr + 12, F(v))
MY = 0x0C0B0000                      # pre-code before stubs, dummy stub addresses
HEAPP = SCRATCH + 0x8FFFC; HEAP = SCRATCH + 0x90000; HEAPSZ = 0x20000
HEAPOUT = [(HEAPP, 4, 'bytes'), (HEAP, HEAPSZ, 'bytes')]
NODES = SCRATCH + 0x60000
def bump_heap(u):
    u.mem_write(HEAPP, I(HEAP)); u.mem_write(HEAP, bytes(HEAPSZ))
    c = b'\xa1' + P(HEAPP) + b'\x8b\x4c\x24\x04\x01\xc1\x83\xc1\x0f\x83\xe1\xf0\x89\x0d' + P(HEAPP) + b'\xc3'
    u.mem_write(MY + 0x7000, c); jmp(u, 0x22D86A, MY + 0x7000); _flush(u, 0x22D86A); _flush(u, MY + 0x7000)
_slot = [0]
def chain(u, addr, pre, id, logs=(), rets=(0,), pops=0):
    """addr -> pre (machine code) -> a w18 tracer stub (id, logs, rets, pops)"""
    k = _slot[0] % 24; _slot[0] += 1
    code = MY + 0x200 * k; dummy = MY + 0x4000 + 0x10 * k
    c = pre + b'\xe9' + struct.pack('<i', dummy - (code + len(pre) + 5))
    u.mem_write(code, c); _flush(u, code)
    stub(u, dummy, id, logs, rets, pops)
    stub_saved_jmp(u, addr, code)
_orig = {}
def stub_saved_jmp(u, addr, to):
    import w18util
    if addr not in w18util._saved: w18util._saved[addr] = bytes(u.mem_read(addr, 5))
    jmp(u, addr, to); _flush(u, addr)
def copy_from_arg(k, n=None, nk=None, fdset=False):
    """log n bytes (or arg nk bytes) from the pointer in stack argument k into the transcript (nothing if null)"""
    c = b'\x56\x57\x51\x8b\x74\x24' + bytes([0x10 + 4 * k])
    body = b'\x8b\x3d' + P(TLEN) + b'\x81\xc7' + P(TBASE)
    if fdset: body += b'\x8b\x0e\x8d\x0c\x8d\x04\x00\x00\x00'   # 4 + 4 * fd_count
    else: body += (b'\xb9' + P(n)) if nk is None else (b'\x8b\x4c\x24' + bytes([0x10 + 4 * nk]))
    body += b'\x01\x0d' + P(TLEN) + b'\xf3\xa4'
    c += b'\x85\xf6\x74' + bytes([len(body)]) + body
    return c + b'\x59\x5f\x5e'
def copy_into_arg(k, src, n=None, naddr=None):
    """copy n bytes (or [naddr] bytes) from src to the pointer in stack argument k"""
    c = b'\x56\x57\x51\x8b\x7c\x24' + bytes([0x10 + 4 * k]) + b'\xbe' + P(src)
    c += (b'\xb9' + P(n)) if naddr is None else (b'\x8b\x0d' + P(naddr))
    return c + b'\xf3\xa4\x59\x5f\x5e'
def critsec(r, u):
    u.mem_write(0x551E14, I(r.choice([0, 0, 1]), r.choice([0, 1])))
    stub(u, MY + 0x5000, 40, ['s0'], [0], 4); stub(u, MY + 0x5010, 41, ['s0'], [0], 4)
    u.mem_write(0x3210C0, I(MY + 0x5000, MY + 0x5010))
def adr(r):
    return I(r.choice([0, 1, 2, 3, 3])) + bytes(r.randrange(256) for _ in range(4)) + bytes(r.randrange(256) for _ in range(10)) + struct.pack('<H', r.randrange(65536))

# --- NET_ErrorString: the strings compared by content
CODES = [0, 1, 10000, 10003, 10004, 10009, 10010, 10013, 10014, 10022, 10024] + list(range(10030, 10070)) + [10090, 10091, 10092, 10093, 10094, 10100, 10101, 10102, 11000, 11001, 11002, 11003, 11004, 11005, -1, 0x7FFFFFFF]
def run_errstr(m, c, rng):
    bad = 0
    def rd(a):
        b = bytes(m.u.mem_read(a, 64)); return b[:b.index(b'\0')]
    for code in CODES:
        m.reset(); a1 = rd(m.call(0x06B8B0, [], {REG['eax']: code}))
        m.reset(); a2 = rd(m.call(m.sym['NET_ErrorString'], [code]))
        if a1 != a2:
            bad += 1; print('  mismatch %d: %r / %r' % (code, a1, a2))
    return bad
CASES = [dict(orig=0x06B8B0, new='NET_ErrorString', run=run_errstr, n=len(CODES))]

# --- address strings
def adrstr(r, u):
    clear_trace(u); u.mem_write(0x452740, bytes(r.randrange(256) for _ in range(64))); u.mem_write(0x448A78, bytes(r.randrange(256) for _ in range(64)))
    return list(struct.unpack('<5I', adr(r)))
def s2sock(r, u):
    clear_trace(u)
    s = r.choice([b'1.2.3.4:27015', b'localhost', b'abc', b'10.0.0.1', b':5', b'1.2.3.4:5:6', b'9' * 200, b'', b'5', b'192.168.1.200',
                  b'0.0.0.0:0', b'12.34', b'1.2.3.4:', b'a.b.c.d:80', b'255.255.255.255:65535', b'7:1000'])
    u.mem_write(SCRATCH + 0x100, s + b'\0'); u.mem_write(SCRATCH + 0x300, bytes(r.randrange(256) for _ in range(32)))
    return [SCRATCH + 0x100, SCRATCH + 0x300]
CASES += [
    dict(orig=0x06B520, new='NET_AdrToString', args=adrstr, ret='eax', out=[(0x452740, 64, 'bytes')], n=500),
    dict(orig=0x06B610, new='NET_BaseAdrToString', args=adrstr, ret='eax', out=[(0x448A78, 64, 'bytes')], n=500),
    dict(orig=0x06B6F0, new='NET_StringToSockaddr', args=s2sock, orig_regs={'ecx': 0, 'ebx': 1}, ret='eax', out=[(SCRATCH + 0x300, 32, 'bytes')], n=500),
    dict(orig=0x06B7F0, new='NET_StringToAdr', args=s2sock, orig_regs={'ecx': 0}, ret='eax', out=[(SCRATCH + 0x300, 32, 'bytes')], n=500),
]

# --- fake lag lists
LAG = 0x448AC8
def lag_lists(r, u, socks=(0, 1, 2), t0=10.0):
    for s in socks:
        head = LAG + 0x28 * s; n = r.choice([0, 0, 1, 2, 3, 5]); base = NODES + 0x400 * s
        nodes = [base + 0x40 * j for j in range(n)]
        ring = [head] + nodes
        for j, p in enumerate(ring):
            nxt = ring[(j + 1) % len(ring)]; prv = ring[j - 1]
            if p == head:
                u.mem_write(p, bytes(0x20) + I(nxt, prv))
            else:
                data = r.choice([0, SCRATCH + 0x2000 + 0x100 * j + 0x1000 * s])
                u.mem_write(p, I(data, r.randrange(1, 200)) + adr(r) + F(t0 + r.uniform(-1, 1)) + I(nxt, prv))
                u.mem_write(SCRATCH + 0x2000 + 0x100 * j + 0x1000 * s, bytes(r.randrange(256) for _ in range(200)))
        if r.random() < 0.05: u.mem_write(head + 0x20, I(0))
LAGOUT = [(LAG, 0x28 * 3, 'bytes'), (NODES, 0xC00, 'bytes')]
def clearlag(r, u):
    clear_trace(u); lag_lists(r, u); stub(u, 0x22C609, 1, ['s0'])
    return [LAG + 0x28 * r.randrange(3)]
CASES += [dict(orig=0x06BC20, new='NET_ClearLagData', args=clearlag, orig_regs={'ebx': 0}, out=TRACEOUT + LAGOUT, n=500)]

def addlag(r, u):
    clear_trace(u); patch_printf(u); bump_heap(u); lag_lists(r, u)
    sock = r.randrange(3)
    u.mem_write(0x551E38, D(*[r.uniform(5, 15) for _ in range(3)]))
    u.mem_write(0x378830, D(r.choice([100000.0, 2000.0, 64.0])))
    pkt = SCRATCH + 0x5000
    u.mem_write(pkt, bytes(0x20) + (I(0, 0) if r.random() < 0.9 else I(r.choice([0, 1]), 1)))
    u.mem_write(SCRATCH + 0x5100, adr(r)); u.mem_write(SCRATCH + 0x5200, bytes(r.randrange(256) for _ in range(300)))
    sb = [0, 0, SCRATCH + 0x5200, 0x1000, r.choice([0, 1, 20, 300])]
    return [sock, LAG + 0x28 * sock, pkt, SCRATCH + 0x5100] + sb + [struct.unpack('<I', F(r.uniform(5, 15)))[0]]
CASES += [dict(orig=0x06BC80, new='NET_AddToLagged', args=addlag, orig_regs={'ecx': 1, 'eax': 2, 'edi': 3},
               out=TRACEOUT + PRINTOUT + HEAPOUT + LAGOUT + [(SCRATCH + 0x5000, 0x28, 'bytes'), (0x551E38, 24, 'bytes')], n=800)]

def adjustlag(r, u):
    clear_trace(u); patch_printf(u)
    rt = r.uniform(0, 100)
    u.mem_write(0x6CE040, D(rt)); u.mem_write(0x551E50, D(rt - r.choice([0.0, 0.01, 0.05, 0.2, -1.0, 3.0])))
    u.mem_write(0x638198, I(r.choice([0, 1, 1])))
    lag = r.choice([0.0, 0.0, 50.0, 200.0, 13.5]); cvar(u, 0x37879C, r.choice([lag, 0.0, 100.0, 7.0]))
    u.mem_write(0x551E30, D(lag))
    bw = r.choice([100000.0, 100000.0, 5000.0, 0.0, 99999.0]); cvar(u, 0x3787B0, r.choice([bw, 100000.0, 64.0, 0.0, 99000.0]))
    u.mem_write(0x378830, D(bw))
    stub(u, 0x0421F0, 1, ['z0', 's1'])
    return []
CASES += [dict(orig=0x06BD50, new='NET_AdjustLag', args=adjustlag, out=TRACEOUT + PRINTOUT + [(0x551E30, 0x28, 'bytes'), (0x378830, 8, 'bytes')], n=1500)]

def lagpacket(r, u):
    clear_trace(u); bump_heap(u); critsec(r, u)
    rt = r.uniform(5, 15); u.mem_write(0x6CE040, D(rt))
    lag_lists(r, u, t0=rt)
    u.mem_write(0x551E30, D(r.choice([0.0, 0.0, 100.0, 500.0, 2000.0])))
    u.mem_write(0x378830, D(r.choice([100000.0, 100000.0, 5000.0])))
    u.mem_write(0x638198, I(r.choice([0, 1, 1])))
    cvar(u, 0x3787C4, r.choice([0.0, 0.0, 30.0, -3.0, -1.0, 100.0, -0.5]))
    u.mem_write(0x452780, I(*[r.randrange(20) for _ in range(3)]))
    stub(u, 0x07AB40, 1, ['s0', 's1'], [r.randrange(101)])
    stub(u, 0x06BC20, 2, ['ebx'])
    stubc(u, 0x06BC80, 'NET_AddToLagged', 3, ['s0', 'ecx', 'eax', 'edi', 's1', 's2', 's3', 's4', 's5', 's6'],
          clogs=['s0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 's8', 's9'])
    stub(u, 0x22C609, 4, ['s0']); stub(u, 0x0421F0, 5, ['z0', 's1'])
    u.mem_write(0x6A95A0, I(0, 0, SCRATCH + 0x8000, 0x1000, 77)); u.mem_write(SCRATCH + 0x8000, bytes(0x100))
    u.mem_write(SCRATCH + 0x5100, adr(r)); u.mem_write(SCRATCH + 0x5200, I(0, 0, SCRATCH + 0x5300, 0x1000, 40))
    return [r.choice([0, 1]), r.randrange(3), SCRATCH + 0x5100, SCRATCH + 0x5200]
CASES += [dict(orig=0x06BF20, new='NET_LagPacket', args=lagpacket, orig_regs={'ecx': 1, 'eax': 3}, ret='eax',
               out=TRACEOUT + HEAPOUT + LAGOUT + [(0x6A95A0, 20, 'bytes'), (0x6BA5A0, 20, 'bytes'), (SCRATCH + 0x8000, 0x100, 'bytes'), (0x452780, 12, 'bytes')], n=1500)]

# --- split packets
def getlong(r, u):
    clear_trace(u); patch_printf(u)
    cvar(u, 0x378698, r.choice([0.0, 4.0]))
    seq = r.choice([5, 6, 7])
    u.mem_write(0x6A95C0, I(r.choice([-1, 5, 6, 7]), r.choice([0, 1, 2, 3]), r.choice([0, 100, 3000, 5000])))
    u.mem_write(0x6A95CC, bytes(r.randrange(256) for _ in range(0x100)))
    u.mem_write(0x378838, I(*[r.choice([-1, 5, 6, 7]) for _ in range(5)]))
    cnt = r.choice([1, 2, 3, 4, 5]); num = r.randrange(cnt) if r.random() < 0.95 else r.randrange(16)
    size = r.choice([9, 10, 50, 300, 1304])
    pkt = I(-2, seq) + bytes([(num << 4) | cnt]) + bytes(r.randrange(256) for _ in range(size - 9))
    u.mem_write(SCRATCH + 0x1000, pkt + bytes(0x1000)); u.mem_write(SCRATCH + 0x100, I(-5))
    return [SCRATCH + 0x1000, size, SCRATCH + 0x100]
CASES += [dict(orig=0x06C1A0, new='NET_GetLong', args=getlong, ret='eax',
               out=TRACEOUT + PRINTOUT + [(0x6A95C0, 0x5800, 'bytes'), (0x378838, 0x20, 'bytes'), (SCRATCH + 0x1000, 0x1000, 'bytes'), (SCRATCH + 0x100, 4, 'bytes')], n=1500)]

# --- NET_QueuePacket: recvfrom fills the buffer and the address
RECV = SCRATCH + 0x9000; RECVFROM = SCRATCH + 0x8F00; RECVLEN = SCRATCH + 0x8EF0
def queuepacket(r, u):
    clear_trace(u); patch_printf(u)
    sock = r.randrange(3)
    u.mem_write(0x551E20, I(*[r.choice([0, 5, 6]) for _ in range(3)]))
    u.mem_write(0x7812E0, I(r.choice([0, 1])))
    n = r.choice([0, 4, 20, 100, 0xFAA]); body = (I(-2) if r.random() < 0.3 else b'') + bytes(r.randrange(256) for _ in range(n))
    u.mem_write(RECV, body[:max(n, 4)]); u.mem_write(RECVLEN, I(n))
    u.mem_write(RECVFROM, struct.pack('<hH', r.choice([2, 2, 23]), r.randrange(65536)) + bytes(r.randrange(256) for _ in range(12)))
    rets = [r.choice([n, n, -1]) for _ in range(2)]
    chain(u, 0x26310B, copy_into_arg(1, RECV, naddr=RECVLEN) + copy_into_arg(4, RECVFROM, 16), 1, ['s0', 's2', 's3'], rets, 24)
    stub(u, 0x2635CF, 2, [], [r.choice([10035, 10054, 10061, 10040, 10050, 10022])])
    stubc(u, 0x06B8B0, 'NET_ErrorString', 3, ['eax'], [SCRATCH + 0x80], clogs=['s0']); u.mem_write(SCRATCH + 0x80, b'WSAEWHATEVER\0')
    stubc(u, 0x06B520, 'NET_AdrToString', 4, ['s0', 's1', 's4'], [SCRATCH + 0x80])
    stubc(u, 0x06C1A0, 'NET_GetLong', 5, ['s0', 's1', 's2'], [r.choice([0, 1])])
    stubc(u, 0x06BF20, 'NET_LagPacket', 6, ['s0', 'ecx', 's1', 'eax'], [r.choice([0, 1])], clogs=['s0', 's1', 's2', 's3'])
    stub(u, 0x0AC090, 7, ['z0'])
    u.mem_write(0x6A95A0, I(0, 0, SCRATCH + 0xA000, 0x1000, 3)); u.mem_write(SCRATCH + 0xA000, bytes(0x1000))
    u.mem_write(0x6BA5A0, adr(r))
    return [sock]
CASES += [dict(orig=0x06C340, new='NET_QueuePacket', args=queuepacket, ret='eax',
               out=TRACEOUT + PRINTOUT + [(0x6A95A0, 20, 'bytes'), (0x6BA5A0, 20, 'bytes'), (SCRATCH + 0xA000, 0x1000, 'bytes')], n=1500)]

def netsleep(r, u):
    clear_trace(u)
    u.mem_write(0x551E20, I(*[r.choice([0, 5, 6, 9]) for _ in range(3)]))
    u.mem_write(0x378828, I(r.choice([0, 1])))
    chain(u, 0x2630C8, copy_from_arg(1, fdset=True) + copy_from_arg(4, 8), 1, ['s0', 's2', 's3'], [r.choice([0, 1, -1])], 20)
    return []
CASES += [dict(orig=0x06C530, new='NET_Sleep', args=netsleep, ret='eax', out=TRACEOUT, n=300)]

def queue_nodes(r, u, base, k):
    n = r.choice([0, 1, 2, 3]); nodes = [base + 0x40 * j for j in range(n)]
    for j, p in enumerate(nodes):
        u.mem_write(p, I(nodes[j + 1] if j + 1 < n else 0, r.choice([0, 1]), SCRATCH + 0x3000 + 0x40 * (j + 4 * k)) + adr(r) + I(r.choice([4, 30])))
    return nodes[0] if n else 0
def allocmsg(r, u):
    clear_trace(u); bump_heap(u)
    u.mem_write(0x551E64, I(queue_nodes(r, u, NODES, 0)))
    return [r.choice([0, 1, 100, 0x600, 0x601, 0x1000])]
CASES += [dict(orig=0x06C740, new='NET_AllocMsg', args=allocmsg, orig_regs={'ebx': 0}, ret='eax',
               out=HEAPOUT + [(0x551E64, 4, 'bytes'), (NODES, 0x200, 'bytes')], n=300)]
def flushq(r, u):
    clear_trace(u); stub(u, 0x22C609, 1, ['s0'])
    u.mem_write(0x551E14, I(r.choice([0, 1]), r.choice([0, 1])))
    for k in range(4): u.mem_write(0x551E58 + 4 * k, I(queue_nodes(r, u, NODES + 0x200 * k, k)))
    return []
CASES += [dict(orig=0x06CA20, new='NET_FlushQueues', args=flushq, out=TRACEOUT + [(0x551E14, 8, 'bytes'), (0x551E58, 16, 'bytes'), (NODES, 0x800, 'bytes')], n=300)]

# --- NET_SendLong
def sendlong(r, u):
    clear_trace(u)
    cvar(u, 0x378698, r.choice([0.0, 4.0]))
    u.mem_write(0x37884C, I(r.choice([0, 5, 0x7FFFFFFF, -3])))
    n = r.choice([0, 10, 0x518, 0x519, 0x50F * 2, 0x50F * 2 + 1, 4000])
    u.mem_write(SCRATCH + 0x1000, bytes(r.randrange(256) for _ in range(4000)))
    u.mem_write(SCRATCH + 0x200, struct.pack('<hH', 2, r.randrange(65536)) + bytes(r.randrange(256) for _ in range(12)))
    chain(u, 0x263134, copy_from_arg(1, nk=2), 1, ['s0', 's2', 's3', 's4', 's5'], [r.choice([0x518, 0x50F + 9, 5, -1]) for _ in range(4)], 24)
    stubc(u, 0x06B520, 'NET_AdrToString', 2, ['s0', 's1'], [SCRATCH + 0x80])
    return [r.choice([0, 1, 1, 2]), 77, SCRATCH + 0x1000, n, r.choice([0, 4]), SCRATCH + 0x200, 16]
CASES += [dict(orig=0x06CAB0, new='NET_SendLong', args=sendlong, orig_regs={'ecx': 0, 'edx': 2}, ret='eax',
               out=TRACEOUT + [(0x37884C, 4, 'bytes')], n=800)]

# --- NET_IPSocket / NET_OpenIP / NET_GetLocalAddress / NET_Config / NET_Shutdown
def ipsocket(r, u):
    clear_trace(u); patch_printf(u)
    stub(u, 0x263056, 1, ['s0', 's1', 's2'], [r.choice([33, 33, 33, -1])], 12)
    stub(u, 0x2635CF, 2, [], [r.choice([10047, 10050])])
    stubc(u, 0x06B8B0, 'NET_ErrorString', 3, ['eax'], [SCRATCH + 0x80], clogs=['s0']); u.mem_write(SCRATCH + 0x80, b'WSAEWHATEVER\0')
    chain(u, 0x263077, copy_from_arg(2, 4), 4, ['s0', 's1'], [r.choice([0, 0, 0, -1])], 12)
    chain(u, 0x263082, copy_from_arg(3, 4), 5, ['s0', 's1', 's2', 's4'], [r.choice([0, 0, 0, -1]), r.choice([0, 0, -1])], 20)
    stub(u, 0x03F160, 6, ['r:edi'], [r.choice([0, 0, 1])])
    chain(u, 0x26309C, copy_from_arg(1, 8), 7, ['s0', 's2'], [r.choice([0, 0, -1])], 12)
    stub(u, 0x263061, 8, ['s0'], [0], 4)
    u.mem_write(SCRATCH + 0x100, r.choice([b'localhost', b'LocalHost', b'', b'10.1.2.3', b'1.2.3.4:99', b'abc']) + b'\0')
    return [r.choice([SCRATCH + 0x100] * 6 + [0]), r.choice([27015, 0, -1, 1000]), r.choice([0, 0, 1])]
CASES += [dict(orig=0x06CDE0, new='NET_IPSocket', args=ipsocket, ret='eax', out=TRACEOUT + PRINTOUT, n=1000)]

def openip(r, u):
    clear_trace(u); patch_printf(u); critsec(r, u)
    u.mem_write(0x7812E0, I(r.choice([0, 1, 5])))
    u.mem_write(0x551E20, I(r.choice([0, 0, 7]), r.choice([0, 0, 8]), 0))
    for a in (0x378724, 0x378738, 0x37874C, 0x378760, 0x378774): cvar(u, a, r.choice([0.0, 0.0, 27015.0, 1000.5]))
    u.mem_write(0x378714, I(SCRATCH + 0x100)); u.mem_write(SCRATCH + 0x100, b'localhost\0')
    u.mem_write(0x378850, I(r.choice([0, 1])))
    stubc(u, 0x06CDE0, 'NET_IPSocket', 1, ['z0', 's1', 's2'], [r.choice([0, 0, 11]) for _ in range(3)])
    stub(u, 0x0AC090, 2, ['z0'])
    return []
CASES += [dict(orig=0x06CFD0, new='NET_OpenIP', args=openip, out=TRACEOUT + PRINTOUT + [(0x551E20, 12, 'bytes'), (0x378850, 4, 'bytes')], n=800)]

XNA = SCRATCH + 0x6000; SADR = SCRATCH + 0x6100
def localaddr(r, u):
    clear_trace(u); patch_printf(u)
    u.mem_write(0x551E1C, I(r.choice([0, 0, 0, 1])))
    u.mem_write(0x6CA600, adr(r)); u.mem_write(0x551E24, I(r.choice([0, 9])))
    name = r.choice([b'localhost', b'localhost', b'10.0.0.2', b'', b'x' * 600])
    u.mem_write(0x378714, I(SCRATCH + 0x100)); u.mem_write(SCRATCH + 0x100, name + b'\0')
    if name == b'localhost':   # the original passes an uninitialised buffer
        stubc(u, 0x06B7F0, 'NET_StringToAdr', 1, ['s0'], [0], clogs=['s1'])
    else:
        stubc(u, 0x06B7F0, 'NET_StringToAdr', 1, ['r:ecx', 's0'], [0], clogs=['z0', 's1'])
    u.mem_write(XNA, bytes(r.randrange(256) for _ in range(36)))
    chain(u, 0x26304B, copy_into_arg(0, XNA, 36), 2, [], r.choice([[1], [0, 0, 2], [0, 4]]), 4)
    stub(u, 0x200B04, 3, ['s0'], [0], 4)
    u.mem_write(SADR, struct.pack('<hH', 2, r.randrange(65536)) + bytes(r.randrange(256) for _ in range(12)))
    chain(u, 0x263091, copy_into_arg(1, SADR, 16), 4, ['s0'], [r.choice([0, 0, -1])], 12)
    stub(u, 0x2635CF, 5, [], [10050])
    stubc(u, 0x06B8B0, 'NET_ErrorString', 6, ['eax'], [SCRATCH + 0x80], clogs=['s0']); u.mem_write(SCRATCH + 0x80, b'WSAEWHATEVER\0')
    stubc(u, 0x06B520, 'NET_AdrToString', 7, ['s0', 's1', 's4'], [SCRATCH + 0x90]); u.mem_write(SCRATCH + 0x90, b'1.2.3.4:5\0')
    stub(u, 0x041F20, 8, ['z0'], [r.choice([0, SCRATCH + 0x400])])
    stub(u, 0x041F90, 9, ['s0', 'z1'])
    return []
CASES += [dict(orig=0x06D150, new='NET_GetLocalAddress', args=localaddr, out=TRACEOUT + PRINTOUT + [(0x6CA600, 20, 'bytes'), (0x551E1C, 4, 'bytes')], n=800)]

def config(r, u):
    clear_trace(u); critsec(r, u)
    u.mem_write(0x448ABC, I(r.choice([0, 1]))); u.mem_write(0x378854, I(r.choice([0, 1]))); u.mem_write(0x551E1C, I(r.choice([0, 1])))
    u.mem_write(0x551E20, I(r.choice([0, 5]), r.choice([0, 6]), r.choice([0, 7])))
    u.mem_write(0x551E6C, I(r.choice([0, 1, 9])))
    stub(u, 0x263061, 1, ['s0'], [0], 4)
    stubc(u, 0x06CFD0, 'NET_OpenIP', 2); stubc(u, 0x06D150, 'NET_GetLocalAddress', 3)
    return [r.choice([0, 1])]
CASES += [dict(orig=0x06D380, new='NET_Config', args=config, orig_regs={'edi': 0},
               out=TRACEOUT + [(0x448ABC, 4, 'bytes'), (0x378854, 4, 'bytes'), (0x551E20, 12, 'bytes'), (0x551E6C, 4, 'bytes')], n=300)]
def shutdown(r, u):
    clear_trace(u); critsec(r, u)
    stub(u, 0x06BC20, 1, ['ebx'])
    stubc(u, 0x06D380, 'NET_Config', 2, ['edi'], clogs=['s0']); stubc(u, 0x06CA20, 'NET_FlushQueues', 3)
    return []
CASES += [dict(orig=0x06D710, new='NET_Shutdown', args=shutdown, out=TRACEOUT, n=100)]

if _os.environ.get('W29ONLY'): CASES = [c for c in CASES if c['new'] in _os.environ['W29ONLY'].split(',')]

# ---------------- delta.c
DT = SCRATCH + 0x1000; PDD = SCRATCH + 0x1100; FROM = SCRATCH + 0x3000; TO = SCRATCH + 0x3400
TYPES = [1, 2, 4, 8, 16, 32, 64, 128]
def rand_delta(r, u, nmax=40):
    n = r.randrange(0, nmax + 1); off = 0
    u.mem_write(FROM, bytes(r.randrange(256) for _ in range(0x400))); u.mem_write(TO, bytes(r.randrange(256) for _ in range(0x400)))
    for i in range(n):
        t = r.choice(TYPES) if r.random() < 0.97 else r.choice([0, 3, 256, 0x7FFFFFFF])
        if r.random() < 0.4 and t not in (16, 32, 64, 128): t |= 0x80000000
        base = t & 0x7FFFFFFF
        size = {1: 1, 2: 2, 128: 16}.get(base, 4)
        bitsmax = {1: 8, 2: 16, 16: 16}.get(base, 32)
        bits = r.randrange(2, bitsmax + 1)
        pre = r.choice([1.0, 8.0, 100.0, 0.5, 128.0, 3.0]); post = r.choice([1.0, 0.125, 0.01, 1 / 3.0])
        u.mem_write(PDD + 0x44 * i, U(t) + b'f%02d' % i + bytes(29) + I(off) + struct.pack('<h', size) + b'\0\0' + I(bits) + F(pre, post)
                    + struct.pack('<h', r.choice([0, 1, 1, 3])) + b'\0\0' + I(r.randrange(100), r.randrange(100)))
        if base in (4, 32, 64):
            a, b = r.uniform(-1000, 1000), r.uniform(-1000, 1000)
            u.mem_write(FROM + off, F(a)); u.mem_write(TO + off, F(r.choice([a, b, b, a + 0.001])))
        elif base == 128:
            w = r.choice([b'hello', b'HeLLo', b'', b'world', b'hell']); x = r.choice([w, w.upper(), b'hello', b'', b'xyz'])
            u.mem_write(FROM + off, w + b'\0'); u.mem_write(TO + off, x + b'\0')
        elif r.random() < 0.4:
            u.mem_write(TO + off, bytes(u.mem_read(FROM + off, size)))
        off += size
    u.mem_write(DT, I(0, n) + bytes(32) + I(0, PDD))
    return n
DOUT = [(DT, 0x30, 'bytes'), (PDD, 0x44 * 40, 'bytes'), (TO, 0x400, 'bytes')]
def encoder(r, u):
    if r.random() < 0.3:
        stub(u, MY + 0x5100, 30, ['s0', 's1', 's2']); u.mem_write(DT + 0x28, I(MY + 0x5100))
def wstubs(u):
    stub(u, 0x03E220, 20, ['eax', 'ecx']); stub(u, 0x03E350, 21, ['eax', 'edi']); stub(u, 0x03E420, 22, ['s0', 'edi'])
def countsend(r, u):
    clear_trace(u); rand_delta(r, u); return [DT]
def marksend(r, u):
    clear_trace(u); patch_printf(u); rand_delta(r, u); encoder(r, u); return [FROM, TO, DT]
def setbits(r, u):
    clear_trace(u); rand_delta(r, u); u.mem_write(SCRATCH + 0x100, I(-1, -1, -1)); return [DT, SCRATCH + 0x100, SCRATCH + 0x108]
def writemarked(r, u):
    clear_trace(u); patch_printf(u); rand_delta(r, u); wstubs(u)
    u.mem_write(0x5EF7D0, D(r.uniform(0, 500))); return [TO, DT]
def checkdelta(r, u):
    clear_trace(u); patch_printf(u); rand_delta(r, u); encoder(r, u); return [FROM, TO, DT]
def writedelta(r, u):
    clear_trace(u); patch_printf(u); rand_delta(r, u); encoder(r, u); wstubs(u)
    u.mem_write(0x5EF7D0, D(r.uniform(0, 500)))
    cb = 0
    if r.random() < 0.5: stub(u, MY + 0x5200, 31); cb = MY + 0x5200
    return [FROM, TO, r.choice([0, 1]), DT, cb]
def parsedelta(r, u):
    clear_trace(u); patch_printf(u); n = rand_delta(r, u)
    u.mem_write(0x74A280, D(r.uniform(0, 500)))
    u.mem_write(0x42FFF8, I(r.randrange(100), r.choice([0, SCRATCH + 0x500]), 0, r.randrange(100), r.randrange(8), 0))
    u.mem_write(0x748404, I(r.randrange(100)))
    bump = b'\xff\x05' + P(0x430008) + b'\xff\x05' + P(0x748404)
    c = r.randrange(8) if r.random() < 0.8 else (n + 7) // 8
    rets = [c] + [r.randrange(256) for _ in range(7)] + [r.choice([0, 1, 5, 200, 0x7FFF, 0x12345678, 0xFFFFFFFF, r.randrange(1 << 32)]) for _ in range(55)] + [0]
    chain(u, 0x03E560, bump, 23, ['eax'], rets)
    chain(u, 0x03E4D0, bump, 24, [], [r.randrange(2) for _ in range(64)])
    return [FROM, TO, DT]
REGS_ = ['a%d' % i for i in range(3)]
def lookupreg(r, u):
    clear_trace(u)
    names = [b'entity_state_t', b'Entity_State_T', b'usercmd_t', b'event_t', b'clientdata_t', b'entity_state_player_t', b'']
    k = r.randrange(0, 5); nodes = [SCRATCH + 0x200 + 0x20 * j for j in range(k)]
    for j, p in enumerate(nodes):
        u.mem_write(p, I(nodes[j + 1] if j + 1 < k else 0, SCRATCH + 0x600 + 0x40 * j, 0x1234 + j))
        u.mem_write(SCRATCH + 0x600 + 0x40 * j, r.choice(names) + b'\0')
    u.mem_write(0x551944, I(nodes[0] if k else 0))
    u.mem_write(SCRATCH + 0x100, r.choice(names) + b'\0')
    return [SCRATCH + 0x100]
CASES += [
    dict(orig=0x044200, new='DELTA_CountSendFields', args=countsend, orig_regs={'edx': 0}, ret='eax', out=DOUT, n=300),
    dict(orig=0x044230, new='DELTA_MarkSendFields', args=marksend, out=DOUT + TRACEOUT + PRINTOUT, n=1000),
    dict(orig=0x0444B0, new='DELTA_SetSendFlagBits', args=setbits, orig_regs={'ebx': 1}, out=[(SCRATCH + 0x100, 12, 'bytes')], n=500),
    dict(orig=0x044530, new='DELTA_WriteMarkedFields', args=writemarked, out=TRACEOUT + PRINTOUT, n=1500),
    dict(orig=0x044800, new='DELTA_CheckDelta', args=checkdelta, orig_regs={'esi': 2}, ret='eax', out=DOUT + TRACEOUT + PRINTOUT, n=500),
    dict(orig=0x044840, new='DELTA_WriteDelta', args=writedelta, orig_regs={'esi': 3, 'eax': 4}, ret='eax', out=DOUT + TRACEOUT + PRINTOUT, n=1000),
    dict(orig=0x0448F0, new='DELTA_ParseDelta', args=parsedelta, ret='eax', out=DOUT + TRACEOUT + PRINTOUT + [(0x42FFF8, 24, 'bytes'), (0x748404, 4, 'bytes')], n=2000),
    dict(orig=0x046070, new='DELTA_LookupRegistration', args=lookupreg, orig_regs={'ecx': 0}, ret='eax', n=500),
]
if _os.environ.get('W29ONLY'): CASES = [c for c in CASES if c['new'] in _os.environ['W29ONLY'].split(',')]
