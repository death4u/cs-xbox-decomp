import struct
from difftest import SCRATCH
from w18util import stub, stubc, clear_trace, TRACEOUT, _flush
from w5util import patch_printf, PRINTOUT
I = lambda *v: struct.pack('<%di' % len(v), *v)
U = lambda *v: struct.pack('<%dI' % len(v), *v)
H = lambda *v: struct.pack('<%dh' % len(v), *v)
F = lambda *v: struct.pack('<%df' % len(v), *v)
D = lambda *v: struct.pack('<%dd' % len(v), *v)
def cvar(u, addr, v): u.mem_write(addr + 12, F(v))
CHANSZ = 0x2520
CLIENTS = SCRATCH + 0x20000          # 4 client_t (0x5010 each)
CHAN = SCRATCH + 0x40000
MSG = SCRATCH + 0x100                # net_message data
FB = SCRATCH + 0x48000               # fragment buffers (0x648 each)
HOOK = 0x0C0BE000
def adr(r):
    return I(r.choice([1, 3, 3])) + bytes(r.choice([10, 20]) for _ in range(4)) + bytes(10) + struct.pack('<H', 27015)
def randchan(r, u, p):
    u.mem_write(p, bytes(r.randrange(256) for _ in range(CHANSZ)))
    # sane flow counters and times
    for f in range(2):
        b = p + 0x20F0 + 0x218 * f
        for k in range(32): u.mem_write(b + 16 * k, I(r.randrange(2000), 0) + D(r.uniform(0, 100)))
        u.mem_write(b + 0x200, I(r.randrange(1000), 0) + D(r.uniform(0, 110)) + F(r.uniform(0, 10), r.uniform(0, 10)))
def update_flow(r, u):
    clear_trace(u)
    randchan(r, u, CHAN)
    u.mem_write(0x6CE040, D(r.uniform(0, 120)))
    if r.random() < 0.2:   # equal times: zero accumulated time
        for f in range(2):
            b = CHAN + 0x20F0 + 0x218 * f
            for k in range(32): u.mem_write(b + 16 * k + 8, D(50.0))
    return [CHAN if r.random() < 0.95 else 0]
CASES = [dict(orig=0x069770, new='Netchan_UpdateFlow', args=update_flow, out=[(CHAN + 0x20F0, 0x430, 'bytes')], n=1000)]

def process(r, u):
    clear_trace(u); patch_printf(u)
    which = r.choice(['cl', 'sv', 'sv', 'other'])
    nclients = r.randrange(0, 5)
    u.mem_write(0x636CE4, I(CLIENTS)); u.mem_write(0x636CE8, I(nclients))
    if which == 'cl': chan = 0x7812E8
    elif which == 'sv': chan = CLIENTS + 0x20 + 0x5010 * r.randrange(0, 4)
    else: chan = CHAN
    randchan(r, u, chan)
    a = adr(r)
    u.mem_write(chan + 4, a); u.mem_write(0x6BA5E0, a if r.random() < 0.8 else adr(r))
    u.mem_write(0x785458, I(r.choice([0, 0, 0, 1]))); u.mem_write(0x785788, I(r.choice([0, 0, 0, 1])))
    u.mem_write(0x6CE040, D(r.uniform(0, 1000))); u.mem_write(0x74A290, D(r.uniform(0, 100))); u.mem_write(0x5EF7D0, D(r.uniform(0, 100)))
    cvar(u, 0x378698, r.choice([0.0, 0.0, 1.0, 3.0, 2.0])); cvar(u, 0x3786AC, r.choice([0.0, 1.0]))
    inc = r.randrange(0, 1000)
    u.mem_write(chan + 0x38, I(inc, r.randrange(1000), r.randrange(2), r.randrange(2), r.randrange(1000), r.randrange(2), inc + r.randrange(-3, 4)))
    u.mem_write(chan + 0x3C, I(inc - r.randrange(0, 3)))
    u.mem_write(chan + 0x60, I(r.choice([0, 1, 2, 3])))
    seq = (inc + r.choice([1, 1, 1, 2, 5, 0, -1])) & 0x3FFFFFFF
    seq |= r.choice([0, 0x40000000, 0x40000000]) | r.choice([0, 0x80000000])
    ack = r.randrange(1000) | r.choice([0, 0x80000000]) | (0x40000000 if r.random() < 0.1 else 0)
    body = U(seq, ack)
    if seq & 0x40000000:
        payload_len = r.randrange(20, 120)
        hdr = b''; offs = []
        for i in range(2):
            if r.random() < 0.6:
                fid = (r.choice([0, 1, 2, 30000]) << 16) | r.choice([0, 1, 3, 30000]) if r.random() < 0.9 else 0
                ln = r.choice([0, 4, 10, 30])
                off = r.choice([0, 5, 20, 0x5000])
                hdr += b'\x01' + U(fid) + H(off, ln)
            else:
                hdr += b'\x00'
        if r.random() < 0.05: hdr = hdr[:r.randrange(len(hdr))]
        body += hdr + bytes(r.randrange(256) for _ in range(payload_len))
    else:
        body += bytes(r.randrange(256) for _ in range(r.randrange(0, 60)))
    u.mem_write(MSG, body + bytes(0x200))
    u.mem_write(0x6BA588, I(MSG, 0x200, len(body)))
    # the ProcessIncomingNet hook
    if r.random() < 0.3:
        stub(u, HOOK, 1, ['s0', 's1'], [r.randrange(2)]); u.mem_write(0x43EB44, I(HOOK))
    else:
        u.mem_write(0x43EB44, I(0))
    stub(u, 0x040330, 2, ['s0', 'eax', 's1'])
    stub(u, 0x06B520, 3, ['s0', 's4'], [SCRATCH + 0x80]); u.mem_write(SCRATCH + 0x80, b'1.2.3.4:5\0')
    stubc(u, 0x069770, 'Netchan_UpdateFlow', 4, ['s0'])
    # fragment buffers: allowoverflow, small or full size
    for k in range(2):
        p = FB + 0x648 * k
        u.mem_write(p, I(0, 0, 0, r.choice([1, 3]), p + 0x1C, r.choice([0x518, 0x518, 8]), r.randrange(0, 50)))
    stub(u, 0x06A160, 5, ['ebx', 'esi', 's0'], [r.choice([FB, FB + 0x648, 0]) for _ in range(2)])
    stub(u, 0x06A1D0, 6, ['s0', 's1', 's2'])
    stub(u, 0x0AC090, 7)   # Sys_Error (not expected)
    return [chan]
def outs_process():
    o = TRACEOUT + PRINTOUT + [(0x7812E8, CHANSZ, 'bytes'), (CLIENTS, 0x5010 * 4, 'bytes'), (CHAN, CHANSZ, 'bytes'),
         (MSG, 0x200, 'bytes'), (0x6BA588, 12, 'bytes'), (0x748404, 4, 'bytes'), (0x748524, 4, 'bytes'),
         (0x6CA720, 4, 'bytes'), (FB, 0x648 * 2, 'bytes')]
    return o
CASES += [dict(orig=0x06A2C0, new='Netchan_Process', args=process, out=outs_process(), ret='eax', n=1500)]

NODES = SCRATCH + 0x60000
def node_list(r, u, base, n, size=0x20):
    for j in range(n):
        u.mem_write(base + size * j, I(base + size * (j + 1) if j + 1 < n else 0, r.randrange(5)))
    return base if n else 0
def chan_lists(r, u, chan):
    k = [0]
    def lst(n):
        b = NODES + 0x400 * k[0]; k[0] += 1
        return node_list(r, u, b, n)
    for i in range(2):
        nw = r.randrange(0, 3); w = NODES + 0x8000 + 0x100 * i
        for j in range(nw):
            u.mem_write(w + 0x20 * j, I(w + 0x20 * (j + 1) if j + 1 < nw else 0, 3, lst(r.randrange(0, 3))))
        u.mem_write(chan + 0x1FA4 + 4 * i, I(w if nw else 0))
        u.mem_write(chan + 0x1FBC + 4 * i, I(lst(r.randrange(0, 3))))
        u.mem_write(chan + 0x1FD4 + 4 * i, I(lst(r.randrange(0, 3))))
    u.mem_write(chan + 0x20E8, I(r.choice([0, SCRATCH + 0x7F000])))
CHANOUT = [(CHAN, CHANSZ, 'bytes')]
def clearfrags(r, u):
    clear_trace(u); stub(u, 0x22C609, 1, ['s0'])
    randchan(r, u, CHAN); chan_lists(r, u, CHAN)
    u.mem_write(0x6BA580, I(0, r.randrange(4), 0, 100, 50)); u.mem_write(0x748404, I(9))
    return [CHAN]
def setup(r, u):
    a = clearfrags(r, u)
    u.mem_write(0x6CE040, D(r.uniform(0, 1000)))
    return [CHAN, r.randrange(3)] + list(struct.unpack('<5I', adr(r))) + [r.randrange(32), r.randrange(1 << 30), r.randrange(1 << 30)]
def unlink(r, u):
    clear_trace(u); stub(u, 0x22C609, 1, ['s0'])
    n = r.randrange(1, 5); node_list(r, u, NODES, n)
    u.mem_write(SCRATCH + 0x10, I(NODES))
    buf = r.choice([NODES + 0x20 * r.randrange(n), NODES + 0x20 * r.randrange(n), SCRATCH + 0x7000])
    return [buf, r.choice([SCRATCH + 0x10] * 9 + [0])]
NETOUT = [(0x6BA580, 20, 'bytes'), (0x748404, 4, 'bytes')]
CASES += [
    dict(orig=0x069390, new='Netchan_UnlinkFragment', args=lambda r, u: (patch_printf(u), unlink(r, u))[1], orig_regs={'edx': 0, 'ecx': 1},
         out=TRACEOUT + PRINTOUT + [(NODES, 0xA0, 'bytes'), (SCRATCH + 0x10, 4, 'bytes')], n=500),
    dict(orig=0x069540, new='Netchan_ClearFragments', args=clearfrags, orig_regs={'ecx': 0}, out=TRACEOUT + CHANOUT + NETOUT, n=500),
    dict(orig=0x069630, new='Netchan_Clear', args=clearfrags, orig_regs={'esi': 0}, out=TRACEOUT + CHANOUT + NETOUT, n=500),
    dict(orig=0x0696A0, new='Netchan_Setup', args=setup, orig_regs={'ebx': 0}, out=TRACEOUT + CHANOUT + NETOUT, n=500),
]
def oob(r, u):
    clear_trace(u)
    u.mem_write(0x785458, I(r.choice([0, 0, 1])))
    stubc(u, 0x06CC70, 'NET_SendPacket', 1, ['ebx', 's0', 'r:ecx', 's1', 's2', 's3', 's4', 's5'], clogs=['s0', 's1', 'z2', 's3', 's4', 's5', 's6', 's7'])
    n = r.randrange(0, 11); u.mem_write(SCRATCH + 0x100, bytes(r.randrange(1, 256) for _ in range(n)) + b'\0' * 4)
    return [r.randrange(3)] + list(struct.unpack('<5I', adr(r))) + [n + 1, SCRATCH + 0x100]   # the NUL ends the logged 16 bytes
def oobprint(r, u):
    a = oob(r, u)
    u.mem_write(SCRATCH + 0x200, r.choice([b'ping\n\0', b'%s %d\0', b'challenge %d\n\0']))
    u.mem_write(SCRATCH + 0x300, b'hello\0')
    return a[:6] + [SCRATCH + 0x200, SCRATCH + 0x300, r.randrange(-100000, 100000)]
CASES += [
    dict(orig=0x0693F0, new='Netchan_OutOfBand', args=oob, orig_regs={'ebx': 0, 'esi': 6}, out=TRACEOUT, n=300),
    dict(orig=0x0694C0, new='Netchan_OutOfBandPrint', args=oobprint, out=TRACEOUT + [(0x43EBB0, 64, 'bytes')], n=300),
]
REQ = SCRATCH + 0x70000
def reqs(r, u):
    clear_trace(u); stub(u, 0x22C609, 1, ['s0'])
    n = r.randrange(0, 5); u.mem_write(0x551E0C, I(node_list(r, u, REQ, n, 0x40)))
    m = r.randrange(0, 5); u.mem_write(0x551E10, I(node_list(r, u, REQ + 0x400, m, 0x40)))
    return [REQ + 0x40 * r.randrange(max(n, 1))] if n and r.random() < 0.9 else [r.choice([0, SCRATCH + 0x7000])]
LISTOUT = TRACEOUT + [(0x551E0C, 8, 'bytes'), (REQ, 0x100, 'bytes'), (REQ + 0x400, 0x100, 'bytes')]
def cancelreq(r, u):
    reqs(r, u); stubc(u, 0x067E20, 'NetAPI_RemoveRequest', 2, ['ebx'], clogs=['s0'])
    return [r.randrange(6)]
def apiadr(r, u):
    clear_trace(u)
    stub(u, 0x06B520, 1, ['s0', 's1', 's2', 's3', 's4'], [SCRATCH + 0x80]); stub(u, 0x06B7F0, 2, ['ecx', 's0'], [r.randrange(2)])
    u.mem_write(SCRATCH + 0x100, adr(r)); u.mem_write(SCRATCH + 0x200, adr(r) if r.random() < 0.5 else bytes(u.mem_read(SCRATCH + 0x100, 20)))
    return [SCRATCH + 0x100, SCRATCH + 0x200]
def initnet(r, u):
    clear_trace(u); stub(u, 0x06CFD0, 1); stub(u, 0x06D150, 2)
    u.mem_write(0x448ABC, I(r.choice([0, 1]))); u.mem_write(0x551E1C, I(r.choice([0, 1])))
    u.mem_write(0x378854, I(r.choice([0, 1]))); u.mem_write(0x551E6C, I(r.choice([0, 7])))
    return []
def status(r, u):
    u.mem_write(0x7812E0, I(r.choice([0, 1, 2, 3, 4, 5, 5])))
    u.mem_write(0x6CA600, adr(r)); u.mem_write(0x7812EC, adr(r))
    u.mem_write(0x785618, F(r.choice([-5.0, 0.0, 3.7, 50.2, 99.9, 100.5, 300.0])))
    u.mem_write(0x3719BC, F(r.uniform(0, 500))); u.mem_write(0x781308, F(r.uniform(0, 500))); u.mem_write(0x6CE040, D(r.uniform(0, 1000)))
    u.mem_write(0x371C28, F(r.uniform(1000, 30000)))
    u.mem_write(SCRATCH + 0x100, bytes(0x48))
    return [r.choice([SCRATCH + 0x100] * 9 + [0])]
CASES += [
    dict(orig=0x067C40, new='NetAPI_CancelAllRequests', args=lambda r, u: (reqs(r, u), [])[1], out=LISTOUT, n=200),
    dict(orig=0x067C70, new='NetAPI_ClearResponses', args=lambda r, u: (reqs(r, u), [])[1], out=LISTOUT, n=200),
    dict(orig=0x067E20, new='NetAPI_RemoveRequest', args=reqs, orig_regs={'ebx': 0}, out=LISTOUT, n=500),
    dict(orig=0x069350, new='NetAPI_CancelRequest', args=cancelreq, out=LISTOUT, n=500),
    dict(orig=0x069150, new='NetAPI_AdrToString', args=lambda r, u: apiadr(r, u)[:1], out=TRACEOUT, ret='eax', n=100),
    dict(orig=0x069180, new='NetAPI_StringToAdr', args=apiadr, out=TRACEOUT, ret='eax', n=100),
    dict(orig=0x0691F0, new='NetAPI_CompareAdr', args=apiadr, ret='eax', n=300),
    dict(orig=0x0691A0, new='NetAPI_InitNetworking', args=initnet, out=TRACEOUT + [(0x448ABC, 4, 'bytes'), (0x378854, 4, 'bytes'), (0x551E6C, 4, 'bytes')], n=200),
    dict(orig=0x069250, new='NetAPI_Status', args=status, out=[(SCRATCH + 0x100, 0x48, 'bytes')], n=1000),
]

from w4util import jmp, sym
from w18util import _saved as _saved_c
PKT = SCRATCH + 0x78000      # NET_SendPacket's data, copied
FSOBJ = SCRATCH + 0x7C000; FSFN = 0x0C0BD000
def sendpacket_copy(u):
    # NET_SendPacket (06CC70) -> copy s0 bytes from ecx to PKT, then the tracer stub at FSFN+0x100
    c = b'\x56\x57\x51\x89\xce\xbf' + struct.pack('<I', PKT) + b'\x8b\x4c\x24\x10\xf3\xa4\x59\x5f\x5e'
    c += b'\xe9' + struct.pack('<i', (FSFN + 0x100) - (FSFN + 0x200 + len(c) + 5))
    u.mem_write(FSFN + 0x200, c); jmp(u, 0x06CC70, FSFN + 0x200); _flush(u, 0x06CC70)
    stub(u, FSFN + 0x100, 20, ['ebx', 's0', 's1', 's2', 's3', 's4', 's5'])
    # w23's C of NET_SendPacket (cdecl: sock, length, data, to)
    c = b'\x56\x57\x51\x8b\x74\x24\x18\xbf' + struct.pack('<I', PKT) + b'\x8b\x4c\x24\x14\xf3\xa4\x59\x5f\x5e'
    c += b'\xe9' + struct.pack('<i', (FSFN + 0x180) - (FSFN + 0x280 + len(c) + 5))
    u.mem_write(FSFN + 0x280, c); s_ = sym('NET_SendPacket')
    if s_ not in _saved_c: _saved_c[s_] = bytes(u.mem_read(s_, 5))
    jmp(u, s_, FSFN + 0x280); _flush(u, s_)
    stub(u, FSFN + 0x180, 20, ['s0', 's1', 's3', 's4', 's5', 's6', 's7'])
def fake_fs(u, openret=0x4444):
    u.mem_write(0x438C28, I(FSOBJ)); u.mem_write(FSOBJ, I(FSOBJ + 0x10))
    for k, (off, logs, pops) in enumerate([(0x2C, ['ecx', 'z0', 'z1', 's2'], 12), (0x30, ['ecx', 's0'], 4), (0x34, ['ecx', 's0', 's1', 's2'], 12), (0x54, ['ecx', 's1', 's2'], 12)]):
        u.mem_write(FSOBJ + 0x10 + off, I(FSFN + 0x20 * k))
        stub(u, FSFN + 0x20 * k, 30 + k, logs, [openret if k == 0 else 0x4444], pops)
def fragbufs(r, u, chan):
    k = 0
    for i in range(2):
        n = r.choice([0, 0, 1, 2])
        for j in range(n):
            p = FB + 0x648 * k; k += 1
            u.mem_write(p, I(p + 0x648 if j + 1 < n else 0, r.randrange(1, 9), 0, 0, p + 0x1C, 0x518, r.choice([0, 8, 100, 400, 1300])))
            u.mem_write(p + 0x1C, bytes(r.randrange(256) for _ in range(64)))
            u.mem_write(p + 0x534, I(r.choice([0, 0, 1]), r.choice([0, 1]), 0))
            u.mem_write(p + 0x53C, b'maps/de_dust.bsp\0'); u.mem_write(p + 0x640, I(r.randrange(10000), r.choice([16, 200, 1100])))
        u.mem_write(chan + 0x1FBC + 4 * i, I(FB + 0x648 * (k - n) if n else 0))
    u.mem_write(chan + 0x1FC4, I(r.randrange(1, 9), r.randrange(1, 9)))
def transmit(r, u):
    clear_trace(u); patch_printf(u)
    which = r.choice(['cl', 'sv', 'other', 'other'])
    nclients = r.randrange(0, 5)
    u.mem_write(0x636CE4, I(CLIENTS)); u.mem_write(0x636CE8, I(nclients))
    chan = 0x7812E8 if which == 'cl' else CLIENTS + 0x20 + 0x5010 * r.randrange(0, 4) if which == 'sv' else CHAN
    randchan(r, u, chan)
    u.mem_write(chan, I(r.randrange(3))); u.mem_write(chan + 4, adr(r))
    u.mem_write(chan + 0x28, D(r.choice([2500.0, 9999.0, 20000.0]), r.uniform(0, 1000)))
    u.mem_write(0x6CE040, D(r.uniform(0, 1000))); u.mem_write(0x74A290, D(r.uniform(0, 100))); u.mem_write(0x5EF7D0, D(r.uniform(0, 100)))
    inc = r.randrange(100, 1000)
    # incoming_sequence .. last_reliable_sequence
    u.mem_write(chan + 0x38, I(inc, inc - r.randrange(3), r.randrange(2), r.randrange(2), inc + r.randrange(-3, 3), r.randrange(2), inc - r.randrange(-1, 3)))
    u.mem_write(chan + 0x5C, I(0, r.choice([0, 0, 0, 1, 2]), chan + 0x70, 3990, r.choice([0, 0, 20, 300, 1250])))
    u.mem_write(chan + 0x1008, I(r.choice([0, 0, 0, 30, 500])))
    u.mem_write(chan + 0x1FAC, I(r.choice([0, 1]), r.choice([0, 1])))
    fragbufs(r, u, chan)
    u.mem_write(0x3799CC, I(r.choice([0, 0, 1]))); u.mem_write(0x785458, I(r.choice([0, 0, 0, 1])))
    u.mem_write(0x5EF7C0, I(r.choice([0, 1]))); cvar(u, 0x3797B8, r.choice([0.0, 1.0])); cvar(u, 0x3797CC, r.choice([500.0, 1000.0, 20000.0]))
    cvar(u, 0x378698, r.choice([0.0, 0.0, 1.0, 2.0, 3.0]))
    u.mem_write(PKT, bytes(0x1000))
    stub(u, 0x06A880, 1, ['eax']); stubc(u, 0x06A910, 'Netchan_CreateFragments_', 2, ['s0', 's1'])
    stubc(u, 0x069390, 'Netchan_UnlinkFragment', 3, ['edx', 'ecx'], clogs=['s0', 's1'])
    stubc(u, 0x069770, 'Netchan_UpdateFlow', 4, ['s0'])
    stub(u, 0x040240, 5, ['eax', 's1'])
    stub(u, 0x06B520, 6, ['s0', 's4'], [SCRATCH + 0x80]); u.mem_write(SCRATCH + 0x80, b'1.2.3.4:5\0')
    if r.random() < 0.3:
        stub(u, HOOK, 7, ['s0']); u.mem_write(0x43EB40, I(HOOK))
    else:
        u.mem_write(0x43EB40, I(0))
    stub(u, 0x0AC090, 8)
    sendpacket_copy(u); fake_fs(u)
    n = r.choice([0, 0, 5, 100, 1500, 4000]); u.mem_write(SCRATCH + 0x8000, bytes(r.randrange(256) for _ in range(min(n, 0x1000))))
    return [chan, n, SCRATCH + 0x8000]
CASES += [dict(orig=0x0698D0, new='Netchan_Transmit', args=transmit, out=TRACEOUT + PRINTOUT + [(PKT, 0x1000, 'bytes'), (0x7812E8, CHANSZ, 'bytes'), (CLIENTS, 0x5010 * 4, 'bytes'), (CHAN, CHANSZ, 'bytes'), (FB, 0x648 * 4, 'bytes')], n=1500)]

HEAPP = SCRATCH + 0x8FFFC; HEAP = SCRATCH + 0x90000; HEAPSZ = 0x2C000
def bump_heap(u):
    # malloc (22D86A) -> a bump allocator at HEAP; free (22C609) -> traced
    u.mem_write(HEAPP, I(HEAP)); u.mem_write(HEAP, bytes(HEAPSZ))
    c = b'\xa1' + struct.pack('<I', HEAPP) + b'\x8b\x4c\x24\x04\x01\xc1\x83\xc1\x0f\x83\xe1\xf0\x89\x0d' + struct.pack('<I', HEAPP) + b'\xc3'
    u.mem_write(FSFN + 0x300, c); jmp(u, 0x22D86A, FSFN + 0x300); _flush(u, 0x22D86A)
HEAPOUT = [(HEAPP, 4, 'bytes'), (HEAP, HEAPSZ, 'bytes')]
BLK = FSFN + 0x400
def frag_chan(r, u):
    clear_trace(u); bump_heap(u)
    randchan(r, u, CHAN)
    stub(u, BLK, 1, ['s0'], [r.choice([128, 512, 1024, 1200, 1300])])
    u.mem_write(CHAN + 0x54, I(r.randrange(1 << 30), BLK))
    u.mem_write(CHAN + 0x5C, I(0, 0, CHAN + 0x70, 3990, r.choice([0, 0, 50, 2000])))
    for i in range(2):
        n = r.randrange(0, 3); w = NODES + 0x100 * i
        for j in range(n): u.mem_write(w + 0x20 * j, I(w + 0x20 * (j + 1) if j + 1 < n else 0, 3, 0))
        u.mem_write(CHAN + 0x1FA4 + 4 * i, I(w if n else 0))
    u.mem_write(SCRATCH + 0x100, I(0, r.choice([0, 1]), SCRATCH + 0x1000, 4000, r.choice([0, 1, 100, 1200, 3000, 4000])))
    u.mem_write(SCRATCH + 0x1000, bytes(r.randrange(256) for _ in range(4000)))
    u.mem_write(CHAN + 0x70, bytes(r.randrange(256) for _ in range(2000)))
def createfrags_(r, u):
    frag_chan(r, u); return [CHAN, SCRATCH + 0x100]
def createfrags(r, u):
    frag_chan(r, u); return [r.randrange(2), CHAN, SCRATCH + 0x100]
def filefrags(r, u):
    frag_chan(r, u)
    u.mem_write(SCRATCH + 0x200, r.choice([b'maps/de_dust.bsp\0', b'\0', b'x' * 90 + b'\0']))
    return [CHAN, r.choice([SCRATCH + 0x200] * 5 + [0]), SCRATCH + 0x1000, r.choice([0, 1, 100, 1200, 3000, 4000])]
FRAGOUT = TRACEOUT + HEAPOUT + [(CHAN + 0x1FA4, 8, 'bytes'), (CHAN + 0x6C, 4, 'bytes'), (NODES, 0x200, 'bytes')]
CASES += [
    dict(orig=0x06A910, new='Netchan_CreateFragments_', args=createfrags_, out=FRAGOUT, n=500),
    dict(orig=0x06AA90, new='Netchan_CreateFragments', args=createfrags, orig_regs={'esi': 1}, out=FRAGOUT, n=500),
    dict(orig=0x06AAC0, new='Netchan_CreateFileFragmentsFromBuffer', args=filefrags, orig_regs={'eax': 3}, out=FRAGOUT, n=500),
]

def copyfile(r, u):
    clear_trace(u); patch_printf(u)
    randchan(r, u, CHAN)
    u.mem_write(CHAN + 0x1FDC, I(r.choice([0, 1]), r.choice([0, 1, 1, 1])))
    u.mem_write(CHAN + 0x20E8, I(r.choice([0, SCRATCH + 0x7F000])))
    n = r.choice([0, 1, 1, 2, 3])
    name = r.choice([b'maps/x.bsp\0', b'!MD5custom\0', b'\0', b'../evil.cfg\0', b'a' * 300 + b'\0', b'sound/a..b.wav\0'])
    for j in range(n):
        p = FB + 0x648 * j
        body = (name if j == 0 else b'') + bytes(r.randrange(256) for _ in range(r.randrange(1, 100)))
        body = body[:0x518]
        u.mem_write(p, I(p + 0x648 if j + 1 < n else 0, j + 1, 0, 0, p + 0x1C, 0x518, len(body)))
        u.mem_write(p + 0x1C, body)
    u.mem_write(CHAN + 0x1FD8, I(FB if n else 0))
    u.mem_write(0x6BA580, I(0, r.choice([1, 3]), SCRATCH + 0x1000, 0x1000, r.randrange(50)))
    u.mem_write(0x748404, I(r.randrange(10), 1))
    stub(u, 0x06AD10, 1, ['ebx', 'edi'])
    fake_fs(u, r.choice([0, 0, 0x5555]))
    stub(u, 0x03F450, 2, ['r:edi'])
    stub(u, 0x0C9170, 3, ['eax'], [r.choice([SCRATCH + 0xA000] * 5 + [0])]); u.mem_write(SCRATCH + 0xA000, bytes(0x1000))
    stub(u, 0x22C609, 4, ['s0'])
    stub(u, 0x03F340, 5, ['z0', 's1', 's2'])
    return [CHAN]
CASES += [dict(orig=0x06AE40, new='Netchan_CopyFileFragments', args=copyfile, ret='eax',
               out=TRACEOUT + PRINTOUT + [(CHAN, CHANSZ, 'bytes'), (0x6BA580, 20, 'bytes'), (0x748404, 4, 'bytes'), (0x748524, 4, 'bytes'), (SCRATCH + 0xA000, 0x1000, 'bytes'), (FB, 0x648 * 3, 'bytes')], n=1500)]

LOOP = 0x440C00
def critsec(r, u):
    u.mem_write(0x551E14, I(r.choice([0, 0, 1]), r.choice([0, 1])))
    stub(u, FSFN + 0x500, 40, ['s0'], [0], 4); stub(u, FSFN + 0x600, 41, ['s0'], [0], 4)
    u.mem_write(0x3210C0, I(FSFN + 0x500, FSFN + 0x600))
def loops(r, u):
    for k in range(2):
        b = LOOP + 0x3F38 * k
        send = r.randrange(0, 20); get = send - r.choice([0, 1, 2, 4, 5, 9])
        u.mem_write(b + 0x3F30, I(get, send))
        for j in range(4):
            u.mem_write(b + 0xFCC * j, bytes(r.randrange(256) for _ in range(48)))
            u.mem_write(b + 0xFCC * j + 0xFC8, I(r.choice([0, 3, 16, 33, 48])))
LOOPOUT = [(LOOP, 0x3F38 * 2, 'bytes')]
def getloop(r, u):
    clear_trace(u); loops(r, u)
    u.mem_write(SCRATCH + 0x100, bytes(r.randrange(256) for _ in range(20)))
    u.mem_write(SCRATCH + 0x200, I(0, 0, SCRATCH + 0x1000, 0x1000, 77)); u.mem_write(SCRATCH + 0x1000, bytes(64))
    return [r.randrange(2), SCRATCH + 0x100, SCRATCH + 0x200]
def sendloop(r, u):
    clear_trace(u); loops(r, u); critsec(r, u)
    u.mem_write(SCRATCH + 0x1000, bytes(r.randrange(256) for _ in range(64)))
    return [r.randrange(2), r.choice([0, 5, 16, 64]), SCRATCH + 0x1000] + list(struct.unpack('<5I', adr(r)))
def getpacket(r, u):
    clear_trace(u); loops(r, u); critsec(r, u)
    stub(u, 0x06BD50, 1); stub(u, 0x06BF20, 2, ['s0', 'ecx', 's1', 'eax'], [r.choice([0, 1])])
    stub(u, 0x06C340, 3, ['s0'], [r.choice([0, 0, 1])]); stub(u, 0x22C609, 4, ['s0'])
    u.mem_write(0x6BA580, I(0, 0, SCRATCH + 0x1000, 0x1000, 0)); u.mem_write(SCRATCH + 0x1000, bytes(0x100))
    u.mem_write(0x6A95A0, I(0, 0, SCRATCH + 0x2000, 0x1000, r.choice([0, 20, 64]))); u.mem_write(SCRATCH + 0x2000, bytes(r.randrange(256) for _ in range(64)))
    u.mem_write(0x6BA5A0, adr(r)); u.mem_write(0x748404, I(5))
    u.mem_write(0x551E64, I(r.choice([0, 0x1234])))
    for k in range(3):
        n = r.choice([0, 0, 1, 2]); b = NODES + 0x200 * k
        for j in range(n):
            q = b + 0x40 * j
            u.mem_write(q, I(q + 0x40 if j + 1 < n else 0, r.choice([0, 1]), SCRATCH + 0x3000 + 0x40 * j) + adr(r) + I(r.choice([4, 30])))
        u.mem_write(0x551E58 + 4 * k, I(b if n else 0))
    u.mem_write(SCRATCH + 0x3000, bytes(r.randrange(256) for _ in range(0x100)))
    return [r.randrange(3)]
def sendpacket(r, u):
    clear_trace(u); loops(r, u); critsec(r, u)
    u.mem_write(0x551E20, I(r.choice([0, 7]), r.choice([0, 8]), r.choice([0, 9])))
    stub(u, 0x06CAB0, 1, ['ecx', 'edx', 's0', 's1', 's2', 's4'], [r.choice([0, 10, -1, -1])])
    stub(u, 0x2635CF, 2, [], [r.choice([10035, 10049, 10054, 10061, 10055, 10050])])
    stub(u, 0x06B8B0, 3, ['eax'], [SCRATCH + 0x80]); u.mem_write(SCRATCH + 0x80, b'WSAEWHATEVER\0')
    stub(u, 0x06B520, 4, ['s0', 's1', 's4'], [SCRATCH + 0x80])
    stubc(u, 0x06BBA0, 'NET_SendLoopPacket', 5, ['eax', 'edi', 's0', 's1', 's2'], clogs=['s0', 's1', 's2', 's3', 's4'])
    stub(u, 0x0AC090, 6)
    patch_printf(u)
    u.mem_write(0x7812E0, I(r.choice([0, 1, 5])))
    a = list(struct.unpack('<5I', adr(r))); a[0] = r.choice([1, 2, 3, 3])
    return [r.randrange(3), r.choice([0, 5, 100]), SCRATCH + 0x1000] + a
CASES += [
    dict(orig=0x06BAF0, new='NET_GetLoopPacket', args=getloop, orig_regs={'ecx': 0, 'ebx': 1, 'edi': 2}, ret='eax',
         out=LOOPOUT + [(SCRATCH + 0x100, 20, 'bytes'), (SCRATCH + 0x200, 20, 'bytes'), (SCRATCH + 0x1000, 64, 'bytes')], n=500),
    dict(orig=0x06BBA0, new='NET_SendLoopPacket', args=sendloop, orig_regs={'eax': 0, 'edi': 1}, out=TRACEOUT + LOOPOUT, n=500),
    dict(orig=0x06C7C0, new='NET_GetPacket', args=getpacket, ret='eax',
         out=TRACEOUT + LOOPOUT + [(0x6BA580, 20, 'bytes'), (0x6BA5E0, 20, 'bytes'), (SCRATCH + 0x1000, 0x100, 'bytes'), (0x551E58, 16, 'bytes'), (NODES, 0x600, 'bytes'), (0x748404, 4, 'bytes')], n=1000),
    dict(orig=0x06CC70, new='NET_SendPacket', args=sendpacket, orig_regs={'ebx': 0, 'ecx': 2}, out=TRACEOUT + PRINTOUT, n=1000),
]
# W23ONLY=name1,name2: run only these cases
import os as _os
if _os.environ.get('W23ONLY'): CASES = [c for c in CASES if c['new'] in _os.environ['W23ONLY'].split(',')]
