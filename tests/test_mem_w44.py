"""w44: operator new / delete wrappers"""
from w3lib import Stubs, logout
CASES = []
def _new(r, u):
    s = Stubs(u); s.add(0x22D86A, ['s0'], eax=0x5678); return [r.choice([0, 1, 100, 0x10000])]
def _del(r, u):
    s = Stubs(u); s.add(0x22C609, ['s0']); return [r.choice([0, 0x1234])]
CASES.append(dict(orig=0x067BF0, new='operator_new', args=_new, ret='eax', out=[logout(2)], n=10))
CASES.append(dict(orig=0x067C00, new='operator_new_eax', args=_new, orig_regs={'eax': 0}, ret='eax', out=[logout(2)], n=10))
CASES.append(dict(orig=0x067C10, new='operator_delete', args=_del, out=[logout(2)], n=10))
CASES.append(dict(orig=0x067C30, new='operator_delete_eax', args=_del, orig_regs={'eax': 0}, out=[logout(2)], n=10))
