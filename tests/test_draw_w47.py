"""w47: draw.c / decals wad caches (042DC0-0435E0)"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake
from w8util import W8Stubs
from w14util import Strs
from w26util import printf_stub, PBUF_OUT
from w34util import FakeFS, Heap, HEAP_OUT, WBUF_OUT
CASES = []
NAMES = 0x742FC0
NAMES_OUT = (NAMES, 256 * 16, 'bytes')
WAD = SCRATCH + 0x5000
CACHE = SCRATCH + 0x5100
RAW = SCRATCH + 0x6000
def _init(r, u):
    s = Strs(u); st = W8Stubs(u); FakeFS(st, u, files={'decals.wad': b'x' * r.choice([0, 12, 500])})
    printf_stub(st, u, 0x0AC090); st.add(0x042C50, ['s0', 'edx', 's1$', 'ecx', 's2'])
    return [s.add(r.choice(['decals.wad', 'nothere.wad'])), r.choice([16, 512]), WAD]
CASES.append(dict(orig=0x042DC0, new='Draw_CacheWadInit', args=_init, orig_regs={'edi': 0}, out=[PBUF_OUT, logout(8)], n=30))
def rawwad(r, u):
    if r.random() < 0.4:   # a valid one-lump logo wad
        datalen = 0x40; body = bytes(r.randrange(256) for _ in range(datalen))
        data = b'WAD3' + struct.pack('<ii', 1, 12 + datalen) + body + struct.pack('<iiibbbb', 12, datalen, datalen, 0x43, 0, 0, 0) + b'Logo'.ljust(16, b'\0')
        u.mem_write(RAW, data); return RAW, len(data)
    numlumps = r.choice([1, 1, 1, 1, 2, 0])
    datalen = r.choice([0x40, 0x100])
    infotableofs = r.choice([12 + datalen, 12 + datalen, 0, -5])
    size = infotableofs + 32 * numlumps + r.choice([0, 0, 0, 0, 4])
    ident = r.choice([b'WAD3', b'WAD3', b'WAD3', b'WAD2', b'XAD3'])
    hdr = ident + struct.pack('<ii', numlumps, infotableofs)
    body = bytes(r.randrange(256) for _ in range(datalen))
    lumps = b''
    for i in range(max(numlumps, 1)):
        fp = r.choice([12, 12, 12, 4, 30])
        ds = r.choice([datalen, datalen, 0, -1, datalen + 50])
        sz = r.choice([ds, ds, ds, ds + 1])
        name = r.choice([b'LOGO', b'{logo', b'abcdefghijklmnop'])[:16].ljust(16, b'\0')
        lumps += struct.pack('<iiibbbb', fp, ds, sz, 0x43, 0, 0, 0) + name
    data = hdr + body + lumps
    u.mem_write(RAW, data)
    return RAW, size
def _custom(r, u):
    st = W8Stubs(u); printf_stub(st, u, 0x040790); Heap(st, u)
    st.add(0x0C91D0, ['eax$'], eax=SCRATCH + 0x5800)
    u.mem_write(WAD, b'\xEE' * 0x24)
    raw, size = rawwad(r, u)
    return [r.choice([16, 4]), WAD, raw, size]
WAD_OUT = [(WAD, 0x24, 'bytes'), HEAP_OUT(0x400), PBUF_OUT, logout(8)]
CASES.append(dict(orig=0x042E20, new='Draw_CustomCacheWadInit', args=_custom, orig_regs={'edx': 2, 'ecx': 3}, ret='eax', out=WAD_OUT, n=200))
def _setname(r, u):
    s = Strs(u); u.mem_write(NAMES, bytes(r.randrange(1, 256) for _ in range(256 * 16)))
    return [r.choice([0, 5, 255, 256, 300]), s.add(r.choice(['', '{blood1', 'x' * 14, 'y' * 15, 'z' * 16, 'w' * 30]))]
CASES.append(dict(orig=0x0430C0, new='Draw_DecalSetName', args=_setname, orig_regs={'eax': 0, 'ecx': 1}, out=[NAMES_OUT], n=100))
DNAMES = ['', '{blood1', '{blood', '{bigblood1', '{yblood1', '{scorch1', '}lambda', 'x' * 15]
def names(r, u):
    for i in range(256): u.mem_write(NAMES + 16 * i, r.choice(DNAMES).encode().ljust(16, b'\0'))
def _dindex(r, u):
    st = W8Stubs(u); names(r, u); printf_stub(st, u, 0x0AC090)
    wr(u, 0x551930, 'I', WAD); st.add(0x043CF0, ['eax', 's0$'], eax=r.randrange(100))
    wr(u, 0x5EF7C0, 'i', r.choice([0, 1])); wr(u, 0x3796D4, 'f', r.choice([0.0, 1.0, float('nan')]))
    return [r.randrange(256)]
CASES.append(dict(orig=0x043110, new='Draw_DecalIndex', args=_dindex, ret='eax', out=[PBUF_OUT, logout(4)], n=150))
def _dtex(r, u):
    st = W8Stubs(u); printf_stub(st, u, 0x0AC090); wr(u, 0x551930, 'I', WAD)
    st.add(0x043790, ['s0', 'ecx'], eax=0x1234).add(0x0438C0, ['s0', 's1', 's2', 'ecx'], eax=r.choice([0, 0x5678]))
    for p in range(17):
        base = 0x7791F0 + 0x24C * p
        u.mem_write(base + 0x104, ('player%d' % p).encode() + b'\0')
        c = SCRATCH + 0x7000 + 0x100 * p
        wr(u, base + 0x194 + 0xA0, 'I', r.choice([0, c, c, c]))
        wr(u, c, 'i', r.choice([0, 1, 1])); wr(u, c + 4 + 0x48, 'i', r.randrange(1000))
        wr(u, c + 0x90, 'i', r.randrange(8)); wr(u, c + 0x98, 'II', r.choice([0, WAD, WAD]), r.choice([0, RAW, RAW]))
    return [r.choice([r.randrange(-17, 0), r.randrange(0, 50)])]
CASES.append(dict(orig=0x0431C0, new='Draw_DecalTexture', args=_dtex, orig_regs={'ecx': 0}, ret='eax', out=[PBUF_OUT, logout(4)], n=150))
def cachewad(r, u, count=None, cmax=None):
    cmax = cmax or r.choice([4, 8])
    count = r.randrange(cmax + 1) if count is None else count
    s = Strs(u, SCRATCH + 0x4000)
    wr(u, WAD, 'IIiiIiiIi', s.add('pldecal.wad'), CACHE, count, cmax, 0, 0, 0, 0, 0)
    u.mem_write(CACHE, b'\0' * 0x44 * 8)
    for i in range(count): u.mem_write(CACHE + 0x44 * i, r.choice(['00101', '00100', '01203', 'x']).encode() + b'\0')
CACHE_OUT = [(WAD, 0x24, 'bytes'), (CACHE, 0x44 * 8, 'bytes')]
def _byindex(r, u):
    st = W8Stubs(u); printf_stub(st, u, 0x0AC090); cachewad(r, u)
    return [WAD, r.choice([0, 1, 3]), r.choice([0, 1, 12])]
CASES.append(dict(orig=0x043250, new='Draw_CacheByIndex', args=_byindex, orig_regs={'edi': 0, 'ecx': 2}, ret='eax', out=CACHE_OUT + [PBUF_OUT], n=150))
def _fromname(r, u):
    s = Strs(u); names(r, u)
    return [s.add(r.choice(DNAMES + ['}blood1', 'nothing', 'x' * 20, '{blood1' + 'z' * 10]))]
CASES.append(dict(orig=0x043310, new='Draw_DecalIndexFromName', args=_fromname, ret='eax', n=150))
def _cdinit(r, u):
    st = W8Stubs(u); printf_stub(st, u, 0x040790); Heap(st, u); printf_stub(st, u, 0x0AC090)
    st.add(0x0C91D0, ['eax$'], eax=SCRATCH + 0x5800)
    u.mem_write(WAD, b'\xEE' * 0x24)
    raw, size = rawwad(r, u)
    return [WAD, raw, size, r.choice([0, 3, 16])]
CASES.append(dict(orig=0x0435E0, new='CustomDecal_Init', args=_cdinit, orig_regs={'eax': 0, 'edx': 1, 'ecx': 2}, ret='eax', out=WAD_OUT, n=200))
def _validate(r, u):
    st = W8Stubs(u); printf_stub(st, u, 0x040790); Heap(st, u); printf_stub(st, u, 0x0AC090)
    st.add(0x0C91D0, ['eax$'], eax=SCRATCH + 0x5800)
    st.add(0x0438C0, ['s0', 's1', 's2', 'ecx'], eax=r.choice([0, 0x5678])).add(0x043050, ['esi'])
    raw, size = rawwad(r, u)
    return [raw, size]
CASES.append(dict(orig=0x043560, new='CustomDecal_Validate', args=_validate, orig_regs={'ebx': 1}, ret='eax', out=[HEAP_OUT(0x400), PBUF_OUT, logout(10)], n=200))
