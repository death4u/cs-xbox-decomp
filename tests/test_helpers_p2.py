"""test_helpers_p2.py (p2, round 8): VectorCtorIterator (071520) and XLiveMatch_DestructJump (0F2AC0), src/xfile/helpers_p2.c.
The constructor / XLiveMatch_Destruct (0FCAB0) are logged stubs (their `this` logged)."""
from difftest import SCRATCH
from w3lib import Stubs, logout
def _vci(r, u):
    s = Stubs(u); s.add(0x0C3F8700, ['ecx'])
    return [SCRATCH + 0x33000 + r.randrange(0x100), r.choice([0, 1, 4, 0x40, 0xFFFFFFF0]), r.choice([0, 1, 2, 7, 0xFFFFFFFF, 0xFFFFFFFE, 33]), 0x0C3F8700]
def _jmp(r, u):
    s = Stubs(u); s.add(0x0FCAB0, ['ecx'])
    return [r.getrandbits(32)]
CASES = [
    dict(orig=0x071520, new='VectorCtorIterator', args=_vci, out=[logout(0x40)], n=200),
    dict(orig=0x0F2AC0, new='XLiveMatch_DestructJump', args=_jmp, orig_regs={'ecx': 0}, out=[logout(2)], n=20),
]
