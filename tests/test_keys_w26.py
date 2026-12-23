"""w26: keys.c leftovers, the interface registry"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake, sym, cstr
from w8util import W8Stubs
from w14util import Strs
from w26util import run_str
CASES = []
REGS = SCRATCH + 0x30000
def _ci(r, u):
    s = Strs(u); st = W8Stubs(u)
    names = ['VEngineClient', 'VFileSystem', 'VGUI_Panel007', 'x']
    n = r.randrange(0, 4); prev = 0
    for i in range(n):
        a = REGS + 0x10 * i; st.add(fake(i), [], eax=0x1000 + i)
        wr(u, a, 'III', fake(i), s.add(names[i]), prev); prev = a
    wr(u, 0x551DE0, 'I', prev)
    rc = SCRATCH + 0x31000; wr(u, rc, 'i', 7)
    return [s.add(r.choice(names + ['VEngine', ''])), r.choice([0, rc])]
CASES.append(dict(orig=0x065B10, new='CreateInterface', args=_ci, ret='eax', out=[(SCRATCH + 0x31000, 4, 'bytes'), logout(4)], n=100))
def _msg(r, u):
    st = W8Stubs(u); st.add(0x03B970, ['edi$'])
    n = r.choice([0, 1, 5, 119, 120]); wr(u, 0x551DF4, 'i', n)
    u.mem_write(0x6CA740, bytes(r.randrange(32, 127) for _ in range(n)) + b'\0' + b'\x55' * (127 - n))
    u.mem_write(0x378498, b'say_team\0'); wr(u, 0x551DF0, 'i', 2)
    return [r.choice([13, 169, 27, 31, 32, 65, 127, 128, 200, 126])]
CASES.append(dict(orig=0x065B90, new='Key_Message', args=_msg, orig_regs={'eax': 0}, out=[(0x551DF0, 8, 'bytes'), (0x6CA740, 128, 'bytes'), (0x378498, 16, 'bytes'), logout(4)], n=200))
def _s2k(r, u):
    s = Strs(u); return [r.choice([0, s.add(r.choice(['', 'a', 'Z', 'ENTER', 'enter', 'MOUSE1', 'mwheelup', 'nokey', 'F1', 'kp_ins', 'TAB']))])]
CASES.append(dict(orig=0x065C70, new='Key_StringToKeynum', args=_s2k, orig_regs={'edi': 0}, ret='eax', n=200))
def _k2s(r, u):
    return [r.choice([-1, 0, 9, 13, 32, 33, 65, 126, 127, 128, 200, 241, 255, 1000, r.randrange(-5, 300)])]
CASES.append(dict(run=run_str, orig=0x065CD0, new='Key_KeynumToString', args=_k2s, orig_regs={'ecx': 0}, out=[(0x43EB20, 2, 'bytes')], n=300))
