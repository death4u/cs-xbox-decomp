"""w47: gl_draw.c leftovers 046950-046F20, 03F940 COM_AddDefaultDir"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake, f2i
from w8util import W8Stubs
from w14util import Strs
from w26util import printf_stub, PBUF_OUT
from w34util import Heap, HEAP_OUT
CASES = []
def _adddir(r, u):
    s = Strs(u); st = W8Stubs(u); st.add(0x046770, ['edi$', 'esi'])
    u.mem_write(0x7481E0, r.choice([b'\0', b'cstrike\0']))
    return [r.choice([0, s.add(''), s.add('valve')])]
CASES.append(dict(orig=0x03F940, new='COM_AddDefaultDir', args=_adddir, orig_regs={'eax': 0}, out=[logout(2)], n=30))
def _texels(r, u):
    st = W8Stubs(u); printf_stub(st, u, 0x040790); wr(u, 0x741F3C, 'i', r.randrange(-5, 1 << 30)); return []
CASES.append(dict(orig=0x046950, new='Draw_Texels_f', args=_texels, out=[PBUF_OUT], n=10))
def _select(r, u):
    st = W8Stubs(u); st.add(fake(1), ['s0'], retn=4); wr(u, 0x5519AC, 'I', fake(1))
    wr(u, 0x37778C, 'i', r.choice([0, 1, 1])); wr(u, 0x377790, 'i', 0x84C0)
    wr(u, 0x3729B8, 'i', 0x84C0 + r.randrange(2)); wr(u, 0x372A24, 'i', r.randrange(100)); wr(u, 0x372A28, 'ii', 7, 9)
    return [0x84C0 + r.randrange(2)]
CASES.append(dict(orig=0x046970, new='GL_SelectTexture', args=_select, orig_regs={'esi': 0},
                  out=[(0x3729B8, 4, 'bytes'), (0x372A24, 4, 'bytes'), (0x372A28, 8, 'bytes'), logout(1)], n=60))
FONT = SCRATCH + 0x5000
def _fontinfo(r, u):
    u.mem_write(FONT, bytes(r.randrange(256) for _ in range(0x410)))
    wr(u, 0x741EEC, 'I', r.choice([0, FONT, FONT])); u.mem_write(SCRATCH + 0x6000, b'\xEE' * 0x200)
    return [r.choice([0, SCRATCH + 0x6000])]
CASES.append(dict(orig=0x046A00, new='Draw_MessageFontInfo', args=_fontinfo, orig_regs={'edx': 0}, ret='eax', out=[(SCRATCH + 0x6000, 0x200, 'bytes')], n=40))
def _init(r, u):
    st = W8Stubs(u); Heap(st, u)
    st.add(0x03C760, ['s0$']).add(0x0422A0, ['s0']).add(0x0487B0, []).add(0x046F40, [])
    st.own(0x042DC0, ['edi$', 's0', 's1'], 'Draw_CacheWadInit', ['s0$', 's1', 's2'])
    u.mem_write(0x742FC0, b'\x55' * 0x1000); wr(u, 0x377788, 'i', r.randrange(1000))
    return []
CASES.append(dict(orig=0x046E30, new='Draw_Init', args=_init,
                  out=[(0x742FC0, 0x1000, 'bytes'), (0x741F18, 0x14, 'bytes'), (0x377788, 4, 'bytes'), (0x551934, 8, 'bytes'), HEAP_OUT(0x40), logout(12)], n=10))
def _color(r, u):
    return [f2i(r.uniform(0, 1)) for _ in range(3)]
CASES.append(dict(orig=0x046F20, new='Draw_SetTextColor', args=_color, out=[(0x372A08, 12, 'bytes')], n=10))
