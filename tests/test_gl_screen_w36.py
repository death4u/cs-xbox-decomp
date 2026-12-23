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
