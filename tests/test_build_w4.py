from difftest import SCRATCH
import struct
MON = ['Jan', 'Feb', 'Mar', 'Apr', 'May', 'Jun', 'Jul', 'Aug', 'Sep', 'Oct', 'Nov', 'Dec', 'xyz']
def _bn(r, u):
    if r.random() < 0.1: u.mem_write(0x551848, struct.pack('<i', 77)); return []
    s = '%s %2d %04d' % (r.choice(MON), r.randrange(1, 32), r.randrange(1990, 2030))
    u.mem_write(SCRATCH, s.encode() + b'\0'); u.mem_write(0x3713A4, struct.pack('<I', SCRATCH)); return []
CASES = [dict(orig=0x01BDE0, new='build_number', args=_bn, out=[(0x551848, 4, 'bytes')], n=300)]
