"""w51: profile save games (saving, deleting, listing)"""
import struct, zlib
from difftest import SCRATCH
from w3lib import wr, logout, fake
from w8util import W8Stubs
OUT = SCRATCH + 0x20000
PROF = 0x552F78
DATA = SCRATCH + 0x30000
DOUT = (DATA, 0x100, 'bytes')
def wcpyn(uc, rg, esp):
    d, s, n = struct.unpack('<III', uc.mem_read(esp + 4, 12)); i = 0
    while i < n - 1:
        c = uc.mem_read(s + 2 * i, 2)
        if c == b'\0\0': break
        uc.mem_write(d + 2 * i, bytes(c)); i += 1
    if n: uc.mem_write(d + 2 * i, b'\0\0')
    return d
def wname(r): return ''.join(r.choice('abcXYZ ') for _ in range(r.randrange(0, 20))).encode('utf-16-le')
def xfs(r, u):
    st = W8Stubs(u)
    st.add(0x1FFCB5, ['s2'], retn=0xC, fn=wcpyn)
    def csg(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 20, 4))[0]; uc.mem_write(p, b'U:\\0123ABCD\\\0'); return 0 if r.random() < 0.9 else 5
    st.add(0x1FF75E, ['s0$', 's1*40', 's2', 's3', 's5'], retn=0x18, fn=csg)
    st.add(0x1FE8E5, ['s0$', 's1', 's2', 's4', 's5'], retn=0x1C, eax=0xFFFFFFFF if r.random() < 0.1 else fake(9))
    wr(u, DATA, 'I', 0)
    def rec(uc, p, n):
        k = struct.unpack('<I', uc.mem_read(DATA, 4))[0]
        if k < 60: uc.mem_write(DATA + 4 + 4 * k, struct.pack('<I', zlib.crc32(bytes(uc.mem_read(p, n)))))
        uc.mem_write(DATA, struct.pack('<I', k + 1))
    def wf(uc, rg, esp):
        p, n, pp = struct.unpack('<III', uc.mem_read(esp + 8, 12)); rec(uc, p, n)
        if r.random() < 0.03: return 0
        uc.mem_write(pp, struct.pack('<I', n if r.random() < 0.97 else n - 1)); return 1
    st.add(0x1FEE5E, ['s0', 's2'], retn=0x14, fn=wf)
    st.add(0x200046, ['s0'], retn=4, eax=0xFFFFFFFF if r.random() < 0.05 else fake(10))
    upd = 1 if r.random() < 0.06 else 0
    def uf(uc, rg, esp):
        p, n = struct.unpack('<II', uc.mem_read(esp + 8, 8)); rec(uc, p, n); return upd
    st.add(0x20005A, ['s0', 's2'], retn=0xC, fn=uf)
    def end(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 8, 4))[0]; uc.mem_write(p, bytes(range(20))); return 1 if r.random() < 0.05 else 0
    st.add(0x2000A8, ['s0'], retn=8, fn=end)
    st.add(0x1FF2F2, ['s0'], retn=4, eax=0 if r.random() < 0.05 else 1)
    st.add(0x1FF9C1, ['s0$', 's1*40'], retn=8, eax=r.choice([0, 0, 5]))
    return st
CASES = []
def _save(r, u):
    xfs(r, u)
    P = OUT + 0x400
    u.mem_write(P, bytes(r.randrange(256) for _ in range(0x152)))
    u.mem_write(P, wname(r) + b'\0\0')
    return [P]
CASES.append(dict(orig=0x019480, new='Profile_SaveData', args=_save, orig_regs={'ebx': 0}, ret='eax', out=[logout(24), DOUT], n=400))
def _del(r, u):
    xfs(r, u); P = OUT + 0x400; u.mem_write(P, wname(r) + b'\0\0'); return [P]
CASES.append(dict(orig=0x0196D0, new='Profile_Delete', args=_del, ret='eax', out=[logout(8)], n=40))
def _cur(r, u):
    xfs(r, u)
    u.mem_write(PROF, bytes(r.randrange(256) for _ in range(0x20)))
    if r.random() < 0.1: u.mem_write(PROF, b'\0\0')
    return []
CASES.append(dict(orig=0x019950, new='Profile_SaveCurrent', args=_cur, ret='eax', out=[logout(16), DOUT], n=300))
def _enum(r, u):
    st = W8Stubs(u); st.add(0x1FFCB5, ['s2'], retn=0xC, fn=wcpyn)
    games = [r.choice(['Profile: ', 'Profile:', 'profile: ', 'Prof', 'Profile: ']) + ''.join(r.choice('ab ') for _ in range(r.randrange(0, 25))) for _ in range(r.randrange(0, 12))]
    pos = [0]
    def fill(p):
        if pos[0] >= len(games): return 0
        u.mem_write(p, bytes(r.randrange(256) for _ in range(0x344)))
        u.mem_write(p + 0x244, games[pos[0]].encode('utf-16-le') + b'\0\0'); pos[0] += 1; return 1
    st.add(0x1FFA91, ['s0$'], retn=8, fn=lambda uc, rg, esp: fake(3) if fill(struct.unpack('<I', uc.mem_read(esp + 8, 4))[0]) else 0xFFFFFFFF)
    st.add(0x1FFB9B, ['s0'], retn=8, fn=lambda uc, rg, esp: fill(struct.unpack('<I', uc.mem_read(esp + 8, 4))[0]))
    st.add(0x1FFBE2, ['s0'], retn=4, eax=1)
    u.mem_write(OUT, b'\xCC' * 0x200)
    return [OUT, r.randrange(0, 10)]
CASES.append(dict(orig=0x019760, new='Profile_Enumerate', args=_enum, orig_regs={'ecx': 0}, ret='eax', out=[(OUT, 0x200, 'bytes'), logout(16)], n=200))
