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
# ---- cmd.c
TB = OUT + 0x4000      # cmd_text data
def cmdtext(r, u, s, texts=('echo a\n', 'b;c', '"x;y";z\n', 'wait\n', '', 'a\nb\nc', 'x' * 30, '"\n', ';;')):
    t = ''.join(r.choice(texts) for _ in range(r.randrange(0, 4))).encode()[:0x3F]
    u.mem_write(TB, b'\x11' * 0x40); u.mem_write(TB, t)
    wr(u, 0x748660, 'IHHIii', s.add('cmd_text'), r.choice([0, 2, 3]), 0, TB, 0x40, len(t))
    return t
CBUF_OUT = [(0x748660, 0x14, 'bytes'), (TB, 0x40, 'bytes')]
def _insert(r, u):
    s = Strs(u); cmdtext(r, u, s); st = W8Stubs(u)
    HB2 = HEAP + 0x200; u.mem_write(HB2, b'\x22' * 0x40)
    st.own(0x0C8E90, ['eax'], 'Z_Malloc', ['s0'], eax=HB2).own(*MDP).add(0x22C609, ['s0']).add(0x040790, ['s0$'])
    return [s.add(r.choice(['exec x.cfg\n', '', 'y' * 20, 'z' * 0x3F]))]
CASES.append(dict(orig=0x03B9D0, new='Cbuf_InsertText', args=_insert, orig_regs={'eax': 0}, out=CBUF_OUT + [(HEAP + 0x200, 0x40, 'bytes'), (0x552318, 4, 'bytes'), logout(6)], n=200))
CASES.append(dict(orig=0x03BA80, new='Cbuf_InsertTextLines', args=_insert, out=CBUF_OUT + [(HEAP + 0x200, 0x40, 'bytes'), (0x552318, 4, 'bytes'), logout(6)], n=200))
def _execute(r, u):
    s = Strs(u); cmdtext(r, u, s); st = W8Stubs(u)
    def ex(uc, rg, esp, own):
        line = cstr(uc, struct.unpack('<I', uc.mem_read(esp + (8 if own else 4), 4))[0])
        if b'wait' in line: uc.mem_write(0x748640, struct.pack('<i', 1))
    wr(u, 0x748640, 'i', 0)
    st.add(0x03CA10, ['eax', 's0$'], fn=lambda uc, rg, esp: ex(uc, rg, esp, False), rid=0)
    st.add(sym('Cmd_ExecuteString'), ['s0', 's1$'], fn=lambda uc, rg, esp: ex(uc, rg, esp, True), rid=0)
    return []
CASES.append(dict(orig=0x03BB50, new='Cbuf_Execute', args=_execute, out=CBUF_OUT + [(0x748640, 4, 'bytes'), logout(12)], n=300))
def _copystr(r, u):
    s = Strs(u); st = W8Stubs(u); u.mem_write(HEAP + 0x100, b'\x33' * 0x40)
    st.add(0x22D86A, ['s0'], eax=HEAP + 0x100).own(*MDP); wr(u, 0x552318, 'i', r.randrange(50))
    return [s.add(r.choice(['', 'a', 'hello world', 'x' * 40]))]
CASES.append(dict(orig=0x03C1E0, new='CopyString', args=_copystr, ret='eax', out=[(HEAP + 0x100, 0x40, 'bytes'), (0x552318, 4, 'bytes'), logout(3)], n=100))
def heapstub(st, u):
    wr(u, HEAP, 'I', HEAP + 0x10)
    def m(uc, rg, esp):
        n = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]; p = struct.unpack('<I', uc.mem_read(HEAP, 4))[0]
        uc.mem_write(HEAP, struct.pack('<I', p + ((n + 15) & ~15))); uc.mem_write(p, b'\x44' * n); return p
    st.add(0x22D86A, ['s0'], fn=m)
CMDLINES = ['map de_dust', '  echo "a b"  c', '', '   ', '\n', 'x\ny', 'a b c d e f', '"' + 'q' * 0x210 + '"', 'cmd say hi', 'say "x" // c',
            'one\xa0two', 'setinfo name x', 'alias1 arg']
def _tokenize(r, u):
    s = Strs(u); st = W8Stubs(u); heapstub(st, u); st.own(*MDP).add(0x22C609, ['s0']); wr(u, 0x552318, 'i', r.randrange(50))
    n = r.randrange(0, 3)
    for i in range(n): wr(u, 0x4251A8 + 4 * i, 'I', s.add('old%d' % i))
    wr(u, 0x4253E8, 'I', n); wr(u, 0x5518E0, 'I', 0x1234)
    line = r.choice(CMDLINES)
    if r.random() < 0.05: line = ' '.join(['w'] * 90)
    t = s.add(line); post(lambda u: (u.mem_write(0x5518E0, struct.pack('<I', (struct.unpack('<I', u.mem_read(0x5518E0, 4))[0] - t) & 0xFFFFFFFF))))
    return [t]
CASES.append(dict(orig=0x03C620, new='Cmd_TokenizeString', args=_tokenize, orig_regs={'eax': 0}, out=[(0x4253E8, 4, 'bytes'), (0x4251A8, 0x140, 'bytes'), (0x5518E0, 4, 'bytes'), (HEAP, 0x1000, 'bytes'), (0x552318, 4, 'bytes'), logout(0x60)], n=200))
CMDN = ['exec', 'echo', 'alias', 'wait', 'cmdlist', 'Exec', 'map', 'zz', 'a']
CMDS = OUT + 0x3000
def cmds(r, u, s, flags=lambda r: 0):
    n = r.sample(CMDN, r.randrange(0, 6)); n.sort(key=lambda x: x.lower())
    for i, nm in enumerate(n): wr(u, CMDS + 0x10 * i, 'IIIi', CMDS + 0x10 * (i + 1) if i + 1 < len(n) else 0, s.add(nm), fake(100 + i), flags(r))
    wr(u, 0x5518E4, 'I', CMDS if n else 0)
    return n
def _addmalloc(r, u):
    s = Strs(u); cmds(r, u, s); st = W8Stubs(u)
    V = OUT + 0x10; wr(u, V, 'II', 0, s.add(r.choice(['', '', 'x'])))
    st.own(0x041F20, ['s0$'], 'Cvar_FindVar', eax=r.choice([0, 0, V])).add(0x040790, ['s0$', 's1$'])
    st.add(0x22D86A, ['s0'], eax=HEAP); u.mem_write(HEAP, b'\x33' * 0x20)
    return [s.add(r.choice(CMDN + ['b', 'map2', 'ZZZ'])), 0x4444, r.choice([0, 2, 3])]
CASES.append(dict(orig=0x03C8C0, new='Cmd_AddMallocCommand', args=_addmalloc, orig_regs={'edi': 0}, out=[(0x5518E4, 4, 'bytes'), (OUT + 0x3000, 0x60, 'bytes'), (HEAP, 0x20, 'bytes'), logout(5)], n=200))
def _addgame(r, u):
    s = Strs(u); W8Stubs(u).add(0x03C8C0, ['edi$', 's0', 's1'], rid=0).add(sym('Cmd_AddMallocCommand'), ['s0$', 's1', 's2'], rid=0)
    return [s.add('kick'), 0x5555]
CASES.append(dict(orig=0x03C970, new='Cmd_AddGameCommand', args=_addgame, out=[logout(2)], n=5))
def _removemalloc(r, u):
    s = Strs(u); cmds(r, u, s, flags=lambda r: r.choice([0, 1, 2, 3])); W8Stubs(u).add(0x22C609, ['s0'])
    return [r.choice([1, 2, 3])]
CASES.append(dict(orig=0x03C990, new='Cmd_RemoveMallocedCommands', args=_removemalloc, orig_regs={'ebx': 0}, out=[(0x5518E4, 4, 'bytes'), (CMDS, 0x60, 'bytes'), logout(6)], n=200))
def _execstr(r, u):
    s = Strs(u); names = cmds(r, u, s, flags=lambda r: r.choice([0, 1])); st = W8Stubs(u)
    for i in range(6): st.add(fake(100 + i), [])
    st.add(0x1141E0, [])
    A = OUT + 0x5000; al = r.sample(['alias1', 'ALIAS2', 'x', 'map'], r.randrange(0, 4))
    for i, nm in enumerate(al):
        u.mem_write(A + 0x30 * i, b'\0' * 0x28); wr(u, A + 0x30 * i, 'I', A + 0x30 * (i + 1) if i + 1 < len(al) else 0)
        u.mem_write(A + 0x30 * i + 4, nm.encode()); wr(u, A + 0x30 * i + 0x24, 'I', s.add('val_' + nm))
    wr(u, 0x748644, 'I', A if al else 0)
    st.own(0x03C620, ['eax$'], 'Cmd_TokenizeString', ['s0$'], fn=lambda uc, rg, esp: tok(uc))
    words = [r.choice(names + ['alias1', 'alias2', 'X', 'nothing', 'MAP'] if names else ['alias1', 'x', 'none'])] + ['arg'] * r.randrange(0, 2)
    if r.random() < 0.1: words = []
    def tok(uc):
        for i, w in enumerate(words): uc.mem_write(0x4251A8 + 4 * i, struct.pack('<I', s.add(w)))
        uc.mem_write(0x4253E8, struct.pack('<I', len(words)))
    st.own(0x03B9D0, ['eax$'], 'Cbuf_InsertText', ['s0$']).add(0x020370, ['eax$']).own(0x042580, [], 'Cvar_Command', eax=r.choice([0, 1]))
    st.own(0x03CB30, ['ebx'], 'Cmd_ForwardToServerInternal', ['s0'])
    wr(u, 0x7812E0, 'i', r.choice([0, 1, 3, 4, 5])); wr(u, 0x785454, 'i', r.choice([0, 1])); wr(u, 0x78578C, 'i', r.choice([0, 0, 1]))
    return [r.choice([0, 1]), s.add('line')]
CASES.append(dict(orig=0x03CA10, new='Cmd_ExecuteString', args=_execstr, orig_regs={'eax': 0}, out=[(0x748648, 4, 'bytes'), logout(6)], n=300))
def _fwd(r, u):
    s = Strs(u); st = W8Stubs(u); st.add(0x1141E0, []).add(0x040790, ['s0$', 's1$']).add(0x0AC090, ['s0$'])
    argv(r, u, s, ['cmd', 'say', 'setinfo', 'x' * 30, 'Cmd'])
    wr(u, 0x5518E0, 'I', s.add(r.choice(['hello there', 'a' * 50, ''])))
    wr(u, 0x7812E0, 'i', r.choice([0, 1, 3, 4, 5, 5])); wr(u, 0x785458, 'i', r.choice([0, 0, 0, 1])); wr(u, 0x5EF670, 'i', r.choice([0, 0, 0, 1]))
    B = OUT + 0x6000; D = OUT + 0x6100; u.mem_write(D, b'\x55' * 0x80)
    wr(u, B, 'IHHIii', s.add('buf'), r.choice([0, 1]), 0, D, r.choice([0x80, 0x20]), r.choice([0, 0x10, 0x60]))
    return [B]
CASES.append(dict(orig=0x03CB30, new='Cmd_ForwardToServerInternal', args=_fwd, orig_regs={'ebx': 0}, ret='eax', out=[(OUT + 0x6000, 0x14, 'bytes'), (OUT + 0x6100, 0x80, 'bytes'), logout(6)], n=300))
def _echo(r, u):
    s = Strs(u); argv(r, u, s, ['a', 'b', 'cc']); st = W8Stubs(u).add(0x1141E0, [])
    def cp(uc, rg, esp):   # log the word printed by "%s " (the final "\n" has no argument)
        f = cstr(uc, struct.unpack('<I', uc.mem_read(esp + 4, 4))[0])
        if f == b'%s ': uc.mem_write(OUT, cstr(uc, struct.unpack('<I', uc.mem_read(esp + 8, 4))[0]) + b'|'); 
    st.add(0x040790, ['s0$'], fn=cp)
    return []
CASES.append(dict(orig=0x03C170, new='Cmd_Echo_f', args=_echo, out=[logout(12)], n=50))
def _wait(r, u): wr(u, 0x748640, 'i', 0); return []
CASES.append(dict(orig=0x03B8F0, new='Cmd_Wait_f', args=_wait, out=[(0x748640, 4, 'bytes')], n=3))
