"""agent w22: gl_draw.c helpers (GL_ComputeScaledSize 047990 ...)"""
from difftest import SCRATCH
from w3lib import Stubs, logout, wr
OUTS = SCRATCH + 0x100
def _css(r, u):
    wr(u, 0x37297C, 'f', r.choice([0.0, 1.0, 2.0, 3.0, -1.0, 1.5]))
    wr(u, 0x372990, 'f', r.choice([0.0, 0.0, 1.0, 2.0]))
    wr(u, 0x372968, 'f', r.choice([0.0, 256.0, 1024.0, 100.5]))
    wr(u, OUTS, 'ii', -1, -1)
    p = r.choice([0, 1, 2, 3])
    return [r.choice([1, 2, 3, 16, 17, 24, 31, 100, 256, 600, 2000, r.randrange(-5, 3000)]),
            r.choice([1, 2, 3, 16, 17, 24, 31, 100, 256, 600, 2000, r.randrange(-5, 3000)]),
            OUTS if p & 1 else 0, OUTS + 4 if p & 2 else 0]
CASES = [
    dict(orig=0x047990, new='GL_ComputeScaledSize', args=_css, orig_regs={'eax': 0, 'ebx': 1}, out=[(OUTS, 8, 'bytes'), (0x372968, 4, 'bytes')], n=1000),
]
IMG = SCRATCH + 0x1000
def _mip(r, u):
    w, h = r.choice([(1, 1), (2, 2), (4, 2), (8, 8), (16, 4), (3, 5), (64, 32)])
    u.mem_write(IMG, bytes(r.randrange(256) for _ in range(0x4000)))
    return [IMG, w, h]
CASES += [dict(orig=0x047E90, new='GL_MipMap', args=_mip, orig_regs={'ecx': 1, 'eax': 2}, out=[(IMG, 0x4000, 'bytes')], n=300)]
OUTIMG = SCRATCH + 0x20000
def _rs(r, u):
    iw, ih = r.choice([(16, 16), (17, 9), (64, 32), (3, 100), (256, 4)])
    ow, oh = r.choice([(16, 16), (32, 8), (8, 64), (4, 4), (128, 2)])
    u.mem_write(IMG, bytes(r.randrange(256) for _ in range(iw * ih * 4)))
    u.mem_write(OUTIMG, b'\0' * 0x8004)
    return [IMG, iw, ih, OUTIMG, ow, oh]
CASES += [dict(orig=0x047AE0, new='GL_ResampleTexture', args=_rs, out=[(OUTIMG, 0x8004, 'bytes')], n=150),
          dict(orig=0x047CB0, new='GL_ResampleTexture8', args=_rs, out=[(OUTIMG, 0x8004, 'bytes')], n=150)]
def _ftt(r, u):
    w, h = r.choice([(1, 1), (2, 3), (8, 8), (5, 7)])
    u.mem_write(IMG, bytes(r.choice([0, 0, 255, r.randrange(256)]) for _ in range(w * h * 4)))
    col, row = r.randrange(-1, w + 1), r.randrange(-1, h + 1)
    T = SCRATCH + 0x8000; u.mem_write(T, b'\x11\x22\x33\x44')
    return [T, IMG, h, row, col, w]
CASES += [dict(orig=0x047FD0, new='GL_FillTransparentTexel', args=_ftt, orig_regs={'edx': 4, 'edi': 5}, out=[(SCRATCH + 0x8000, 4, 'bytes')], n=1500)]
