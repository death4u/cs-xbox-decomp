"""w14: cvar.c / cmd.c / common.c helpers"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake, f2i, cstr, post, canon, sym
from w8util import W8Stubs
from w14util import Strs, dtramp, DT_O, DT_OUT
OUT = SCRATCH + 0x20000
HEAP = SCRATCH + 0x40000
CASES = []
WORDS = ['abc', 'ABC', 'aBd', 'ab', '', 'xyz{', 'Z_', 'sv_gravity', 'SV_GRAVITY', '`', '@']
def _strncasecmp(r, u):
    s = Strs(u)
    return [s.add(r.choice(WORDS)), s.add(r.choice(WORDS)), r.choice([0, 1, 2, 3, 99999, -1])]
CASES.append(dict(orig=0x03DC30, new='Q_strncasecmp', args=_strncasecmp, orig_regs={'ecx': 0, 'edx': 1, 'eax': 2}, ret='eax', n=400))
NUMS = ['0', '1', '-1', '123', '0x1F', '0XfF', '-0x10', "'a", "-'b", '12abc', '', '-', '3.25', '.5', '1.', '-0.125', '1.2.3',
        '99999999999', '0x', '0xG', '7e3', ' 5', '1e', '0.000001', '1234.5678', '0x7fffffff', '2147483648']
def _atoi(r, u):
    s = Strs(u); w = r.choice(NUMS)
    if r.random() < 0.3: w = ''.join(r.choice('0123456789.-xXaFg\'') for _ in range(r.randrange(0, 12)))
    return [s.add(w)]
CASES.append(dict(orig=0x03DC80, new='Q_atoi', args=_atoi, orig_regs={'edx': 0}, ret='eax', n=400))
def _atof(r, u):
    dtramp(u, 0x03DD30, 'Q_atof')
    return _atoi(r, u)
CASES.append(dict(orig=DT_O, new='w14_dtramp', args=_atof, orig_regs={'ecx': 0}, out=[DT_OUT], n=500))
# ---- cvars
CV = OUT + 0x2000
NAMES = ['developer', 'console', 'chase_up', 'Chase_back', 'net_log', 'gl_ztrick', 'vid_d3d', 'a', 'zz', 'sv_gravity', 'sv_', '_x']
def cvars(r, u, s, n=None, flags=lambda r: 0):
    names = r.sample(NAMES, r.randrange(0, 8) if n is None else n)
    names.sort(key=lambda x: x.lower())
    for i, nm in enumerate(names):
        wr(u, CV + 0x20 * i, 'IIifI', s.add(nm), s.add('%d' % i), flags(r), float(i), CV + 0x20 * (i + 1) if i + 1 < len(names) else 0)
        wr(u, 0x434A20 + 4 * i, 'I', CV + 0x20 * i)
    wr(u, 0x551928, 'I', len(names)); wr(u, 0x551924, 'I', CV if names else 0)
    return names
MDP = (0x0C8690, ['ecx', 's0$', 's1'], 'Mem_DPrintf', ['s0', 's1$', 's2'])
HB = HEAP + 0x100
VALS = ['1', '0', '', 'abc', 'a\x01b\x1fc', '\x02\x03', '-2.5', 'longer value here', '"q"', 'x' * 60]
def _directset(r, u):
    s = Strs(u); st = W8Stubs(u)
    V = CV; old = r.choice(VALS)
    wr(u, V, 'IIifI', s.add(r.choice(NAMES)), s.add(old), r.choice([0, 0x80, 2, 4, 6, 0x24, 0x104, 0x86, 0x84, 0xA6, 0x1A6, 0x7]), 3.0, 0)
    wr(u, 0x7812E0, 'i', r.choice([0, 0, 1, 2, 3, 5]))
    u.mem_write(HB, b'\xAA' * 0x60); u.mem_write(OUT + 0x50, b'\xBB' * 4)
    st.add(0x0659B0, ['s0', 'eax$', 's1$', 's2']).add(0x09F900, ['s0$', 's1'])
    st.add(0x03ECE0, ['s0', 's1'], eax=OUT + 0x50).add(0x03F300, ['s0$', 's1$', 's2$'], eax=s.add('vastr')).add(0x03ED90, ['ecx', 'edi$'])
    st.add(0x094090, ['s0$', 's1$', 's2$']).add(0x05C460, ['s0$', 's1$', 's2$']).add(0x22C609, ['s0'])
    st.own(*MDP).own(0x0C8E90, ['eax'], 'Z_Malloc', ['s0'], eax=HB)
    wr(u, 0x552318, 'i', r.randrange(50))
    nv = r.choice(VALS + [old, old])
    return [r.choice([V, V, V, 0]), r.choice([s.add(nv)] * 9 + [0])]
CASES.append(dict(orig=0x041F90, new='Cvar_DirectSet', args=_directset, out=[(CV, 0x14, 'bytes'), (HB, 0x60, 'bytes'), (OUT + 0x50, 4, 'bytes'), (0x552318, 4, 'bytes'), logout(12)], n=500))
def _cvarset(r, u):
    s = Strs(u); cvars(r, u, s); st = W8Stubs(u); wr(u, 0x3785E0, 'I', fake(80)); st.add(fake(80), [])
    st.own(0x041F90, ['s0', 's1$'], 'Cvar_DirectSet')
    return [s.add(r.choice(NAMES + ['b', 'DEVELOPER'])), s.add(r.choice(VALS))]
CASES.append(dict(orig=0x0421D0, new='Cvar_Set', args=_cvarset, orig_regs={'eax': 0}, out=[logout(3)], n=200))
def _removehud(r, u):
    s = Strs(u); cvars(r, u, s, flags=lambda r: r.choice([0, 0x10, 0x11, 1, 0x10]))
    st = W8Stubs(u); st.add(0x22C609, ['s0']).own(*MDP); wr(u, 0x552318, 'i', r.randrange(50))
    return []
CASES.append(dict(orig=0x042400, new='Cvar_RemoveHudCvars', args=_removehud, out=[(0x434A20, 0x40, 'bytes'), (0x551924, 8, 'bytes'), (CV, 0x200, 'bytes'), (0x552318, 4, 'bytes'), logout(20)], n=300))
LINES = ['developer', 'developer 1', '"a b" c', '', '  ', 'sv_gravity "800"', 'x // y', 'a;b', '"' + 'q' * 600 + '"', 'one\ntwo', '{ }']
def _multitok(r, u):
    s = Strs(u); u.mem_write(0x5C9668, b'\xCC' * 0x204)
    return [s.add(r.choice(LINES))]
CASES.append(dict(orig=0x042500, new='Cvar_IsMultipleTokens', args=_multitok, orig_regs={'eax': 0}, ret='eax', out=[(0x5C9668, 0x204, 'bytes')], n=300))
def argv(r, u, s, words):
    n = r.randrange(0, 4)
    for i in range(n): wr(u, 0x4251A8 + 4 * i, 'I', s.add(r.choice(words)))
    wr(u, 0x4253E8, 'I', n)
def _cvarcmd(r, u):
    s = Strs(u); cvars(r, u, s, flags=lambda r: r.choice([0, 0x40])); st = W8Stubs(u)
    st.add(0x1141E0, [])   # the debug hooks (Cmd_Argv, Cmd_Argc, Cvar_FindVar) are Con_DPrintf
    argv(r, u, s, NAMES + ['b', 'developer 1', 'a b', '5', '"x"'])
    wr(u, 0x7812E0, 'i', r.choice([0, 1, 2, 3])); wr(u, 0x778A5C, 'i', r.choice([1, 2, 16]))
    st.own(0x041F90, ['s0', 's1$'], 'Cvar_DirectSet').add(0x040790, ['s0$', 's1$'])   # (the third argument only for some formats)
    return []
CASES.append(dict(orig=0x042580, new='Cvar_Command', args=_cvarcmd, ret='eax', out=[logout(6)], n=400))
def _writevars(r, u):
    s = Strs(u); cvars(r, u, s, flags=lambda r: r.choice([0, 1, 3])); W8Stubs(u).add(0x0468A0, ['s0', 's1$', 's2$', 's3$'])
    return [0x1234]
CASES.append(dict(orig=0x0426C0, new='Cvar_WriteVariables', args=_writevars, orig_regs={'edi': 0}, out=[logout(10)], n=100))
def _md5print(r, u):
    H = OUT + 0x10; u.mem_write(H, bytes(r.randrange(256) for _ in range(16))); u.mem_write(0x4349E0, b'\x77' * 0x40)
    return [H]
CASES.append(dict(orig=0x041E30, new='MD5_Print', args=_md5print, orig_regs={'ebx': 0}, ret='eax', out=[(0x4349E0, 0x40, 'bytes')], n=50))
def _argv(r, u):
    s = Strs(u); argv(r, u, s, ['a', 'b']); W8Stubs(u).add(0x1141E0, ['s0'])
    return [r.randrange(0, 5)]
CASES.append(dict(orig=0x03C5E0, new='Cmd_Argv', args=_argv, ret='eax', out=[logout(1)], n=50))
def _argc(r, u):
    s = Strs(u); argv(r, u, s, ['a']); W8Stubs(u).add(0x1141E0, [])
    return []
CASES.append(dict(orig=0x03C5D0, new='Cmd_Argc', args=_argc, ret='eax', out=[logout(1)], n=10))
def _args(r, u):
    wr(u, 0x5518E0, 'I', r.randrange(1 << 32)); return []
CASES.append(dict(orig=0x03C610, new='Cmd_Args', args=_args, ret='eax', n=10))
