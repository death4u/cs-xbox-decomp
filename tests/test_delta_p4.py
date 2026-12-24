"""p4: DELTA_AddEncoder (src/engine/delta_p4.c)"""
from w3lib import wr
from w4util import patch_heap
from w14util import Strs
CASES = []
def _add(r, u):
    patch_heap(u)
    s = Strs(u); wr(u, 0x551940, 'I', r.choice([0, 0x1234]))
    return [r.choice([0, s.add(''), s.add('Player'), s.add('a' * 40)]), r.choice([0, 0x5678])]
CASES.append(dict(orig=0x044EE0, new='DELTA_AddEncoder', args=_add, out=[(0x551940, 4, 'bytes'), (0x0C00C000, 0x100, 'bytes')], n=40))
