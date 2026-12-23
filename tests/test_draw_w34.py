"""w34: draw.c leftovers (Draw_CacheReload)"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake, cstr, sym
from w8util import W8Stubs
from w14util import Strs
from w26util import printf_stub, PBUF_OUT
from w34util import FakeFS, Heap, WBUF_OUT, HEAP, HEAP_OUT, zero
CASES = []
WAD, LUMP, PIC, TMP = SCRATCH + 0x5000, SCRATCH + 0x5100, SCRATCH + 0x5200, SCRATCH + 0x6000
def _reload(r, u):
    s = Strs(u); st = W8Stubs(u); Heap(st, u); printf_stub(st, u, 0x0AC090)
    fs = FakeFS(st, u, files={'w': bytes(r.randrange(256) for _ in range(600))}); fs.h[0x201] = ['w', 0]
    zero(u, WAD, 0x24); wr(u, WAD, 'I', s.add('decals.wad')); wr(u, WAD + 0x18, 'i', r.choice([0, 8]))
    st.add(fake(1), ['s0', 's1']); wr(u, WAD + 0x1C, 'I', r.choice([0, fake(1)])); wr(u, WAD + 0x20, 'i', r.choice([0, 1]))
    wr(u, LUMP, 'iii', r.choice([0, 12, 300]), 0, r.choice([0, 16, 200]))
    zero(u, PIC, 0x44); zero(u, TMP, 0x400)
    st.add(0x0C8FA0, ['s0'], eax=r.choice([TMP, TMP, 0])); st.add(0x0C89E0, ['s0'])
    wr(u, 0x55232C, 'II', r.choice([0, HEAP + 0x8000]), HEAP + 0x8000); zero(u, HEAP + 0x8000, 0x10)
    return [WAD, LUMP, 0x201, PIC, s.add('{logo')]
CASES.append(dict(orig=0x043970, new='Draw_CacheReload', args=_reload, orig_regs={'ebx': 1}, ret='eax',
                  out=[(PIC, 0x44, 'bytes'), (TMP, 0x400, 'bytes'), (0x55232C, 8, 'bytes'), HEAP_OUT(0x400), (HEAP + 0x8000, 0x10, 'bytes'), PBUF_OUT, logout(0x10)], n=80))
