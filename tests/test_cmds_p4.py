"""p4: maxplayers, ClientDLL_DeactivateMouse / ClearStates, RunEngine_CacheIdle (src/engine/cmds_p4.c)"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake
from w8util import W8Stubs, TRAMP
import struct
from w14util import Strs
from w26util import printf_stub, PBUF_OUT
CASES = []
def _maxp(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790)
    argv = ['maxplayers'] + [r.choice(['0', '1', '2', '16', '32', '-5', 'x', '99'])] * r.choice([0, 1, 1, 1, 2])
    wr(u, 0x4253E8, 'I', len(argv))
    for i, a in enumerate(argv): wr(u, 0x4251A8 + 4 * i, 'I', s.add(a))
    wr(u, 0x5EF7C0, 'i', r.choice([0, 0, 1])); wr(u, 0x636CE8, 'i', r.choice([1, 8])); wr(u, 0x636CEC, 'i', r.choice([1, 16, 32]))
    st.add(0x041F20, ['s0$'], eax=r.choice([0, 0x5000])); st.add(0x041F90, ['s0', 's1$'])
    return []
CASES.append(dict(orig=0x06D440, new='MaxPlayers_f', args=_maxp, out=[logout(0x10), PBUF_OUT, (0x636CE8, 4, 'bytes')], n=200))
def _mouse(off, flag):
    def f(r, u):
        st = W8Stubs(u); wr(u, 0x55184C, 'i', r.choice([0, 1])); wr(u, 0x7D6D4C, 'i', 7)
        if r.random() < 0.7: st.add(fake(1), []); wr(u, 0x7D6CA0 + off, 'I', fake(1))
        else: wr(u, 0x7D6CA0 + off, 'I', 0)
        return []
    return f
CASES.append(dict(orig=0x0ACF30, new='ClientDLL_DeactivateMouse', args=_mouse(0x28, 0), out=[logout(4), (0x7D6D4C, 4, 'bytes')], n=30))
CASES.append(dict(orig=0x0ACF50, new='ClientDLL_ClearStates', args=_mouse(0x30, 1), out=[logout(4), (0x7D6D4C, 4, 'bytes')], n=30))
def _modp(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790)
    n = r.choice([0, 1, 3]); wr(u, 0x551984, 'i', n)
    for i in range(n): u.mem_write(0x6E88E0 + 0x188 * i, (r.choice([b'models/a.mdl', b'*1', b'sprites/x.spr']) + b'\0')); wr(u, 0x6E88E0 + 0x188 * i + 0x184, 'I', r.choice([0, 0x123456, 0xABCDEF01]))
    return []
CASES.append(dict(orig=0x04B480, new='Mod_Print', args=_modp, out=[logout(0x10), PBUF_OUT], n=20))
def _gld(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790)
    for a in (0x6CE22C, 0x6CE224, 0x6CE238, 0x6CE228): wr(u, a, 'I', r.choice([0, s.add('NVIDIA'), s.add('GL_ARB_x GL_EXT_y')]))
    return []
CASES.append(dict(orig=0x04F060, new='GL_Dump_f', args=_gld, out=[logout(0x10), PBUF_OUT], n=20))
PART = SCRATCH + 0x40000
def _pts(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790)
    m = s.add(r.choice(['maps/de_aztec.bsp', 'maps/x', 'a.b/c'])); wr(u, 0x778A68, 'I', m)
    st.add(0x03EE10, ['esi$'], fn=lambda uc, rg, esp: uc.mem_write(struct.unpack('<I', uc.mem_read(esp + 4, 4))[0], b'maps/de_aztec\0'))
    st.add(0x22D56D, ['s0$', 's1$'], eax=r.choice([0, 0x7777, 0x7777]))
    left = [r.choice([0, 1, 3, 9])]; t = TRAMP + 0x20 * st.n     # the stub's trampoline: its result word at t + 1C
    def scan(uc, rg, esp):
        ok = left[0] > 0; left[0] -= 1
        if ok:
            for k in range(3): uc.mem_write(struct.unpack('<I', uc.mem_read(esp + 12 + 4 * k, 4))[0], struct.pack('<f', 1.5 * left[0] + k))
        uc.mem_write(t + 0x1C, struct.pack('<i', 3 if ok else -1))
    st.add(0x22DB53, ['s0', 's1$'], fn=scan)
    st.add(0x22D75E, ['s0'])
    n = r.choice([0, 2, 20]); prev = 0
    for i in range(n):
        a = PART + 0x40 * i; u.mem_write(a, bytes(0x2C)); wr(u, a + 0x10, 'I', prev); prev = a
    wr(u, 0x6A81A8, 'I', prev); wr(u, 0x6A8198, 'I', 0x5555); u.mem_write(0x551DFC, struct.pack('<3f', 0, 0, 0))
    return []
CASES.append(dict(orig=0x083220, new='R_ReadPointFile_f', args=_pts, out=[logout(0x20), PBUF_OUT, (0x6A81A8, 4, 'bytes'), (0x6A8198, 4, 'bytes'), (PART, 0x40 * 20, 'bytes')], n=60))
FSV = SCRATCH + 0x48000
def _cvl(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790)
    words = ['?', 'log', 'LOG', '-a', '-s', 'sv_', 'mp_c', 'x', '']
    argv = ['cvarlist'] + [r.choice(words) for _ in range(r.choice([0, 1, 1, 2, 3]))]
    wr(u, 0x4253E8, 'I', len(argv))
    for i, a in enumerate(argv): wr(u, 0x4251A8 + 4 * i, 'I', s.add(a))
    prev = 0
    for i in range(r.choice([0, 3, 8])):
        v = FSV + 0x100 + 0x20 * i; wr(u, v, 'IIifI', s.add(r.choice(['sv_gravity', 'mp_c4timer', 'cl_x', 'SV_cheats'])), 0, r.choice([0, 1, 4, 5]), 1.0, prev); prev = v
    wr(u, 0x551924, 'I', prev)
    st.add(0x042700, ['esi', 'edi'])
    busy = [r.choice([0, 2, 100])]; t = TRAMP + 0x20 * st.n
    def opn(uc, rg, esp):
        mode = struct.unpack('<I', uc.mem_read(esp + 8, 4))[0]
        if uc.mem_read(mode, 2) == b'wt': h = r.choice([0, 0x6666])
        else: h = 0x5555 if busy[0] > 0 else 0; busy[0] -= 1
        uc.mem_write(t + 0x1C, struct.pack('<I', h))
    st.add(fake(1), ['ecx', 's0$', 's1$', 's2'], retn=12, fn=opn); st.add(fake(2), ['ecx', 's0'], retn=4)
    wr(u, FSV, 'I', FSV + 0x10); wr(u, FSV + 0x10 + 0x2C, 'II', fake(1), fake(2)); wr(u, 0x438C28, 'I', FSV)
    return []
CASES.append(dict(orig=0x042890, new='Cvar_CvarList_f', args=_cvl, out=[logout(0x40), PBUF_OUT], n=200))
def _env(r, u):
    s = Strs(u); st = W8Stubs(u)
    wr(u, 0x778A70, 'i', r.choice([0, 5])); ents = SCRATCH + 0x50000; wr(u, 0x551890, 'I', ents); wr(u, ents + 0x70C, 'I', r.choice([0, s.add('maps/de_dust.bsp')]))
    st.add(0x03EED0, ['edi$'], fn=lambda uc, rg, esp: uc.mem_write(rg['ebx'], b'de_dust\0'))
    st.add(fake(1), ['s0'], retn=4); st.add(fake(2), ['s0'], retn=4); st.add(fake(3), [])
    wr(u, 0x6A8BEC, 'I', fake(1)); wr(u, 0x6A8A9C, 'I', fake(2)); wr(u, 0x5EF674, 'I', fake(3))
    st.add(0x056A10, ['esi', 'edx', 'ecx', 's0']); st.add(0x04EF00, [])
    wr(u, 0x6E7A20, 'iiiiI', 1, 2, 640, 480, 0x1234); wr(u, 0x6E7ACC, 'i', 7); u.mem_write(0x377598, struct.pack('<f', r.choice([256.0, 64.5, 128.0])))
    u.mem_write(0x6E7A9C, struct.pack('<3f', 5, 6, 7))
    return []
CASES.append(dict(orig=0x04F330, new='R_Envmap_f', args=_env, out=[logout(0x40), (0x6E7A20, 20, 'bytes'), (0x6E7ACC, 4, 'bytes'), (0x6E7A9C, 12, 'bytes')], n=20))
