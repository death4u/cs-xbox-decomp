"""p4: keys.c console commands (src/engine/keys_p4.c)"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout
from w8util import W8Stubs
from w14util import Strs
from w26util import printf_stub, PBUF_OUT
CASES = []
KB = 0x6CABE0
BINDS = ['', '+attack', '+duck;+jump', 'say hi', 'toggleconsole', 'quit']
KEYS = ['', 'a', 'Z', 'ENTER', 'ESCAPE', 'escape', 'MOUSE1', 'nokey', 'F1', 'TAB', 'kp_ins', 'x']
def _args(r, u, s, argv):
    wr(u, 0x4253E8, 'I', len(argv))
    for i, a in enumerate(argv): wr(u, 0x4251A8 + 4 * i, 'I', s.add(a))
def _binds(r, u, s, dense=0.3):
    for i in range(256): wr(u, KB + 4 * i, 'I', s.add(r.choice(BINDS)) if r.random() < dense else 0)
def _stubs(u):
    st = W8Stubs(u); st.add(0x065D20, ['ebx', 'eax$']); printf_stub(st, u, 0x040790); return st
def _unbind(r, u):
    s = Strs(u); _binds(r, u, s); _stubs(u)
    _args(r, u, s, ['unbind'] + [r.choice(KEYS) for _ in range(r.choice([0, 1, 1, 1, 2]))]); return []
OUT = [logout(0x10), PBUF_OUT]
CASES.append(dict(orig=0x065DC0, new='Key_Unbind_f', args=_unbind, out=OUT, n=200))
def _unbindall(r, u):
    s = Strs(u); _binds(r, u, s, r.choice([0, 0.1, 0.5, 1])); _stubs(u); return []
CASES.append(dict(orig=0x065EA0, new='Key_Unbindall_f', args=_unbindall, out=[logout(0x200)], n=20))
def _esc(r, u):
    st = W8Stubs(u); st.add(0x03B970, ['edi$']); st.add(0x03BB50, []); st.add(0x0AC090, ['s0$'])
    wr(u, 0x5EF188, 'i', r.choice([0, 1, 0x10, 0x14, 4])); wr(u, 0x551DF0, 'i', r.choice([0, 1, 2]))
    wr(u, 0x551DF4, 'i', 5); u.mem_write(0x6CA740, b'hello\0'); wr(u, 0x5EF7A0, 'i', 7); wr(u, 0x551F98, 'i', 9); return []
CASES.append(dict(orig=0x065ED0, new='Key_Escape_f', args=_esc, out=[logout(0x10), (0x5EF188, 4, 'bytes'), (0x5EF7A0, 4, 'bytes'), (0x551F98, 4, 'bytes'), (0x551DF0, 8, 'bytes'), (0x6CA740, 8, 'bytes')], n=60))
WORDS = ['+attack', 'say', 'hello', 'world', '"x"', 'a' * 300, '+duck;+jump', '']
def _bind(r, u):
    s = Strs(u); _binds(r, u, s); _stubs(u)
    n = r.choice([1, 2, 2, 3, 3, 4, 6])
    _args(r, u, s, ['bind'] + ([r.choice(KEYS)] if n > 1 else []) + [r.choice(WORDS) for _ in range(max(0, n - 2))]); return []
CASES.append(dict(orig=0x065F40, new='Key_Bind_f', args=_bind, out=OUT, n=300))
