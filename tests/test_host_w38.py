"""w38: host.c leftovers (Host_Shutdown)"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake
from w8util import W8Stubs
from w26util import printf_stub, PBUF_OUT
from w34util import FakeFS
CASES = []
G = [(0x551D94, 4), (0x551D7C, 4), (0x63B000, 4), (0x4251A8, 0x144), (0x5518E0, 8), (0x551924, 8), (0x5EF7A8, 8), (0x6CE278, 4),
     (0x551904, 4), (0x5518E8, 8), (0x551980, 4), (0x551930, 12), (0x525610, 0x60), (0x636D14, 4), (0x6CE040, 8), (0x6CABE0, 0x400),
     (0x5EF7D0, 8), (0x74A290, 8)]
def _shutdown(r, u):
    st = W8Stubs(u); printf_stub(st, u, 0x094090); FakeFS(st, u)
    st.add(0x22D431, ['s0$']); st.add(0x22C609, ['s0'])
    for a in (0x05BFF0, 0x101EB0, 0x01CA40, 0x0A2780, 0x06D710, 0x0B5340, 0x0ACD30, 0x0290F0, 0x02B7D0, 0x044F60, 0x045770, 0x046000, 0x0596E0): st.add(a)
    st.add(0x03C990, ['ebx']); st.add(0x043050, ['esi']); st.add(0x0956E0, ['s0'])
    st.add(fake(1), ['s0']); st.add(fake(2)); st.add(fake(3))
    for a, n in G: u.mem_write(a, bytes(r.randrange(256) for _ in range(n)))
    wr(u, 0x551D94, 'i', r.choice([0, 0, 0, 1]))
    for a in (0x551D7C, 0x636CE0, 0x5EF7C0, 0x7812E0, 0x551938): wr(u, a, 'i', r.choice([0, 1, 5]))
    for a in (0x5EF7A8, 0x5EF7AC, 0x5518E8, 0x5518EC, 0x551980, 0x551934, 0x551930, 0x636D14): wr(u, a, 'I', r.choice([0, 0x1234]))
    wr(u, 0x5EF7D0, 'd', r.uniform(0, 1000)); wr(u, 0x636CEC, 'i', r.choice([0, 1, 4])); wr(u, 0x636CE4, 'I', SCRATCH + 0x100000)
    wr(u, 0x525610, 'i', r.choice([0, 1])); wr(u, 0x525640, 'i', r.choice([0, 1]))
    wr(u, 0x5EF138, 'I', r.choice([0, fake(1)])); wr(u, 0x5EF12C, 'I', fake(2)); wr(u, 0x5EF1A0 + 0x58, 'I', fake(3))
    return []
CASES.append(dict(orig=0x05DDA0, new='Host_Shutdown', args=_shutdown, out=[(a, n, 'bytes') for a, n in G] + [PBUF_OUT, logout(0x60)], n=200))
