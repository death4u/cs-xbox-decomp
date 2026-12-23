"""w26: cmd.c / common.c leftovers"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake, sym, cstr, ftramp, FT_O, OUTF
from w8util import W8Stubs
from w14util import Strs
from w26util import printf_stub, PBUF_OUT, run_str, snprintf_stub
CASES = []
OUT = SCRATCH + 0x20000
BIG = SCRATCH + 0x100000
def heap(st, u, size=0x4000):
    u.mem_write(BIG, b'\xAB' * size); p = [BIG]
    def m(uc, rg, esp):
        n = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]; a = p[0]; p[0] = (a + n + 15) & ~15; return a
    st.add(0x22D86A, ['s0'], fn=m).add(0x22C609, ['s0'])
def argv(u, s, words):
    a = [s.add(w) for w in words]
    u.mem_write(0x4251A8, struct.pack('<%dI' % len(a), *a)); wr(u, 0x4253E8, 'i', len(a))
WORDS = ['-dev', '+map', 'de_dust', '+set', 'developer', '1', '-', '+', '+exec', 'a+b', 'x-y', '']
def _stuff(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); heap(st, u); st.add(0x03B9D0, ['eax$'])
    n = r.choice([0, 1, 2, 5, 12]); av = OUT + 0x100
    for i in range(n): wr(u, av + 4 * i, 'I', 0 if (i and r.random() < 0.1) else s.add(r.choice(WORDS)))
    wr(u, 0x748528, 'i', n); wr(u, 0x7482E4, 'I', av); wr(u, 0x552318, 'i', 3)
    argv(u, s, ['stuffcmds', 'x'][:r.choice([1, 1, 1, 2])])
    return []
CASES.append(dict(orig=0x03BCD0, new='Cmd_StuffCmds_f', args=_stuff, out=[PBUF_OUT, logout(8), (BIG, 0x400, 'bytes'), (0x552318, 4, 'bytes')], n=300))
FILE = SCRATCH + 0x60000
def _exec(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); st.add(0x22C609, ['s0'])
    st.add(0x03BB50, []).add(0x03BA80, ['s0$'])
    data = r.choice([b'echo hi\nbind x y\n', b'a\nb\nc\n' * 10, b''])
    u.mem_write(FILE, data + b'\0'); found = r.choice([0, FILE, FILE])
    def load(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 8, 4))[0]; uc.mem_write(p, struct.pack('<i', len(data))); return found
    st.add(0x03FD30, ['s0$'], fn=load)
    wr(u, 0x748660 + 0xC, 'ii', r.choice([0x4000, 40]), r.choice([0, 10, 30]))
    name = r.choice(['autoexec.cfg', 'x.cfg', 'valve.rc', 'a.txt', 'a.b.cfg', 'c:x.cfg', '..\\x.cfg', 'dir/../a.cfg', 'game.cfg', 'cfg', 'x.cfgx', 'noext'])
    argv(u, s, ['exec', name, 'z'][:r.choice([1, 2, 2, 2, 3])])
    return []
CASES.append(dict(orig=0x03BF60, new='Cmd_Exec_f', args=_exec, out=[PBUF_OUT, logout(0x40), (0x747DC0, 0x40, 'bytes')], n=300))
PATHS = ['maps/de_dust.bsp', 'de_dust', 'a.b/c', 'a\\b.c\\d.e', '.cfg', '', 'x.', 'dir/file.longextension', 'a/b/c', '/', 'file.tar.gz']
def _skip(r, u):
    s = Strs(u); return [s.add(r.choice(PATHS))]
CASES.append(dict(orig=0x03EDF0, new='COM_SkipPath', args=_skip, orig_regs={'edx': 0}, ret='eax', n=100))
def _strip(r, u):
    s = Strs(u); o = OUT + 0x10; u.mem_write(o - 8, b'\x77' * 0x60); return [s.add(r.choice(PATHS)), o]
CASES.append(dict(orig=0x03EE10, new='COM_StripExtension', args=_strip, orig_regs={'esi': 0}, out=[(OUT + 8, 0x60, 'bytes')], n=100))
def _ext(r, u):
    s = Strs(u); u.mem_write(0x4339D0, b'\x55' * 8); return [s.add(r.choice(PATHS))]
CASES.append(dict(run=run_str, orig=0x03EE80, new='COM_FileExtension', args=_ext, orig_regs={'eax': 0}, out=[(0x4339D0, 8, 'bytes')], n=100))
def _defext(r, u):
    s = Strs(u); p = OUT + 0x100; u.mem_write(p, r.choice(PATHS + ['x' * 250]).encode().ljust(0x120, b'\0'))
    return [p, s.add(r.choice(['.cfg', '.bsp', '']))]
CASES.append(dict(orig=0x03EF20, new='COM_DefaultExtension', args=_defext, orig_regs={'edx': 0}, out=[(OUT + 0x100, 0x120, 'bytes')], n=100))
ALIAS = SCRATCH + 0x40000
def _alias(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); heap(st, u); wr(u, 0x552318, 'i', 3)
    n = r.choice([0, 1, 3]); prev = 0
    for i in range(n):
        a = ALIAS + 0x30 * i; u.mem_write(a, b'\0' * 0x28)
        wr(u, a, 'I', prev); u.mem_write(a + 4, r.choice([b'jump', b'buy', b'x' * 31]) + b'\0'); wr(u, a + 0x24, 'I', s.add(r.choice(['+jump\n', 'say hi\n', '\n']))); prev = a
    wr(u, 0x748644, 'I', prev)
    words = ['alias', r.choice(['jump', 'buy', 'new', 'y' * 31, 'z' * 32]), '+jump', 'say', 'hi', 'w' * 300, 'v' * 400, 'u' * 400]
    argv(u, s, words[:r.choice([1, 2, 2, 3, 5, 8])])
    return []
CASES.append(dict(orig=0x03C260, new='Cmd_Alias_f', args=_alias, out=[PBUF_OUT, (ALIAS, 0x90, 'bytes'), (0x748644, 4, 'bytes'), (BIG, 0x800, 'bytes'), (0x552318, 4, 'bytes')], n=300))
FS = OUT + 0x3000
CMDS = SCRATCH + 0x50000
def _cmdlist(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790)
    vt = FS + 0x10; wr(u, FS, 'I', vt)
    for k in range(0x34): wr(u, vt + 4 * k, 'I', fake(16 + k))
    st.add(fake(16 + 0x2C // 4), ['ecx', 's0$', 's1$', 's2'], retn=12, eax=r.choice([0, 0x4444, 0x4444])).add(fake(16 + 0x30 // 4), ['ecx', 's0'], retn=4)
    wr(u, 0x438C28, 'I', FS)
    st.add(0x0468A0, ['s0', 's1$', 's2$'])
    names = ['map', 'maps', 'MaxPlayers', 'echo', 'exec', 'a_very_long_command_name_here', 'm']
    prev = 0
    for i, nm in enumerate(names):
        a = CMDS + 0x10 * i; wr(u, a, 'IIII', prev, s.add(nm), 0, 0); prev = a
    wr(u, 0x5518E4, 'I', prev)
    words = ['cmdlist', r.choice(['?', 'log', 'LOG', 'ma', 'M', '', 'x']), r.choice(['ma', 'e', '', 'zz'])]
    argv(u, s, words[:r.choice([1, 2, 2, 3])])
    return []
CASES.append(dict(orig=0x03CCD0, new='Cmd_CmdList_f', args=_cmdlist, out=[PBUF_OUT, logout(16)], n=300))
CV = SCRATCH + 0x58000
def _pcv(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); snprintf_stub(st, u); st.add(0x0468A0, ['s0', 's1$', 's2$'])
    v = r.choice([0.0, 1.0, -1.0, 2.5, 100.0, 1e9, -0.5, 0.0001, r.uniform(-1000, 1000), float(r.randrange(-99999, 99999))])
    wr(u, CV, 'IIif', s.add(r.choice(['sv_gravity', 'x' * 30, ''])), s.add('str'), r.randrange(0, 16), v)
    return [CV, r.choice([0, 0x4444])]
CASES.append(dict(orig=0x042700, new='Cvar_PrintCvar', args=_pcv, orig_regs={'esi': 0, 'edi': 1}, out=[PBUF_OUT, logout(4)], n=300))
# ---- bit coords, usercmds
def _rbc(r, u):
    st = W8Stubs(u); bits = [r.random() < 0.5 for _ in range(40)]; pos = [0]
    def one(uc, rg, esp): v = bits[pos[0] % 40]; pos[0] += 1; return int(v)
    st.add(0x03E4D0, [], fn=one).add(0x03E560, ['eax'], fn=lambda uc, rg, esp: r.randrange(0, 1 << rg['eax']))
    ftramp(u, 0x03E6E0, 'MSG_ReadBitCoord')
    return []
CASES.append(dict(orig=FT_O, new='w3_ftramp', args=_rbc, out=[(OUTF, 4, 'f32'), logout(8)], n=200))
def coordv(r): return r.choice([0.0, 0.1, 0.125, -0.125, -0.1, 0.13, 1.0, -1.0, 4095.9, 5000.0, -4096.0, r.uniform(-5000, 5000), r.uniform(-1, 1)])
def _wbc(r, u):
    st = W8Stubs(u); st.add(0x03E160, ['s0']).add(0x03E220, ['eax', 'ecx'])
    return [struct.unpack('<I', struct.pack('<f', coordv(r)))[0]]
CASES.append(dict(orig=0x03E760, new='MSG_WriteBitCoord', args=_wbc, out=[logout(8)], n=300))
def _wbv(r, u):
    st = W8Stubs(u); st.add(0x03E160, ['s0']).add(0x03E220, ['eax', 'ecx'])
    v = OUT + 0x40; wr(u, v, 'fff', coordv(r), coordv(r), coordv(r)); return [v]
CASES.append(dict(orig=0x03E7F0, new='MSG_WriteBitVec3Coord', args=_wbv, out=[logout(24)], n=300))
def _wuc(r, u):
    st = W8Stubs(u); st.add(0x046070, ['ecx$'], eax=OUT + 0x80); wr(u, OUT + 0x80, 'I', 0x7777)
    st.add(0x044840, ['s0', 's1', 's2', 'esi', 'eax']).add(0x03E1D0, [])   # (its argument is unused: the original passes `to`)
    buf = OUT + 0x100; wr(u, buf, 'IHHIii', 0, 0, 0, 0x5000, 0x100, r.randrange(0, 50)); u.mem_write(0x4319C0, b'\x99' * 12)
    return [buf, OUT + 0x200, OUT + 0x300]
CASES.append(dict(orig=0x03E080, new='MSG_WriteUsercmd', args=_wuc, orig_regs={'eax': 0}, out=[(0x4319C0, 12, 'bytes'), logout(4)], n=20))
def _ruc(r, u):
    st = W8Stubs(u); st.add(0x094D50, ['s0$'], eax=0x7777); st.add(0x0448F0, ['s0', 's1', 's2'], fn=lambda uc, rg, esp: uc.mem_write(0x42FFF8, struct.pack('<i', r.randrange(0, 60))))
    st.add(0x067600, ['ecx'])
    wr(u, 0x6BA580, 'IHHIii', 0, 0, 0, 0x5000, 0x100, r.randrange(0, 50)); wr(u, 0x748404, 'i', r.randrange(0, 52)); wr(u, 0x748524, 'i', 0)
    u.mem_write(0x42FFF8, b'\x99' * 0x18)
    return [OUT + 0x200, OUT + 0x300]
CASES.append(dict(orig=0x03EC30, new='MSG_ReadUsercmd', args=_ruc, orig_regs={'edi': 0}, out=[(0x42FFF8, 0x18, 'bytes'), (0x748404, 4, 'bytes'), (0x748524, 4, 'bytes'), logout(4)], n=100))
# ---- hex helpers, disconnect reason
def _hex(r, u):
    s = Strs(u); o = OUT + 0x400; u.mem_write(o, b'\x55' * 0x40)
    t = ''.join(r.choice('0123456789abcdefABCDEFxyz /') for _ in range(r.randrange(0, 60)))
    return [s.add(t), r.randrange(0, 61), o]
CASES.append(dict(orig=0x03DE60, new='COM_HexConvert', args=_hex, orig_regs={'ebx': 0, 'edi': 1, 'eax': 2}, out=[(OUT + 0x400, 0x40, 'bytes')], n=200))
def _bin(r, u):
    st = W8Stubs(u); snprintf_stub(st, u); b = OUT + 0x600; u.mem_write(b, bytes(r.randrange(256) for _ in range(0x900)))
    u.mem_write(0x430810, b'\x66' * 0x1000)
    return [b, r.choice([0, 1, 16, 100, 2047, 2048, 2100])]
CASES.append(dict(orig=0x03DEE0, new='COM_BinPrintf', args=_bin, orig_regs={'ebx': 1}, ret='eax', out=[(0x430810, 0x1000, 'bytes')], n=40))
def _explain(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790)
    u.mem_write(0x5EF6A0, b'\x77' * 256); wr(u, 0x551F9C, 'i', 0)
    return [r.choice([0, 1]), s.add(r.choice(['#Valve_Reject_Server_Full', 'Kicked %s', 'z' * 300, '', '%s%s'])), s.add(r.choice(['you', 'q' * 200])), s.add('b')]
CASES.append(dict(orig=0x03DF70, new='COM_ExplainDisconnection', args=_explain, out=[(0x5EF6A0, 256, 'bytes'), (0x551F9C, 4, 'bytes'), (0x42FBF8, 0x400, 'bytes'), PBUF_OUT], n=100))
