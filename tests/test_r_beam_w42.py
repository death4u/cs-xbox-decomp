"""agent w42: beams (allocation, setup, entities)"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i, fake
BEAMS = SCRATCH + 0x20000       # BEAM 0x7C each
MOD = SCRATCH + 0x400
A, B = SCRATCH + 0x100, SCRATCH + 0x110
def rnd(r, n): return bytes(r.randrange(256) for _ in range(n))
def rv(r, a=4000): return [r.uniform(-a, a) for _ in range(3)]
def beams(r, u, nfree, nact=2):
    n = nfree + nact; u.mem_write(BEAMS, rnd(r, 0x7C * (n + 1)))
    ix = list(range(n)); r.shuffle(ix)
    def chain(l):
        for k, i in enumerate(l): wr(u, BEAMS + 0x7C * i, 'I', BEAMS + 0x7C * l[k + 1] if k + 1 < len(l) else 0)
        return BEAMS + 0x7C * l[0] if l else 0
    wr(u, 0x49F688, 'I', chain(ix[:nfree])); wr(u, 0x49F67C, 'I', chain(ix[nfree:]))
BOUT = [(BEAMS, 0x7C * 6, 'bytes'), (0x49F67C, 0x10, 'bytes')]
def model(r, u, s):
    u.mem_write(MOD, rnd(r, 0x200)); wr(u, MOD + 0x44, 'i', r.choice([1, 1, 3, 3, 0, 2])); wr(u, MOD + 0x184, 'I', MOD + 0x1C0)
    wr(u, MOD + 0x1CC, 'i', r.choice([-1, 0, 1, 4]))
    s.add(0x02C200, ['edi'], eax=r.choice([0, MOD, MOD, MOD])); s.add(0x08B9E0, ['eax'], eax=r.choice([0, 1, 3]))
def setup_args(r, u):
    wr(u, A, '3f', *rv(r)); wr(u, B, '3f', *[x + r.choice([0.0, r.uniform(-50, 50), r.uniform(-3000, 3000)]) for x in struct.unpack('<3f', u.mem_read(A, 12))])
    wr(u, 0x74A290, 'd', r.uniform(0, 3000))
    return [A, f2i(r.uniform(0, 10)), f2i(r.uniform(0, 50)), f2i(r.choice([0.0, 0.5, 0.49, r.uniform(0, 3)])), f2i(r.uniform(0, 255)), f2i(r.uniform(-50, 50))]
def _setup(r, u):
    s = Stubs(u); model(r, u, s); beams(r, u, 1, 0)
    return [BEAMS, r.randrange(-5, 300), B] + setup_args(r, u)
CASES = [dict(orig=0x0870B0, new='R_BeamSetup', args=_setup, orig_regs={'esi': 0, 'eax': 1, 'ebx': 2}, out=BOUT + [logout(4)], n=300)]
def _light(r, u):
    s = Stubs(u); beams(r, u, r.choice([0, 1, 3]))
    s.add(0x0870B0, ['esi', 'eax', 'ebx*12', 's0*12', 's1', 's2', 's3', 's4', 's5'])
    a = setup_args(r, u)
    return [A, B, r.choice([-1, 0, 5])] + a[1:]
CASES += [dict(orig=0x087040, new='R_BeamLightning', args=_light, ret='eax', out=BOUT + [logout(4)], n=100)]
def _gent(r, u):
    s = Stubs(u); s.add(fake(2), ['s0'], eax=0x1234); wr(u, 0x7D6D30, 'I', r.choice([0, fake(2)])); wr(u, 0x551890, 'I', 0x400000)
    return [r.choice([0, 1, 5, 4096 + 3, -1, -5, -4100, 0x7FFFFFFF])]
CASES += [dict(orig=0x087390, new='R_BeamGetEntity', args=_gent, orig_regs={'eax': 0}, ret='eax', out=[logout(2)], n=50)]
def _epos(r, u):
    e = SCRATCH + 0x1000; wr(u, e, 'i', r.choice([1, 2, 5])); wr(u, 0x771224, 'i', r.choice([0, 1, 4]))
    return [r.choice([0, 1, 0x1000, 0x3005, -0x2001, 0xF000, 0x10000]), e]
CASES += [dict(orig=0x0873D0, new='R_BeamEntityPosition', args=_epos, orig_regs={'eax': 0, 'ecx': 1}, ret='eax', n=50)]
