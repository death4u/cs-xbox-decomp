"""w47: client sprite / effect helpers 03B3A0-03B8A0"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake, f2i
from w8util import W8Stubs
from w26util import printf_stub, PBUF_OUT
CASES = []
SPR = SCRATCH + 0x5000
def _frame(r, u):
    st = W8Stubs(u); printf_stub(st, u, 0x040790)
    n = r.choice([1, 3, 8]); wr(u, SPR, 'iiii', 0, 2, 0, n)
    for i in range(n): wr(u, SPR + 0x1C + 8 * i, 'iI', r.choice([0, 0, 1]), 0x1000 + i)
    return [r.choice([SPR, SPR, SPR, 0]), r.choice([-1, 0, 1, 2, n - 1, n, 50])]
CASES.append(dict(orig=0x03B3A0, new='R_GetSpriteFrame', args=_frame, orig_regs={'esi': 0, 'eax': 1}, ret='eax', out=[PBUF_OUT], n=150))
ENT = SCRATCH + 0x6000
def _color(r, u):
    u.mem_write(ENT, b'\0' * 0x74C); wr(u, ENT + 0x226, 'i', r.choice([0, 1, 2, 3, 4, 5]))
    if r.random() < 0.7: u.mem_write(ENT + 0x25A, bytes(r.choice([0, 1, 128, 255]) for _ in range(3)))
    out = SCRATCH + 0x5800; u.mem_write(out, b'\xEE' * 12)
    return [out, ENT, r.choice([0, 1, 100, 255, 256, 1000])]
CASES.append(dict(orig=0x03B670, new='R_SpriteColor', args=_color, orig_regs={'esi': 0, 'ecx': 1}, out=[(SCRATCH + 0x5800, 12, 'bytes')], n=150))
def _attach(r, u):
    wr(u, 0x551890, 'I', SCRATCH + 0x100000)
    return [r.randrange(0, 600), r.choice([0, 1, 2, 4])]
CASES.append(dict(orig=0x03B6F0, new='R_GetAttachmentPoint', args=_attach, orig_regs={'eax': 0, 'ecx': 1}, ret='eax', n=50))
POS = SCRATCH + 0x5900
def _expl(r, u):
    st = W8Stubs(u); wr(u, POS, 'fff', *[r.uniform(-1000, 1000) for _ in range(3)])
    wr(u, 0x74A290, 'd', r.uniform(0, 1000))
    dl = [SCRATCH + 0x5A00, SCRATCH + 0x5A40]; u.mem_write(dl[0], b'\xEE' * 0x80)
    k = [0]
    def ad(uc, rg, esp): k[0] += 1; return dl[(k[0] - 1) & 1]
    st.add(fake(1), ['s0'], fn=ad); wr(u, 0x371548, 'I', fake(1))
    st.add(0x037A50, ['s0', 's1', 's2'], eax=0x4321)
    st.add(fake(2), ['s0', 's1', 's2']); wr(u, 0x3714DC, 'I', fake(2))
    st.add(fake(3), ['s0']); wr(u, 0x37147C, 'I', fake(3))
    st.add(0x07AB40, ['s0', 's1'], eax=r.randrange(3))
    st.add(0x100F10, ['s0', 's1', 's2', 'ecx', 's3', 's4', 's5', 's6'])
    return [POS, r.randrange(100), f2i(r.choice([0.0, 1.5, -2.0, float('nan')])), f2i(r.uniform(0, 30)), r.randrange(16)]
CASES.append(dict(orig=0x03B720, new='R_Explosion', args=_expl, out=[(SCRATCH + 0x5A00, 0x80, 'bytes'), logout(10)], n=150))
def _custom(r, u):
    st = W8Stubs(u); wr(u, 0x74A290, 'd', r.uniform(0, 1000))
    t = SCRATCH + 0x5A00; u.mem_write(t, b'\x01' * 0x40)
    ret = r.choice([0, t, t])
    st.add(fake(1), ['s0', 's1'], eax=ret); wr(u, 0x371550, 'I', fake(1))
    st.add(fake(2), ['s0', 's1'], eax=ret); wr(u, 0x371558, 'I', fake(2))
    return [POS, 0x777, r.choice([0, 1, 5]), 0x12345]
CASES.append(dict(orig=0x03B8A0, new='CL_TentEntAllocCustom', args=_custom, ret='eax', out=[(SCRATCH + 0x5A00, 0x40, 'bytes'), logout(2)], n=60))
AX = SCRATCH + 0x5C00
def _axes(r, u):
    st = W8Stubs(u); printf_stub(st, u, 0x0AC090)
    u.mem_write(ENT, b'\0' * 0x74C)
    wr(u, ENT + 0x6CC, 'fff', r.uniform(-90, 90), r.uniform(-180, 180), r.choice([0.0, 0.0, 30.0, -45.5]))
    cur = SCRATCH + 0x7000; u.mem_write(cur, b'\0' * 0x74C); wr(u, cur + 0x6D4, 'f', r.uniform(-180, 180)); wr(u, 0x6E7FA4, 'I', cur)
    def vec(): return [r.uniform(-1, 1) for _ in range(3)]
    wr(u, 0x6E8890, 'fff', *(r.choice([vec(), [0.0, 0.0, 1.0], [0.01, 0.0, -0.99999]]))); wr(u, 0x6E7AC0, 'fff', *vec()); wr(u, 0x6E7FE0, 'fff', *vec())
    wr(u, 0x6E8000, 'fff', *r.choice([[r.uniform(-500, 500) for _ in range(3)], [0.0, 0.0, -100.0]]))
    u.mem_write(AX, b'\xEE' * 36)
    return [ENT, r.choice([0, 1, 2, 2, 3, 4, 5, -1]), AX, AX + 12, AX + 24]
CASES.append(dict(orig=0x03B3F0, new='R_GetSpriteAxes', args=_axes, orig_regs={'ecx': 0, 'edi': 2, 'edx': 3, 'esi': 4}, out=[(AX, 36, 'bytes'), PBUF_OUT], n=300))
