import struct
from difftest import SCRATCH
from w18util import stub, stubc, clear_trace, TRACEOUT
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
