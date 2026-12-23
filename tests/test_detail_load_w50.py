"""w50: DetailTexture.cpp loading"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr
from w9util import heap, HEAPOUT
S = SCRATCH
PIX = S + 0x40000
CASES = []
def rd(u, a): return struct.unpack('<I', u.mem_read(a, 4))[0]
def _cd(r, u):
    heap(u); s = Stubs(u)
    fail = r.choice([0, 0, 0, 1, 2]); pitch = r.choice([128, 256]); bpp = r.choice([4, 4, 2])
    def enc(uc, regs, sp):
        fo, so = rd(uc, sp + 4 + 4 * 6), rd(uc, sp + 4 + 4 * 7)
        wr(uc, fo, 'I', 0x11223344); wr(uc, so, 'I', 0x55667788); return 0x1000
    s.add(0x30D310, ['eax', 'edx', 's0', 's1', 's2', 's3', 's4', 's5'], retn=32, fn=enc)
    st = {'k': 0}
    def xa(uc, regs, sp):
        k = st['k']; st['k'] += 1
        return 0 if (fail >> k) & 1 else (S + 0x30000 if k == 0 else 0x8C000000 | PIX)
    s.add(0x202E9A, ['s0', 's1'], retn=8, fn=xa); s.add(0x202F3A, ['s0', 's1'], retn=8)
    s.add(0x0AC090, ['s0$']); s.add(0x0B17C0, ['eax', 's0$', 's1']); s.add(0x30A3E0, ['eax'])
    def gld(uc, regs, sp):
        wr(uc, rd(uc, sp + 16), 'I', PIX); wr(uc, rd(uc, sp + 20), 'I', pitch)
    s.add(0x30D040, ['s0', 's1', 's2'], retn=32, fn=gld); s.add(0x2D0C85, ['s0'], retn=4, eax=bpp)
    wr(u, 0x5BD960, 'B', r.choice([0, 0, 0, 1])); u.mem_write(S + 0x30000, b'\0' * 0x20); u.mem_write(PIX, b'\0' * 0x2000)
    return []
CASES.append(dict(orig=0x0136A0, new='DetailTexture_CreateDefault', args=_cd, out=[(0x5BD960, 1, 'bytes'), (0x3A97D0, 4, 'bytes'), (S + 0x30000, 0x20, 'bytes'), (PIX, 0x2000, 'bytes'), logout(10)], n=100))
from test_mstring_w12 import Ctx, mstr, LONG
TXT = S + 0x42000; PP = S + 0x43000; STAT = S + 0x43010; OUTS = S + 0x43020; VARR = S + 0x44000
WORDS = [b'tex1', b'{blue', b'detail/rock01', b'8.5', b'12', b'a_b.c-d~e!f+g', b'-3', b'X', b'longtexturename_1234567890']
def text(r, eof=True):
    parts = []
    for i in range(r.choice([0, 1, 2, 4, 8, 12])):
        parts.append(r.choice([b' ', b'\t', b'\r\n', b'\n', b'  ']))
        if r.random() < 0.15: parts.append(b'// comment ' + r.choice(WORDS) + r.choice([b'\r\n', b'\n', b'']))
        parts.append(r.choice(WORDS) if r.random() < 0.95 else r.choice([b'#', b'$x', b'"q"']))
    parts.append(r.choice([b'\n', b'']))
    return b''.join(parts) + (b'\xff' if eof or r.random() < 0.8 else b'\0') + b'\0'
def _tok(r, u):
    heap(u); c = Ctx(r, u); u.mem_write(TXT, text(r)); mstr(c, OUTS)
    wr(u, PP, 'I', TXT + r.randrange(4)); wr(u, STAT, 'i', r.choice([1, 2, 3, 6, 7])); return [PP, STAT, OUTS]
CASES.append(dict(orig=0x0137D0, new='DT_GetToken', args=_tok, ret='eax_lo8', out=[(PP, 0x40, 'bytes'), (LONG, 0x1000, 'bytes')] + HEAPOUT, n=600))
def _parse(r, u):
    heap(u); s = Stubs(u); s.add(0x040790, ['s0$']); u.mem_write(TXT, text(r, False))
    n = r.choice([0, 0, 1, 3, 8]); k = r.randrange(n + 1) if n else 0
    for i in range(8): wr(u, VARR + 4 * i, 'I', r.getrandbits(32))
    wr(u, 0x552F68, 'IIII', 0, VARR if n else 0, VARR + 4 * k if n else 0, VARR + 4 * n if n else 0)
    return [TXT]
CASES.append(dict(orig=0x0139A0, new='DT_ParseDetailList', args=_parse, out=[(0x552F68, 16, 'bytes'), (VARR, 0x20, 'bytes'), logout(4)] + HEAPOUT, n=400))
from w9util import xapi
WAD = S + 0x45000; WP = S + 0x45800; HEADS = S + 0x46000; ENT = S + 0x47000
def _lm(r, u):
    heap(u); c = Ctx(r, u)
    body = text(r, False)[:-2] if r.random() < 0.8 else b''
    useWad = r.choice([0, 1, 1]); openOk = r.choice([0, 1, 1]); short = r.random() < 0.2
    fail = r.choice([0, 0, 0, 1]) ; handle = r.choice([0x4400, 0x4400, 0xFFFFFFFF])
    s = xapi(u, body, handle=handle, fail=fail)
    s.add(0x040790, ['s0$']); s.add(0x240860, ['s0']); s.add(0x110030, ['s0$'])
    u.mem_write(WAD, b'\0' * 0x2C4); wr(u, WAD + 0x238, 'I', len(body)); wr(u, WAD + 0x244, 'B', r.choice([0, 1]))
    wr(u, WAD + 0x230, 'IIII', 5, 6, len(body), 7); wr(u, WAD + 0x240, 'I', 9)
    wr(u, WP, 'I', WAD); wr(u, 0x552744, 'I', WP if useWad else 0)
    s.add(0x1FC6B0, ['edi', 's0$'], retn=4, eax=openOk)
    def rd_(uc, regs, sp):
        buf, n = struct.unpack('<II', uc.mem_read(sp + 4, 8)); k = n - 1 if short and n else n
        uc.mem_write(buf, body[:k]); return k
    s.add(0x1FC970, ['esi', 's1'], retn=8, fn=rd_)
    # old entries: k detailtex_t on the heap-like area, trees with only their heads
    k = r.choice([0, 1, 3])
    arr = ENT + 0x800
    for i in range(k):
        e = ENT + 0x60 * i; mstr(c, e); mstr(c, e + 0x1C); wr(u, arr + 4 * i, 'I', e if r.random() < 0.8 else 0)
    wr(u, 0x552F68, 'IIII', 0, arr if k else 0, arr + 4 * k if k else 0, arr + 4 * k if k else 0)
    for j, (m, nil) in enumerate(((0x552F50, 0x15), (0x552F5C, 0x2D))):
        h = HEADS + 0x40 * j; u.mem_write(h, b'\0' * 0x30); wr(u, h, 'III', h, h, h); wr(u, h + nil, 'B', 1)
        wr(u, m, 'III', 0, h, r.randrange(3))
    return [r.choice([0x552000, NAMEBUF])]
NAMEBUF = S + 0x45F00
def _lm2(r, u):
    a = _lm(r, u); u.mem_write(NAMEBUF, r.choice([b'de_dust\0', b'cs_italy2\0', b'x\0'])); return [NAMEBUF]
CASES.append(dict(orig=0x013C60, new='DetailTexture_LoadMap', args=_lm2, out=[(0x552F50, 0x28, 'bytes'), (HEADS, 0x80, 'bytes'), (WAD + 0x230, 0x18, 'bytes'), logout(12)] + HEAPOUT, n=300))
NAMES = [b'detail/rock', b'detail/sand', b'grass', b'detail/very_long_detail_name_01', b'metal']
TEXN = [b'{BLUE', b'C1A0_FLOOR', b'crete3', b'out_wall_long_texture_name']
NODES2 = S + 0x48000
def _ld(r, u):
    heap(u); c = Ctx(r, u); s = Stubs(u)
    s.add(0x0725E0, ['s0$', 's1', 's2', 's3', 's4'], eax=r.choice([0xFFFFFFFF, 7, 300]))
    s.add(0x040790, ['s0$', 's1$'])
    wr(u, 0x723268, 'I', r.choice([10, 1498, 1499, 1500])); wr(u, 0x377788, 'I', r.randrange(50))
    k = r.choice([0, 1, 3, 4]); arr = ENT + 0x800
    for i in range(k):
        e = ENT + 0x60 * i
        mstr(c, e, r.choice(TEXN)); mstr(c, e + 0x1C, r.choice(NAMES)); wr(u, e + 0x38, 'ffii', 2.0, 3.0, 0, 0)
        wr(u, arr + 4 * i, 'I', e)
    wr(u, 0x552F68, 'IIII', 0, arr if k else 0, arr + 4 * k if k else 0, arr + 4 * k if k else 0)
    # map<int, T*> empty; map<string, int> with some names in order (a degenerate right chain)
    h = HEADS; u.mem_write(h, b'\0' * 0x30); wr(u, h, 'III', h, h, h); wr(u, h + 0x15, 'B', 1); wr(u, 0x552F50, 'III', 0, h, 0)
    h2 = HEADS + 0x40; u.mem_write(h2, b'\0' * 0x30); wr(u, h2 + 0x2D, 'B', 1)
    names = sorted(r.sample(NAMES, r.randrange(len(NAMES) + 1)))
    nodes = [NODES2 + 0x30 * i for i in range(len(names))]
    for i, (a, nm) in enumerate(zip(nodes, names)):
        u.mem_write(a, b'\0' * 0x30); mstr(c, a + 0xC, nm, long=False if len(nm) < 16 else True)
        wr(u, a, 'III', h2, nodes[i - 1] if i else h2, nodes[i + 1] if i + 1 < len(nodes) else h2)
        wr(u, a + 0x28, 'I', 100 + i); wr(u, a + 0x2C, 'BB', 1, 0)
    wr(u, h2, 'III', nodes[0] if nodes else h2, nodes[0] if nodes else h2, nodes[-1] if nodes else h2)
    wr(u, 0x552F5C, 'III', 0, h2, len(nodes))
    nm = (r.choice(TEXN).lower() if r.random() < 0.7 else b'nothing') + b'\0'
    u.mem_write(NAMEBUF, nm)
    return [NAMEBUF, r.randrange(1, 4000)]
CASES.append(dict(orig=0x014040, new='DT_LoadDetailTexture', args=_ld, out=[(0x552F50, 0x28, 'bytes'), (0x723268, 4, 'bytes'), (0x377788, 4, 'bytes'), (ENT, 0x200, 'bytes'), (HEADS, 0x80, 'bytes'), (NODES2, 0x100, 'bytes'), logout(8)] + HEAPOUT, n=400))
import w3lib
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP, UC_X86_REG_ECX
def silent(u, addr, retn, fn):
    """addr -> ret(n) with fn(u, ecx, esp) giving eax; not logged (the stream calls only the original makes)"""
    if addr not in w3lib._patched: w3lib._patched[addr] = bytes(u.mem_read(addr, 5))
    u.mem_write(addr, (b'\xc2' + struct.pack('<H', retn)) if retn else b'\xc3'); w3lib.flush(u, addr, 5)
    def cb(uc, a, size, ud):
        e = fn(uc, {'ecx': uc.reg_read(UC_X86_REG_ECX)}, uc.reg_read(UC_X86_REG_ESP))
        if e is not None: uc.reg_write(UC_X86_REG_EAX, e)
    w3lib._hooks.append(u.hook_add(UC_HOOK_CODE, cb, begin=addr, end=addr))
FSO = S + 0x49000; FVT = S + 0x49100; HDRS = S + 0x49400; BITS = 0x0C800000
def _bump(r, u):
    heap(u); s = Stubs(u)
    failAt = r.choice([99, 99, 0, 5, 16]); memFail = r.choice([99, 99, 99, 3, 8])
    wr(u, 0x438C28, 'I', FSO); wr(u, FSO, 'I', FVT)
    for k, a in ((0x2C, 0x0C3F8100), (0x54, 0x0C3F8200), (0x30, 0x0C3F8300)): wr(u, FVT + k, 'I', a)
    st = {'o': 0, 'rd': 0, 'x': 0}
    def op(uc, regs, sp):
        k = st['o']; st['o'] += 1; return 0 if k == failAt else 0x7000 + k
    s.add(0x0C3F8100, ['ecx', 's0$', 's1$', 's2'], retn=12, fn=op)
    def rd_(uc, regs, sp):
        buf, n, f = struct.unpack('<III', uc.mem_read(sp + 4, 12)); st['rd'] += 1
        uc.mem_write(buf, bytes((st['rd'] * 7 + j) & 0xFF for j in range(min(n, 0x8000)))); return n
    s.add(0x0C3F8200, ['ecx', 's1', 's2'], retn=12, fn=rd_)
    s.add(0x0C3F8300, ['ecx', 's0'], retn=4)
    def enc(uc, regs, sp):
        fo, so = rd(uc, sp + 4 + 4 * 6), rd(uc, sp + 4 + 4 * 7)
        wr(uc, fo, 'I', 0x1234); wr(uc, so, 'I', 0x5678); return 0xAAAA
    s.add(0x30D310, ['eax', 'edx', 's0', 's1', 's2', 's3', 's4', 's5'], retn=32, fn=enc)
    def xa(uc, regs, sp):
        k = st['x']; st['x'] += 1
        if k // 2 == memFail and k % 2 == 1: return 0
        return HDRS + 0x20 * (k // 2) if k % 2 == 0 else 0x8C000000 | (BITS + 0x100 * k)
    s.add(0x202E9A, ['s0', 's1'], retn=8, fn=xa); s.add(0x202F3A, ['s0', 's1'], retn=8)
    s.add(0x0B17C0, ['eax', 's0$', 's1'])
    def gdesc(uc, regs, sp):
        lv = regs['ebx']; wr(uc, regs['esi'], 'IIIIIII', 0x28, 0, 0, 0, 0, 128 >> lv, 128 >> lv)
    s.add(0x30CFA0, ['edi', 'ebx'], fn=gdesc); s.add(0x30A3E0, ['eax'])
    def gld(uc, regs, sp):
        lv = rd(uc, sp + 12); wr(uc, rd(uc, sp + 16), 'I', BITS + 0x10000 * lv); wr(uc, rd(uc, sp + 20), 'I', 256 >> lv)
    s.add(0x30D040, ['s0', 's1', 's2'], retn=32, fn=gld); s.add(0x2D0C85, ['s0'], retn=4, eax=2)
    s.add(0x107E30, ['ebx*28', 's0*8'])
    s.add(0x2D0D01, ['s1', 's2', 's3', 's4', 's5', 's6', 's7', 's0*16'], retn=32)
    # the original's ostringstream (library code, replaced by sprintf in the C): stubs that build the same name
    sb = {'b': b''}
    def cat(uc, regs, sp):
        sb['b'] += bytes(uc.mem_read(rd(uc, sp + 8), 64)).split(b'\0')[0]; return rd(uc, sp + 4)
    def cati(uc, regs, sp):
        sb['b'] += str(struct.unpack('<i', uc.mem_read(sp + 8, 4))[0]).encode(); return rd(uc, sp + 4)
    def strf(uc, regs, sp):
        b = sb['b']; sb['b'] = b''; uc.mem_write(NAMEOUT, b + b'\0')
        wr(uc, regs['ecx'], 'II', 0, NAMEOUT); wr(uc, regs['ecx'] + 0x14, 'II', len(b), max(len(b), 16)); return regs['ecx']
    silent(u, 0x016730, 8, lambda uc, regs, sp: rd(uc, sp + 4)); silent(u, 0x018B10, 0, cat); silent(u, 0x016300, 8, cati)
    silent(u, 0x016870, 0, strf); silent(u, 0x016800, 0, lambda *a: None); silent(u, 0x22B60A, 0, lambda *a: None)
    u.mem_write(0x3A97D8, b'\0' * 0x44); u.mem_write(HDRS, b'\0' * 0x240); u.mem_write(BITS, b'\0' * 0x30000)
    return []
CASES.append(dict(orig=0x015EC0, new='Water_LoadBumpMap', args=_bump, ret='eax', out=[(0x3A97D8, 0x44, 'bytes'), (HDRS, 0x240, 'bytes'), (BITS, 0x30000, 'bytes'), logout(0x60), HEAPOUT[0]], n=60))
NAMEOUT = S + 0x49800
