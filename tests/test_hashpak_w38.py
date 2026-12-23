"""w38: hashpak.c (the rest)"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake, cstr, sym
from w8util import W8Stubs
from w14util import Strs
from w26util import printf_stub, PBUF_OUT
from w34util import FakeFS, WBUF_OUT, HEAP, HEAP_OUT, zero
from w38util import Heap38
CASES = []
Q = SCRATCH + 0x70000
OUT = SCRATCH + 0x5000
def rb(r, n): return bytes(r.randrange(256) for _ in range(n))
def hpk(r, hashes, ver=1, stamp=b'HPAK'):
    """a hash pak with one lump per hash; returns the file"""
    n = len(hashes); lumps = b''; ents = b''
    for h in hashes:
        d = rb(r, r.choice([0, 8, 40])); off = 12 + len(lumps); lumps += d
        res = rb(r, 0x88); res = res[:0x4D] + h + res[0x5D:]
        ents += res + struct.pack('<ii', r.choice([off] * 4 + [0, -5]), r.choice([len(d)] * 4 + [0, -1, 0x200000]))
    cnt = r.choice([n] * 8 + [-1, 0, 0x9000])
    return stamp + struct.pack('<ii', ver, 12 + len(lumps)) + lumps + struct.pack('<i', cnt) + ents
def hpk_setup(r, u, st, s, hashes):
    files = {}
    if r.random() < 0.9:
        files[r.choice(['custom.hpk', 'custom.hpk', 'other.hpk'])] = hpk(r, hashes, ver=r.choice([1] * 6 + [2]), stamp=r.choice([b'HPAK'] * 6 + [b'HPAX', b'H\0AK']))
    return FakeFS(st, u, files=files)
def queue(r, u, s, hashes):
    zero(u, Q, 0x4000); prev = 0
    for k in range(r.choice([0, 1, 3])):
        node = Q + 0x400 * k; size = r.choice([0, 16, 64])
        u.mem_write(node + 0x200, rb(r, 0x100))
        res = rb(r, 0x88); h = r.choice(hashes) if hashes and r.random() < 0.6 else rb(r, 16)
        res = res[:0x4D] + h + res[0x5D:]
        u.mem_write(node + 4, res)
        wr(u, node, 'I', s.add(r.choice(['custom', 'CUSTOM', 'other', 'custom.hpk'])))
        wr(u, node + 0x8C, 'iII', size, node + 0x200, prev); prev = node
    wr(u, 0x551D70, 'I', prev)
def _getdata(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); Heap38(st, u)
    st.add(0x0AC090, ['s0$', 's1'])
    hashes = [rb(r, 16) for _ in range(r.choice([0, 1, 3]))]
    queue(r, u, s, hashes)
    hpk_setup(r, u, st, s, hashes)
    res = SCRATCH + 0x6000; u.mem_write(res, rb(r, 0x88))
    if hashes and r.random() < 0.7: u.mem_write(res + 0x4D, r.choice(hashes))
    zero(u, OUT, 8)
    return [s.add(r.choice(['custom', 'custom', 'Custom', 'other'])), res, r.choice([0, OUT]), r.choice([0, OUT + 4])]
CASES.append(dict(orig=0x0590B0, new='HPAK_GetDataPointer', args=_getdata, ret='eax', out=[(OUT, 8, 'bytes'), HEAP_OUT(0x1000), PBUF_OUT, logout(0x30)], n=300))
