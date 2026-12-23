"""w44: keys.c rest: Key_CountBindings, Key_WriteBindings, Key_NameForBinding, Key_Event"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake
from w8util import W8Stubs
from w14util import Strs
CASES = []
KB = 0x6CABE0
BINDS = ['', '+attack', '+duck;+jump', 'say hi', '+use;say x;+reload', 'toggleconsole', '+a;', ';', 'quit']
def _binds(r, u, s, dense=0.3):
    for i in range(256):
        wr(u, KB + 4 * i, 'I', s.add(r.choice(BINDS)) if r.random() < dense else 0)
def _count(r, u):
    s = Strs(u); _binds(r, u, s, r.random()); return []
CASES.append(dict(orig=0x0661A0, new='Key_CountBindings', args=_count, ret='eax', n=50))
def _write(r, u):
    s = Strs(u); _binds(r, u, s, r.choice([0, 0.05, 0.3])); st = W8Stubs(u); st.add(0x0468A0, ['s0', 's1$', 's2$', 's3$'])
    return [0x1234]
CASES.append(dict(orig=0x0661F0, new='Key_WriteBindings', args=_write, orig_regs={'edi': 0}, out=[logout(0x60)], n=30))
def _nfb(r, u):
    s = Strs(u); _binds(r, u, s, r.choice([0.02, 0.3]))
    return [s.add(r.choice(['attack', 'ATTACK', '+attack', 'duck', 'say', 'say hi', 'quit', 'zz', '', 'toggle']))]
CASES.append(dict(orig=0x066230, new='Key_NameForBinding', args=_nfb, ret='eax', out=[(0x43EB20, 2, 'bytes')], n=200))
def _ev(r, u):
    s = Strs(u); _binds(r, u, s, r.choice([0.3, 0.9]))
    st = W8Stubs(u); st.add(0x03B970, ['edi$']); st.add(0x040790, ['s0$', 's1$']); st.add(0x0AC090, ['s0$']); st.add(0x065B90, ['eax'])
    key = r.choice([r.randrange(256), 127, 255, 150, 134, 27, 200, 230, 65, 32])
    wr(u, 0x551DF0, 'i', r.choice([0, 0, 1, 2]))
    if r.random() < 0.5:
        st.add(fake(1), ['s0', 's1', 's2$'], eax=r.choice([0, 1, 1])); wr(u, 0x7D6D28, 'I', fake(1))
    else: wr(u, 0x7D6D28, 'I', 0)
    wr(u, 0x6CDBE0 + 4 * key, 'i', r.choice([0, 0, 1, 5]))
    for a in (0x6CA7C0, ):   # keyshift
        for i in range(256): wr(u, a + 4 * i, 'i', i if r.random() < 0.7 else r.randrange(256))
    for a in (0x6CB3E0, 0x6CB7E0):
        for i in range(256): wr(u, a + 4 * i, 'i', r.random() < 0.5)
    wr(u, 0x551DE4, 'i', r.choice([0, 1])); wr(u, 0x55190C, 'i', r.choice([0, 1])); wr(u, 0x551910, 'i', r.choice([0, 1]))
    wr(u, 0x5EF188, 'i', r.choice([0, 0x10, 0x14])); wr(u, 0x785458, 'i', r.choice([0, 0, 1])); wr(u, 0x78578C, 'i', r.choice([0, 1]))
    return [key, r.choice([0, 1, 1, 2])]
OUT_EV = [logout(0x10), (0x6CAFE0, 0x400, 'bytes'), (0x6CDBE0, 0x400, 'bytes'), (0x551DE4, 4, 'bytes'), (0x551910, 4, 'bytes')]
CASES.append(dict(orig=0x066510, new='Key_Event', args=_ev, out=OUT_EV, n=600))
