"""agent w36: the screen (gl_screen.c): centre print, radio / chat texts, ..."""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i
from w22env import rf, vec, qgl
S1 = SCRATCH + 0x100; S2 = SCRATCH + 0x200; W = SCRATCH + 0x1000
TXT = [b'Required number of votes: 3\0', b'A player cast a vote for map change\0', b'#Cstrike_Hello\0', b'\0', b'x' * 200 + b'\0']
def wstr(u, a, s): u.mem_write(a, s.encode('utf-16-le') + b'\0\0')
def locfn(uc, regs, esp):
    p = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
    return W + 0x100 * (uc.mem_read(p, 1)[0] % 4) if p else 0
def loc2(uc, regs, esp): return W + 0x400 + 0x100 * (uc.mem_read(regs['ebx'], 1)[0] % 2)
def strs(r, u):
    for i in range(6): wstr(u, W + 0x100 * i, r.choice(['abc', 'abc', 'Hello there', 'x' * 30, '']))
def _cp(r, u):
    s = Stubs(u); s.add(0x0BA690, ['s0$'], fn=locfn); strs(r, u)
    u.mem_write(S1, r.choice(TXT)); u.mem_write(0x551CD8, r.choice(TXT)[:127])
    wr(u, 0x6CE280, 'f', r.choice([0.0, 2.0, -1.0])); wr(u, 0x37768C, 'f', r.choice([2.0, 3.5])); wr(u, 0x74A290, 'd', rf(r, 0, 5000))
    wr(u, 0x551CC4, 'II', r.choice([0, W, W + 0x100, W + 0x200]), r.choice([0, W, W + 0x300, W + 0x200]))
    return [r.choice([S1, S1, S1, S2])]
CASES = [dict(orig=0x055180, new='SCR_CenterPrint', args=_cp, orig_regs={'esi': 0},
              out=[(0x551CD8, 0x80, 'bytes'), (0x6CE280, 0x10, 'bytes'), (0x551CC4, 8, 'bytes'), logout(4)], n=500)]
def _ui(r, u):
    s = Stubs(u); s.add(0x0BA690, ['s0$'], fn=locfn); s.add(0x0BB6A0, ['ebx$'], fn=loc2); strs(r, u)
    u.mem_write(S1, r.choice(TXT)); u.mem_write(S2, r.choice(TXT)); wr(u, 0x74A290, 'd', rf(r, 0, 5000))
    return [S1, S2]
UOUT = [(0x6CE300, 0x200, 'bytes'), (0x551CCC, 8, 'bytes'), logout(4)]
CASES += [dict(orig=0x055230, new='UI_SetRadioText', args=_ui, orig_regs={'ebx': 0}, out=UOUT, n=100),
          dict(orig=0x055270, new='UI_SetChatText', args=_ui, orig_regs={'ebx': 0}, out=UOUT, n=100)]
FONT = SCRATCH + 0x3000; FPTR = SCRATCH + 0x3100; LS = SCRATCH + 0x2000; WLOG = SCRATCH + 0x5000
def wlog(get):
    # appends the wide string an argument points at (to its terminator) to WLOG
    def f(uc, regs, esp):
        a = get(uc, regs, esp); w = b''
        while a:
            c = bytes(uc.mem_read(a + len(w), 2))
            if c == b'\0\0' or len(w) > 400: break
            w += c
        n = struct.unpack('<I', uc.mem_read(WLOG, 4))[0]; uc.mem_write(WLOG + 4 + n, w + b'\xFF\xFF'); wr(uc, WLOG, 'I', n + len(w) + 2)
    return f
def arg(k): return lambda uc, regs, esp: struct.unpack('<I', uc.mem_read(esp + 4 + 4 * k, 4))[0]
def fonts(r, u, s):
    s.add(0x0BCBC0, ['ebx', 's0', 's1', 's2', 's3', 's4', 's5', 's6', 's7'], st0=1.0, fn=wlog(lambda uc, regs, esp: regs['edi']))
    s.add(0x0BC900, []); s.add(0x0BCD60, ['ecx', 'eax*4'], eax=FPTR); wr(u, FPTR, 'I', FONT)
    h = r.choice([20.0, 13.5, 7.25])
    def ext(uc, regs, esp): wr(uc, struct.unpack('<I', uc.mem_read(esp + 12, 4))[0], 'f', h); return 1
    s.add(0x0B96A0, ['s0', 's3'], retn=16, fn=lambda uc, regs, esp: (wlog(lambda uc, regs, esp: regs['eax'])(uc, regs, esp), ext(uc, regs, esp))[1])
    s.add(0x0BCB40, ['eax'], fn=wlog(arg(0)), st0=r.choice([100.0, 543.5, 544.0, 600.25, 496.0, 497.5]))
    s.add(0x0BCD00, ['eax', 's0'])
    wr(u, 0x552049, 'B', r.choice([0, 1])); wr(u, 0x74A290, 'd', rf(r, 10, 5000))
def lines(r, u, a):
    t = ''.join(r.choice(['ab', 'c', '\n', '\n\n', 'x' * 30, 'Hello there ']) for _ in range(r.randrange(1, 12)))
    wstr(u, a, t)
def _lines(r, u):
    s = Stubs(u); fonts(r, u, s); lines(r, u, LS)
    wr(u, 0x74A27C, 'i', r.choice([0, 1])); wr(u, 0x6CE28C, 'f', rf(r, 0, 5000)); wr(u, 0x3776B4, 'f', r.choice([8.0, 100.0]))
    t = struct.unpack('<f', u.mem_read(0x6CE28C, 4))[0]; wr(u, 0x74A290, 'd', t + r.choice([0.0, 0.5, 2.0, 30.0]))
    return [LS, r.randrange(0, 400), r.randrange(0, 300), 1, 2, 3, r.randrange(256)]
COUT = [(0x43DF20, 162, 'bytes'), logout(0x40), (WLOG, 0x800, 'bytes')]
def _center(r, u):
    s = Stubs(u); fonts(r, u, s); lines(r, u, LS); lines(r, u, LS + 0x400)
    wr(u, 0x551CC4, 'II', r.choice([0, LS]), r.choice([0, LS + 0x400])); wr(u, 0x6CE280, 'f', r.choice([0.0, -1.0, 0.5, 1.5, 3.0]))
    wr(u, 0x74A27C, 'i', 0)
    return []
def _radio(r, u):
    s = Stubs(u); fonts(r, u, s); strs(r, u); wstr(u, 0x6CE3E0, 'Bob'); wstr(u, 0x6CE460, 'Fire in the hole'); wstr(u, 0x6CE420, 'Alice')
    wstr(u, 0x6CE300, r.choice(['hi', 'x' * 100])); t = rf(r, 0, 5000); wr(u, 0x551CCC, 'ff', t, t)
    wr(u, 0x74A290, 'd', t + r.choice([0.0, 1.0, 2.4, 2.6, 4.9, 5.1, 100.0]))
    return []
CASES += [dict(orig=0x0552B0, new='SCR_DrawCenterLines', args=_lines, orig_regs={'eax': 0}, out=COUT, n=800),
          dict(orig=0x055490, new='SCR_DrawCenterString', args=_center, out=COUT, n=800),
          dict(orig=0x0555A0, new='SCR_DrawRadioText', args=_radio, out=[logout(0x10), (WLOG, 0x400, 'bytes')], n=300),
          dict(orig=0x055670, new='SCR_DrawChatText', args=_radio, out=[logout(0x10), (WLOG, 0x400, 'bytes')], n=300)]
def _check(r, u):
    s = Stubs(u); s.add(0x0555A0, []); s.add(0x055670, []); s.add(0x055490, [])
    t = rf(r, 10, 5000); wr(u, 0x74A290, 'd', t)
    wr(u, 0x551CCC, 'ff', r.choice([0.0, t - 1, t - 5, t - 4.99]), r.choice([0.0, t - 1, t - 6]))
    wr(u, 0x6CE280, 'f', r.choice([0.0, 1.0, 0.01, -2.0])); wr(u, 0x6CE0E0, 'd', r.choice([0.01, 0.1]))
    wr(u, 0x74A27C, 'i', r.choice([0, 0, 1])); wr(u, 0x551DF0, 'i', r.choice([0, 0, 1])); wr(u, 0x551CC8, 'I', 1234)
    return []
CASES += [dict(orig=0x055790, new='SCR_CheckDrawCenterString', args=_check, out=[(0x551CC4, 0x10, 'bytes'), (0x6CE280, 4, 'bytes'), logout(4)], n=500)]
def _calc(r, u):
    wr(u, 0x377668, 'f', r.choice([5.0, 10.0, 90.0, 170.0, 171.0, 9.99])); wr(u, 0x74A27C, 'i', r.choice([0, 1]))
    wr(u, 0x6CE3C8, 'i', r.choice([640, 50, 95, 96, 720, 1])); wr(u, 0x6CE274, 'i', r.choice([480, 30, 576, 7]))
    wr(u, 0x6E7A30, 'I', r.getrandbits(32)); wr(u, 0x6CE240, 'i', 5); wr(u, 0x6CE2CC, 'i', 5)
    return []
def _size(r, u):
    s = Stubs(u); s.add(0x0421F0, ['s0$', 's1']); wr(u, 0x377660, 'f', r.choice([10.0, 29.0, 30.0, 31.0, 110.0, 119.5, 120.0, 130.0]))
    return []
CASES += [dict(orig=0x055850, new='SCR_CalcRefdef', args=_calc,
               out=[(0x377660, 0xC, 'bytes'), (0x6CE240, 4, 'bytes'), (0x6CE2CC, 4, 'bytes'), (0x6CE284, 4, 'bytes'), (0x6E7A20, 0x14, 'bytes'), (0x6CE260, 0x14, 'bytes')], n=300),
          dict(orig=0x055970, new='SCR_SizeUp_f', args=_size, out=[(0x6CE2CC, 4, 'bytes'), logout(4)], n=100),
          dict(orig=0x0559B0, new='SCR_SizeDown_f', args=_size, out=[(0x6CE2CC, 4, 'bytes'), logout(4)], n=100)]
def _init(r, u):
    s = Stubs(u); s.add(0x0422A0, ['s0']); s.add(0x03C760, ['s0$', 's1']); return []
CASES += [dict(orig=0x0559F0, new='SCR_Init', args=_init, out=[(0x6CE40C, 4, 'bytes'), logout(0x10)], n=5)]
def _plaque(r, u):
    s = Stubs(u); s.add(0x106380, ['ebx']); s.add(0x055E10, ['s0'])
    wr(u, 0x7812E0, 'i', r.choice([0, 2, 3, 4, 5, 6])); wr(u, 0x784800, 'i', r.choice([1, 2, 2])); wr(u, 0x6CE040, 'd', rf(r, 0, 1000))
    for a in (0x6CE280, 0x6CE408, 0x6CE288, 0x6CE240, 0x6CE2F0, 0x6CE278): wr(u, a, 'i', 7)
    return []
def _tile(r, u):
    s = Stubs(u); s.add(0x0476C0, ['s0', 's1', 's2', 's3', 's4', 's5', 's6', 's7'])
    wr(u, 0x6E7A20, '4i', r.choice([0, 5, -3]), r.choice([0, 10]), r.choice([320, 300]), r.choice([152, 100, 160]))
    return []
CASES += [dict(orig=0x055CB0, new='SCR_BeginLoadingPlaque', args=_plaque, out=[(0x6CE240, 0x200, 'bytes'), logout(4)], n=200),
          dict(orig=0x055D40, new='SCR_TileClear', args=_tile, out=[logout(4)], n=200)]
