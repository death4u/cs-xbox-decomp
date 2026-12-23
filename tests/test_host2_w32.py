"""w32: host.c, part 2 (memory, host info)"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake, cstr, sym
from w8util import W8Stubs
from w14util import Strs
from w26util import printf_stub, PBUF_OUT
CASES = []
CL = SCRATCH + 0x100000
def clients(r, u, n):
    u.mem_write(CL, b'\0' * (0x5010 * max(n, 1)))
    for i in range(n): wr(u, CL + 0x5010 * i + 0x3598, 'I', r.choice([0, 0x1000 + i]))
    wr(u, 0x636CE4, 'I', r.choice([CL, CL, 0]) if n else CL); wr(u, 0x636CE8, 'i', n); wr(u, 0x636CEC, 'i', n)
def _ccf(r, u):
    st = W8Stubs(u); st.add(0x0956E0, ['s0']); clients(r, u, r.choice([0, 1, 4]))
    return []
CASES.append(dict(orig=0x05CC10, new='Host_ClearClientFrames', args=_ccf, out=[logout(8)], n=40))
def _clrmem(r, u):
    st = W8Stubs(u); st.add(0x22C609, ['s0']).add(0x0A06A0, []).add(0x048E10, []).add(0x0C8B10, ['eax', 'ecx']).add(0x028D50, [])
    st.own(0x05CC10, [], 'Host_ClearClientFrames').own(0x05CBB0, [], 'SV_ClearClientStates')
    wr(u, 0x5518E8, 'II', r.choice([0, 0x111]), r.choice([0, 0x222])); wr(u, 0x6CE0D8, 'i', r.choice([0, 0x5000]))
    wr(u, 0x784800, 'i', 3); u.mem_write(0x5EF7C0, b'\x11' * 0x1000)
    for i in range(1, 256): wr(u, 0x620B10 + 0x10 * i, 'IIII', 1, (0x2222 if i < 30 else 0), 3, 4)
    return []
CASES.append(dict(orig=0x05CC60, new='Host_ClearMemory', args=_clrmem, out=[(0x5518E8, 8, 'bytes'), (0x784800, 4, 'bytes'), (0x5EF7C0, 0x46418, 'bytes'), (0x620B10, 0x1004, 'bytes'), logout(0x10)], n=20))
def _lan(r, u):
    st = W8Stubs(u); st.add(0x03F160, ['edi$'], eax=r.choice([0, 1]))
    wr(u, 0x551FCC, 'i', r.choice([0, 1])); wr(u, 0x3797C4, 'f', r.choice([0.0, 1.0, -0.0]))
    return []
CASES.append(dict(orig=0x05CF10, new='Host_IsLanGame', args=_lan, ret='eax', out=[logout(4)], n=40))
O = SCRATCH + 0x5000
def _hinfo(r, u):
    st = W8Stubs(u); n = r.randrange(0, 9)
    st.add(0x095B10, [], fn=lambda uc, rg, esp: uc.mem_write(rg['edx'], struct.pack('<i', n)))
    wr(u, 0x551D88, 'd', r.choice([0.0, -1.0, 0.016, 0.1])); u.mem_write(0x5EF7F0, r.choice([b'\0', b'de_dust\0']))
    wr(u, 0x636CE8, 'i', r.randrange(1, 32)); u.mem_write(O, b'\x77' * 0x80)
    return [O, O + 4, r.choice([0, O + 8]), O + 12, r.choice([0, O + 0x10])]
CASES.append(dict(orig=0x05CF50, new='Host_GetHostInfo', args=_hinfo, orig_regs={'ecx': 0, 'edi': 2, 'ebx': 3, 'esi': 4},
                  out=[(O, 0x80, 'bytes'), (0x551D88, 8, 'bytes')], n=60))
def _snd(r, u):
    st = W8Stubs(u); vals = [r.choice([0.0, 1.0, 1.0]) for _ in range(2)]
    from w3lib import TRAMP
    def vn(uc, rg, esp): uc.mem_write(TRAMP + 0x18, struct.pack('<f', vals.pop(0) if vals else 1.0))
    st.add(0x1BA870, ['ecx'], st0=0.0, fn=vn).add(0x0C59A0, ['edx', 'ecx', 'eax']).add(0x1045B0, ['s0'], retn=4)
    wr(u, 0x784800, 'i', r.choice([1, 2, 2]))
    return []
CASES.append(dict(orig=0x05D1E0, new='Host_UpdateSounds', args=_snd, out=[logout(8)], n=40))
def _ccf2(r, u):
    s = Strs(u)
    wr(u, 0x7812E0, 'i', r.choice([0, 1, 1])); wr(u, 0x3776E8, 'I', s.add(r.choice(['', '', 'x'])))
    wr(u, 0x5EF188, 'i', r.choice([0, 4, 3])); wr(u, 0x372124, 'f', r.choice([0.0, 1.0]))
    wr(u, 0x377E4C, 'i', r.choice([5, 1, 0, -1])); wr(u, 0x5EF7A0, 'i', 7)
    return []
CASES.append(dict(orig=0x05D280, new='Host_CheckConnectionFailure', args=_ccf2, out=[(0x377E4C, 4, 'bytes'), (0x5EF7A0, 4, 'bytes')], n=60))
def _sp(r, u):
    wr(u, 0x5EF7C0, 'i', r.choice([0, 1])); wr(u, 0x636CE8, 'i', r.choice([1, 2])); wr(u, 0x778A5C, 'i', r.choice([1, 2])); return []
CASES.append(dict(orig=0x05D790, new='Host_IsSinglePlayerGame', args=_sp, ret='eax', n=20))
def _hulls(r, u):
    st = W8Stubs(u); k = r.randrange(0, 6)
    cnt = [0]
    def gb(uc, rg, esp):
        i, a, b = struct.unpack('<iII', uc.mem_read(esp + 4, 12)); uc.mem_write(a, struct.pack('<fff', i, 1, 2)); cnt[0] += 1; return 1 if cnt[0] <= k else 0
    st.add(fake(9), ['s0', 's1', 's2'], fn=gb); wr(u, 0x5EF258, 'I', fake(9))
    return []
CASES.append(dict(orig=0x05E060, new='SV_InitPlayerHulls', args=_hulls, out=[(0x378890, 0x60, 'bytes'), logout(8)], n=20))
def _blend(r, u):
    st = W8Stubs(u); n = r.choice([0, 1, 3])
    res = [r.choice([0, 1]) for _ in range(4)]
    st.add(fake(10), ['s0', 's1', 's2', 's3', 's4'], fn=lambda uc, rg, esp: res.pop(0) if res else 0)
    st.add(0x0C2690, ['s0$'], fn=lambda uc, rg, esp: r.choice([0, fake(10)]))
    wr(u, 0x551FD0, 'i', n); wr(u, 0x378CAC, 'I', 0x1234)
    return []
CASES.append(dict(orig=0x0650D0, new='SV_CheckBlendingInterface', args=_blend, out=[(0x378CAC, 4, 'bytes'), logout(8)], n=60))
def _igdll(r, u):
    st = W8Stubs(u)
    st.add(0x06D380, ['edi']).add(0x0AC820, ['s0']).add(0x03F160, ['edi$'], eax=r.choice([0, 1])).add(0x094DE0, [])
    st.add(fake(11), []).add(fake(12), []); wr(u, 0x5EF1A0, 'I', fake(11)); wr(u, 0x5EF244, 'I', fake(12))
    st.add(0x1A5850, []).add(0x1A1140, []).add(0x0A2050, []).add(0x0A7160, []).add(0x03BB50, []).add(0x0A6B50, []).add(0x0A6D20, [])
    st.own(0x05E060, [], 'SV_InitPlayerHulls').own(0x0650D0, [], 'SV_CheckBlendingInterface')
    wr(u, 0x636CE8, 'i', r.choice([1, 2])); wr(u, 0x636CE0, 'i', r.choice([0, 0, 1])); wr(u, 0x6CE0C0, 'I', 0x4321)
    wr(u, 0x5EF670, 'i', r.choice([0, 1])); wr(u, 0x5EF4B4, 'i', r.choice([0, 1])); wr(u, 0x552C30, 'i', r.choice([0, 1]))
    wr(u, 0x636DC8, 'i', r.choice([0, 1])); wr(u, 0x552C34, 'I', 0)
    return []
CASES.append(dict(orig=0x05E0A0, new='Host_InitializeGameDLL', args=_igdll, out=[(0x636CE0, 4, 'bytes'), (0x552C30, 8, 'bytes'), logout(0x20)], n=80))
