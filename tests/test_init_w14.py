"""w14: the subsystem *_Init functions of Host_Init"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake, sym
from w8util import W8Stubs
OUT = SCRATCH + 0x20000
HEAP = SCRATCH + 0x40000
CASES = []
def reg(st):
    return st.own(0x0422A0, ['s0'], 'Cvar_RegisterVariable').own(0x03C760, ['s0$', 's1'], 'Cmd_AddCommand')
def _hostlocal(r, u):
    st = reg(W8Stubs(u)); st.add(0x064D80, []).add(0x0A1960, []); wr(u, 0x377D00, 'f', 7.0); return []
CASES.append(dict(orig=0x05BE30, new='Host_InitLocal', args=_hostlocal, out=[(0x377D00, 4, 'bytes'), logout(0x18)], n=2))
def _vinit(r, u):
    st = reg(W8Stubs(u)); st.add(0x0B56A0, ['s0']); return []
CASES.append(dict(orig=0x0B6710, new='V_Init', args=_vinit, out=[logout(10)], n=2))
def _cominit(r, u):
    u.mem_write(0x4319C0, b'\x77' * 0x10); u.mem_write(0x42FFF8, b'\x77' * 0x20); return []
CASES.append(dict(orig=0x03E0D0, new='COM_Init', args=_cominit, out=[(0x4319C0, 0x10, 'bytes'), (0x42FFF8, 0x20, 'bytes')], n=2))
def _hpak(r, u):
    reg(W8Stubs(u)); wr(u, 0x551D70, 'I', 0x1234); return []
CASES.append(dict(orig=0x05BA60, new='HPAK_Init', args=_hpak, out=[(0x551D70, 4, 'bytes'), logout(5)], n=2))
def _key(r, u):
    reg(W8Stubs(u)); u.mem_write(0x6CA7C0, bytes(r.randrange(256) for _ in range(0x3420))); return []
CASES.append(dict(orig=0x0662B0, new='Key_Init', args=_key, out=[(0x6CA7C0, 0x3420, 'bytes'), logout(5)], n=3))
def _con(r, u):
    reg(W8Stubs(u)); u.mem_write(0x744060, bytes(r.randrange(256) for _ in range(0x3D00))); wr(u, 0x551904, 'iiiiiiii', *[r.randrange(9) for _ in range(8)]); return []
CASES.append(dict(orig=0x040650, new='Con_Init', args=_con, out=[(0x744060, 0x3D00, 'bytes'), (0x551904, 0x20, 'bytes'), logout(12)], n=3))
def _delta(r, u):
    st = reg(W8Stubs(u)); st.add(0x0456A0, ['s0$', 's1', 's2']); return []
CASES.append(dict(orig=0x0461F0, new='DELTA_Init', args=_delta, out=[logout(10)], n=2))
def _rtex(r, u):
    st = W8Stubs(u); st.add(0x22D86A, ['s0'], eax=HEAP); u.mem_write(HEAP, bytes(r.randrange(256) for _ in range(0x1C0)))
    st.own(0x0C86F0, ['esi', 'edi'], 'X_AddBlockToListTail', ['s0', 's1'])
    return []
CASES.append(dict(orig=0x04F0C0, new='R_InitTextures', args=_rtex, out=[(HEAP, 0x1C0, 'bytes'), (0x6E7FC0, 4, 'bytes'), logout(3)], n=5))
def _b6e40(r, u):
    u.mem_write(0x5E13A0, b'\x66' * 0x1C60); return []
CASES.append(dict(orig=0x0B6E40, new='Host_ClearState_B6E40', args=_b6e40, out=[(0x5E1390, 0x1C80, 'bytes')], n=2))
