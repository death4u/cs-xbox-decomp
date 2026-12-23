"""w38: the event API (cl_events)"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout
from w8util import W8Stubs
from w14util import Strs
CASES = []
O = SCRATCH + 0x5000; PM = SCRATCH + 0x40000
def rf(r, u, a, n): u.mem_write(a, bytes(r.randrange(256) for _ in range(n)))
def _stop(r, u):
    s = Strs(u); st = W8Stubs(u); st.add(0x046290, ['s0', 's1*12', 's2', 's3$', 's4', 's5', 's6', 's7'])
    return [r.randrange(-5, 50), r.randrange(8), s.add(r.choice(['weapons/ak47-1.wav', '']))]
CASES.append(dict(orig=0x046360, new='EV_StopSound', args=_stop, out=[logout(4)], n=30))
def _findmodel(r, u):
    s = Strs(u); n = r.choice([0, 1, 2, 6]); wr(u, 0x772A28, 'i', n)
    names = ['models/v_ak47.mdl', 'sprites/a.spr', 'MODELS/P_C4.MDL', '*1']
    for i in range(8): wr(u, 0x772228 + 4 * i, 'I', r.choice([0, s.add(r.choice(names)), s.add(r.choice(names))]))
    return [s.add(r.choice(names + ['models/p_c4.mdl', 'x']))]
CASES.append(dict(orig=0x046390, new='EV_FindModelIndex', args=_findmodel, ret='eax', n=200))
CASES.append(dict(orig=0x0463E0, new='EV_LocalPlayerDucking', args=lambda r, u: wr(u, 0x74A26C, 'i', r.choice([0, 1, 2, 3])) or [], ret='eax', n=20))
CASES.append(dict(orig=0x0463F0, new='EV_LocalPlayerViewheight', args=lambda r, u: rf(r, u, 0x74A238, 12) or [O], out=[(O, 12, 'bytes')], n=20))
CASES.append(dict(orig=0x046410, new='EV_LocalPlayerBounds', args=lambda r, u: [r.randrange(4), r.choice([0, O]), r.choice([0, O + 12])], out=[(O, 24, 'bytes')], n=40))
def _pm(r, u):
    wr(u, 0x552C34, 'I', PM); wr(u, PM + 0x240, 'i', r.choice([0, 1, 3, 600])); rf(r, u, PM + 0x244, 0xD4 * 4)
def _idx(r, u):
    _pm(r, u); wr(u, O + 0x30, 'i', r.randrange(4)); return [r.choice([0, O, O])]
CASES.append(dict(orig=0x046470, new='EV_IndexFromTrace', args=_idx, ret='eax', n=40))
def _phys(r, u): _pm(r, u); return [r.choice([-1, 0, 1, 2, 3, 700])]
CASES.append(dict(orig=0x046490, new='EV_GetPhysent', args=_phys, ret='eax', n=60))
def _pred(r, u): st = W8Stubs(u); st.add(0x025EC0, ['s0']); return [r.randrange(3), r.randrange(3)]
CASES.append(dict(orig=0x0464C0, new='EV_SetUpPlayerPrediction', args=_pred, out=[logout(4)], n=20))
def _hull(r, u): _pm(r, u); return [r.randrange(-1, 4)]
CASES.append(dict(orig=0x0464D0, new='EV_SetTraceHull', args=_hull, out=[(PM + 0xBC, 4, 'bytes')], n=20))
CASES.append(dict(orig=0x046550, new='EV_IsLocalEngine', args=lambda r, u: wr(u, 0x771224, 'i', r.randrange(3)) or [r.randrange(3)], ret='eax', n=30))
def _wanim(r, u): rf(r, u, 0x7791E0, 8); rf(r, u, 0x778CA8, 16); return [r.randrange(1 << 32), r.randrange(1 << 32)]
CASES.append(dict(orig=0x046570, new='EV_WeaponAnimation', args=_wanim, out=[(0x7791E0, 8, 'bytes'), (0x778CA8, 16, 'bytes')], n=20))
