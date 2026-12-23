"""w44: mathlib.c rest"""
import struct
from difftest import SCRATCH
CASES = []
A, B, O = SCRATCH + 0x100, SCRATCH + 0x200, SCRATCH + 0x300
def _f(u, a, v): u.mem_write(a, struct.pack('<%df' % len(v), *v))
def _ang(r, u):
    _f(u, A, [r.choice([0.0, 90.0, -90.0, r.uniform(-720, 720)]) for _ in range(3)]); return [A, O]
CASES.append(dict(orig=0x067540, new='AngleMatrix', args=_ang, orig_regs={'ecx': 0, 'eax': 1}, out=[(O, 48, 'bytes')], n=400))
def _two(r, u):
    _f(u, A, [r.choice([0.0, r.uniform(-1000, 1000)]) for _ in range(12)]); _f(u, B, [r.uniform(-2, 2) for _ in range(12)])
    return [A, B, O]
CASES.append(dict(orig=0x067830, new='CrossProduct_eng', args=_two, orig_regs={'ecx': 0, 'eax': 1, 'edx': 2}, out=[(O, 12, 'bytes')]))
def _vv(r, u):
    f = [r.choice([0.0, r.uniform(-1, 1)]) for _ in range(3)]
    _f(u, A, f); return [A, O, O + 0x10]
CASES.append(dict(orig=0x067860, new='VectorVectors', args=_vv, orig_regs={'edx': 0, 'ecx': 1, 'esi': 2}, out=[(O, 0x1C, 'bytes')], n=400))
def _va(r, u):
    _f(u, A, [r.choice([0.0, -0.0, r.uniform(-500, 500)]) for _ in range(3)]); return [A, O]
CASES.append(dict(orig=0x067910, new='VectorAngles_eng', args=_va, orig_regs={'ecx': 0, 'edx': 1}, out=[(O, 12, 'bytes')], n=400))
def _cat(n):
    def g(r, u):
        _f(u, A, [r.uniform(-3, 3) for _ in range(n)]); _f(u, B, [r.uniform(-3, 3) * r.choice([1, 100]) for _ in range(n)]); return [A, B, O]
    return g
CASES.append(dict(orig=0x0679E0, new='R_ConcatRotations', args=_cat(9), orig_regs={'ecx': 0, 'eax': 1, 'edx': 2}, out=[(O, 36, 'bytes')]))
CASES.append(dict(orig=0x067AC0, new='R_ConcatTransforms', args=_cat(12), orig_regs={'eax': 0, 'ecx': 1, 'edx': 2}, out=[(O, 48, 'bytes')]))
def _inv(r, u):
    k = r.random()
    if k < 0.1: m = [0.0] * 16
    elif k < 0.3: m = [r.choice([0.0, 1.0, -1.0, 2.0]) for _ in range(16)]
    else: m = [r.uniform(-10, 10) for _ in range(16)]
    _f(u, A, m); u.mem_write(O, b'\x55' * 64); return [A, O]
CASES.append(dict(orig=0x066CB0, new='InvertMatrix', args=_inv, orig_regs={'eax': 0, 'ebx': 1}, out=[(O, 64, 'bytes')], ret='eax', n=600))
