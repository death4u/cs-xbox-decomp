"""agent w16: PVS (0x03CF30-0x03D03F)"""
from difftest import SCRATCH
from w3lib import wr
from w10env import run
MOD = SCRATCH + 0x400; LEAFS = SCRATCH + 0x1000; VIS = SCRATCH + 0x4000; CACHE = SCRATCH + 0x20000
G_NOVIS, G_DEC, G_ROW, G_PVS, G_PAS = 0x4253F0, 0x4257F8, 0x4257F0, 0x5518EC, 0x5518E8
def vis(r, u, a, nbytes):
    d = b''; n = 0
    while n < nbytes + r.choice([0, 0, 3]):
        if r.random() < 0.3: c = r.choice([0, 1, 5, 40]); d += bytes([0, c]); n += c
        else: d += bytes([r.randrange(1, 256)]); n += 1
    u.mem_write(a, d + b'\0' * 8)
def _leafpvs(r, u):
    nl = r.randrange(1, 200); wr(u, MOD + 0x88, 'iI', nl, LEAFS)
    u.mem_write(G_DEC, b'\x55' * 1100); u.mem_write(G_NOVIS, b'\xff' * 1024)
    li = r.choice([0, r.randrange(nl)]); wr(u, LEAFS + 0x3C * li + 0x24, 'I', r.choice([0, VIS]))
    vis(r, u, VIS, (nl + 7) >> 3)
    wr(u, G_PVS, 'I', r.choice([0, 0, CACHE])); wr(u, G_ROW, 'i', (nl + 7) >> 3)
    return [LEAFS + 0x3C * li, MOD]
def _decomp(r, u):
    n = r.randrange(0, 300); vis(r, u, VIS, n); u.mem_write(G_NOVIS, b'\xff' * 1024); u.mem_write(SCRATCH + 0x8000, b'\x55' * 0x400)
    return [r.choice([VIS, VIS, 0]), SCRATCH + 0x8000, n]
def _leaf(r, u):
    wr(u, G_PVS, 'I', r.choice([0, CACHE])); wr(u, G_PAS, 'I', r.choice([0, CACHE + 0x1000])); wr(u, G_ROW, 'i', r.randrange(1, 100))
    return [r.randrange(0, 1000)]
OUT = [(G_DEC, 1100, 'bytes')]
CASES = [
    dict(orig=0x03CF30, new='Mod_LeafPVS', args=_leafpvs, orig_regs={'eax': 0, 'edx': 1}, ret='eax', out=OUT, n=400, run=run),
    dict(orig=0x03CFA0, new='CM_DecompressPVS', args=_decomp, orig_regs={'ecx': 0, 'edx': 2}, out=[(SCRATCH + 0x8000, 0x400, 'bytes')], n=400, run=run),
    dict(orig=0x03D000, new='CM_LeafPVS', args=_leaf, ret='eax', n=50, run=run),
    dict(orig=0x03D020, new='CM_LeafPAS', args=_leaf, ret='eax', n=50, run=run),
]
