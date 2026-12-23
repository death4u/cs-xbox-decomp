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
