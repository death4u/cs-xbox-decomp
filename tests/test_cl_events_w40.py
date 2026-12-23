"""w40: the rest of the event API (cl_events)"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, f2i
from w8util import W8Stubs
from w14util import Strs
CASES = []
O = SCRATCH + 0x5000
def _play(r, u):
    s = Strs(u); st = W8Stubs(u)
    st.add(0x100F10, ['s0', 's1', 's2$', 'ecx*12', 's3', 's4', 's5', 's6'])
    st.add(0x1011C0, ['s0', 's1', 'ecx$', 's2*12', 's3', 's4', 's5', 's6'])
    for i in range(4): wr(u, 0x5DF780 + 4 * i, 'I', s.add(r.choice(['HG_GO', 'BA_HELP', 'x' * 70])))
    wr(u, O, 'fff', *(r.uniform(-500, 500) for _ in range(3)))
    fl = r.choice([0, 0x10, 0x20, 0x30, 0x2])
    smp = r.choice(['weapons/ak47-1.wav', '!0', '!3', '!2', '', 'player/pl_step1.wav'])
    if fl & 0x10 and not smp.startswith('!'): smp = '!1'
    return [r.randrange(-5, 50), O, r.choice([0, 1, 6, 6, 4]), s.add(smp), f2i(r.random()), f2i(r.uniform(0, 3)), fl, r.randrange(256)]
CASES.append(dict(orig=0x046290, new='EV_PlaySound', args=_play, out=[logout(4)], n=150))
def _pb(r, u):
    st = W8Stubs(u); st.add(0x031390, ['ebx', 's0', 's1', 's2*0x48'])
    wr(u, O, '6f', *(r.uniform(-500, 500) for _ in range(6)))
    return [r.choice([0, 1, 2, 0x20, 0x22, 0x101]), r.randrange(1 << 32), r.randrange(1 << 16), f2i(r.uniform(0, 2)), O, O + 12,
            f2i(r.uniform(-9, 9)), f2i(r.uniform(-9, 9)), r.randrange(-99, 99), r.randrange(-99, 99), r.randrange(2), r.randrange(2)]
CASES.append(dict(orig=0x0465E0, new='EV_PlaybackEvent', args=_pb, out=[logout(4)], n=60))
def _kill(r, u):
    s = Strs(u); st = W8Stubs(u); st.add(0x031170, ['esi'])
    names = ['events/ak47.sc', 'EVENTS/AK47.SC', 'events/usp.sc']
    for i in range(8): wr(u, 0x771228 + 16 * i + 4, 'I', s.add(r.choice(names)))
    for i in range(64):
        a = 0x77F7C4 + 0x58 * i
        wr(u, a, 'H', r.choice([0, 0, 1, 3, 7])); wr(u, a + 0x10, 'i', r.randrange(4))
    return [r.randrange(4), s.add(r.choice(names))]
CASES.append(dict(orig=0x0466E0, new='EV_KillEvents', args=_kill, out=[logout(64)], n=40))
def _ptrace(r, u):
    st = W8Stubs(u); PM = SCRATCH + 0x40000
    def fn(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]; uc.mem_write(p, bytes(range(0x44))); return p
    st.add(0x0756D0, ['s1', 's2', 's3', 's4', 's5', 's6', 's7'], fn=fn)
    wr(u, 0x552C34, 'I', PM); wr(u, PM + 0x240, 'i', r.randrange(5))
    u.mem_write(O, b'\0' * 0x44)
    return [0x1111, 0x2222, r.randrange(4), r.randrange(-1, 4), O]
CASES.append(dict(orig=0x0464F0, new='EV_PlayerTrace', args=_ptrace, out=[(O, 0x44, 'bytes'), logout(2)], n=20))
def _prec(r, u):
    s = Strs(u); names = ['events/ak47.sc', 'EVENTS/USP.SC', 'events/knife.sc']
    n = r.choice([0, 1, 3, 6])
    for i in range(1, 10): wr(u, 0x771228 + 16 * i + 4, 'I', s.add(r.choice(names)) if i <= n else 0)
    return [r.randrange(3), s.add(r.choice(names + ['events/usp.sc', 'x']))]
CASES.append(dict(orig=0x046590, new='EV_PrecacheEvent', args=_prec, ret='eax_lo8', n=100))
