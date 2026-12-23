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

BM = SCRATCH + 0x3000
def efx(r, u, nent=False):
    s = Stubs(u); u.mem_write(BM, rnd(r, 0x7C))
    s.add(0x087040, ['s0*12', 's1*12', 's2', 's3', 's4', 's5', 's6', 's7'], eax=r.choice([0, BM, BM]))
    s.add(0x0894C0, ['edx*12', 'ecx*12', 's0'], eax=r.choice([0, 1]))
    wr(u, A, '3f', *rv(r)); wr(u, B, '3f', *rv(r)); wr(u, 0x551DFC, '3f', 0, 0, 0)
    ents = SCRATCH + 0x8000; wr(u, 0x551890, 'I', ents)
    for i in range(4): wr(u, ents + 0x74C * i + 0x70C, 'I', r.choice([0, 0x1234]))
    s.add(fake(2), ['s0'], eax=r.choice([0, ents + 0x74C * 3])); wr(u, 0x7D6D30, 'I', r.choice([0, fake(2)]))
    return s
EOUT = [(BM, 0x7C, 'bytes'), logout(4)]
def fl(r): return f2i(r.uniform(-300, 300))
def life(r): return f2i(r.choice([0.0, 0.0, r.uniform(0, 10)]))
def ent(r): return r.choice([0, 1, 2, 3, -1, -2, 0x2001])
def _pts(r, u):
    efx(r, u); return [A, B, r.randrange(300), life(r), fl(r), fl(r), fl(r), fl(r), r.randrange(-5, 30), fl(r), fl(r), fl(r), fl(r)]
CASES += [dict(orig=0x087670, new='R_BeamPoints', args=_pts, ret='eax', out=EOUT, n=100)]
def _circ(r, u):
    efx(r, u); return [r.randrange(30)] + _pts(r, u)
CASES += [dict(orig=0x087720, new='R_BeamCirclePoints', args=_circ, ret='eax', out=EOUT, n=100)]
def _fol(r, u):
    efx(r, u); return [ent(r), r.randrange(300), life(r), fl(r), fl(r), fl(r), fl(r), fl(r)]
CASES += [dict(orig=0x0877A0, new='R_BeamFollow', args=_fol, ret='eax', out=EOUT, n=100)]
def _ents(r, u):
    efx(r, u); return [ent(r), ent(r), r.randrange(300), life(r), fl(r), fl(r), fl(r), fl(r), r.randrange(-5, 30), fl(r), fl(r), fl(r), fl(r)]
CASES += [dict(orig=0x087410, new='R_BeamEnts', args=_ents, ret='eax', out=EOUT, n=200),
          dict(orig=0x087810, new='R_BeamRing', args=_ents, ret='eax', out=EOUT, n=200)]
def _ep(r, u):
    efx(r, u); return [ent(r), B, r.randrange(300), life(r), fl(r), fl(r), fl(r), fl(r), r.randrange(-5, 30), fl(r), fl(r), fl(r), fl(r)]
CASES += [dict(orig=0x087570, new='R_BeamEntPoint', args=_ep, ret='eax', out=EOUT, n=200)]

def _kill(r, u):
    s = Stubs(u); s.add(0x083170, ['eax']); beams(r, u, 2, r.randrange(0, 4))
    wr(u, 0x74A290, 'd', r.uniform(0, 3000))
    for i in range(6):
        a = BEAMS + 0x7C * i; wr(u, a + 4, 'i', r.choice([0, 22, 24])); wr(u, a + 8, 'I', r.choice([0, 1, 2, 3, 0x80000003]))
        wr(u, a + 0x64, 'ii', r.choice([1, 2]), r.choice([1, 2])); wr(u, a + 0x78, 'I', r.choice([0, 0, SCRATCH + 0x5000]))
    u.mem_write(SCRATCH + 0x5000, rnd(r, 0x38)); wr(u, SCRATCH + 0x5010, 'I', 0)
    return [r.choice([1, 2])]
CASES += [dict(orig=0x087970, new='R_KillDeadBeams', args=_kill, out=BOUT + [(SCRATCH + 0x5000, 0x38, 'bytes'), logout(8)], n=200),
          dict(orig=0x087A90, new='R_BeamKill', args=_kill, out=BOUT, n=200)]

from test_r_part_w42 import rng, RNG
def _noise(r, u):
    rng(r, u); n = r.choice([0, 1, 2, 3, 8, 16, 64, 128]); u.mem_write(SCRATCH + 0x6000, struct.pack('<129f', *[r.uniform(-1, 1) for _ in range(129)]))
    return [SCRATCH + 0x6000, n]
CASES += [dict(orig=0x087CB0, new='FracNoise', args=_noise, out=RNG + [(SCRATCH + 0x6000, 129 * 4, 'bytes')], n=100)]
import os as _os
if _os.environ.get('W42ONLY'): CASES = [c for c in CASES if c['new'] in _os.environ['W42ONLY'].split(',')]
