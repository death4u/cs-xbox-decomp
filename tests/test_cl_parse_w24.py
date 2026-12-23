"""w24: client message parsing (cl_parse.c) continued"""
import struct
from difftest import SCRATCH
from w11util import *
from w5util import patch_printf, PRINTOUT, patch_reglog
from w4util import jmp, sym, patch_heap, patch_log, CALLLOG
from test_cl_parse_w21 import _fresh, I, F, HEAPOUT
SB = SCRATCH + 0x500
def sbuf(r, u, size=0x400, cur=None, flags=0):
    u.mem_write(SB, I(0, flags, SCRATCH + 0x600, size, r.choice([0, 5, 0x30]) if cur is None else cur))
    u.mem_write(SCRATCH + 0x600, bytes(r.randrange(256) for _ in range(size)))
SBOUT = [(SB, 0x14, 'bytes'), (SCRATCH + 0x600, 0x400, 'bytes')]
CNAMES = [b'models/player.mdl', b'sound/x.wav', b'quux.mdl', b'a', b'', b'x' * 300, b'w' * 259, b'v' * 258]
def consist(r, u):
    patch_printf(u, 0x040790, 0x05BD30); stub(u, 0x041C70, 'w24_md5'); stub(u, 0x092880, 'w24_bounds')
    u.mem_write(0x749E54, I(r.choice([0, 1, 1, 1])))
    n = r.randrange(0, 6); u.mem_write(0x778A2C, I(n)); u.mem_write(0x74A058, I(r.randrange(1 << 31)))
    for i in range(n):
        nm = SCRATCH + 0x2000 + 0x200 * i
        name = r.choice(CNAMES); snd = r.choice([0, 1]) if len(name) < 250 else 0   # Q_snprintf leaves a truncated name unterminated
        u.mem_write(nm, name + b'\0')
        u.mem_write(0x77322C + 0x2C * i, I(nm, snd, r.randrange(4096), r.randrange(1 << 31), r.choice([0, 1, 2, 3, 0, 1, 4])))
    sbuf(r, u, cur=r.choice([0, 5, 0x30, 0x3F8]), flags=r.choice([0, 0, 1]))
    return [SB]
CASES = [
    dict(orig=0x02CFA0, new='CL_SendConsistencyInfo', args=_fresh(consist), orig_regs={'ebx': 0}, out=PRINTOUT + SBOUT + [(0x749E54, 4, 'bytes'), (0x77322C, 0x2C * 6, 'bytes'), (0x4319C0, 12, 'bytes')], n=300),
]
import w18util
from w18util import clear_trace, stubc, TRACEOUT, fld1
def regres(r, u):
    clear_trace(u); patch_printf(u, 0x0AC090); fld1(u, 0x0AC240)
    w18util.stub(u, 0x0C3B10, 1); w18util.stub(u, 0x0C4770, 2, logs=('r:edx',)); w18util.stub(u, 0x04F8D0, 3); w18util.stub(u, 0x033A50, 4)
    stubc(u, 0x02CED0, 'CL_PrecacheBSPModels', 5, logs=('eax',), clogs=('s0',))
    stubc(u, 0x02CFA0, 'CL_SendConsistencyInfo', 6, logs=('ebx',), clogs=('s0',))
    u.mem_write(0x785610, I(r.choice([0, 0, 0, 1]))); u.mem_write(0x784800, I(r.choice([0, 2, 2]))); u.mem_write(0x7812E0, I(r.choice([5, 1, 3, 4])))
    u.mem_write(0x371CDC, F(r.choice([0.0, 1.0]))); u.mem_write(0x785458, I(r.choice([0, 1]))); u.mem_write(0x785788, I(r.choice([0, 0, 1])))
    u.mem_write(SCRATCH + 0x100, b'maps/de_dust.bsp\0'); u.mem_write(0x77222C, I(r.choice([SCRATCH + 0x100] * 5 + [0])))
    u.mem_write(0x551890, I(SCRATCH + 0x1000)); u.mem_write(0x77F7C0, I(r.randrange(-1 << 31, 1 << 31))); u.mem_write(0x74A058, I(r.randrange(1 << 31)))
    u.mem_write(0x551D9C, I(7))
    sbuf(r, u, cur=r.choice([0, 5, 0x30, 0x3F8]))
    return [SB]
CASES += [
    dict(orig=0x02D350, new='CL_RegisterResources', args=_fresh(regres), orig_regs={'eax': 0}, out=PRINTOUT + SBOUT + TRACEOUT + [(0x785610, 4, 'bytes'), (0x778A68, 4, 'bytes'), (SCRATCH + 0x170C, 4, 'bytes'), (0x551D9C, 4, 'bytes')], n=300),
]
RES = SCRATCH + 0x2000
RNAMES = [b'maps/de_dust.bsp', b'*1', b'../evil.cfg', b'sound/a.wav', b'models/x.mdl', b'x.dll', b'abc.txt', b'gfx/m.tga', b'']
def batch(r, u):
    clear_trace(u); patch_printf(u); patch_heap(u)
    ret_imm(u, 0x03F500, r.choice([-1, -1, 0, 100]))
    w18util.stub(u, 0x0590B0, 1, logs=('z0',), rets=[r.choice([0, 1]) for _ in range(8)])
    stubc(u, 0x0282E0, 'CL_PrecacheResources', 2, rets=(r.choice([0, 1, 1]),))
    stubc(u, 0x02D350, 'CL_RegisterResources', 3)
    stub(u, 0x06A910, 'w24_frag'); patch_reglog(u, 0x06A880, 0, 'eax')
    u.mem_write(0x7812E0, I(r.choice([5, 5, 3, 1]))); u.mem_write(0x371B10, F(r.choice([0.0, 1.0, 1.0]))); u.mem_write(0x371B4C, F(r.choice([0.0, 1.0])))
    u.mem_write(0x785788, I(r.choice([0, 0, 1]))); u.mem_write(0x785458, I(0))
    u.mem_write(0x781344, I(0x1234, 0, SCRATCH + 0x200, 0x40, r.choice([0, 0, 3]))); u.mem_write(SCRATCH + 0x200, b'abcdef')
    for head, base, k in ((0x749D44, RES + 0x1000, r.randrange(0, 3)), (0x749DCC, RES, r.randrange(0, 9))):
        nodes = [base + 0x90 * i for i in range(k)]; ring = [head] + nodes
        for i, a in enumerate(nodes):
            u.mem_write(a, (r.choice(RNAMES) + bytes(64))[:63]); u.mem_write(a + 0x40, I(r.randrange(7)))
            u.mem_write(a + 0x4C, bytes([r.choice([2, 2, 2, 0, 10, 6])]) + bytes(r.randrange(256) for _ in range(16)))
        for i, a in enumerate(ring): u.mem_write(a + 0x80, I(ring[(i + 1) % len(ring)], ring[i - 1]))
    if r.random() < 0.1: u.mem_write(0x749DCC + 0x80, I(0))
    return []
CASES += [
    dict(orig=0x02D580, new='CL_BatchUploadRequest', args=_fresh(batch), out=PRINTOUT + TRACEOUT + [(RES, 0x1400, 'bytes'), (0x749D44, 0x110, 'bytes'), (0x781344, 0x14, 'bytes')] + HEAPOUT, n=400),
]
def startdl(r, u):
    clear_trace(u); fld1(u, 0x0AC240); stubc(u, 0x02D580, 'CL_BatchUploadRequest', 1)
    u.mem_write(0x371CDC, F(r.choice([0.0, 1.0]))); u.mem_write(0x6CE040, struct.pack('<d', r.uniform(0, 1e5)))
    u.mem_write(0x78559C, bytes(r.randrange(256) for _ in range(0x80))); u.mem_write(0x551F9C, I(5)); u.mem_write(0x7812E0, I(3))
    k = r.randrange(0, 9); nodes = [RES + 0x90 * i for i in range(k)]; ring = [0x749DCC] + nodes
    for i, a in enumerate(nodes): u.mem_write(a + 0x40, I(r.randrange(6), r.randrange(3), r.randrange(10000)))
    for i, a in enumerate(ring): u.mem_write(a + 0x80, I(ring[(i + 1) % len(ring)], ring[i - 1]))
    return [r.choice([0, 1])]
CASES += [
    dict(orig=0x02D800, new='CL_StartResourceDownloading', args=_fresh(startdl), out=TRACEOUT + [(0x78559C, 0x80, 'bytes'), (0x551F9C, 4, 'bytes'), (0x7812E0, 4, 'bytes'), (0x785590, 4, 'bytes')], n=200),
]
MNAMES = [b'models/a.mdl', b'models/b.mdl', b'sound/x.wav', b'maps/de_dust.bsp', b'xmodels/c.mdl', b'gfx.tga']
def consinfo(r, u):
    patch_printf(u, 0x040790, 0x05BD30, 0x0AC090); fld1(u, 0x0AC240)
    u.mem_write(0x371CDC, F(r.choice([0.0, 1.0]))); u.mem_write(0x74A058, I(r.randrange(1 << 31)))
    u.mem_write(0x778A2C, I(r.choice([0, 3, 510, 512]))); u.mem_write(0x749E54, I(7))
    nm = 3; u.mem_write(0x551984, I(nm))
    for i in range(nm): u.mem_write(0x6E88E0 + 0x188 * i, MNAMES[i] + b'\0')
    k = r.randrange(1, 9); nodes = [RES + 0x90 * i for i in range(k)]; ring = [0x749DCC] + nodes
    u.mem_write(0x749DCC, bytes(0x80))
    for i, a in enumerate(nodes):
        u.mem_write(a, (r.choice(MNAMES) + bytes(64))[:63]); u.mem_write(a + 0x40, I(r.choice([0, 2, 2, 4])))
        u.mem_write(a + 0x5E, bytes(32) if r.random() < 0.4 else bytes(32 - 1) + b'\x01' if r.random() < 0.2 else bytes(r.randrange(256) for _ in range(32)))
    for i, a in enumerate(ring): u.mem_write(a + 0x80, I(ring[(i + 1) % len(ring)], ring[i - 1]))
    b = Bits().put(r.choice([0, 1, 1, 1]), 1)
    last = 0
    for j in range(r.randrange(0, 6)):
        b.put(1, 1)
        if r.random() < 0.6: d = r.randrange(0, 4); b.put(1, 1).put(d, 5)
        else: b.put(0, 1).put(r.randrange(0, 2 * k + 2), 10)
    b.put(0, 1)
    set_msg(u, b.bytes() + bytes(8), bitreading=True)
    return []
CASES += [
    dict(orig=0x02D960, new='CL_ParseConsistencyInfo', args=_fresh(consinfo), out=PRINTOUT + MSGOUT + [(0x749E54, 4, 'bytes'), (0x778A2C, 4, 'bytes'), (0x77322C, 0x2C * 8, 'bytes'), (0x77322C + 0x2C * 509, 0x2C * 3, 'bytes'), (0x438C38, 12 * 8, 'bytes'), (0x6E88E0, 0x188 * 8, 'bytes'), (0x551984, 4, 'bytes'), (RES, 0x90 * 9, 'bytes')], n=400),
]
def reslist(r, u):
    clear_trace(u); patch_printf(u, 0x040790, 0x0AC090); fld1(u, 0x0AC240); patch_heap(u)
    stubc(u, 0x02D960, 'CL_ParseConsistencyInfo', 1); stubc(u, 0x02D800, 'CL_StartResourceDownloading', 2, logs=('s0',))
    u.mem_write(0x371CDC, F(r.choice([0.0, 1.0])))
    k = r.randrange(0, 3); nodes = [RES + 0x90 * i for i in range(k)]; ring = [0x749DCC] + nodes
    for i, a in enumerate(ring): u.mem_write(a + 0x80, I(ring[(i + 1) % len(ring)], ring[i - 1]))
    if r.random() < 0.1: u.mem_write(0x749DCC + 0x80, I(0, 0))
    b = Bits(); n = r.randrange(0, 5); b.put(n, 12)
    for j in range(n):
        b.put(r.randrange(16), 4)
        nm = r.choice([b'abc', b'', b'models/player/x.mdl', b'y' * 70])
        for c in nm: b.put(c, 8)
        b.put(0, 8).put(r.randrange(4096), 12).put(r.randrange(1 << 24), 24).put(r.randrange(8), 3)
        for q in range(48): b.put(r.randrange(256), 8)   # md5 and/or reserved (or the next resource)
    data = b.bytes() + bytes(r.randrange(256) for _ in range(40)) + bytes(600)   # not truncated: past the end MSG_ReadBits returns 1 (an endless name)
    set_msg(u, data, bitreading=False)
    u.mem_write(0x748404, I(0))
    return []
CASES += [
    dict(orig=0x02DC00, new='CL_ParseResourceList', args=_fresh(reslist), out=PRINTOUT + MSGOUT + TRACEOUT + HEAPOUT + [(0x749DCC, 0x88, 'bytes'), (0x425BF8, 0x100, 'bytes')], n=400),
]
def remcust(r, u):
    clear_trace(u)
    w18util.stub(u, 0x22C609, 1, logs=('s0',)); w18util.stub(u, 0x053160, 2, logs=('esi',)); w18util.stub(u, 0x0C9020, 3, logs=('eax',))
    w18util.stub(u, 0x0C9080, 4, logs=('s0',), rets=[r.choice([0, 1]) for _ in range(20)])
    u.mem_write(0x7812E0, I(r.choice([5, 3])))
    pl = r.randrange(17); head = 0x779384 + 0x24C * pl
    n = r.randrange(0, 5); nodes = [RES + 0xB0 * i for i in range(n)]
    chain = [head] + nodes
    for i, a in enumerate(chain):
        if i: u.mem_write(a, I(r.choice([0, 1, 1]))); u.mem_write(a + 0x44, I(r.choice([3, 3, 0])))
        if i: u.mem_write(a + 0x98, I(r.choice([0, RES + 0x800 + 0x40 * i]), r.choice([0, 0x5550 + i])))
        u.mem_write(a + 0xA0, I(chain[i + 1] if i + 1 < len(chain) else 0))
        wad = RES + 0x800 + 0x40 * i; u.mem_write(wad, I(0x6660 + i, RES + 0x1000, r.randrange(0, 4), 0, 0x7770 + i))
    rem = r.choice(nodes + [0x1234]) if nodes else 0x1234
    if r.random() < 0.2 and n >= 2: u.mem_write(nodes[-1] + 0xA0, I(nodes[0])) if False else None
    return [pl, rem]
CASES += [
    dict(orig=0x02DEA0, new='CL_RemoveCustomization', args=_fresh(remcust), out=TRACEOUT + [(RES, 0xB0 * 5, 'bytes'), (0x779384, 0x24C * 17, 'bytes')], n=300),
]
def parsecust(r, u):
    clear_trace(u); patch_printf(u, 0x040790, 0x05BD30); patch_heap(u)
    w18util.stub(u, 0x22C609, 1, logs=('s0',)); w18util.stub(u, 0x0590B0, 2, logs=('z0',), rets=(r.choice([0, 1]),))
    w18util.stub(u, 0x03D620, 3, logs=('s0', 's2', 's3', 's4', 's5'))
    stubc(u, 0x02DEA0, 'CL_RemoveCustomization', 4, logs=('s0', 's1')); stubc(u, 0x02D800, 'CL_StartResourceDownloading', 5, logs=('s0',))
    u.mem_write(0x7812E0, I(r.choice([5, 3]))); u.mem_write(0x371B10, F(r.choice([0.0, 1.0, 1.0]))); u.mem_write(0x371B4C, F(r.choice([0.0, 1.0])))
    for i, a in enumerate([0x749DCC]): u.mem_write(a + 0x80, I(a, a))
    md5 = bytes(r.randrange(256) for _ in range(16))
    pl = r.choice([0, 3, 16, 17, 200])
    for p in range(17):
        n = r.randrange(0, 3); base = SCRATCH + 0x3000 + p * 0x200
        u.mem_write(0x7791F0 + 0x24C * p + 0x234, I(base if n else 0))
        for i in range(n):
            u.mem_write(base + 0xA8 * i + 0x44, I(r.randrange(4))); u.mem_write(base + 0xA8 * i + 0x51, md5 if r.random() < 0.3 else bytes(16))
            u.mem_write(base + 0xA8 * i + 0xA0, I(base + 0xA8 * (i + 1) if i + 1 < n else 0))
    data = bytes([pl, r.randrange(4)]) + r.choice([b'logo', b'', b'z' * 80]) + b'\0' + I(r.randrange(-5, 5000), r.randrange(1 << 31)) + bytes([r.choice([4, 6, 0, 0xFF])]) + md5
    set_msg(u, data[:r.choice([len(data)] * 5 + [r.randrange(len(data))])], bitreading=False)
    return []
CASES += [
    dict(orig=0x02DFE0, new='CL_ParseCustomization', args=_fresh(parsecust), out=PRINTOUT + MSGOUT + TRACEOUT + HEAPOUT + [(0x749DCC, 0x88, 'bytes')], n=400),
]
def realloc(r, u):
    clear_trace(u); patch_printf(u, 0x040790, 0x0AC090)
    w18util.stub(u, 0x22D86A, 2, logs=('s0',), rets=(0x01000000,)); u.mem_write(0x01000000, b'\x55' * 0x10000); u.mem_write(0x01200000, b'\x55' * 0x10000)
    w18util.stub(u, 0x093180, 1, logs=('ebx', 'm:0x749D40'))
    u.mem_write(0x551890, I(r.choice([0, 0x1234]))); u.mem_write(0x371CF0, I(r.choice([2, 4, 1])))
    u.mem_write(0x74A2A0, bytes(r.randrange(1, 256) for _ in range(0x1B60 * 5)))
    return [r.choice([1, 16, 32, 0])]   # <= 0 entities: Sys_Error does not return
CASES += [
    dict(orig=0x02E2E0, new='CL_ReallocateDynamicData', args=_fresh(realloc), orig_regs={'eax': 0}, out=PRINTOUT + TRACEOUT + [(0x01000000, 0x10000, 'bytes'), (0x01200000, 0x10000, 'bytes'), (0x74A2A0, 0x1B60 * 5, 'bytes'), (0x749D40, 4, 'bytes'), (0x551890, 4, 'bytes')], n=50),
]
def gamedir(r, u):
    clear_trace(u); patch_printf(u)
    w18util.stub(u, 0x028F20, 1); w18util.stub(u, 0x05C9D0, 2, logs=('s0',))
    u.mem_write(0x5EF7C0, I(r.choice([0, 1])))
    u.mem_write(0x7481E0, r.choice([b'D:\\cstrike', b'cstrike', b'/x/valve', b'']) + b'\0')
    u.mem_write(SCRATCH + 0x200, r.choice([b'cstrike', b'CSTRIKE', b'valve', b'', b'cstrike2']) + b'\0')
    return [r.choice([SCRATCH + 0x200] * 5 + [0])]
CASES += [
    dict(orig=0x02E3A0, new='CL_CheckGameDirectory', args=_fresh(gamedir), orig_regs={'esi': 0}, out=PRINTOUT + TRACEOUT, n=200),
]
def preload(r, u):
    clear_trace(u); patch_printf(u); patch_heap(u); stub(u, 0x22E1E7, 'w24_realloc')
    w18util.stub(u, 0x0790D0, 1, logs=('z0',), rets=[r.choice([0, 1, 1]) for _ in range(30)])
    u.mem_write(0x7481E0, r.choice([b'D:\\cstrike', b'cstrike']) + b'\0')
    maps = [b'de_dust', b'cs_office', b'de_aztec', b'as_oilrig', b'x' * 40]
    cyc = b' '.join(r.choice(maps) + r.choice([b'', b'\n', b'\r\n', b' ', b'//c\n']) for _ in range(r.randrange(0, 8)))
    if r.random() < 0.1: cyc = b''
    u.mem_write(SCRATCH + 0x200, cyc + b'\0'); u.mem_write(SCRATCH + 0x100, r.choice(maps) + b'\0')
    u.mem_write(SCRATCH + 0x80, I(0x5555))
    return [SCRATCH + 0x80, SCRATCH + 0x200, SCRATCH + 0x100]
CASES += [
    dict(orig=0x02E440, new='CL_BuildMapPreloadList', args=_fresh(preload), ret='eax', out=PRINTOUT + TRACEOUT + [(0x0C00C000, 0x2000, 'bytes'), (0x0C00FFFC, 4, 'bytes'), (SCRATCH + 0x80, 4, 'bytes'), (0x747DC0, 64, 'bytes')], n=300),
]
def baseline(r, u):
    clear_trace(u); patch_printf(u, 0x040790, 0x05BD30)
    u.mem_write(SCRATCH + 0x40, I(0xE1, 0xE2, 0xE3))
    w18util.stub(u, 0x046070, 1, logs=('r:ecx',), rets=(SCRATCH + 0x40, SCRATCH + 0x44, SCRATCH + 0x48))
    stub(u, 0x0448F0, 'w24_parsedelta')
    u.mem_write(0x551890, I(SCRATCH + 0x100000)); u.mem_write(0x778A70, I(r.randrange(0, 30))); u.mem_write(0x749D40, I(900))
    u.mem_write(0x778A5C, I(r.choice([1, 16, 32]))); u.mem_write(0x37A5B8, I(r.randrange(-2, 2))); u.mem_write(0x778A30, I(77))
    u.mem_write(0x77B8FC, b'\x77' * 0x3EC0)
    b = Bits()
    for j in range(r.randrange(1, 8)):
        b.put(r.choice([0, 1, 5, 16, 17, 33, r.randrange(40)]), 11).put(r.randrange(4), 2).put(r.randrange(256), 8)
    b.put(0xFFFF, 16).put(n := r.randrange(0, 64), 6)
    for j in range(n): b.put(r.randrange(256), 8)
    set_msg(u, b.bytes() + bytes(8), bitreading=False)
    return []
CASES += [
    dict(orig=0x02EF00, new='CL_ParseBaseline', args=_fresh(baseline), out=PRINTOUT + MSGOUT + TRACEOUT + [(SCRATCH + 0x100000, 0x74C * 40, 'bytes'), (0x77B8FC, 0x3EC0, 'bytes'), (0x77F7BC, 4, 'bytes'), (0x778A30, 4, 'bytes'), (0x37A5B8, 4, 'bytes'), (0x526AE8, 64, 'bytes'), (0x778A70, 4, 'bytes')], n=300),
]
def small(r, u):
    """state for the small svc_ handlers: a message of random bytes and strings, callees traced"""
    clear_trace(u); patch_printf(u, 0x040790, 0x05BD30, 0x05BC40)
    w18util.stub(u, 0x03DF70, 1, logs=('s0', 'z1')); w18util.stub(u, 0x055180, 2, logs=('r:esi',)); w18util.stub(u, 0x03B970, 3, logs=('r:edi',))
    w18util.stub(u, 0x02E780, 4); w18util.stub(u, 0x0242F0, 5, logs=('s0', 's1', 'm:0x785628')); w18util.stub(u, 0x025BF0, 6); w18util.stub(u, 0x02FCC0, 7, logs=('r:edx',))
    for a in (0x6CE240, 0x6CE278, 0x6CE288, 0x778A64, 0x74A25C, 0x74A27C, 0x785628): u.mem_write(a, I(0x55))
    u.mem_write(0x6CE2CC, I(r.choice([0, 1, 5]))); u.mem_write(0x552B9D, b'\x07'); u.mem_write(0x377D00, F(0.5))
    u.mem_write(0x74A120, F(r.uniform(-360, 360), r.uniform(-360, 360), r.uniform(-360, 360)))
    u.mem_write(0x781320, I(r.randrange(1 << 20))); u.mem_write(0x371CF0, I(r.choice([64, 32, 3])))
    data = r.choice([I(46), I(r.randrange(100)), b'hello %s %d\0', b'\0', bytes(r.randrange(256) for _ in range(6))])
    set_msg(u, data[:r.choice([len(data)] * 4 + [r.randrange(len(data) + 1)])], bitreading=False)
    return []
SMALLOUT = PRINTOUT + MSGOUT + TRACEOUT + [(0x6CE240, 4, 'bytes'), (0x6CE278, 4, 'bytes'), (0x6CE288, 4, 'bytes'), (0x778A64, 4, 'bytes'), (0x74A25C, 4, 'bytes'),
    (0x74A27C, 4, 'bytes'), (0x785628, 4, 'bytes'), (0x6CE2CC, 4, 'bytes'), (0x552B9D, 1, 'bytes'), (0x377D00, 4, 'bytes'), (0x74A120, 12, 'bytes'), (0x74A2A0, 0x1B60 * 64, 'bytes')]
for a, n in [(0x030910, 'CL_Parse_Disconnect'), (0x030940, 'CL_Parse_Version'), (0x030A00, 'CL_Parse_SetView'), (0x030A50, 'CL_Parse_Print'), (0x030A70, 'CL_Parse_CenterPrint'),
             (0x030A80, 'CL_Parse_StuffText'), (0x030A90, 'CL_Parse_ServerInfo'), (0x030BD0, 'CL_Parse_AddAngle'), (0x030D40, 'CL_Parse_StopSound'), (0x030DA0, 'CL_Parse_SetPause'),
             (0x031030, 'CL_Parse_Intermission'), (0x031060, 'CL_Parse_Finale'), (0x031090, 'CL_Parse_Cutscene'), (0x0310C0, 'CL_Parse_PacketEntities'),
             (0x0310E0, 'CL_Parse_DeltaPacketEntities'), (0x031100, 'CL_Parse_Choke'), (0x030ED0, 'CL_Parse_Restore')]:
    CASES.append(dict(orig=a, new=n, args=_fresh(small), out=SMALLOUT, n=60))
