"""test_dual_names_p4.py (p4): names that stand for two original functions (tools/dual_names.py) where the Vita build
links the callers of one to the C of the other: the two originals must compute the same, so the original the callers
called runs against the C they now reach.
  - VectorAngles: the engine's 067910 (PF_vectoangles_I, R_MultiGunshot, R_Projectile call it) vs the C of the
    client's 1BA790 (cl_util_c2.c)
  - CrossProduct: the engine's 067830 (R_DecalNode) vs the C of the bot code's 17ADE0 (nav_area_c2.c)"""
import struct
from difftest import SCRATCH
A, B, OUT = SCRATCH + 0x100, SCRATCH + 0x200, SCRATCH + 0x300
def vec(r):
    k = r.random()
    if k < 0.1: return [0.0, 0.0, r.uniform(-500, 500)]
    if k < 0.15: return [0.0, 0.0, 0.0]
    if k < 0.25: return [r.choice([0.0, 1.0, -1.0]) for _ in range(3)]
    return [r.uniform(-1000, 1000) for _ in range(3)]
def _angles(r, u):
    u.mem_write(A, struct.pack('<3f', *vec(r))); u.mem_write(OUT, b'\0' * 12)
    return [A, OUT]
def _cross(r, u):
    u.mem_write(A, struct.pack('<3f', *vec(r))); u.mem_write(B, struct.pack('<3f', *vec(r))); u.mem_write(OUT, b'\0' * 12)
    return [A, B, OUT]
CASES = [
    dict(orig=0x067910, new='VectorAngles', args=_angles, orig_regs={'ecx': 0, 'edx': 1}, out=[(OUT, 12, 'bytes')], n=2000),
    dict(orig=0x067830, new='CrossProduct', args=_cross, orig_regs={'ecx': 0, 'eax': 1, 'edx': 2}, out=[(OUT, 12, 'bytes')], n=2000),
]
