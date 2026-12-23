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
# ---- batch 2: the simple state entry points
from w3lib import cstr, post
from unicorn.x86_const import UC_X86_REG_EAX
import math
FUNCS = [0x1FF, 0x200, 0x203, 0x207, 0x208, 0x206]
def _af(r, u):
    gstubs(r, u); return [r.choice(FUNCS), f2i(r.choice([0.0, 0.5, 1.0, r.uniform(0, 1), 0.666]))]
CASES.append(dict(orig=0x06F870, new='glAlphaFunc', args=_af, out=XSTATE + [logout(4)], n=200))
def _bt(r, u):
    wr(u, 0x45281C, 'i', r.choice([0, 1])); wr(u, 0x4527E4, 'i', 1); return [0xDE1, r.randrange(3000)]
CASES.append(dict(orig=0x070050, new='glBindTexture', args=_bt, out=[(0x45280C, 8, 'bytes'), (0x4527E4, 4, 'bytes')], n=20))
BF = [0, 1, 2, 0x300, 0x301, 0x302, 0x303, 0x304, 0x305, 0x306, 0x307, 0x308, 0x309, 0x2FF]
def _bf(r, u):
    gstubs(r, u); wr(u, 0x551998, 'i', r.choice([0, 0, 0, 1])); return [r.choice(BF), r.choice(BF)]
CASES.append(dict(orig=0x070070, new='glBlendFunc', args=_bf, out=XSTATE + [logout(4)], n=400))
def _clr(r, u):
    s = Stubs(u); s.add(0x309810, ['s0', 's1', 's2', 's3', 's4', 's5'], retn=24); wr(u, 0x452840, 'I', r.getrandbits(32))
    return [r.getrandbits(16) & 0x4500 | r.getrandbits(32) & r.choice([0, 0xFFFFFFFF])]
CASES.append(dict(orig=0x070190, new='glClear', args=_clr, out=[logout(2)], n=100))
CASES.append(dict(orig=0x070660, new='glColorPointer', args=lambda r, u: [3, 0x1406, 12, r.getrandbits(32)], out=[(0x452858, 4, 'bytes')], n=5))
def _cf(r, u):
    gstubs(r, u); wr(u, 0x4527E0, 'i', r.choice([0, 1, 2])); return [r.choice([0x404, 0x405, 0x408])]
CASES.append(dict(orig=0x070670, new='glCullFace', args=_cf, out=XSTATE + [(0x4527D0, 4, 'bytes'), logout(4)], n=100))
def _df(r, u):
    gstubs(r, u); return [r.choice(FUNCS)]
CASES.append(dict(orig=0x0706C0, new='glDepthFunc', args=_df, out=XSTATE + [logout(4)], n=100))
def _dm(r, u):
    gstubs(r, u); wr(u, 0x551998, 'i', r.choice([0, 0, 1])); return [r.choice([0, 1, 0x100, 0x1FF, 0xFF00])]
CASES.append(dict(orig=0x0707B0, new='glDepthMask', args=_dm, out=XSTATE + [logout(4)], n=100))
def _ff(r, u):
    gstubs(r, u); return [r.choice([0xB61, 0xB62, 0xB63, 0xB64, 0xB65]), f2i(r.uniform(0, 4000))]
CASES.append(dict(orig=0x070EE0, new='glFogf', args=_ff, out=XSTATE + [logout(4)], n=200))
def _ffv(r, u):
    gstubs(r, u); u.mem_write(SCRATCH + 0x100, struct.pack('<4f', *[r.choice([0.0, 1.0, r.uniform(0, 1), 1.5]) for _ in range(4)]))
    return [0xB66, SCRATCH + 0x100]
CASES.append(dict(orig=0x070FD0, new='glFogfv', args=_ffv, out=XSTATE + [(0x551EAC, 4, 'bytes'), logout(4)], n=200))
def _fi(r, u):
    gstubs(r, u); return [r.choice([0xB65, 0xB65, 0xB64]), r.choice([0x800, 0x801, 0x2601, 0x2600, 0])]
CASES.append(dict(orig=0x071050, new='glFogi', args=_fi, out=XSTATE + [logout(4)], n=100))
def _gs(r, u):
    def p(u):
        a = u.reg_read(UC_X86_REG_EAX); u.mem_write(SCRATCH + 0x200, cstr(u, a)[:60].ljust(64, b'\0'))
    post(p); return [r.choice([0x1F00, 0x1F01, 0x1F02, 0x1F03, 0x1F04, 0])]
CASES.append(dict(orig=0x071230, new='glGetString', args=_gs, out=[(SCRATCH + 0x200, 64, 'bytes')], n=30))
def mstubs2(r, u):
    s = Stubs(u); s.add(0x3060E0, ['eax', 'edx*64']); s.add(0x3061F0, ['ebx', 'eax*64']); s.add(0x306240, ['s0*24'], retn=4)
    wr(u, 0x316FE8, 'I', DEV); u.mem_write(DEV + 0xC60, struct.pack('<160f', *[r.uniform(-5, 5) for _ in range(160)]))
    wr(u, DEV + 0xEE0, 'IIIIff', 1, 2, 640, 480, 0.0, r.uniform(0, 1)); wr(u, 0x4527D4, 'i', r.choice([1, 6]))
    wr(u, 0x4527DC, 'f', r.uniform(0, 1))
    return s
def _li(r, u):
    mstubs2(r, u); return []
CASES.append(dict(orig=0x071280, new='glLoadIdentity', args=_li, out=[logout(2)], n=10))
def _lm(r, u):
    mstubs2(r, u); u.mem_write(SCRATCH + 0x100, struct.pack('<16f', *[r.uniform(-5, 5) for _ in range(16)])); return [SCRATCH + 0x100]
CASES.append(dict(orig=0x071290, new='glLoadMatrixf', args=_lm, out=[logout(2)], n=10))
CASES.append(dict(orig=0x0712B0, new='glMatrixMode', args=lambda r, u: [r.choice([0x1700, 0x1701, 0x1702])], out=[(0x4527D4, 4, 'bytes')], n=20))
def _po(r, u):
    mstubs2(r, u); return [f2i(r.uniform(-5, 5)), f2i(r.choice([0.0, -1.0, r.uniform(-3, 3)]))]
CASES.append(dict(orig=0x071400, new='glPolygonOffset', args=_po, out=[logout(2)], n=100))
STK = SCRATCH + 0x3000
def stack(r, u, cap, cnt, data=SCRATCH + 0x4000):
    for a in (0x382070, 0x38207C):
        wr(u, a, 'Iii', data, cnt, cap); data += 0x800
    u.mem_write(SCRATCH + 0x4000, struct.pack('<512f', *[r.uniform(-5, 5) for _ in range(512)]))
def _msp(r, u):
    from w4util import patch_heap
    patch_heap(u); cap = r.choice([1, 2, 4]); cnt = r.randrange(cap + 1)
    wr(u, STK, 'Iii', SCRATCH + 0x4000, cnt, cap); u.mem_write(SCRATCH + 0x4000, struct.pack('<64f', *[r.uniform(-5, 5) for _ in range(64)]))
    u.mem_write(SCRATCH + 0x100, struct.pack('<16f', *[r.uniform(-5, 5) for _ in range(16)]))
    return [STK, SCRATCH + 0x100]
CASES.append(dict(orig=0x071460, new='MatrixStack_Push', args=_msp, orig_regs={'ebx': 0},
                  out=[(STK, 12, 'bytes'), (0x0C00C000, 0x800, 'bytes'), (0x0C00B000, 8, 'bytes'), (SCRATCH + 0x4000, 0x100, 'bytes')], n=200))
def _pop(r, u):
    mstubs2(r, u); stack(r, u, 8, r.choice([1, 2, 5])); return []
CASES.append(dict(orig=0x071550, new='glPopMatrix', args=_pop, out=[logout(2), (0x382070, 0x18, 'bytes')], n=50))
def _pop0(r, u):
    s = Stubs(u); s.add(0x3060E0, ['eax']); s.add(0x040790, ['s0$']); stack(r, u, 8, 0); wr(u, 0x4527D4, 'i', r.choice([1, 6])); return []
CASES.append(dict(orig=0x071550, new='glPopMatrix', args=_pop0, out=[logout(2), (0x382070, 0x18, 'bytes')], n=10))
def _push(r, u):
    mstubs2(r, u); stack(r, u, 8, r.choice([0, 1, 5])); return []
CASES.append(dict(orig=0x0715C0, new='glPushMatrix', args=_push, out=[logout(2), (0x382070, 0x18, 'bytes'), (SCRATCH + 0x4000, 0x1000, 'bytes')], n=50))
def _rot(r, u):
    mstubs2(r, u); wr(u, 0x5D14A0, 'I', r.choice([0, 2, 1])); wr(u, 0x5D1498, 'd', math.pi if r.random() < 0.5 else 0.0)
    ax = [r.choice([0.0, 1.0, 1.0, -1.0, 0.5]) for _ in range(3)]
    return [f2i(r.choice([0.0, 90.0, -90.0, 180.0, r.uniform(-720, 720)]))] + [f2i(x) for x in ax]
CASES.append(dict(orig=0x071610, new='glRotatef', args=_rot, out=[logout(2), (0x5D1498, 12, 'bytes')], n=400))
def _te(r, u):
    wr(u, 0x45281C, 'i', r.choice([0, 1])); wr(u, 0x4527E4, 'i', 1)
    return [0x2300, r.choice([0x2200, 0x2201]), f2i(r.choice([0x2100, 0x1E01, 0x2101, 0xBE2]) + r.choice([0, 0.5]))]
CASES.append(dict(orig=0x071920, new='glTexEnvf', args=_te, out=[(0x452820, 8, 'bytes'), (0x4527E4, 4, 'bytes')], n=50))
CASES.append(dict(orig=0x071E80, new='glVertexPointer', args=lambda r, u: [2, 0x1406, r.randrange(64), r.getrandbits(32)], out=[(0x452854, 0x14, 'bytes')], n=5))
CASES.append(dict(orig=0x071EA0, new='glTexCoordPointer', args=lambda r, u: [2, 0x1406, r.randrange(64), r.getrandbits(32)], out=[(0x452854, 0x14, 'bytes')], n=5))
def _da(r, u):
    s = gstubs(r, u); pb(r, u, s); s.add(0x310470, []); s.add(0x307AD0, ['s0'], retn=4); s.add(0x309D10, ['s0'], retn=4)
    wr(u, 0x378877, 'B', r.choice([0, 1])); wr(u, DEV + 8, 'I', r.getrandbits(32)); wr(u, 0x49EDFC, 'i', r.choice([0, 0x144]))
    wr(u, 0x45281C, 'i', r.choice([0, 0, 1]))
    u.mem_write(SCRATCH + 0x8000, struct.pack('<256f', *[r.uniform(-500, 500) for _ in range(256)]))
    wr(u, 0x452854, 'Ii', SCRATCH + 0x8000, 0); wr(u, 0x45285C, 'I', SCRATCH + 0x8100)
    wr(u, 0x452860, 'ii', r.choice([8, 12, 16, 9]), r.choice([8, 12, 16, 10]))
    return [7, r.choice([0, 0, 1, 2]), r.choice([0, 4, 8, 12, 7, -4])]
CASES.append(dict(orig=0x071EC0, new='glDrawArrays', args=_da,
                  out=XSTATE + [(DEV, 0x10, 'bytes'), (PB, 0x200, 'bytes'), (PB2, 0x40, 'bytes'), (0x4527D8, 4, 'bytes'), (0x49EDFC, 4, 'bytes'), logout(0x20)], n=300))
def _dt(r, u):
    s = gstubs(r, u); s.add(0x0B18B0, ['eax', 's0$', 's1']); s.add(0x307E80, ['edi'])
    for i in range(8):
        a = SCRATCH + 0x5000 + 0x40 * i
        wr(u, a, 'IIIIII', r.choice([1, 2, 0x80001, 0x50001, 0x50002]), 0, 0, 0, 0, r.choice([0, SCRATCH + 0x5400]))
    wr(u, SCRATCH + 0x5400, 'I', r.choice([1, 2]))
    u.mem_write(SCRATCH + 0x100, struct.pack('<4i', *[r.randrange(8) for _ in range(4)]))
    return [r.randrange(5), SCRATCH + 0x100]
CASES.append(dict(orig=0x0723C0, new='glDeleteTextures', args=_dt, out=XSTATE + [(SCRATCH + 0x5000, 0x404, 'bytes'), logout(0x10)], n=300))
def _gts(r, u):
    rnd_tex(r, u); wr(u, 0x45281C, 'i', r.choice([0, 1]))
    for i in range(8):
        wr(u, TEX + 0x2C * i + 4, 'ii', r.randrange(1, 512), r.randrange(1, 512))
        wr(u, TEX + 0x2C * i + 0x28, 'I', SCRATCH + 0x5000 + 0x40 * i); wr(u, SCRATCH + 0x5010 + 0x40 * i, 'I', r.choice([0, 0x1234]))
    return [SCRATCH + 0x100, SCRATCH + 0x104]
CASES.append(dict(orig=0x072F30, new='XGL_GetTexCoordScale', args=_gts, orig_regs={'edx': 0, 'ecx': 1}, out=[(SCRATCH + 0x100, 8, 'bytes')], n=50))
def _mtc(r, u):
    s = d3d_stubs(u); pb(r, u, s); rnd_tex(r, u); wr(u, 0x45281C, 'i', r.choice([0, 1]))
    for i in range(8): wr(u, TEX + 0x2C * i + 4, 'ii', r.randrange(1, 512), r.randrange(1, 512))
    return [r.choice([0x835E, 0x835F]), f2i(r.uniform(-2, 2)), f2i(r.uniform(-2, 2))]
CASES.append(dict(orig=0x072F80, new='glMTexCoord2fSGIS', args=_mtc, out=[(DEV, 8, 'bytes'), (PB, 0x20, 'bytes'), (PB2, 0x20, 'bytes')], n=100))
CASES.append(dict(orig=0x073030, new='glSelectTextureSGIS', args=lambda r, u: [r.choice([0x835E, 0x835F, 0])], out=[(0x45281C, 4, 'bytes')], n=10))
def _sf(r, u):
    gstubs(r, u); return [r.choice(FUNCS), r.randrange(256), r.choice([0xFF, 0xFFFFFFFF, 1])]
CASES.append(dict(orig=0x073050, new='glStencilFunc', args=_sf, out=XSTATE + [logout(4)], n=100))
OPS = [0, 0x1E00, 0x1E01, 0x1E02, 0x1E03, 0x150A]
def _so(r, u):
    gstubs(r, u); return [r.choice(OPS) for _ in range(3)]
CASES.append(dict(orig=0x0731D0, new='glStencilOp', args=_so, out=XSTATE + [logout(4)], n=200))
CASES.append(dict(orig=0x073180, new='XGL_StencilOp', args=lambda r, u: [r.choice(OPS)], orig_regs={'eax': 0}, ret='eax', n=30))
# ---- batch 3: .xpr textures
GLT = 0x723280
def rnd_glt(r, u, n=6, names=None):
    wr(u, 0x723268, 'i', n)
    for i in range(8):
        nm = (names or [b'tex%d' % r.randrange(4)])[0] if names else b'tex%d' % r.randrange(4)
        u.mem_write(GLT + 0x54 * i, struct.pack('<ihhiii', r.randrange(8), 0, 0, 0, 0, 0) + nm.ljust(64, b'\0'))
def _abt(r, u):
    s = Stubs(u); rnd_tex(r, u); rnd_glt(r, u, r.randrange(8))
    res = SCRATCH + 0x6000
    wr(u, res, 'II', r.choice([1, 2, 0x20001, 0x10001]), 0x81234567)
    s.add(0x0C7510, ['esi', 's0$'], retn=4, eax=r.choice([0, res]))
    wr(u, SCRATCH + 0x100, 'III', 0x200, 0x300, 0x80100000); u.mem_write(SCRATCH + 0x200, b'tex%d\0' % r.randrange(4))
    wr(u, SCRATCH + 0x300, 'I', SCRATCH + 0x200)
    return [SCRATCH + 0x100, SCRATCH + 0x300]
CASES.append(dict(orig=0x072490, new='GL_AttachBundleTexture', args=_abt, orig_regs={'eax': 0}, out=[(TEX, 0x2C * 8, 'bytes'), (SCRATCH + 0x6000, 8, 'bytes'), logout(8)], n=300))
def _dbt(r, u):
    rnd_tex(r, u); rnd_glt(r, u, r.randrange(8)); u.mem_write(SCRATCH + 0x200, b'tex%d\0' % r.randrange(4)); return [SCRATCH + 0x200]
CASES.append(dict(orig=0x072560, new='GL_DetachBundleTexture', args=_dbt, out=[(TEX, 0x2C * 8, 'bytes')], n=100))
CASES.append(dict(orig=0x072480, new='glTexSubImage2D', args=lambda r, u: list(range(9)), n=2))
NAMES = [b'{grate', b'}fence', b'world/wall01', b'missing_tex', b'models/v_ak47.mdlhand_skin123.bmp', b'models/player/de_prodigy/militia.mdlmilitiahead2.bmp',
         b'x' * 70, b'', b'models/player/de_prodigy/militia.mdlmilitiahead2.bmq', b'abcdefghijklmnopqrstuvwxyz0123456789abcdefghijklmnopqrstuvwxyz0']
def find_fn(miss):
    def fn(uc, regs, esp):
        a = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
        nm = cstr(uc, a)
        return 0 if (b'missing' in nm or nm in miss) else SCRATCH + 0x5000 + (len(nm) & 7) * 0x40
    return fn
def lxt(r, u):
    s = Stubs(u); rnd_tex(r, u); rnd_glt(r, u)
    miss = set(n for n in [b'shared/handfinal256.bmp', b'models/player/de_prodigy/militia.mdlmilitiahead3.bmp'] if r.random() < 0.3)
    s.add(0x0C4C20, ['edi', 's0$'], retn=4, fn=find_fn(miss))
    def desc(uc, regs, esp):
        uc.mem_write(regs['esi'], struct.pack('<7I', r.choice([6, 0xE, 0xC]), 3, 0, 0, 0, r.choice([64, 256]), r.choice([32, 128])))
    s.add(0x30CFA0, ['edi', 'ebx'], fn=desc); s.add(0x0C2FE0, ['s0$', 's1', 's2'])
    wr(u, 0x5520B4, 'i', r.choice([0, 1])); wr(u, 0x37A5B8, 'i', r.choice([-3, 0, 5])); wr(u, 0x5520A8, 'i', r.choice([0, 3, 10]))
    wr(u, 0x551E74, 'B', r.choice([0, 1])); wr(u, 0x3A3FE0, 'i', r.choice([-1, -1, -2, 77])); wr(u, 0x45281C, 'i', r.choice([0, 1]))
    wr(u, 0x551D98, 'i', r.randrange(-5, 70000)); wr(u, 0x3729B0, 'ii', r.choice([0x2600, 0x2703]), r.choice([0x2600, 0x2601]))
    u.mem_write(SCRATCH + 0x200, r.choice(NAMES) + b'\0')
    return s
LOUT = [(TEX, 0x2C * 8, 'bytes'), (GLT, 0x54 * 8, 'bytes'), (0x45280C, 8, 'bytes'), (0x4527E4, 4, 'bytes'), (0x37A5B8, 4, 'bytes'), (0x5520A8, 4, 'bytes'),
        (0x3A3FE0, 4, 'bytes'), (0x723268, 4, 'bytes'), (0x377788, 4, 'bytes'), logout(8)]
def _lxt(r, u):
    lxt(r, u); return [SCRATCH + 0x200, r.choice([0, 1]), r.randrange(7), r.randrange(8), r.randrange(8)]
CASES.append(dict(orig=0x0725E0, new='GL_LoadXboxTexture', args=_lxt, out=LOUT, ret='eax', n=600))
def _lp(r, u):
    lxt(r, u); wr(u, 0x723268, 'i', r.choice([0, 3, 7, 1499])); wr(u, 0x377788, 'i', r.randrange(8))
    return [r.randrange(7), SCRATCH + 0x200, r.choice([0, 1])]
CASES.append(dict(orig=0x072840, new='GL_LoadPicture', args=_lp, orig_regs={'edx': 0}, out=LOUT, ret='eax', n=300))
