"""w20: Host_Init's remaining callees (host_w20.c)"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake, f2i, cstr, sym
from w8util import W8Stubs
from w14util import Strs
OUT = SCRATCH + 0x20000
BIG = SCRATCH + 0x100000          # malloc'ed memory (filled with a pattern per case: not reset between runs)
CASES = []
def heap(st, u, size=0x80000, fill=0xAB):
    """malloc (22D86A) -> sequential blocks from BIG; free (22C609) logged"""
    u.mem_write(BIG, bytes([fill]) * size)
    p = [BIG]
    def m(uc, rg, esp):
        n = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]; a = p[0]; p[0] = (a + n + 15) & ~15; return a
    st.add(0x22D86A, ['s0'], fn=m).add(0x22C609, ['s0'])
    return [(BIG, size, 'bytes')]
WORDS = ['', 'a', 'clientdata_t', 'entity_state_t', 'ENTITY_STATE_T', 'weapon_data_t', 'usercmd_t', 'event_t', 'x' * 40, 'Entity_State_T\x7f']
def _strdup(r, u):
    s = Strs(u); st = W8Stubs(u); heap(st, u, 0x100)
    return [r.choice([0, s.add(r.choice(WORDS)), s.add(r.choice(WORDS))])]
CASES.append(dict(orig=0x0C91D0, new='X_StrDup', args=_strdup, orig_regs={'eax': 0}, ret='eax', out=[(BIG, 0x100, 'bytes'), logout(4)], n=100))
DEFS = OUT + 0x1000
def _adddef(r, u):
    s = Strs(u); st = W8Stubs(u); ho = heap(st, u, 0x400)
    n = r.randrange(0, 5); names = r.sample(WORDS[1:], n)
    for i, nm in enumerate(names):
        wr(u, DEFS + 0x10 * i, 'IIII', DEFS + 0x10 * (i + 1) if i + 1 < n else 0, s.add(nm), i, 0x1000 + i)
    wr(u, 0x55193C, 'I', DEFS if n else 0)
    return [s.add(r.choice(WORDS)), r.randrange(1 << 32), r.randrange(100)]
CASES.append(dict(orig=0x0456A0, new='DELTA_AddDefinition', args=_adddef, out=[(DEFS, 0x50, 'bytes'), (0x55193C, 4, 'bytes'), (BIG, 0x400, 'bytes'), logout(6)], n=300))
GAMMA_OUT = [(0x5E6340, 0x100, 'bytes'), (0x5E4340, 0x1000, 'bytes'), (0x5E5340, 0x1000, 'bytes'), (0x5E3320, 0x1000, 'bytes'),
             (0x37A190, 4, 'bytes'), (0x37A1A4, 4, 'bytes'), (0x37A1B8, 4, 'bytes'), (0x37A1CC, 4, 'bytes')]
def _gamma(r, u):
    for a in (0x5E6340, 0x5E4340, 0x5E5340, 0x5E3320): u.mem_write(a, b'\x5A' * 0x1000 if a != 0x5E6340 else b'\x5A' * 0x100)
    wr(u, 0x5EF7C0, 'i', r.choice([0, 1])); wr(u, 0x636CE8, 'i', r.choice([1, 2, 16])); wr(u, 0x778A5C, 'i', r.choice([1, 1, 8]))
    def v(): return r.choice([0.25, 0.5, 1.0, 1.5, 1.8, 2.0, 2.2, 2.5, 3.0, 3.5, r.uniform(0.1, 4.0)])
    wr(u, 0x37A1A4, 'f', r.choice([0.0, -1.0, 0.5, 1.0, 1.5, 2.5]))
    wr(u, 0x37A190, 'f', v()); wr(u, 0x37A1B8, 'f', v()); wr(u, 0x37A1CC, 'f', v())
    return [f2i(v())]
CASES.append(dict(orig=0x0B56A0, new='BuildGammaTable', args=_gamma, out=GAMMA_OUT, n=60))
CL = SCRATCH + 0x200000
def clients(r, u, n):
    u.mem_write(CL, b'\x3C' * (0x5010 * 17 + 0x100))
    wr(u, 0x636CE4, 'I', CL); wr(u, 0x636CEC, 'i', n)
def _allocframes(r, u):
    st = W8Stubs(u); ho = heap(st, u, 0x30000); clients(r, u, r.randrange(0, 5)); wr(u, 0x379970, 'i', r.choice([8, 16]))
    return []
CASES.append(dict(orig=0x0951E0, new='SV_AllocClientFrames', args=_allocframes, out=[(CL, 0x5010 * 5, 'bytes'), (BIG, 0x30000, 'bytes'), logout(8)], n=20))
def _setmax(r, u):
    s = Strs(u); st = W8Stubs(u); ho = heap(st, u, 0x56000, 0xCD); clients(r, u, r.randrange(0, 4))
    st.add(0x0956E0, ['s0']).add(0x0421F0, ['s0$', 's1']).add(0x0C86F0, ['esi', 'edi'])
    st.own(0x0951E0, [], 'SV_AllocClientFrames')
    argv = OUT + 0x100; words = ['cs', '-maxplayers', r.choice(['0', '1', '4', '17', '18', '-3', 'x', '32'])]
    if r.random() < 0.4: words = ['cs', '-dev']
    for i, w in enumerate(words): wr(u, argv + 4 * i, 'I', s.add(w))
    wr(u, 0x7482E4, 'I', argv); wr(u, 0x7482E0, 'i', len(words))
    wr(u, 0x5EF670, 'i', r.choice([0, 1])); wr(u, 0x7812E0, 'i', 7); wr(u, 0x636CE8, 'i', 99)
    return []
CASES.append(dict(orig=0x0A1960, new='SV_SetMaxclients', args=_setmax, out=[(0x636CE4, 12, 'bytes'), (0x379970, 8, 'bytes'), (0x7812E0, 4, 'bytes'),
                                                                           (BIG, 0x56000, 'bytes'), logout(12)], n=40))
# ---- Host_Version: a fake file system object (vtable in scratch, slots stubbed)
FS = OUT + 0x3000
INF = ['PatchVersion=1.1.2.5\nProductName=cstrike\n', 'x=1\nPatchVersion=1.2\n', 'patchversion=9.9.9', '', '\n\n', 'PatchVersion=',
       'PatchVersion=' + 'z' * 50, 'a b c', '"PatchVersion=quoted 1"', 'PatchVersionX']
def _version(r, u):
    s = Strs(u); st = W8Stubs(u); heap(st, u, 0x200)
    data = r.choice(INF).encode(); u.mem_write(0x7481C0, b'\x77' * 32)
    vt = FS + 0x10; wr(u, FS, 'I', vt)
    for k in range(0x34): wr(u, vt + 4 * k, 'I', fake(k))
    fh = r.choice([0, 0x4444, 0x4444])
    def rd(uc, rg, esp):
        p, n = struct.unpack('<II', uc.mem_read(esp + 4, 8)); uc.mem_write(p, data[:n]); return n
    st.add(fake(0x2C // 4), ['ecx', 's0$', 's1$', 's2'], retn=12, eax=fh).add(fake(0x30 // 4), ['ecx', 's0'], retn=4)
    st.add(fake(0x34 // 4), ['ecx', 's0', 's1', 's2'], retn=12).add(fake(0x38 // 4), ['ecx', 's0'], retn=4, eax=len(data))
    st.add(fake(0x54 // 4), ['ecx', 's1', 's2'], retn=12, fn=rd)
    def ver(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]; uc.mem_write(p, b'steam9\0')
    st.add(fake(0xC8 // 4), ['ecx', 's1'], retn=8, fn=ver)
    wr(u, 0x438C28, 'I', FS)
    argv = OUT + 0x100; words = r.choice([['cs'], ['cs', '-steam'], ['cs', '-dev', '-steam']])
    for i, w in enumerate(words): wr(u, argv + 4 * i, 'I', s.add(w))
    wr(u, 0x7482E4, 'I', argv); wr(u, 0x7482E0, 'i', len(words))
    wr(u, 0x7812E0, 'i', r.choice([0, 1]))
    st.add(0x040790, ['s0$', 's1']).add(0x01BDE0, [], eax=1234)
    return []
CASES.append(dict(orig=0x05D7B0, new='Host_Version', args=_version, out=[(0x7481C0, 32, 'bytes'), (0x747DC0, 0x40, 'bytes'), logout(16)], n=200))
# ---- Decal_Init
LUMPS = SCRATCH + 0x30000
def _decal(r, u):
    s = Strs(u); st = W8Stubs(u); heap(st, u, 0x100)
    vt = FS + 0x10; wr(u, FS, 'I', vt)
    for k in range(0x34): wr(u, vt + 4 * k, 'I', fake(k))
    fh = r.choice([0, 0x4444, 0x4444, 0x4444])
    st.add(fake(0x2C // 4), ['ecx', 's0$', 's1$', 's2'], retn=12, eax=fh).add(fake(0x30 // 4), ['ecx', 's0'], retn=4)
    st.add(fake(0x3C // 4), ['ecx', 's0'], retn=4, eax=0x1234)
    wr(u, 0x438C28, 'I', FS)
    n = r.choice([0, 1, 3, 10, 256, 257])
    u.mem_write(LUMPS, bytes(r.randrange(1, 256) for _ in range(0x20 * 260)))
    for i in range(min(n, 260)):
        nm = r.choice([b'{blood1', b'', b'x' * 20, b'{scorch', b'n%d' % i])
        u.mem_write(LUMPS + 0x20 * i + 0x10, (nm + b'\0')[:16])
    def init(uc, rg, esp):
        w = struct.unpack('<I', uc.mem_read(esp + 12, 4))[0]
        uc.mem_write(w + 0x10, struct.pack('<Ii', LUMPS, n))
    st.add(0x042C50, ['s0', 'edx', 's1$', 'ecx', 's2'], fn=init)
    st.add(0x043050, ['esi']).add(0x0AC090, ['s0$'])
    old = OUT + 0x2000; u.mem_write(old, b'\x11' * 0x24)
    wr(u, 0x551930, 'I', r.choice([0, old])); wr(u, 0x551F24, 'i', 77)
    u.mem_write(0x635BE0, b'\x5A' * (0x11 * 258))
    return []
CASES.append(dict(orig=0x0433B0, new='Decal_Init', args=_decal, out=[(0x551930, 4, 'bytes'), (0x551F24, 4, 'bytes'), (0x635BE0, 0x11 * 258, 'bytes'), (BIG, 0x100, 'bytes'), logout(12)], n=100))
