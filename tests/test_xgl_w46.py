"""w46: the Xbox GL layer part 2 (glBegin/glEnd, glEnable/glDisable, the texture environment, 2D quads, textures)"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i
from test_xgl_w44 import rnd_cache, pb, STATE, DEV, PB, PB2, RS1
def d3d_stubs(u, settexture=True, skip=()):
    s = Stubs(u)
    s.add(0x3042E0, ['ecx', 'edx'])
    for a in RS1:
        if a not in skip: s.add(a, ['s0'], retn=4)
    s.add(0x304310, ['esi', 's0'], retn=4); s.add(0x304490, ['eax', 'ebx']); s.add(0x3044E0, ['eax', 'ebx'])
    s.add(0x304420, ['eax', 's0', 's1'], retn=8)
    if settexture: s.add(0x306460, ['eax', 's0'], retn=4)
    wr(u, 0x316FE8, 'I', DEV)
    return s
CASES = []
TEX = 0x452DFC
XSTATE = STATE + [(0x4527E4, 4, 'bytes'), (TEX, 0x2C * 8, 'bytes'), (0x316FF0, 4, 'bytes'), (0x317FC8, 0x10, 'bytes'), (0x452DEC, 0x10, 'bytes'),
                  (0x551EA8, 4, 'bytes'), (0x4527E8, 4, 'bytes'), (0x4527F0, 4, 'bytes'), (0x4527E0, 4, 'bytes'), (0x4527DC, 4, 'bytes')]
def rnd_tex(r, u):
    for i in range(8):
        wr(u, TEX + 0x2C * i, 'i', r.choice([0, 1, 3, 4, 2]))
        for k in range(5): wr(u, TEX + 0x2C * i + 0x14 + 4 * k, 'i', r.choice([0, 1, 2, 3, 6]))
        wr(u, TEX + 0x2C * i + 0x28, 'I', r.choice([0, SCRATCH + 0x5000 + 0x40 * i]))
    wr(u, 0x45280C, 'ii', r.randrange(8), r.randrange(8))
    wr(u, 0x452820, 'ii', r.choice([0x1E01, 0x2100, 0x2101, 0xBE2, 0]), r.choice([0x1E01, 0x2100, 0x2101, 0xBE2, 0]))
    wr(u, 0x4527E8, 'i', r.choice([1, 1, 0, 2])); wr(u, 0x4527F0, 'i', r.choice([0, 1]))
    wr(u, 0x4527E4, 'i', r.choice([0, 0, 1])); wr(u, 0x378878, 'i', r.choice([0, 1, 1]))
def gstubs(r, u, settexture=True, skip=()):
    s = d3d_stubs(u, settexture, skip); rnd_cache(r, u); rnd_tex(r, u); wr(u, 0x316FF0, 'I', r.getrandbits(32))
    for i in range(5): wr(u, 0x551E98 + 4 * i, 'I', r.choice([0, 0xFFFFFFFF, r.getrandbits(32)]))
    return s
def _ats(r, u):
    gstubs(r, u); return []
CASES.append(dict(orig=0x06F910, new='XGL_ApplyTextureStages', args=_ats, out=XSTATE + [logout(0x20)], n=1500))
RES = SCRATCH + 0x6000
def res_stubs(r, u, s):
    """a vertex buffer bound to stream 0 (released by SetStreamSource(0, NULL, 0))"""
    s.add(0x307E80, ['edi'])
    wr(u, RES, 'III', r.choice([0x80000, 0x100000, 0x80001]), 0, 0)
    wr(u, 0x317FD0, 'I', r.choice([0, RES])); wr(u, 0x317FC8, 'I', r.choice([0, 0x1C]))
    wr(u, DEV + 0x2C, 'I', 0x1234)
def _tq(r, u):
    s = gstubs(r, u); res_stubs(r, u, s)
    s.add(0x304F70, ['eax']); s.add(0x0C06D0, ['s0'], retn=4); s.add(0x0BEE10, ['esi'])
    s.add(0x307AD0, ['s0'], retn=4); s.add(0x308200, ['s0', 's1', 's2*0x70', 's3'], retn=16)
    wr(u, 0x5539F8, 'BB', r.choice([0, 1]), r.choice([0, 1])); wr(u, 0x37A2FC, 'f', r.choice([0.0, 1.0]))
    wr(u, 0x49EE0C, 'I', 0x777)
    u.mem_write(0x452830, struct.pack('<4f', *[r.choice([0.0, 1.0, 0.5, r.uniform(0, 1.2), -0.3]) for _ in range(4)]))
    return [f2i(r.uniform(-100, 700)) for _ in range(4)] + [f2i(r.uniform(0, 1)) for _ in range(4)]
CASES.append(dict(orig=0x06F080, new='Draw_TexturedQuad', args=_tq, out=XSTATE + [(RES, 12, 'bytes'), (0x5539F8, 1, 'bytes'), logout(0x20)], n=400))
def _fq(r, u):
    s = gstubs(r, u, False); pb(r, u, s); s.add(0x307E80, ['edi'])
    wr(u, RES, 'III', r.choice([0x80000, 0x100000, 0x80001]), 0, 0); wr(u, DEV + 0xF88, 'I', r.choice([0, RES])); wr(u, DEV + 0x2C, 'I', 0x1234)
    s.add(0x304F70, ['eax']); s.add(0x307AD0, ['s0'], retn=4); s.add(0x308200, ['s0', 's1', 's2*0x50', 's3'], retn=16)
    return [r.getrandbits(32)] + [f2i(r.uniform(-100, 700)) for _ in range(4)]
CASES.append(dict(orig=0x06F550, new='Draw_FilledQuad', args=_fq, orig_regs={'edx': 0},
                  out=XSTATE + [(RES, 12, 'bytes'), (DEV, 0x10, 'bytes'), (DEV + 0xF88, 4, 'bytes'), (PB, 0x20, 'bytes'), (PB2, 0x20, 'bytes'), logout(0x20)], n=300))
def _begin(r, u):
    s = gstubs(r, u); pb(r, u, s); s.add(0x310470, []); s.add(0x307AD0, ['s0'], retn=4)
    wr(u, 0x378877, 'B', r.choice([0, 1])); wr(u, DEV + 8, 'I', r.getrandbits(32))
    return [r.choice(list(range(11)) + [0x55, -1])]
CASES.append(dict(orig=0x06FF60, new='glBegin', args=_begin,
                  out=XSTATE + [(DEV, 0x10, 'bytes'), (PB, 0x20, 'bytes'), (PB2, 0x20, 'bytes'), (0x4527D8, 4, 'bytes'), (0x45279C, 4, 'bytes'), logout(0x20)], n=400))
def _end(r, u):
    s = d3d_stubs(u); pb(r, u, s); s.add(0x309D10, ['s0'], retn=4); wr(u, DEV + 8, 'I', r.getrandbits(32)); return []
CASES.append(dict(orig=0x070ED0, new='glEnd', args=_end, out=[(DEV, 0x10, 'bytes'), (PB, 0x20, 'bytes'), (PB2, 0x20, 'bytes'), logout(4)], n=50))
CAPS = [0xB44, 0xB60, 0xB71, 0xB90, 0xBC0, 0xBE2, 0xDE1, 0x8037, 0xB45, 0x1234, 0xBE1]
def _cap(r, u):
    s = gstubs(r, u, skip=(0x303B00,)); pb(r, u, s)
    for a in (0x304E30, 0x3079B0, 0x304780): s.add(a, [], eax=PB + 0x80)
    s.add(0x304980, ['edx', 's0'], retn=4, eax=PB + 0x100)
    s.add(0x306240, ['s0*24'], retn=4)
    wr(u, 0x317234, 'I', r.choice([0, 1, 2])); wr(u, DEV + 0x1A08, 'I', r.choice([0, 1]))
    wr(u, DEV + 0xEE0, 'IIIIff', 1, 2, 640, 480, 0.25, r.uniform(0, 1)); wr(u, 0x4527DC, 'f', r.uniform(0, 1))
    wr(u, 0x551998, 'i', r.choice([0, 0, 1])); wr(u, 0x45281C, 'i', r.choice([0, 1, 2])); wr(u, 0x4527D0, 'i', r.choice([0x404, 0x405, 0x408]))
    wr(u, 0x4527E0, 'i', 7)
    return [r.choice(CAPS)]
COUT = XSTATE + [(DEV, 0x10, 'bytes'), (PB, 0x20, 'bytes'), (PB2, 0x20, 'bytes'), (0x317234, 4, 'bytes'), logout(0x10)]
CASES.append(dict(orig=0x070870, new='w46_glDisable', args=_cap, out=COUT, n=800))
CASES.append(dict(orig=0x070C20, new='w46_glEnable', args=_cap, out=COUT, n=800))
def _pm(r, u):
    s = gstubs(r, u); return [r.randrange(3), r.choice([0x1B00, 0x1B01, 0x1B02, 0x1B03, 0])]
CASES.append(dict(orig=0x0713B0, new='glPolygonMode', args=_pm, out=XSTATE + [logout(4)], n=200))
def _sm(r, u):
    s = gstubs(r, u); return [r.choice([0x1D00, 0x1D01, 5])]
CASES.append(dict(orig=0x071840, new='glShadeModel', args=_sm, out=XSTATE + [logout(4)], n=100))
def _tp(r, u):
    gstubs(r, u); wr(u, 0x45281C, 'i', r.choice([0, 1]))
    pn = r.choice([0x2800, 0x2801, 0x2802, 0x2803, 0x2804, 0x27FF])
    v = r.choice([0x2600, 0x2601, 0x2700, 0x2701, 0x2702, 0x2703, 0x2900, 0x812F, 0x2704, 0x2602]) + r.choice([0, 0, 0.5])
    return [0xDE1, pn, f2i(v)]
CASES.append(dict(orig=0x071950, new='glTexParameterf', args=_tp, out=XSTATE, n=600))
