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
        res = (b'lump%d' % r.randrange(100)).ljust(8, b'\0') + res[8:]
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
def _remove(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); Heap38(st, u)
    st.add(0x0596E0); st.add(0x03F6F0, ['ebx', 'edi', 's0']); st.add(0x238F72, ['s0$']); st.add(0x22CBBB, ['s0$', 's1$'])
    hashes = [rb(r, 16) for _ in range(r.choice([1, 1, 2, 4]))]
    if len(hashes) > 2 and r.random() < 0.3: hashes[2] = hashes[0]
    fs = hpk_setup(r, u, st, s, hashes)
    if r.random() < 0.15: fs.nowrite = True
    res = SCRATCH + 0x6000; u.mem_write(res, rb(r, 0x88)); u.mem_write(res, b'logo.bmp\0')
    if r.random() < 0.8: u.mem_write(res + 0x4D, r.choice(hashes))
    wr(u, 0x4253E8, 'i', 2); wr(u, 0x4251A8 + 4, 'I', s.add(r.choice(['custom', 'custom.hpk', 'other'])))
    wr(u, 0x6CE0F0, 'III', 0x11, 0x22, 0x33)
    return [r.choice([0, s.add(''), s.add('custom'), s.add('custom'), s.add('custom')]), r.choice([0, res, res, res, res])]
CASES.append(dict(orig=0x059D80, new='HPAK_RemoveLump', args=_remove, out=[(0x6CE0F0, 12, 'bytes'), WBUF_OUT, HEAP_OUT(0x1000), PBUF_OUT, logout(0x30)], n=300))
def _forindex(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); Heap38(st, u)
    hashes = [rb(r, 16) for _ in range(r.choice([1, 2, 4]))]
    hpk_setup(r, u, st, s, hashes)
    wr(u, 0x748648, 'i', r.choice([1, 1, 1, 0]))
    zero(u, OUT, 0x88)
    return [r.choice([-1, 0, 1, 2, 3, 4, 5]), s.add(r.choice(['custom', 'other'])), OUT]
CASES.append(dict(orig=0x05A380, new='HPAK_ResourceForIndex', args=_forindex, orig_regs={'ecx': 0}, ret='eax', out=[(OUT, 0x88, 'bytes'), HEAP_OUT(0x1000), PBUF_OUT, logout(0x30)], n=300))
def _forhash(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); Heap38(st, u)
    hashes = [rb(r, 16) for _ in range(r.choice([0, 1, 3]))]
    queue(r, u, s, hashes)
    hpk_setup(r, u, st, s, hashes)
    h = SCRATCH + 0x6000; u.mem_write(h, r.choice(hashes) if hashes and r.random() < 0.7 else rb(r, 16))
    zero(u, OUT, 0x88)
    return [s.add(r.choice(['custom', 'CUSTOM', 'other'])), h, r.choice([0, OUT])]
CASES.append(dict(orig=0x05A5E0, new='HPAK_ResourceForHash', args=_forhash, ret='eax', out=[(OUT, 0x88, 'bytes'), HEAP_OUT(0x1000), PBUF_OUT, logout(0x30)], n=300))
def _list(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); Heap38(st, u); st.add(0x0596E0)
    hashes = [rb(r, 16) for _ in range(r.choice([1, 2, 4]))]
    fs = hpk_setup(r, u, st, s, hashes)
    for nm, f in fs.files.items():   # readable names and types 0..6
        b = bytearray(f); n = struct.unpack('<i', b[8:12])[0] if len(b) >= 12 else 0
        q = n + 4
        while q + 0x90 <= len(b):
            b[q:q + 32] = (r.choice(['logo', 'sprays/a.bmp', 'x/y/z.wav', '']) + '\0').encode().ljust(32, b'\0'); b[q + 0x40:q + 0x44] = struct.pack('<i', r.choice([0, 1, 2, 3, 4, 5, 6, -1])); b[q + 0x48:q + 0x4C] = struct.pack('<i', r.choice([0, 1000, 12345, -7])); q += 0x90
        fs.files[nm] = bytes(b)
    wr(u, 0x748648, 'i', r.choice([1, 1, 1, 0])); wr(u, 0x4253E8, 'i', 2); wr(u, 0x4251A8 + 4, 'I', s.add(r.choice(['custom'] * 4 + ['other'])))
    return []
CASES.append(dict(orig=0x05A880, new='HPAK_List_f', args=_list, out=[HEAP_OUT(0x1000), PBUF_OUT, logout(0x30)], n=300))
import hashlib
def _create(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); Heap38(st, u)
    st.add(0x03F6F0, ['ebx', 'edi', 's0'])
    size = r.choice([0, 16, 100, 0x300])
    data = rb(r, size); d = SCRATCH + 0x8000; u.mem_write(d, data)
    fs = FakeFS(st, u, files={'src': rb(r, 8) + data})
    if r.random() < 0.1: fs.nowrite = True
    fs.h[0x201] = ['src', 8]
    res = SCRATCH + 0x6000; u.mem_write(res, rb(r, 0x88)); wr(u, res + 0x48, 'i', size)
    u.mem_write(res + 0x4D, hashlib.md5(data).digest() if r.random() < 0.8 else rb(r, 16))
    wr(u, 0x6CE0F0, 'III', 0x11, 0x22, 0x33); wr(u, 0x551D74, 'II', 5, 0x77)
    pd, pf = r.choice([(d, 0), (d, 0), (0, 0x201), (0, 0x201), (0, 0), (d, 0x201)])
    return [s.add(r.choice(['custom', 'a.hpk'])), res, pd, pf]
CASES.append(dict(orig=0x05ABA0, new='HPAK_CreatePak', args=_create, out=[(0x6CE0F0, 12, 'bytes'), (0x551D74, 8, 'bytes'), WBUF_OUT, HEAP_OUT(0x1000), PBUF_OUT, logout(0x30)], n=300))
def _removef(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); Heap38(st, u)
    st.add(0x0596E0); st.add(0x03F6F0, ['ebx', 'edi', 's0']); st.add(0x238F72, ['s0$']); st.add(0x22CBBB, ['s0$', 's1$'])
    hashes = [rb(r, 16) for _ in range(r.choice([1, 2, 4]))]
    hpk_setup(r, u, st, s, hashes)
    wr(u, 0x748648, 'i', r.choice([1, 1, 1, 0])); wr(u, 0x4253E8, 'i', r.choice([3, 3, 3, 2]))
    wr(u, 0x4251A8 + 4, 'II', s.add(r.choice(['custom'] * 4 + ['other'])), s.add(r.choice(['0', '1', '2', '3', '5', 'x'])))
    wr(u, 0x6CE0F0, 'III', 0x11, 0x22, 0x33)
    return []
CASES.append(dict(orig=0x05AFB0, new='HPAK_Remove_f', args=_removef, out=[(0x6CE0F0, 12, 'bytes'), WBUF_OUT, HEAP_OUT(0x1000), PBUF_OUT, logout(0x30)], n=300))
def _validate(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); Heap38(st, u); st.add(0x0596E0)
    n = r.choice([1, 2, 4]); lumps = b''; ents = b''
    for k in range(n):
        d = rb(r, r.choice([0, 8, 40, 300])); off = 12 + len(lumps); lumps += d
        res = bytearray(rb(r, 0x88)); res[0:32] = (r.choice(['logo', 'a/b.wav', '']) + '\0').encode().ljust(32, b'\0')
        res[0x40:0x44] = struct.pack('<i', r.choice([0, 1, 2, 3, 4, 5, 9])); res[0x48:0x4C] = struct.pack('<i', r.choice([0, 1000, len(d)]))
        res[0x4D:0x5D] = hashlib.md5(d).digest() if r.random() < 0.6 else rb(r, 16)
        ents += bytes(res) + struct.pack('<ii', off, r.choice([len(d)] * 5 + [0, -1, 0x20000]))
    f = r.choice([b'HPAK'] * 8 + [b'HPAX']) + struct.pack('<ii', r.choice([1] * 8 + [2]), 12 + len(lumps)) + lumps + struct.pack('<i', r.choice([n] * 8 + [0, 0x9000])) + ents
    FakeFS(st, u, files={'custom.hpk': f} if r.random() < 0.9 else {})
    wr(u, 0x748648, 'i', r.choice([1, 1, 1, 0])); wr(u, 0x4253E8, 'i', r.choice([2, 2, 2, 3]))
    wr(u, 0x4251A8 + 4, 'I', s.add('custom'))
    return []
CASES.append(dict(orig=0x05B0F0, new='HPAK_Validate_f', args=_validate, out=[HEAP_OUT(0x1000), PBUF_OUT, logout(0x30)], n=300))
def _extract(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); Heap38(st, u); st.add(0x0596E0)
    n = r.choice([1, 2, 4]); lumps = b''; ents = b''
    for k in range(n):
        d = rb(r, r.choice([0, 8, 40, 300])); off = 12 + len(lumps); lumps += d
        res = bytearray(rb(r, 0x88)); res[0:32] = (r.choice(['logo', 'a/b.wav', '']) + '\0').encode().ljust(32, b'\0')
        res[0x40:0x44] = struct.pack('<i', r.choice([0, 1, 2, 3, 4, 5, 9])); res[0x48:0x4C] = struct.pack('<i', r.choice([0, 1000, len(d)]))
        ents += bytes(res) + struct.pack('<ii', off, r.choice([len(d)] * 5 + [0, 0x20000]))
    f = r.choice([b'HPAK'] * 8 + [b'HPAX']) + struct.pack('<ii', r.choice([1] * 8 + [2]), 12 + len(lumps)) + lumps + struct.pack('<i', r.choice([n] * 8 + [0, 0x9000])) + ents
    fs = FakeFS(st, u, files={'custom.hpk': f} if r.random() < 0.9 else {})
    if r.random() < 0.2: fs.nowrite = True
    wr(u, 0x748648, 'i', r.choice([1, 1, 1, 0])); wr(u, 0x4253E8, 'i', r.choice([3, 3, 3, 2]))
    wr(u, 0x4251A8 + 4, 'II', s.add('custom'), s.add(r.choice(['all', 'ALL', '0', '1', '3', '-1', 'x'])))
    return []
CASES.append(dict(orig=0x05B580, new='HPAK_Extract_f', args=_extract, out=[WBUF_OUT, HEAP_OUT(0x1000), PBUF_OUT, logout(0x40)], n=300))
