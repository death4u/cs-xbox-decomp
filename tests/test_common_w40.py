"""w40: common.c COM_Munge / COM_UnMunge 1-3"""
from difftest import SCRATCH
from w3lib import wr
CASES = []
O = SCRATCH + 0x5000
def _m(r, u):
    n = r.choice([0, 1, 3, 4, 7, 8, 16, 33, 64, 255, 300])
    off = r.randrange(4)
    u.mem_write(O, bytes(r.randrange(256) for _ in range(320)))
    return [O + off, n, r.choice([0, 1, 255, r.randrange(1 << 32), -1 & 0xFFFFFFFF, r.randrange(256)])]
for a, n in [(0x040050, 'COM_Munge'), (0x040140, 'COM_UnMunge'), (0x040240, 'COM_Munge2'), (0x040330, 'COM_UnMunge2'),
             (0x040430, 'COM_Munge3'), (0x040520, 'COM_UnMunge3')]:
    CASES.append(dict(orig=a, new=n, args=_m, orig_regs={'eax': 1}, out=[(O, 320, 'bytes')], n=200))
import struct
from w3lib import logout, fake
from w8util import W8Stubs
from w14util import Strs
from w26util import printf_stub, PBUF_OUT
from w34util import FakeFS, WBUF_OUT
P = SCRATCH + 0x6000
def _va(r, u):
    s = Strs(u); wr(u, 0x5518F8, 'i', r.randrange(16)); u.mem_write(0x42BBF8, b'\0' * 0x500)
    return [s.add(r.choice(['%s-%d', 'abc%s%i', 'plain'])), s.add(r.choice(['x', 'longer string here', ''])), r.randrange(-99, 99)]
CASES.append(dict(orig=0x03F300, new='va', args=_va, ret='eax', out=[(0x5518F8, 4, 'bytes'), (0x42BBF8, 0x500, 'bytes')], n=100))
def _wf(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x0AC190); fs = FakeFS(st, u); fs.nowrite = r.random() < 0.3
    u.mem_write(P, bytes(r.randrange(256) for _ in range(64)))
    return [s.add(r.choice(['save/a.txt', 'a/b/c.dat', 'x.cfg'])), P, r.randrange(64)]
CASES.append(dict(orig=0x03F340, new='COM_WriteFile', args=_wf, out=[WBUF_OUT, PBUF_OUT, logout(30)], n=60))
def _exp(r, u):
    s = Strs(u); st = W8Stubs(u); FakeFS(st, u)
    lp = r.choice(['', 'D:\\cstrike\\maps\\de_dust.bsp', 'x'])
    def fn(uc, rg, esp):
        b = struct.unpack('<I', uc.mem_read(esp + 8, 4))[0]; uc.mem_write(b, lp.encode() + b'\0'); return b
    st.add(fake(40 + 0x7C // 4), ['ecx', 's0$', 's2'], retn=12, fn=fn)
    a = s.add('maps/de_dust.bsp' + ' ' * 40); return [a]
CASES.append(dict(orig=0x03F490, new='COM_ExpandFilename', args=_exp, orig_regs={'esi': 0}, ret='eax', out=[(SCRATCH + 0x10000, 64, 'bytes'), logout(4)], n=40))
def _fsize(r, u):
    s = Strs(u); st = W8Stubs(u); FakeFS(st, u)
    st.add(fake(40 + 0x24 // 4), ['ecx', 's0$'], retn=4, eax=r.choice([0, 0, 123]))
    st.add(fake(40 + 0x20 // 4), ['ecx', 's0$'], retn=4, eax=r.choice([0, 1, 0x100]))
    return [s.add('a.wav')]
CASES.append(dict(orig=0x03F500, new='COM_FileSize', args=_fsize, ret='eax', out=[logout(4)], n=40))
def _cft(r, u):
    s = Strs(u); st = W8Stubs(u); FakeFS(st, u, times={'a': r.randrange(3), 'b': r.randrange(3)}); wr(u, P, 'i', 7)
    return [r.choice([0, s.add('a')]), r.choice([0, s.add('b'), s.add('a')]), P]
CASES.append(dict(orig=0x03FED0, new='COM_CompareFileTime', args=_cft, ret='eax', out=[(P, 4, 'bytes')], n=60))
def _gd(r, u):
    u.mem_write(0x7481E0, r.choice([b'cstrike\0', b'valve\0', b'x' * 300 + b'\0'])); u.mem_write(P, b'\x55' * 0x110)
    return [r.choice([0, P])]
CASES.append(dict(orig=0x03FF30, new='COM_GetGameDir', args=_gd, out=[(P, 0x110, 'bytes')], n=30))
from w3lib import f2i
H1, H2 = SCRATCH + 0x2D00, SCRATCH + 0x2D20
def _auth(r, u):
    st = W8Stubs(u); printf_stub(st, u, 0x040790)
    rets = [r.choice([2, 0, 1]), r.choice([2, 0])]
    def get(uc, rg, esp): return rets.pop(0) if rets else 0
    st.add(H1, [], fn=get); st.add(H2, [], eax=r.choice([0, 1]))
    wr(u, 0x5EF158, 'I', r.choice([0, H1, H1, H1])); wr(u, 0x5EF15C, 'I', r.choice([0, H2, H2, H2])); wr(u, 0x551E1C, 'i', r.choice([0, 0, 1]))
    t = [r.uniform(0, 1000)]; t.append(t[0] + r.uniform(0, 5))
    st.add(0x0AC240, [], st0=0.0, fn=lambda uc, rg, esp: None)
    wr(u, 0x7847C0, 'd', r.uniform(0, 100)); wr(u, 0x551FCC, 'i', 5)
    return []
CASES.append(dict(orig=0x03FF60, new='Auth_Init', args=_auth, out=[(0x551FCC, 4, 'bytes'), (0x7847C0, 8, 'bytes'), PBUF_OUT, logout(8)], n=80))
