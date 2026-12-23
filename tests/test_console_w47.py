"""w47: console.c (040620-040ED0)"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake, f2i, sym
from w8util import W8Stubs
from w14util import Strs
from w26util import printf_stub, PBUF_OUT
from w34util import FakeFS, WBUF_OUT
CASES = []
LINES = 0x744060
LINES_OUT = (LINES, 201 * 78, 'bytes')
VIS, CX, CCUR, WRAP = 0x551910, 0x551918, 0x55191C, 0x551914
STATE_OUT = [(VIS, 4, 'bytes'), (CX, 4, 'bytes'), (CCUR, 4, 'bytes'), (WRAP, 4, 'bytes')]
INPUT, INLEN = 0x743FE0, 0x551920
WORDS = ['', 'a', 'hello world', 'x' * 77, 'y' * 78, 'z' * 79, 'q' * 200]
def state(r, u, lines=True):
    wr(u, VIS, 'i', r.choice([0, 1, 1, 1]))
    wr(u, CCUR, 'i', r.choice([0, 1, 5, 9, 10, 11, 100, 199, 200, r.randrange(201)]))
    wr(u, CX, 'i', r.choice([0, 1, 9, 10, 11, 150, 200, r.randrange(201), struct.unpack('<i', u.mem_read(CCUR, 4))[0]]))
    wr(u, WRAP, 'i', r.choice([0, 1]))
    if lines:
        for i in range(201):
            w = r.choice(WORDS + ['line %d' % i])[:77]
            u.mem_write(LINES + 78 * i, w.encode() + b'\0')
        if r.random() < 0.5: u.mem_write(LINES + 78 * 200, b'\0')
def _vis(r, u):
    wr(u, VIS, 'i', r.choice([0, 1, 5])); return []
CASES.append(dict(orig=0x040620, new='Con_IsVisible', args=_vis, ret='eax', n=10))
CASES.append(dict(orig=0x040630, new='Con_ToggleConsole_f', args=_vis, out=[(VIS, 4, 'bytes')], n=10))
def crt(st, u, r):
    st.add(0x23743F, ['s0$', 's1', 's2'], eax=r.choice([3, -1])).add(0x233D08, ['s0', 's1$', 's2']).add(0x233E34, ['s0'])
FMTS = [('%s', 1), ('%s %d\n', 2), ('plain\n', 0), ('%d: %s', 2)]
def fmtargs(r, s):
    f, n = r.choice(FMTS)
    a = [s.add(r.choice(['hello', 'x' * 100, 'y' * 2000, 'z' * 5000, '']))]
    if n == 2: a = ([r.randrange(-999, 999)] + a) if f.startswith('%d') else (a + [r.randrange(-999, 999)])
    return [s.add(f)] + a[:n]
def _dlog(r, u):
    s = Strs(u); st = W8Stubs(u); crt(st, u, r)
    return [s.add(r.choice(['qconsole.log', 'a.txt']))] + fmtargs(r, s)
CASES.append(dict(orig=0x040720, new='Con_DebugLog', args=_dlog, out=[(0x4345E0, 0x400, 'bytes'), logout(6)], n=60))
def _printf(r, u):
    s = Strs(u); st = W8Stubs(u); crt(st, u, r); state(r, u)
    printf_stub(st, u, 0x0AC190)
    st.add(0x09B570, [], fn=lambda uc, rg, esp: uc.mem_write(0x637C20, b'\0'))
    wr(u, 0x6391A4, 'i', r.choice([0, 0, 1, 2])); wr(u, 0x551900, 'i', r.choice([0, 1]))
    wr(u, 0x551D7C, 'i', r.choice([0, 1, 1])); wr(u, 0x551904, 'i', r.choice([0, 1, 1])); wr(u, 0x7812E0, 'i', r.choice([0, 1, 2]))
    u.mem_write(0x637C20, b'o' * r.choice([0, 10, 1000, 1390, 1399]) + b'\0')
    return fmtargs(r, s)
CASES.append(dict(orig=0x040790, new='w47_Con_Printf', args=_printf,
                  out=[LINES_OUT, (0x637C20, 1400, 'bytes'), (0x4345E0, 0x400, 'bytes'), PBUF_OUT, logout(8)] + STATE_OUT, n=200))
def _safe(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790)
    wr(u, 0x6CE278, 'i', r.choice([0, 1, 7])); wr(u, 0x551908, 'i', r.choice([0, 5]))
    return fmtargs(r, s)
CASES.append(dict(orig=0x0408A0, new='Con_SafePrintfEngine', args=_safe, out=[PBUF_OUT, (0x6CE278, 4, 'bytes'), (0x551908, 4, 'bytes')], n=80))
def _scroll(r, u):
    state(r, u, lines=False); u.mem_write(LINES + 78 * 200, bytes([r.choice([0, 65])])); return []
CASES.append(dict(orig=0x040920, new='Con_ConsoleUp_f', args=_scroll, out=STATE_OUT, n=150))
CASES.append(dict(orig=0x040970, new='Con_ConsoleDown_f', args=_scroll, out=STATE_OUT, n=150))
def _addline(r, u):
    s = Strs(u); state(r, u); return [s.add(r.choice(WORDS))]
CASES.append(dict(orig=0x0409C0, new='Con_AddLine', args=_addline, orig_regs={'ecx': 0}, out=[LINES_OUT] + STATE_OUT, n=150))
def _exec(r, u, buttons=False):
    st = W8Stubs(u); st.add(0x03B970, ['edi$']); wr(u, VIS, 'i', r.choice([0, 1, 1]))
    n = r.choice([0, 1, 50, 97, 98, 99, 100, 127]); u.mem_write(INPUT, b'c' * n + b'\0'); u.mem_write(INLEN, bytes([n]))
    return [r.choice([0, 1, 0x10, 0x11, 0x20, 0x101, 0x110])] if buttons else []
INPUT_OUT = [(INPUT, 0x80, 'bytes'), (INLEN, 1, 'bytes'), (VIS, 4, 'bytes'), logout(2)]
CASES.append(dict(orig=0x040A40, new='Con_ConsoleExecute_f', args=_exec, out=INPUT_OUT, n=60))
CASES.append(dict(orig=0x040A90, new='Con_HandleButtons', args=lambda r, u: _exec(r, u, True), out=INPUT_OUT, n=80))
def _joy(r, u):
    _scroll(r, u)
    v = [-1.0, -0.5, -0.49, 0.0, 0.3, 0.5, 0.51, 1.0, float('nan')]
    return [f2i(r.choice(v)), f2i(r.choice(v))]
CASES.append(dict(orig=0x040AC0, new='Con_HandleJoystick', args=_joy, out=STATE_OUT, n=200))
def _draw(r, u):
    st = W8Stubs(u); state(r, u)
    u.mem_write(INPUT, r.choice([b'', b'say hi', b'x' * 99]) + b'\0')
    st.add(0x0BB6A0, ['ebx$'], fn=lambda uc, rg, esp: rg['ebx'])
    st.add(0x0BCBC0, ['edi$', 'ebx', 's0', 's1', 's2', 's3', 's4', 's5', 's6', 's7'], st0=1.5)
    return []
CASES.append(dict(orig=0x040B20, new='Con_DrawConsole', args=_draw, out=[logout(0x20)], n=150))
NOTE_OUT = (0x4339D8, 32 * 0x60, 'bytes')
def hook(st, u, addr, r):
    """the hook (default the no-op 1141E0) gets pointers to the first two arguments: log them, sometimes change the first"""
    if r.random() < 0.3: return
    ch = r.choice([None, 3, 40])
    def fn(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
        if ch is not None: wr(uc, p, 'I', ch if ch != 3 else SCRATCH + 0x5800)
    st.add(fake(3), ['s0*4', 's1*4'], fn=fn); wr(u, addr, 'I', fake(3))
def _nprintf(r, u):
    s = Strs(u); st = W8Stubs(u); wr(u, 0x6CE040, 'd', r.uniform(0, 5000))
    wr(u, SCRATCH + 0x5800, 'iffff', 3, 1.5, 0.25, 0.5, 0.75)
    if r.random() < 0.5: wr(u, 0x372168, 'fff', 0.1, 0.2, 0.3)
    hook(st, u, 0x378568, r)
    return [r.choice([-1, 0, 5, 31, 32, 100])] + fmtargs(r, s)
CASES.append(dict(orig=0x040C50, new='Con_NPrintf', args=_nprintf, out=[NOTE_OUT, logout(2)], n=100))
def _nxprintf(r, u):
    s = Strs(u); st = W8Stubs(u); wr(u, 0x6CE040, 'd', r.uniform(0, 5000))
    info = SCRATCH + 0x5000
    wr(u, info, 'iffff', r.choice([-1, 0, 7, 31, 32]), r.uniform(0, 10), r.random(), r.random(), r.random())
    wr(u, SCRATCH + 0x5800, 'iffff', 3, 1.5, 0.25, 0.5, 0.75)
    hook(st, u, 0x37856C, r)
    return [r.choice([info, info, 0])] + fmtargs(r, s)
CASES.append(dict(orig=0x040CE0, new='Con_NXPrintf', args=_nxprintf, out=[NOTE_OUT, logout(2)], n=100))
def _dump(r, u):
    st = W8Stubs(u); printf_stub(st, u, 0x040790); state(r, u)
    k = r.choice([0, 1, 3, 1000])
    fs = FakeFS(st, u, files={'condump%03d.txt' % i: b'x' for i in range(min(k, 1000))}); fs.nowrite = r.random() < 0.2
    if k == 1000: wr(u, CCUR, 'i', 2)
    else: wr(u, CCUR, 'i', r.choice([-1, 0, 2, 5]))
    return []
CASES.append(dict(orig=0x040D80, new='Con_Dump_f', args=_dump, out=[WBUF_OUT, PBUF_OUT, logout(0x20)], n=40))
