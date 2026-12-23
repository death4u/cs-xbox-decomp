"""w34: hashpak.c (HPAK_FindResource, HPAK_AddToQueue)"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake, cstr, sym
from w8util import W8Stubs
from w14util import Strs
from w26util import printf_stub, PBUF_OUT
from w34util import FakeFS, Heap, WBUF_OUT, HEAP, HEAP_OUT, zero
CASES = []
DIR = SCRATCH + 0x60000
ENT = SCRATCH + 0x61000
OUT = SCRATCH + 0x5000
def _find(r, u):
    n = r.choice([0, 1, 5]); hashes = [bytes(r.randrange(256) for _ in range(16)) for _ in range(n)]
    for i in range(n):
        e = bytes(r.randrange(256) for _ in range(0x90)); e = e[:0x4D] + hashes[i] + e[0x5D:]; u.mem_write(ENT + 0x90 * i, e)
    wr(u, DIR, 'iI', n, ENT)
    h = SCRATCH + 0x5800
    if n and r.random() < 0.6: u.mem_write(h, r.choice(hashes))
    else: u.mem_write(h, bytes(r.randrange(256) for _ in range(16)))
    if n and r.random() < 0.2: u.mem_write(h, hashes[0][:15] + b'\x00')
    zero(u, OUT, 0x100)
    return [DIR, h, r.choice([0, OUT])]
CASES.append(dict(orig=0x059490, new='HPAK_FindResource', args=_find, orig_regs={'eax': 0, 'edx': 1}, ret='eax', out=[(OUT, 0x100, 'bytes')], n=100))
def _queue(r, u):
    s = Strs(u); st = W8Stubs(u); Heap(st, u); printf_stub(st, u, 0x0AC090)
    res = SCRATCH + 0x5000; u.mem_write(res, bytes(r.randrange(256) for _ in range(0x88))); wr(u, res + 0x48, 'i', r.choice([0, 16, 100]))
    data = SCRATCH + 0x5800; u.mem_write(data, bytes(r.randrange(256) for _ in range(0x100)))
    fs = FakeFS(st, u, files={'f': bytes(range(256)) * 2}); fs.h[0x201] = ['f', 3]
    wr(u, 0x551D70, 'I', 0x4444)
    return [r.choice([0, s.add(''), s.add('custom.hpk')]), res, r.choice([0, data]), r.choice([0, 0x201])]
CASES.append(dict(orig=0x059500, new='HPAK_AddToQueue', args=_queue, orig_regs={'eax': 0}, out=[HEAP_OUT(0x400), (0x551D70, 4, 'bytes'), PBUF_OUT, logout(0x10)], n=80))
import hashlib
Q = SCRATCH + 0x70000
def hpk(r, ver=1, n=None):
    n = r.choice([0, 1, 3]) if n is None else n
    lumps = b'L' * r.choice([0, 20]); off = 12 + len(lumps)
    ents = b''.join(bytes(r.randrange(256) for _ in range(0x90)) for _ in range(n))
    cnt = r.choice([n] * 8 + [-1, 0x9000])
    return b'HPAK' + struct.pack('<ii', ver, off) + lumps + struct.pack('<i', cnt) + ents, ents
def _flush(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); Heap(st, u)
    zero(u, Q, 0x4000); nq = r.choice([0, 1, 2]); prev = 0
    files = {}
    if r.random() < 0.8:
        f, ents = hpk(r, ver=r.choice([1, 1, 1, 2])); files['custom.hpk'] = f
    for k in range(nq):
        node = Q + 0x1000 * k; size = r.choice([1024, 1100, 1500, 100, 0x30000])
        data = bytes(r.randrange(256) for _ in range(min(size, 0x800)))
        u.mem_write(node + 0x200, data.ljust(min(size, 0x800), b'\0'))
        md5 = hashlib.md5((data.ljust(min(size, 0x800), b'\0') + bytes(u.mem_read(node + 0x200 + 0x800, max(0, size - 0x800))) if size <= 0x800 else b'')[:size]).digest() if size <= 0x800 else b'\0' * 16
        if r.random() < 0.15: md5 = bytes(16)
        res = bytes(r.randrange(256) for _ in range(0x88)); res = res[:0x48] + struct.pack('<i', size) + res[0x4C:0x4D] + md5 + res[0x5D:]
        u.mem_write(node + 4, res)
        wr(u, node, 'I', r.choice([s.add('custom'), s.add('custom'), 0]))
        wr(u, node + 0x8C, 'iII', size, r.choice([node + 0x200, node + 0x200, 0]), prev); prev = node
    wr(u, 0x551D70, 'I', prev)
    FakeFS(st, u, files=files)
    st.add(0x03F6F0, ['ebx', 'edi', 's0']); st.add(0x05ABA0, ['s0$', 's1', 's2', 's3'])
    st.add(0x238F72, ['s0$']); st.add(0x22CBBB, ['s0$', 's1$'])
    wr(u, 0x6CE0F0, 'III', 0x11, 0x22, 0x33)
    return []
CASES.append(dict(orig=0x0596E0, new='HPAK_FlushHostQueue', args=_flush, out=[(0x551D70, 4, 'bytes'), (0x6CE0F0, 12, 'bytes'), WBUF_OUT, PBUF_OUT, HEAP_OUT(0x2000), logout(0x40)], n=150))
def _csize(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790, also=()); 
    st.add(0x0AC190, ['s0$']); st.add(0x094090, ['s0$', 's1$']); st.add(0x041F90, ['s0', 's1$'])
    wr(u, 0x3798DC, 'f', r.choice([0.0, -1.0, 0.001, 0.002, 4.0, float('nan')]))
    files = {}
    if r.random() < 0.8: files['custom.hpk'] = b'x' * r.choice([0, 1500, 2000, 5000])
    FakeFS(st, u, files=files)
    return [r.choice([0, s.add('custom'), s.add('custom'), s.add('custom.hpk')])]
CASES.append(dict(orig=0x05BAB0, new='HPAK_CheckSize', args=_csize, orig_regs={'ecx': 0}, out=[PBUF_OUT, logout(0x10)], n=80))
