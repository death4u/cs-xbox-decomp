"""w21: client main (cl_main.c) leftovers"""
import struct
from difftest import SCRATCH
from w11util import *
from w5util import patch_printf, PRINTOUT, patch_reglog
from w4util import jmp, sym, patch_heap, patch_log, CALLLOG
from test_cl_parse_w21 import _fresh, I, F
def resblock(r, u):
    patch_printf(u); stub(u, 0x06AA90, 'w21_createfrag'); patch_reglog(u, 0x06A880, 0, 'eax')
    u.mem_write(0x7812E0, I(r.choice([0, 1, 2, 3, 5]))); u.mem_write(0x785458, I(r.choice([0, 0, 1])))
    u.mem_write(0x74A058, I(7))
    data = I(r.choice([7, 7, 8]), r.choice([0, 0, 1, -1]))
    set_msg(u, data[:r.choice([8, 8, 8, 4, 2])], bitreading=False)
    return []
CASES = [
    dict(orig=0x02B5E0, new='CL_SendResourceListBlock', args=_fresh(resblock), out=PRINTOUT + MSGOUT, n=200),
]
