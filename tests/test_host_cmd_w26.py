"""w26: host_cmd.c (Host_InitCommands and the command handlers)"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake, f2i, cstr, sym
from w8util import W8Stubs
from w14util import Strs
OUT = SCRATCH + 0x20000
CASES = []
def _initcmds(r, u):
    st = W8Stubs(u); st.add(0x03C760, ['s0$', 's1']).add(0x0422A0, ['s0'])
    return []
CASES.append(dict(orig=0x064D80, new='Host_InitCommands', args=_initcmds, out=[logout(0x80)], n=2))
