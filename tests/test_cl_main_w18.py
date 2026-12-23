import struct
from difftest import SCRATCH
from w18util import stub, stubc, clear_trace, TRACEOUT
from w5util import patch_printf, PRINTOUT
I = lambda *v: struct.pack('<%di' % len(v), *v)
F = lambda *v: struct.pack('<%df' % len(v), *v)
D = lambda *v: struct.pack('<%dd' % len(v), *v)
def cvar(u, addr, v): u.mem_write(addr + 12, F(v))
def adr(r):
    return I(r.choice([1, 3, 3])) + bytes(r.choice([10, 20]) for _ in range(4)) + bytes(10) + struct.pack('<H', 27015)
def readpackets(r, u):
    clear_trace(u); patch_printf(u)
    u.mem_write(0x7812E0, I(r.choice([0, 1, 2, 3, 4, 5, 5])))
    demo = r.choice([0, 0, 1]); u.mem_write(0x785458, I(demo)); u.mem_write(0x785788, I(r.choice([0, 0, 1])))
    u.mem_write(0x74A290, D(r.uniform(0, 100))); u.mem_write(0x6CE0E0, D(r.uniform(0, 0.1)))
    rt = r.uniform(0, 1000); u.mem_write(0x6CE040, D(rt)); u.mem_write(0x781304, F(rt - r.choice([0, 1, 30, 70])))
    cvar(u, 0x371A3C, 60.0); cvar(u, 0x371A50, r.choice([0.0, 1.0]))
    k = r.choice([0, 1, 3, 5, 260])
    u.mem_write(0x6BA588, I(SCRATCH + 0x200)); u.mem_write(SCRATCH + 0x200, I(r.choice([-1, 0, 0])))
    u.mem_write(0x6BA590, I(r.choice([4, 8, 100])))
    u.mem_write(0x6BA5E0, adr(r)); u.mem_write(0x7812EC, adr(r))
    u.mem_write(SCRATCH + 0x300, b'1.2.3.4:5\0')
    stub(u, 0x022940, 1, [], [1] * k + [0]); stub(u, 0x06C7C0, 2, ['s0'], [1] * k + [0])
    stub(u, 0x027CE0, 3); stubc(u, 0x06B3C0, 'NET_CompareAdr', 4, ['s0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 's8', 's9'], [r.randrange(2) for _ in range(30)])
    stub(u, 0x06B520, 5, ['s0', 's1', 's4'], [SCRATCH + 0x300])
    stub(u, 0x06A2C0, 6, ['s0'], [r.randrange(2) for _ in range(30)])
    stub(u, 0x030260, 7, ['s0', 'm:0x748404', 'm:0x7812E0'])
    stub(u, 0x025BF0, 8); stubc(u, 0x06B190, 'Netchan_IncomingReady', 9, ['ecx'], [r.randrange(2)], clogs=['s0'])
    stubc(u, 0x06AD60, 'Netchan_CopyNormalFragments', 10, ['s0'], [r.randrange(2)]); stub(u, 0x06AE40, 11, ['s0'], [r.randrange(2)])
    stub(u, 0x0285F0, 12, ['s0', 's1']); stub(u, 0x028F20, 13); stubc(u, 0x06B1B0, 'Netchan_UpdateProgress', 14, ['edi'], clogs=['s0']); stubc(u, 0x067E60, 'NetAPI_CheckTimeouts', 15)
    u.mem_write(0x748404, I(7)); u.mem_write(0x748524, I(1))
    return []
CASES = [
    dict(orig=0x028A40, new='CL_ReadPackets', args=readpackets, out=TRACEOUT + PRINTOUT + [(0x7812E0, 4, 'bytes'), (0x74A290, 16, 'bytes'), (0x748404, 4, 'bytes'), (0x748524, 4, 'bytes')], n=1000),
]
from w4util import patch_heap
REQ = SCRATCH + 0x1000
def checktimeouts(r, u):
    clear_trace(u)
    n = r.randrange(0, 6); rt = r.uniform(0, 1000); u.mem_write(0x6CE040, D(rt))
    for i in range(n):
        p = REQ + 0x40 * i
        u.mem_write(p, I(REQ + 0x40 * (i + 1) if i + 1 < n else 0, r.randrange(100), r.randrange(5), 0)
                    + D(rt - r.uniform(0, 10), r.choice([1.0, 5.0, 20.0])) + adr(r) + I(r.choice([0, 1])))   # callback: 0 or (set below) the logger
    u.mem_write(0x551E0C, I(REQ if n else 0))
    stub(u, 0x22C609, 2, ['s0'])
    return []
def timeoutreq(r, u):
    clear_trace(u)
    rt = r.uniform(0, 1000); u.mem_write(0x6CE040, D(rt))
    u.mem_write(REQ, I(0, r.randrange(100), r.randrange(5), 0) + D(rt - r.uniform(0, 10), 1.0) + adr(r) + I(r.choice([0, 0x0C0BF000])))
    return [REQ]
def resp_log(u):
    # callback: copies the 0x30-byte response to SCRATCH+0x2000
    code = b'\x56\x57\x8b\x74\x24\x0c\xbf' + struct.pack('<I', SCRATCH + 0x2000) + b'\xb9\x0c\x00\x00\x00\xf3\xa5\x5f\x5e\xc3'
    u.mem_write(0x0C0BF000, code)
def timeoutreq2(r, u):
    a = timeoutreq(r, u); resp_log(u); return a
def checktimeouts2(r, u):
    a = checktimeouts(r, u); resp_log(u)
    for i in range(6):
        p = REQ + 0x40 * i + 0x34
        if struct.unpack('<I', bytes(u.mem_read(p, 4)))[0]: u.mem_write(p, I(0x0C0BF000))
    stubc(u, 0x067DA0, 'NetAPI_TimeoutRequest', 3, ['s0'])
    return a
CASES += [
    dict(orig=0x067DA0, new='NetAPI_TimeoutRequest', args=timeoutreq2, out=[(SCRATCH + 0x2000, 0x30, 'bytes')], n=200),
    dict(orig=0x067E60, new='NetAPI_CheckTimeouts', args=checktimeouts2, out=TRACEOUT + [(0x551E0C, 4, 'bytes'), (REQ, 0x180, 'bytes')], n=500),
]
CHAN = SCRATCH + 0x4000
FRAGS = SCRATCH + 0x8000
def chan_frags(r, u):
    u.mem_write(CHAN + 0x1FBC, b'\0' * 0x28); k = 0
    for i in range(2):
        if r.random() < 0.6:
            n = r.randrange(1, 5); tot = r.choice([0, n, n + 3, 10])
            for j in range(n):
                p = FRAGS + 0x100 * k; k += 1
                nxt = FRAGS + 0x100 * k if j + 1 < n else 0
                name = r.choice([b'maps/de_dust.bsp', b'!ModuleC.dll', b'', b'x' * 200, b'sound/a.wav'])
                u.mem_write(p, I(nxt, (r.randrange(1, 9) << 16) | tot, 0, 0, p + 0x20) + name + b'\0')
            u.mem_write(CHAN + 0x1FD4 + 4 * i, I(FRAGS + 0x100 * (k - n)))
        elif r.random() < 0.6:
            p = FRAGS + 0x100 * k; k += 1
            u.mem_write(p, I(0, r.randrange(0, 20)))
            u.mem_write(CHAN + 0x1FBC + 4 * i, I(p)); u.mem_write(CHAN + 0x1FC4 + 4 * i, I(r.choice([0, 7, 20])))
    u.mem_write(CHAN + 0x1FDC, I(r.choice([0, 0, 1]), r.choice([0, 0, 1])))
def progress(r, u):
    clear_trace(u); chan_frags(r, u)
    cvar(u, 0x3786C0, r.choice([0.0, 1.0])); cvar(u, 0x3776D0, 5.0)
    u.mem_write(0x6CA620, b'junk' * 64)
    return [CHAN]
CASES += [
    dict(orig=0x06B190, new='Netchan_IncomingReady', args=lambda r, u: (clear_trace(u), chan_frags(r, u), [CHAN])[2], orig_regs={'ecx': 0}, ret='eax', n=100),
    dict(orig=0x06B1B0, new='Netchan_UpdateProgress', args=progress, orig_regs={'edi': 0}, out=[(0x3776DC, 4, 'bytes'), (0x6CA620, 256, 'bytes')], n=1000),
]
def adrw(r):
    t = r.choice([0, 1, 2, 3, 3, 3])
    ip = r.choice([[10, 1, 2, 3], [127, 0, 0, 1], [172, r.choice([15, 16, 31, 32]), 1, 1], [192, r.choice([167, 168, 200]), 1, 1], [10, 1, 2, 4], [r.randrange(256) for _ in range(4)]])
    return struct.unpack('<5I', struct.pack('<i4B10sH', t, *ip, bytes(r.randrange(256) for _ in range(10)), r.choice([27015, 27016])))
def twoadr(r, u):
    a = adrw(r); b = list(a) if r.random() < 0.3 else adrw(r)
    if r.random() < 0.3: b = list(a); b[4] ^= r.choice([1, 0x10000, 0x10000000])
    if r.random() < 0.2: b = list(a); b[1] ^= r.choice([0x1000000, 0x10000, 0x100])
    return list(a) + list(b)
def tosock(r, u):
    u.mem_write(SCRATCH + 0x100, struct.pack('<5I', *adrw(r))); u.mem_write(SCRATCH + 0x200, bytes(r.randrange(256) for _ in range(16)))
    return [SCRATCH + 0x100, SCRATCH + 0x200]
CASES += [
    dict(orig=0x06B370, new='NetadrToSockadr', args=tosock, orig_regs={'ecx': 0, 'eax': 1}, out=[(SCRATCH + 0x200, 16, 'bytes')], n=300),
    dict(orig=0x06B3C0, new='NET_CompareAdr', args=twoadr, ret='eax', n=1000),
    dict(orig=0x06B430, new='NET_CompareClassBAdr', args=twoadr, ret='eax', n=1000),
    dict(orig=0x06B470, new='NET_IsReservedAdr', args=lambda r, u: list(adrw(r)), ret='eax', n=1000),
    dict(orig=0x06B4C0, new='NET_CompareBaseAdr', args=twoadr, ret='eax', n=1000),
]
NODES = SCRATCH + 0xA000
def fragsend(r, u):
    clear_trace(u); stub(u, 0x22C609, 1, ['s0'])
    u.mem_write(CHAN + 0x1FA4, b'\0' * 0x28)
    for i in range(2):
        if r.random() < 0.7:
            u.mem_write(CHAN + 0x1FBC + 4 * i, I(r.choice([0, 0, 0x1234])))
        if r.random() < 0.7:
            w = NODES + 0x20 * i
            u.mem_write(w, I(r.choice([0, NODES + 0x100]), r.randrange(50), r.randrange(1, 1 << 30)))
            u.mem_write(CHAN + 0x1FA4 + 4 * i, I(w))
    return [CHAN if r.random() < 0.95 else 0]
def frag_list(r, u, n):
    ids = sorted(r.randrange(1, 10) for _ in range(n))
    for j in range(n):
        u.mem_write(NODES + 0x20 * j, I(NODES + 0x20 * (j + 1) if j + 1 < n else 0, (ids[j] << 16) | r.choice([3, n])))
    return ids
def addbuf(r, u):
    n = r.randrange(0, 5); frag_list(r, u, n)
    u.mem_write(SCRATCH + 0x100, I(NODES if n else 0))
    u.mem_write(SCRATCH + 0x200, I(0x55555555, (r.randrange(0, 11) << 16) | 3))
    return [r.choice([SCRATCH + 0x100] * 9 + [0]), SCRATCH + 0x200]
def findbuf(r, u):
    clear_trace(u); stub(u, 0x22D86A, 1, ['s0'], [SCRATCH + 0xC000])
    u.mem_write(SCRATCH + 0xC000, b'\xaa' * 0x648)
    n = r.randrange(0, 5); ids = frag_list(r, u, n)
    u.mem_write(SCRATCH + 0x100, I(NODES if n else 0))
    want = struct.unpack('<i', bytes(u.mem_read(NODES, 8))[4:])[0] if n and r.random() < 0.4 else (r.randrange(1, 10) << 16) | 3
    return [SCRATCH + 0x100, want, r.choice([0, 1])]
def flushin(r, u):
    clear_trace(u); stub(u, 0x22C609, 1, ['s0'])
    n = r.randrange(0, 4); frag_list(r, u, n)
    st = r.randrange(2)
    u.mem_write(CHAN + 0x1FD4, I(r.randrange(1 << 20), r.randrange(1 << 20), 1, 1)); u.mem_write(CHAN + 0x1FD4 + 4 * st, I(NODES if n else 0))
    u.mem_write(0x6BA584, I(r.choice([0, 2, 3]))); u.mem_write(0x6BA590, I(77)); u.mem_write(0x748404, I(5))
    return [CHAN, st]
NODEOUT = [(NODES, 0xA0, 'bytes')]
CASES += [
    dict(orig=0x06A880, new='Netchan_FragSend', args=fragsend, orig_regs={'eax': 0}, out=TRACEOUT + [(CHAN + 0x1FA4, 0x28, 'bytes'), (NODES, 0x40, 'bytes')], n=500),
    dict(orig=0x06A8D0, new='Netchan_AddBufferToList', args=addbuf, orig_regs={'ecx': 0, 'edx': 1}, out=NODEOUT + [(SCRATCH + 0x100, 4, 'bytes'), (SCRATCH + 0x200, 8, 'bytes')], n=1000),
    dict(orig=0x06A160, new='Netchan_FindBufferById', args=findbuf, orig_regs={'ebx': 0, 'esi': 1}, ret='eax',
         out=TRACEOUT + NODEOUT + [(SCRATCH + 0x100, 4, 'bytes'), (SCRATCH + 0xC000, 8, 'bytes'), (SCRATCH + 0xC00C, 0x648 - 0xC, 'bytes')], n=1000),
    dict(orig=0x06AD10, new='Netchan_FlushIncoming', args=flushin, orig_regs={'ebx': 0, 'edi': 1}, out=TRACEOUT + [(CHAN + 0x1FD4, 16, 'bytes'), (0x6BA584, 16, 'bytes'), (0x748404, 4, 'bytes')], n=300),
]
def copynormal(r, u):
    clear_trace(u); stub(u, 0x22C609, 1, ['s0']); patch_printf(u)
    n = r.randrange(0, 4)
    for j in range(n):
        p = NODES + 0x100 * j; ln = r.choice([0, 4, 8, 5, 13, 0x20])
        u.mem_write(p, I(NODES + 0x100 * (j + 1) if j + 1 < n else 0, 0, 0, 0, p + r.choice([0x40, 0x41]), 0x80, ln))
        u.mem_write(p + 0x40, bytes(r.randrange(256) for _ in range(0x40)))
    u.mem_write(CHAN + 0x1FD4, I(NODES if n else 0, 0x99, r.choice([0, 1, 1]), 0x88))
    u.mem_write(0x6BA584, I(r.choice([0, 2, 3]))); u.mem_write(0x6BA590, I(r.choice([0, 1, 3]))); u.mem_write(0x748404, I(5, 0)); u.mem_write(0x748524, I(1))
    return [CHAN]
CASES += [dict(orig=0x06AD60, new='Netchan_CopyNormalFragments', args=copynormal, ret='eax', out=TRACEOUT + PRINTOUT + [(CHAN + 0x1FD4, 16, 'bytes'), (0x6BA580, 0x20, 'bytes'), (0x6BA600, 0x100, 'bytes'), (0x748404, 4, 'bytes'), (0x748524, 4, 'bytes')], n=500)]
def canpacket(r, u):
    rt = r.uniform(0, 100); u.mem_write(0x6CE040, D(rt)); cvar(u, 0x3786D4, r.choice([0.0, 1.0]))
    ch = r.choice([CHAN, 0x7812E8])
    u.mem_write(ch + 4, I(r.choice([1, 3]))); u.mem_write(ch + 0x30, D(rt + r.choice([-1, 0, 1])))
    return [ch]
def completion(r, u):
    clear_trace(u); patch_printf(u); stub(u, 0x03B970, 1, ['r:edi'])
    ch = r.choice([CHAN, 0x7812E8]); st = r.randrange(2)
    n = r.randrange(0, 5)
    for j in range(n):
        u.mem_write(NODES + 0x20 * j, I(NODES + 0x20 * (j + 1) if j + 1 < n else 0, (r.choice([j + 1, j + 1, j + 2]) << 16) | n))
    u.mem_write(ch + 0x1FD4, I(0, 0, 0, 0)); u.mem_write(ch + 0x1FD4 + 4 * st, I(NODES if n else 0))
    return [ch, st, r.choice([n, n + 1])]
def validate(r, u):
    v = lambda lim: r.choice([0, lim, lim + 1, -1, r.randrange(lim)])
    u.mem_write(SCRATCH + 0x100, I(r.choice([0, 1]), r.choice([0, 1])))
    u.mem_write(SCRATCH + 0x110, struct.pack('<2I', *[(r.choice([1, 25000, 25001, 65535]) << 16) | r.choice([1, 25000, 25001]) for _ in range(2)]))
    u.mem_write(SCRATCH + 0x120, I(v(0x4000), v(0x4000))); u.mem_write(SCRATCH + 0x130, I(v(0x800), v(0x800)))
    return [SCRATCH + 0x100, SCRATCH + 0x110, SCRATCH + 0x120, SCRATCH + 0x130]
CASES += [
    dict(orig=0x069730, new='Netchan_CanPacket', args=canpacket, orig_regs={'ecx': 0}, ret='eax', out=[(CHAN + 0x30, 8, 'bytes'), (0x781318, 8, 'bytes')], n=300),
    dict(orig=0x06A1D0, new='Netchan_CheckForCompletion', args=completion, out=TRACEOUT + PRINTOUT + [(CHAN + 0x1FD4, 16, 'bytes'), (0x7812E8 + 0x1FD4, 16, 'bytes')], n=500),
    dict(orig=0x06A240, new='Netchan_Validate', args=validate, orig_regs={'eax': 1, 'edx': 2, 'ecx': 3}, ret='eax', n=1000),
]
