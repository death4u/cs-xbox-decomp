from difftest import SCRATCH
import struct
def _vecs(n4):
    def g(r, u):
        v = [r.uniform(-4096, 4096) for _ in range(4)]; m = [r.uniform(-2, 2) for _ in range(16)]
        u.mem_write(SCRATCH + 0x100, struct.pack('<4f', *v)); u.mem_write(SCRATCH + 0x200, struct.pack('<16f', *m))
        return [SCRATCH, SCRATCH + 0x100, SCRATCH + 0x200]
    return g
CASES = [
    dict(orig=0x240220, new='Vec3TransformRowMat4', args=_vecs(3), out=[(SCRATCH, 16, 'f32')], ret='eax'),
    dict(orig=0x2402AB, new='Vec4TransformRowMat4', args=_vecs(4), out=[(SCRATCH, 16, 'f32')], ret='eax'),
]
