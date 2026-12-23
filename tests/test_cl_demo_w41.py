"""w41: the demo editing commands (cl_demo.c)"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr
from w5util import patch_fs5, FSOUT5, set_args, patch_printf, PRINTOUT, patch_heap
from test_cl_demo_w5 import demofile
WM = SCRATCH + 0x3000
def append(r, u):
    patch_heap(u); patch_printf(u)
    data = bytearray(demofile(r, True))
    if r.random() < 0.15: data[8:12] = struct.pack('<i', 4)
    if r.random() < 0.1: data[12:16] = struct.pack('<i', 47)
    patch_fs5(u, bytes(data), handles=(r.choice([0, 0x1234, 0x1234, 0x1234, 0x1234]), r.choice([0, 0x5678, 0x5678, 0x5678, 0x5678]), 0x9ABC, 0xDEF0))
    s = Stubs(u); s.add(0x238F72, ['s0$']); s.add(0x03F6F0, ['ebx', 'edi', 's0']); s.add(0x22CBBB, ['s0$', 's1$'])
    u.mem_write(0x748648, struct.pack('<I', r.choice([1, 1, 1, 1, 0])))
    u.mem_write(0x785454, struct.pack('<II', r.random() < 0.05, r.random() < 0.05))
    wr(u, 0x7812E0, 'i', r.choice([5, 5, 5, 5, 4]))
    u.mem_write(WM, r.choice([b'maps/de_dust2.bsp\0', b'maps/de_dust2.bsp\0', b'maps/cs_office.bsp\0'])); wr(u, 0x778A68, 'I', WM)
    wr(u, 0x6CE040, 'd', r.uniform(0, 5000)); wr(u, 0x6CE048, 'i', r.randrange(1 << 20))
    args = ['appenddemo', r.choice(['demo1', 'x.dem', 'foo/bar', '../evil', 'a..b'])]
    if r.random() < 0.4: args.append(r.choice(['3', '12', 'x']))
    if r.random() < 0.05: args.append('z')
    set_args(u, args)
    return []
OUT = PRINTOUT + FSOUT5 + [logout(8), (0x785454, 0x140, 'bytes'), (0x7D61A0, 0x220, 'bytes'), (0x551858, 0x10, 'bytes'), (0x7D6190, 4, 'bytes'),
                           (0x0C00C000, 0x3000, "bytes")]
CASES = [dict(orig=0x01E2C0, new='CL_AppendDemo_f', args=append, out=OUT, n=600)]
def swap(r, u):
    append(r, u)
    set_args(u, r.choice([['swapdemo', r.choice(['demo1', 'x.dem', '../evil']), str(r.randrange(0, 4)), str(r.randrange(1, 4))]] * 5 + [['swapdemo', 'a', '2']]))
    return []
CASES += [dict(orig=0x01E8E0, new='CL_SwapDemo_f', args=swap, out=OUT, n=600)]
OPTS = ['title', '"My title"', 'TITLE', '-title', 'play', '7', 'PLAY', '-play', 'fade', 'in', 'out', 'fast', 'slow', 'FAST', '-fade', 'bogus', 'x' * 80, '']
PHRASES = [['title', 'My title'], ['TITLE', 'y' * 80], ['title'], ['-title'], ['play', '7'], ['PLAY', 'x'], ['play'], ['-play'], ['-FADE'],
           ['fade', 'in', 'fast'], ['fade', 'IN', 'SLOW'], ['fade', 'out', 'fast'], ['Fade', 'Out', 'slow'], ['fade', 'out', 'medium'],
           ['fade', 'sideways', 'fast'], ['fade'], ['fade', 'in'], ['bogus', 'title', 'x'], ['']]
def setinfo(r, u):
    append(r, u)
    if r.random() < 0.05: args = ['setdemoinfo', 'demo1']
    else: args = ['setdemoinfo', r.choice(['demo1', 'x.dem', '../evil']), str(r.choice([0, 1, 2, 2, 3, 3]))] + sum((r.choice(PHRASES) for _ in range(r.randrange(0, 4))), [])
    set_args(u, args)
    return []
CASES += [dict(orig=0x01EE20, new='CL_SetDemoInfo_f', args=setinfo, out=OUT, n=3000)]
def rmdemo(r, u):
    append(r, u)
    if r.random() < 0.05: args = ['removedemo', 'demo1']
    else: args = ['removedemo', r.choice(['demo1', 'x.dem', '../evil']), str(r.choice([0, 1, 2, 2, 3, 3, 4, 5]))]
    set_args(u, args)
    return []
CASES += [dict(orig=0x01F5B0, new='CL_RemoveDemo_f', args=rmdemo, out=OUT, n=2000)]
