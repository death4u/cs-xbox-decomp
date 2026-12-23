"""w32: host.c (Host_EndGame, Host_Error, SV_DropClient, Host_ClearClients, Host_ShutdownServer, CL_AddVoiceToDatagram)"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake, cstr, sym
from w8util import W8Stubs
from w14util import Strs
from w26util import printf_stub, PBUF_OUT
CASES = []
def stop(uc, rg, esp): uc.emu_stop()
def longjmp(st):
    st.add(0x22D498, ['s0', 's1'], fn=stop)
FMTS = ['bad %s', 'error %d: %s', 'plain', 'x' * 1100 + '%s']
def fmt(r, s):
    return [s.add(r.choice(FMTS)), r.choice([5, -1]), s.add(r.choice(['abc', 'y' * 50]))]
def _fmtargs(r, s, f):
    return [s.add(f), r.randrange(-99, 99), s.add(r.choice(['abc', 'y' * 50]))]
def _endgame(r, u):
    s = Strs(u); st = W8Stubs(u)
    st.own(0x05C9D0, ['s0'], 'Host_ShutdownServer', fn=lambda uc, rg, esp: uc.mem_write(0x5EF7C0, struct.pack('<i', r.choice([0, 1]))))
    st.add(0x0AC090, ['s0$', 's1$']).add(0x028F20, []).add(0x0644E0, []).add(0x03B970, ['edi$']).add(0x03BB50, [])
    longjmp(st)
    wr(u, 0x5EF7C0, 'i', r.choice([0, 1])); wr(u, 0x7812E0, 'i', r.choice([0, 1, 5])); wr(u, 0x785250, 'i', r.choice([-1, -1, 0, 3]))
    wr(u, 0x6CE278, 'i', 7)
    f = r.choice(['Host_EndGame %s', 'end %d %s', 'x' * 1100])
    return [s.add(f), s.add('arg') if '%s' in f[:20] and '%d' not in f else r.randrange(100), s.add('second')]
G = [(0x785250, 4, 'bytes'), (0x6CE278, 4, 'bytes'), (0x5EF7C0, 4, 'bytes'), logout(12)]
CASES.append(dict(orig=0x05BC40, new='Host_EndGame', args=_endgame, out=G, n=80))
def _error(r, u):
    s = Strs(u); st = W8Stubs(u)
    st.own(0x05C9D0, ['s0'], 'Host_ShutdownServer')
    st.add(0x0AC090, ['s0$']).add(0x028F20, []).add(0x0301B0, ['s0', 's1']); printf_stub(st, u, 0x040790)
    longjmp(st)
    wr(u, 0x5EF7C0, 'i', r.choice([0, 1])); wr(u, 0x7812E0, 'i', r.choice([0, 1, 5])); wr(u, 0x785250, 'i', r.choice([-1, 0, 3]))
    wr(u, 0x551D84, 'i', r.choice([0, 0, 0, 1])); wr(u, 0x377DCC, 'f', r.choice([0.0, 1.0, -0.0, 2.0]))
    for a in (0x6CE278, 0x6CE240, 0x6CE288): wr(u, a, 'i', 7)
    f = r.choice(['Host_Error %s', 'x' * 1100])
    return [s.add(f), s.add('arg')]
CASES.append(dict(orig=0x05BD30, new='Host_Error', args=_error, out=G + [(0x551D84, 4, 'bytes'), (0x6CE240, 4, 'bytes'), (0x6CE288, 4, 'bytes'), PBUF_OUT], n=80))
# ---- clients
CL = SCRATCH + 0x100000
MSG = SCRATCH + 0x70000
FR = SCRATCH + 0x80000
def clients(r, u, n):
    u.mem_write(CL, bytes(r.randrange(256) for _ in range(64)) * (0x5010 * max(n, 1) // 64 + 1))
    for i in range(n):
        c = CL + 0x5010 * i
        wr(u, c, 'iiii', r.choice([0, 1, 1]), r.choice([0, 1]), r.choice([0, 1]), r.choice([0, 1]))
        wr(u, c + 0x2548, 'i', r.choice([0, 0, 1]))
        wr(u, c + 0x7C, 'IHHIii', 0, 0, 0, MSG + 0x400 * i, 0x400, r.choice([0, 9, 0x3FF])); u.mem_write(MSG + 0x400 * i, b'\0' * 0x400)
        wr(u, c + 0x40, 'f', r.uniform(0, 200)); wr(u, c + 0x24, 'i', r.choice([0, 0, 1, 3]))
        wr(u, c + 0x4B9C, 'I', r.choice([0, SCRATCH + 0x9000]))
        u.mem_write(c + 0x4D10, b'Player%d\0' % i)
        wr(u, c + 0x3598, 'I', r.choice([0, FR + 0x2000 * i]))
        wr(u, c + 0x4BA4, 'i', r.randrange(1, 50))
    u.mem_write(FR, b'\x55' * 0x8000)
    wr(u, 0x636CE4, 'I', CL); wr(u, 0x636CE8, 'i', n); wr(u, 0x636CEC, 'i', n)
    wr(u, 0x6CE040, 'd', r.uniform(0, 300)); wr(u, 0x636D4C, 'i', 3); wr(u, 0x636D50, 'f', 12.5)
def CLOUT(n): return [(CL, 0x5010 * n, 'bytes'), (MSG, 0x400 * n, 'bytes'), (0x636D4C, 8, 'bytes'), (0x6CDFEC, 4, 'bytes'), logout(0x40)]
def dropstubs(st, u):
    st.add(fake(1), ['s0']); wr(u, 0x5EF1E0, 'I', fake(1))
    printf_stub(st, u, 0x0AC190)
    st.add(0x0698D0, ['s0', 's1', 's2*1']).add(0x069630, ['esi']).add(0x03D500, ['s0', 's1']).add(0x09CAC0, ['s0', 'edi'])
    st.add(0x0EF930, ['edx', 's0']).add(0x0956E0, ['s0'])
def _drop(r, u):
    s = Strs(u); st = W8Stubs(u); dropstubs(st, u); clients(r, u, 1)
    return [CL, r.choice([0, 0, 1]), s.add(r.choice(['Kicked', 'Kicked!', 'Timed out %s', 'Kick'])), s.add('arg')]
CASES.append(dict(orig=0x05C600, new='SV_DropClient', args=_drop, out=CLOUT(1) + [PBUF_OUT], n=150))
def _clear(r, u):
    st = W8Stubs(u); n = r.choice([0, 1, 3]); clients(r, u, n)
    wr(u, 0x379970, 'i', r.choice([1, 3]))
    st.add(0x095250, ['ebx']).add(0x0696A0, ['ebx'] + ['s%d' % k for k in range(9)]).add(0x03D500, ['s0', 's1']).add(0x0956E0, ['s0']).add(0x0951E0, [])
    return [r.choice([0, 1])]
CASES.append(dict(orig=0x05C7C0, new='Host_ClearClients', args=_clear, out=CLOUT(3) + [(FR, 0x8000, 'bytes')], n=60))
def _ccs(r, u):
    st = W8Stubs(u); n = r.choice([0, 1, 3]); clients(r, u, n)
    st.add(0x03D500, ['s0', 's1']).add(0x0A7B80, ['edi']).add(0x0AC090, ['s0$'])
    return []
CASES.append(dict(orig=0x05CBB0, new='SV_ClearClientStates', args=_ccs, out=[logout(0x20)], n=20))
def _shut(r, u):
    st = W8Stubs(u); n = r.choice([0, 1, 3]); clients(r, u, n)
    wr(u, 0x5EF7C0, 'i', r.choice([0, 1, 1, 1])); wr(u, 0x5EF7D0, 'd', r.uniform(0, 1000))
    u.mem_write(0x5EF7D8, bytes(r.randrange(256) for _ in range(0x100)))
    wr(u, 0x636CE0, 'i', r.choice([0, 1])); st.add(fake(2), []); wr(u, 0x5EF1F8, 'I', fake(2))
    wr(u, 0x551E14, 'ii', r.choice([0, 1]), r.choice([0, 1]))
    st.add(fake(3), ['s0'], retn=4).add(fake(4), ['s0'], retn=4); wr(u, 0x3210C0, 'II', fake(3), fake(4))
    st.add(0x06BC20, ['ebx'])
    st.own(0x05C600, ['s0', 's1', 's2$'], 'SV_DropClient')
    st.add(0x028F20, []).add(0x0A06A0, []).add(0x07BC60, []).add(0x028D50, [])
    st.own(0x05CBB0, [], 'SV_ClearClientStates').own(0x05C7C0, ['s0'], 'Host_ClearClients')
    st.add(0x0956E0, ['s0']).add(0x0596E0, [])
    printf_stub(st, u, 0x094090)
    for i in range(1, 256):
        wr(u, 0x620B10 + 0x10 * i, 'IIII', 0x11111111, (0x2222 if i < 40 else 0) if r.random() < 0.8 else 0x3333, 0x4444, 0x5555)
    fs = SCRATCH + 0x3000; wr(u, fs, 'I', fs + 0x10)
    for k in range(0x20): wr(u, fs + 0x10 + 4 * k, 'I', fake(16 + k))
    st.add(fake(16 + 0x30 // 4), ['ecx', 's0'], retn=4); wr(u, 0x438C28, 'I', fs)
    wr(u, 0x636D14, 'i', r.choice([0, 0x777]))
    return [r.choice([0, 1])]
CASES.append(dict(orig=0x05C9D0, new='Host_ShutdownServer', args=_shut,
                  out=CLOUT(3) + [(0x5EF7C0, 0x46418, 'bytes'), (0x63B000, 4, 'bytes'), (0x620B10, 0x1004, 'bytes'), (0x636D14, 4, 'bytes'), PBUF_OUT], n=60))
DG = SCRATCH + 0x60000
def _voice(r, u):
    st = W8Stubs(u)
    wr(u, 0x7812E0, 'i', r.choice([5, 5, 5, 4])); wr(u, 0x5526F0, 'i', r.choice([1, 1, 0])); u.mem_write(0x5526B8, bytes([r.choice([0, 0, 0, 1])]))
    size = r.choice([0, 1, 100, 300, 2000])
    def gc(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]; uc.mem_write(p, bytes(r.randrange(256) for _ in range(size))); return size
    st.add(0x102440, ['s1', 's2'], fn=gc)
    wr(u, 0x783808, 'IHHIii', 0, 0, 0, DG, 0x800, r.choice([0, 10, 1700, 2000])); u.mem_write(DG, b'\0' * 0x1000)
    return [r.choice([0, 1])]
CASES.append(dict(orig=0x05D120, new='CL_AddVoiceToDatagram', args=_voice, out=[(0x783808, 0x14, 'bytes'), (DG, 0x1000, 'bytes'), logout(4)], n=80))
# ---- stats
def _ustats(r, u):
    st = W8Stubs(u); t = [r.uniform(0, 5000)]
    def ft(uc, rg, esp):
        t[0] += r.choice([0, 0.5, 2.0, 7.0]); uc.mem_write(TS, struct.pack('<f', t[0]))
    st.add(0x0AC240, [], fn=ft, st0=0.0)
    st.add(0x20098D, [], retn=4, fn=lambda uc, rg, esp: uc.mem_write(struct.unpack('<I', uc.mem_read(esp + 4, 4))[0], struct.pack('<q', r.randrange(10**9, 10**12))))
    wr(u, 0x43E108, 'i', r.choice([0, 0, 1234]))
    wr(u, 0x551DB0, 'ff', r.choice([0.0, t[0] - 3, t[0] + 50]), r.choice([0.0, t[0] - 10, t[0]]))
    wr(u, 0x551DB8, 'qq', r.randrange(0, 10**8), r.choice([0, r.randrange(1, 10**9)]))
    wr(u, 0x6CDFE0, 'q', r.randrange(0, 10**8))
    return []
from w3lib import TRAMP
TS = TRAMP + 0x18   # slot 0: the st0 value Sys_FloatTime returns
CASES.append(dict(orig=0x05E410, new='Host_UpdateStats', args=_ustats, out=[(0x43E108, 4, 'bytes'), (0x551DA8, 0x20, 'bytes'), logout(8)], n=150))
def _stats(r, u):
    st = W8Stubs(u); st.add(0x0AC240, [], st0=r.uniform(1000, 9000)); printf_stub(st, u, 0x040790)
    n = r.choice([0, 1, 3, 4, 5, 9]); clients(r, u, n)
    for i in range(n):
        wr(u, CL + 0x5010 * i + 0x253C, 'f', r.uniform(0, 30)); wr(u, CL + 0x5010 * i + 0x2324, 'f', r.uniform(0, 30))
    wr(u, 0x43E108, 'i', r.randrange(0, 900)); wr(u, 0x551DA8, 'd', r.random()); wr(u, 0x3791E8, 'i', r.randrange(0, 20))
    wr(u, 0x6CE0E0, 'd', r.choice([0.01, 0.033, 0.1]))
    return []
CASES.append(dict(orig=0x05E530, new='Host_Stats_f', args=_stats, out=[PBUF_OUT, (0x6CDFEC, 4, 'bytes')], n=100))
# ---- status
def argv(u, s, words):
    a = [s.add(w) for w in words]
    if a: u.mem_write(0x4251A8, struct.pack('<%dI' % len(a), *a))
    wr(u, 0x4253E8, 'i', len(a))
def hooks(st, u):
    st.add(fake(5), []).add(fake(6), ['s0*4']); wr(u, 0x378558, 'II', fake(5), fake(6))
def _sprintf(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); printf_stub(st, u, 0x05C3E0)
    st.add(0x03FCA0, ['ecx$', 's0$', 's1$'])
    return [r.choice([0, 1]), r.choice([0, 1]), s.add(r.choice(['%s users\n', 'x' * 5000 + '%s', '#%2i %8s'])), s.add('abc'), 7]
CASES.append(dict(orig=0x05E7C0, new='Host_Status_Printf', args=_sprintf, out=[PBUF_OUT, logout(8)], n=40))
def _status(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); printf_stub(st, u, 0x05C3E0); hooks(st, u)
    st.add(0x03FCA0, ['ecx$', 's0$', 's1$']).add(0x03CB30, ['ebx']).add(0x238F72, ['s0$'])
    cv = SCRATCH + 0x5000; wr(u, cv, 'II', 0, s.add('My Server'))
    st.add(0x041F20, ['s0$'], eax=r.choice([0, cv])).add(0x01BDE0, [], eax=r.randrange(5000))
    st.add(0x06B520, ['s0', 's1', 's4'], eax=s.add('1.2.3.4:27015'))
    st.add(0x0A2B90, ['ebx'], eax=s.add('BOT')).add(0x09C900, ['s0'], fn=lambda uc, rg, esp: r.randrange(999))
    n = r.choice([0, 1, 3, 5]); clients(r, u, n)
    def cp(uc, rg, esp): uc.mem_write(rg['edx'], struct.pack('<i', n))
    st.add(0x095B10, [], fn=cp)
    ed = SCRATCH + 0x9000; wr(u, ed + 0x1E4, 'f', r.uniform(-50, 50))
    for i in range(n):
        c = CL + 0x5010 * i
        wr(u, c + 0x254C, 'i', r.choice([0, 0, 1])); wr(u, c + 0x4B9C, 'I', ed); wr(u, c + 0x25A4, 'f', r.uniform(0, 100))
        wr(u, c + 0x40, 'f', r.choice([0.0, 100.0, r.uniform(0, 9000)]))
        u.mem_write(c + 0x4BC8, r.choice([b'\\hltv_specs\\5\\hltv_slots\\10\\hltv_delay\\30\0', b'\\name\\x\0', b'\\hltv_slots\\\0']))
    wr(u, 0x6CE040, 'd', r.uniform(9000, 99999))
    wr(u, 0x748648, 'i', r.choice([1, 1, 0])); wr(u, 0x5EF7C0, 'i', r.choice([1, 1, 0])); wr(u, 0x551E1C, 'i', r.choice([0, 1]))
    wr(u, 0x636DC8, 'i', r.choice([0, 1])); u.mem_write(0x5EF7F0, b'de_dust2\0')
    wr(u, 0x6E7FD0, 'fff', *[r.uniform(-4000, 4000) for _ in range(3)])
    argv(u, s, ['status'] + [r.choice(['log', 'LOG', 'x'])][:r.choice([0, 1, 1])])
    return []
CASES.append(dict(orig=0x05E880, new='Host_Status_f', args=_status, out=[PBUF_OUT, logout(0x60)], n=150))
CASES.append(dict(orig=0x05ED30, new='Host_Status_Formatted_f', args=_status, out=[PBUF_OUT, logout(0x60)], n=150))
# ---- the map list
MAPS = ['de_airstrip', 'DE_AZTEC', 'cs_office', 'de_vostok', 'de_inferno', 'de_dust', 'de_dust2', 'de_dust3', 'x', '']
def _mapidx(r, u):
    s = Strs(u); return [r.choice([0] + [s.add(m) for m in MAPS])]
CASES.append(dict(orig=0x05F830, new='Map_IndexForName', args=_mapidx, orig_regs={'esi': 0}, ret='eax', n=60))
def _mapname(r, u):
    o = SCRATCH + 0x5000; u.mem_write(o, b'\x77' * 32); return [o, r.choice([-1, 0, 5, 13, 19, 20, 100]) & 0xFFFFFFFF if r.random() < 0.3 else r.randrange(20)]
CASES.append(dict(orig=0x05FA20, new='Map_NameForIndex', args=_mapname, orig_regs={'eax': 0, 'ecx': 1}, out=[(SCRATCH + 0x5000, 32, 'bytes')], n=80))
def _maprand(r, u):
    s = Strs(u); st = W8Stubs(u); st.add(0x22D58D, [], fn=lambda uc, rg, esp: r.randrange(32768))
    wr(u, 0x5523B8, 'ii', r.choice([0, 1]), r.choice([0, 1]))
    o = SCRATCH + 0x5000; u.mem_write(o, b'\x77' * 32)
    return [s.add(r.choice(MAPS)), o]
CASES.append(dict(orig=0x05FCE0, new='Map_PickRandom', args=_maprand, orig_regs={'eax': 0}, out=[(SCRATCH + 0x5000, 32, 'bytes'), logout(4)], n=100))
def _relmap(r, u):
    s = Strs(u); st = W8Stubs(u)
    st.add(0x0790D0, ['s0$'], eax=r.choice([0, 1])).add(0x238F72, ['s0$']).add(0x22D56D, ['s0$', 's1$'], eax=0x1234)
    st.add(0x22D6C6, ['s0$', 's1', 's2', 's3']).add(0x22D75E, ['s0']).add(0x0BF0E0, ['s0*0x7C', 's0+0x200*8'])
    return [s.add(r.choice(['de_dust', 'x' * 300]))]
CASES.append(dict(orig=0x05F750, new='Host_WriteReleaseMap', args=_relmap, orig_regs={'ecx': 0}, out=[logout(8)], n=20))
def _hostmap(r, u):
    s = Strs(u); st = W8Stubs(u); hooks(st, u)
    st.own(0x05C9D0, ['s0'], 'Host_ShutdownServer')
    st.add(0x055CB0, []).add(0x0C3D00, ['ebx$', 'edi']).add(0x0C2AC0, []).add(0x0C3E90, ['eax$']).add(0x106380, ['ebx'])
    st.add(fake(7), []); wr(u, 0x5EF1D8, 'I', fake(7))
    st.add(0x0A18A0, []).add(0x09FEF0, ['s0$', 's1'], eax=r.choice([0, 1, 1, 1])).add(0x0625A0, ['ecx$', 's0'], eax=r.choice([0, 1]))
    st.add(0x07B930, ['eax']).add(0x09FC00, ['s0'], fn=lambda uc, rg, esp: uc.mem_write(0x5EF7C0, struct.pack('<i', r.choice([0, 1, 1]))))
    st.add(0x03CA10, ['eax', 's0$'])
    wm = SCRATCH + 0x6000; wr(u, wm + 0x180, 'I', 0x5678); wr(u, 0x5EF8F0, 'I', wm)
    wr(u, 0x7812E0, 'i', r.choice([0, 1])); u.mem_write(0x784908, b'\x55' * 64); u.mem_write(0x784948, b'\x66' * 0x800)
    argv(u, s, ['map', 'de_dust'] + [r.choice(['a', 'bb', 'x' * 1500]) for _ in range(r.choice([0, 1, 3]))])
    um = SCRATCH + 0x6800; u.mem_write(um, b'\0' * 0x100)
    for k in range(3): wr(u, um + 0x20 * k + 0x18, 'I', um + 0x20 * (k + 1) if k < 2 else 0)
    wr(u, 0x551F28, 'II', r.choice([0, um + 0x80]), r.choice([0, um]))
    wr(u, 0x551DF0, 'i', 3)
    return [r.choice([0, 1]), s.add(r.choice(['', 'de_dust', 'm' * 80, 'n' * 63, 'o' * 62])), s.add('de_dust'), r.choice([0, 1])]
CASES.append(dict(orig=0x05F520, new='Host_Map', args=_hostmap, orig_regs={'eax': 1},
                  out=[(0x784908, 64, 'bytes'), (0x784948, 0x800, 'bytes'), (0x5EF7C4, 8, 'bytes'), (0x551F28, 8, 'bytes'), (SCRATCH + 0x6800, 0x100, 'bytes'), (0x551DF0, 4, 'bytes'), (0x636CF4, 4, 'bytes'), logout(0x30)], n=200))
def _mapf(r, u):
    s = Strs(u); st = W8Stubs(u); hooks(st, u); printf_stub(st, u, 0x040790)
    st.add(0x028F20, []).add(0x03F160, ['edi$'], eax=r.choice([0, 1]))
    fs = SCRATCH + 0x3000; wr(u, fs, 'I', fs + 0x10)
    for k in range(0x30): wr(u, fs + 0x10 + 4 * k, 'I', fake(16 + k))
    st.add(fake(16 + 0x98 // 4), ['ecx', 's0$'], retn=4); wr(u, 0x438C28, 'I', fs)
    st.add(0x22D58D, [], fn=lambda uc, rg, esp: r.randrange(32768)).add(0x110280, ['ebx$'])
    k = st.n; st.add(0x05F750, ['ecx$'], rid=k).add(sym('Host_WriteReleaseMap'), ['s0$'], rid=k)
    st.own(0x05E0A0, [], 'Host_InitializeGameDLL'); st.add(0x055E10, ['s0']).add(0x0790D0, ['s0$'], eax=r.choice([0, 1, 1])).add(0x0AC190, ['s0$']).add(0x03FF60, [])
    cv = SCRATCH + 0x5000; wr(u, cv, 'II', 0, s.add('x'))
    st.add(0x041F20, ['s0$'], eax=r.choice([0, cv])).add(0x041F90, ['s0', 's1$'])
    k = st.n; st.add(0x05F520, ['eax$', 's0', 's1$', 's2'], rid=k).add(sym('Host_Map'), ['s1$', 's0', 's2$', 's3'], rid=k)
    wr(u, 0x748648, 'i', r.choice([1, 1, 1, 0])); wr(u, 0x5EF670, 'i', r.choice([0, 1])); wr(u, 0x551854, 'i', r.choice([0, 1]))
    wr(u, 0x636CE0, 'i', r.choice([0, 1])); wr(u, 0x636CE8, 'i', r.choice([1, 2])); wr(u, 0x3797C4, 'f', r.choice([0.0, 1.0]))
    wr(u, 0x551DA0, 'i', 7); wr(u, 0x5523B8, 'ii', r.choice([0, 1]), r.choice([0, 1]))
    m = r.choice(['de_dust', 'de_dust2.bsp', 'random', 'random_cs_office', 'xrandomx', 'a.bsp', 'm' * 70, '.bsp', 'abc.BSP'])
    words = ['map', m] + ['extra'] * r.choice([0, 0, 1, 8])
    argv(u, s, words); wr(u, 0x5518E0, 'I', s.add(' '.join(words[1:])))
    return []
CASES.append(dict(orig=0x05FD50, new='Host_Map_f', args=_mapf, out=[PBUF_OUT, (0x551DA0, 4, 'bytes'), logout(0x30)], n=200))
def _maps(r, u):
    s = Strs(u); st = W8Stubs(u); hooks(st, u); printf_stub(st, u, 0x040790); st.add(0x03FA70, ['s0'])
    argv(u, s, ['maps', r.choice(['de', '*', '', '*x'])][:r.choice([1, 2, 2, 2])] + ['x'] * r.choice([0, 0, 1]))
    return []
CASES.append(dict(orig=0x060200, new='Host_Maps_f', args=_maps, out=[PBUF_OUT, logout(4)], n=40))
CASES.append(dict(orig=0x060270, new='Host_Changelevel_f', args=_maps, out=[PBUF_OUT], n=2))
def _restart(r, u):
    s = Strs(u); st = W8Stubs(u)
    st.add(0x106380, ['ebx']).add(fake(7), []).add(0x0A18A0, []).add(0x09FEC0, []).add(0x09FEF0, ['s0$', 's1']).add(0x07B930, ['eax']).add(0x09FC00, ['s0'])
    wr(u, 0x5EF1D8, 'I', fake(7))
    def frs(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]; uc.mem_write(p, b'save1\0'); return r.choice([0, p])
    st.add(0x060290, [], fn=frs).add(0x061450, ['ecx$'], eax=r.choice([0, 1]))
    wm = SCRATCH + 0x6000; wr(u, wm + 0x180, 'I', 0x5678); wr(u, 0x5EF8F0, 'I', wm)
    wr(u, 0x785458, 'i', r.choice([0, 0, 1])); wr(u, 0x5EF7C0, 'i', r.choice([1, 1, 0])); wr(u, 0x748648, 'i', r.choice([1, 1, 0]))
    wr(u, 0x7812E0, 'i', r.choice([0, 3, 5])); u.mem_write(0x5EF7F0, r.choice([b'\0', b'de_dust\0']))
    wr(u, 0x37802C, 'I', s.add('cs_office'))
    return []
for a, n in ((0x0604E0, 'Host_Restart_f'), (0x0605D0, 'Host_Reload_f')):
    CASES.append(dict(orig=a, new=n, args=_restart, out=[(0x7812E0, 4, 'bytes'), logout(0x10)], n=60))
def _reconnect(r, u):
    s = Strs(u); st = W8Stubs(u)
    st.add(0x06B520, ['s0', 's1'], eax=s.add('1.2.3.4')).add(0x03B970, ['edi$']).add(0x055CB0, []).add(0x069630, ['esi'])
    wr(u, 0x7812E0, 'i', r.choice([0, 1, 2, 3, 5])); wr(u, 0x785788, 'i', r.choice([0, 0, 1]))
    buf = SCRATCH + 0x7000; u.mem_write(buf, b'\0' * 0x100)
    wr(u, 0x781344, 'IHHIii', 0, r.choice([0, 2, 3]), 0, buf, 0x100, r.choice([0, 5]))
    wr(u, 0x784800, 'i', 4); wr(u, 0x377D00, 'f', 0.5)
    return []
CASES.append(dict(orig=0x060680, new='Host_Reconnect_f', args=_reconnect,
                  out=[(0x7812E0, 4, 'bytes'), (0x784800, 4, 'bytes'), (0x377D00, 4, 'bytes'), (0x781344, 0x14, 'bytes'), (SCRATCH + 0x7000, 0x100, 'bytes'), logout(8)], n=60))
def _cl2(r, u):
    s = Strs(u); st = W8Stubs(u); hooks(st, u); printf_stub(st, u, 0x040790)
    st.add(0x055CB0, []).add(0x106380, ['ebx']).add(0x061680, [], eax=r.choice([0, 0x4444])).add(0x09FEC0, [])
    fs = SCRATCH + 0x3000; wr(u, fs, 'I', fs + 0x10)
    for k in range(0x30): wr(u, fs + 0x10 + 4 * k, 'I', fake(16 + k))
    st.add(fake(16 + 0x98 // 4), ['ecx', 's0$'], retn=4); wr(u, 0x438C28, 'I', fs)
    st.add(0x09FEF0, ['s0$', 's1$'], eax=r.choice([0, 1, 1])).add(0x0AC090, ['s0$', 's1$']).add(0x060CE0, ['esi'])
    st.add(0x0625A0, ['ecx$', 's0'], eax=r.choice([0, 1])).add(0x0A0690, []).add(0x062C30, ['s0$', 's1$']).add(0x09FC00, ['s0'])
    wr(u, 0x5EF7C0, 'i', r.choice([1, 1, 1, 0])); wr(u, 0x785458, 'i', r.choice([0, 0, 0, 1])); wr(u, 0x5EF7C4, 'ii', r.choice([0, 0, 0, 1]), 0)
    wr(u, 0x636CE8, 'i', r.choice([1, 1, 2])); wr(u, 0x5EF7D0, 'd', r.uniform(0, 1000)); u.mem_write(0x5EF7F0, r.choice([b'\0', b'c1a0\0', b'z' * 70 + b'\0']))
    argv(u, s, ['changelevel2'] + [r.choice(['c1a1', 'q' * 80, '', 'landmark'])] * r.choice([0, 1, 2, 2, 3]))
    return []
CASES.append(dict(orig=0x063290, new='Host_Changelevel2_f', args=_cl2, out=[PBUF_OUT, (0x5EF7A0, 4, 'bytes'), (0x5EF7C4, 8, 'bytes'), (0x63B000, 4, 'bytes'), logout(0x20)], n=150))
def _info(r, u):
    s = Strs(u); st = W8Stubs(u); hooks(st, u); printf_stub(st, u, 0x040790)
    st.add(0x065760, ['s0', 's1$', 's2$', 's3']).add(0x03CB30, ['ebx']).add(0x0659E0, ['ecx'])
    clients(r, u, 1); wr(u, 0x6CDFEC, 'I', CL); wr(u, CL + 0x4CC8, 'i', 0)
    wr(u, 0x748648, 'i', r.choice([0, 1]))
    full = r.choice(['\\name\\bob\\rate\\2500', 'name\\bob', '\\*sid\\1\\x\\y', '\\name', '\\a\\b\\', '', '\\\\', '\\k' * 3])
    w = r.choice([['setinfo'], ['setinfo', 'name', 'bob'], ['setinfo', '*x', 'y'], ['setinfo', 'a'], ['fullinfo', full], ['fullinfo']])
    argv(u, s, w)
    return []
INFO = [PBUF_OUT, (CL + 0x4CC8, 4, 'bytes'), logout(0x10)]
CASES.append(dict(orig=0x063530, new='Host_FullInfo_f', args=_info, out=INFO, n=150))
CASES.append(dict(orig=0x063700, new='Host_SetInfo_f', args=_info, out=INFO, n=100))
def _say(r, u):
    s = Strs(u); st = W8Stubs(u); hooks(st, u); printf_stub(st, u, 0x0AC190); printf_stub(st, u, 0x094090)
    st.add(0x03CB30, ['ebx'])
    cv = SCRATCH + 0x5000; wr(u, cv, 'II', 0, s.add(r.choice(['My Server', 'h' * 120])))
    st.add(0x041F20, ['s0$'], eax=r.choice([0, cv]))
    n = r.choice([0, 1, 3]); clients(r, u, n); wr(u, 0x6CDFEC, 'I', 0x1234)
    wr(u, 0x7812E0, 'i', r.choice([0, 0, 1])); wr(u, 0x748648, 'i', r.choice([0, 1]))
    txt = r.choice(['hello', '"quoted hi"', 'x' * 100, '"' + 'y' * 90 + '"', '"', ''])
    a = SCRATCH + 0x5800; u.mem_write(a, txt.encode() + b'\0'); wr(u, 0x5518E0, 'I', r.choice([a, a, 0]))
    argv(u, s, ['say', 'w'][:r.choice([1, 2, 2])])
    return []
for a, n in ((0x063800, 'Host_SayEngine'), (0x063990, 'Host_Say_f')):
    CASES.append(dict(orig=a, new=n, args=_say, out=[PBUF_OUT, (SCRATCH + 0x5800, 0x80, 'bytes'), (0x6CDFEC, 4, 'bytes'), logout(0x10)], n=100))
def _kick(r, u):
    s = Strs(u); st = W8Stubs(u); hooks(st, u); printf_stub(st, u, 0x040790); printf_stub(st, u, 0x05C3E0)
    st.add(0x03CB30, ['ebx']).add(0x11D8E0, ['esi$'])
    st.own(0x05C600, ['s0', 's1', 's2$'], 'SV_DropClient')
    n = r.choice([0, 1, 3]); clients(r, u, n)
    for i in range(n):
        c = CL + 0x5010 * i; wr(u, c + 0x4BA4, 'i', i + 2); u.mem_write(c + 0x4D10, r.choice([b'Bob\0', b'bob\0', b'Al\0']))
    me = SCRATCH + 0x9800; u.mem_write(me, b'\0' * 0x40); wr(u, me + 0x24, 'i', r.choice([1, 1, 3]))
    wr(u, 0x6CDFEC, 'I', r.choice([me, CL]) if n else me)
    wr(u, 0x748648, 'i', r.choice([0, 1, 1])); wr(u, 0x5EF7C0, 'i', r.choice([0, 1, 1, 1]))
    w = r.choice([['kick'], ['kick', 'Bob'], ['kick', 'Al', 'go', 'away'], ['kick', '#3'], ['kick', '#', '2', 'bye'], ['kick', '#9']])
    argv(u, s, w)
    a = SCRATCH + 0x5800; u.mem_write(a, (' '.join(w[1:]) + '\0').encode()); wr(u, 0x5518E0, 'I', a)
    return []
KICK = [PBUF_OUT, (0x6CDFEC, 4, 'bytes'), logout(0x20)]
CASES.append(dict(orig=0x063D10, new='Host_Kick_f', args=_kick, out=KICK, n=200))
CASES.append(dict(orig=0x063F70, new='Host_BotKick_f', args=_kick, out=KICK, n=200))
def _bgetmod(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790)
    st.add(0x06CFD0, []).add(0x06D150, []).add(0x06B520, ['s0', 's1'], eax=s.add('5.6.7.8')).add(0x06CC70, ['ebx', 's0', 'ecx$', 's1', 's2'])
    wr(u, 0x448ABC, 'i', r.choice([0, 1])); wr(u, 0x551E1C, 'i', r.choice([0, 1])); wr(u, 0x378854, 'i', r.choice([0, 1])); wr(u, 0x551E6C, 'i', 7)
    wr(u, 0x377D6C, 'i', r.choice([0, 0, 1]))
    m = SCRATCH + 0x6000; u.mem_write(m, bytes(r.randrange(256) for _ in range(0x100)))
    k = r.choice([0, 1, 3])
    for i in range(3): wr(u, m + 0x40 * i + 0x2C, 'I', m + 0x40 * (i + 1) if i + 1 < k else 0)
    wr(u, 0x551D80, 'I', m if k else 0)
    return []
CASES.append(dict(orig=0x064A50, new='Host_BGetMod_f', args=_bgetmod, out=[PBUF_OUT, (0x448ABC, 4, 'bytes'), (0x378854, 4, 'bytes'), (0x551E6C, 4, 'bytes'), logout(0x10)], n=60))
# ---- config files
def _infowv(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x0468A0, fmtarg=1)
    st.add(0x041F20, ['s0$'], fn=lambda uc, rg, esp: 0x1234 if cstr(uc, struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]) == b'name' else 0)
    u.mem_write(0x785148, r.choice([b'\\name\\bob\\rate\\2500\\*sid\\5\0', b'name\\x\\k\\\0', b'\\a\0', b'\0', b'\\a\\b\\c\0', b'\\\\\\x\0']))
    wr(u, 0x43E100, 'i', r.randrange(-3, 5))
    return [0x777]
CASES.append(dict(orig=0x05BF00, new='Info_WriteVars', args=_infowv, orig_regs={'edi': 0}, out=[PBUF_OUT, (0x43E100, 4, 'bytes'), logout(8)], n=60))
def cfgstubs(r, u, st, s):
    printf_stub(st, u, 0x040790)
    fs = SCRATCH + 0x3000; wr(u, fs, 'I', fs + 0x10)
    for k in range(0x30): wr(u, fs + 0x10 + 4 * k, 'I', fake(16 + k))
    opens = [r.choice([0, 0x55, 0x55]), r.choice([0, 0x66])]
    st.add(fake(16 + 0x2C // 4), ['ecx', 's0$', 's1$', 's2'], retn=12, fn=lambda uc, rg, esp: opens.pop(0) if opens else 0)
    st.add(fake(16 + 0x30 // 4), ['ecx', 's0'], retn=4)
    st.add(fake(16 + 0x7C // 4), ['ecx', 's0$', 's2'], retn=12, fn=lambda uc, rg, esp: uc.mem_write(struct.unpack('<I', uc.mem_read(esp + 8, 4))[0], b'Z:\\config.cfg\0'))
    wr(u, 0x438C28, 'I', fs)
    st.add(0x22D3F3, ['s0$', 's1']).add(0x0661A0, [], eax=r.choice([0, 1, 5, 5])).add(0x0661F0, ['edi']).add(0x0426C0, ['edi'])
    k = st.n; st.add(0x05BF00, ['edi'], rid=k).add(sym('Info_WriteVars'), ['s0'], rid=k)
    printf_stub(st, u, 0x0468A0, fmtarg=1)
    kb = SCRATCH + 0x6000; wr(u, kb, 'iii', 0, 0, r.choice([0, 1, 3])); wr(u, kb + 0x10, 'iii', 0, 0, r.choice([0, 1]))
    names = {b'in_mlook': r.choice([0, kb]), b'in_jlook': r.choice([0, kb + 0x10])}
    st.add(fake(8), ['s0$'], fn=lambda uc, rg, esp: names.get(cstr(uc, struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]), 0))
    wr(u, 0x7D6CE4, 'I', r.choice([0, fake(8), fake(8)]))
    wr(u, 0x551D7C, 'i', r.choice([0, 1, 1, 1])); wr(u, 0x7812E0, 'i', r.choice([0, 1, 1])); wr(u, 0x377DCC, 'f', r.choice([0.0, 1.0]))
def _wcfg(r, u):
    s = Strs(u); st = W8Stubs(u); cfgstubs(r, u, st, s)
    wr(u, 0x5518E0, 'I', s.add(r.choice(['mycfg', 'config', 'Server', '../x', 'autoexec2', 'listenserver', 'a' * 250])))
    return []
CASES.append(dict(orig=0x05BFF0, new='Host_WriteConfiguration', args=_wcfg, out=[PBUF_OUT, logout(0x20)], n=150))
CASES.append(dict(orig=0x05C1D0, new='Host_WriteCustomConfig', args=_wcfg, out=[PBUF_OUT, logout(0x20)], n=150))
