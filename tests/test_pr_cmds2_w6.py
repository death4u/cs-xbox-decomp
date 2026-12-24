from w6env import *
import struct
from w3lib import fake
F = f2i
V = MISC
def _ranstate(r, u):
    wr(u, 0x551EC0, 'ii', r.choice([0, -5, r.randrange(1, 2**31 - 1), -r.randrange(1, 2**31)]), r.choice([0, r.randrange(1, 2**31 - 1)]))
    for i in range(32): wr(u, 0x49EEB8 + 4 * i, 'i', r.randrange(1, 2**31 - 1))
RAN_OUT = [(0x551EC0, 8, 'bytes'), (0x49EEB8, 128, 'bytes')]
def _ran1(r, u): _ranstate(r, u); return []
def _rfloat(r, u):
    _ranstate(r, u); ftramp(u, 0x07AAF0, 'RandomFloat'); a = r.uniform(-100, 100); return [F(a), F(a + r.uniform(0, 100))]
def _rlong(r, u):
    _ranstate(r, u); a = r.randrange(-1000, 1000); return [a, r.choice([a, a + r.randrange(0, 100), a - 1, a + 0x7FFFFFFF, -0x80000000 + 5])]
def _rlong2(r, u):
    """(p4) ranges of a power of two (the C's fast path) and their neighbours"""
    _ranstate(r, u); a = r.randrange(-1000, 1000); k = r.randrange(0, 32)
    return [a, a + (1 << k) - 1 + r.choice([0, 0, 0, -1, 1])]
CASES = [
    dict(orig=0x07AA20, new='ran1', args=_ran1, ret='eax', out=RAN_OUT, n=200),
    dict(orig=FT_O, new='w3_ftramp', name='RandomFloat', args=_rfloat, out=[(OUTF, 4, 'bytes')] + RAN_OUT, n=300),
    dict(orig=0x07AB40, new='RandomLong', args=_rlong, ret='eax', out=RAN_OUT, n=300),
    dict(orig=0x07AB40, new='RandomLong', args=_rlong2, ret='eax', out=RAN_OUT, n=300),
]
from test_pr_cmds_w6 import CL_OUT2
def _cl(r, u, n=4):
    edicts(r, u); clients(r, u); wr(u, G_MAXCLIENTS, 'i', n); wr(u, 0x5EF7C0, 'i', r.choice([0, 1, 1, 1]))
    for i in range(NCL):
        wr(u, cl(i) + 0x4B9C, 'IiiiI', ed(i + 1), 100 + i, r.choice([0, 0, 1, 2]), 0, r.randrange(1 << 32))
        wr(u, cl(i) + 0x4EFC, 'i', r.choice([0, 1]))
def _fade(r, u): _cl(r, u); return [ed(r.randrange(0, 6))] + [r.randrange(256) for _ in range(4)]
def _maxspeed(r, u): _cl(r, u); return [ed(r.randrange(0, 6)), F(r.uniform(0, 400))]
def _userid(r, u): _cl(r, u); return [r.choice([0, ed(1), ed(3), ed(5)])]
def _byuserid(r, u): _cl(r, u); return [r.choice([99, 100, 102, 103, 104])]
def _authid(r, u):
    _cl(r, u); wr(u, 0x3789C4, 'i', r.randrange(5)); u.mem_write(0x49EF38, b'\x55' * 320)
    Stubs(u).add(0x0A2B90, ['ebx'], eax=0x333A74)
    return [r.choice([0, ed(1), ed(2), ed(3), ed(4), ed(5)])]
AUTH_OUT = [(0x49EF38, 320, 'bytes'), (0x3789C4, 4, 'bytes'), logout(2)]
def _buildsound(r, u):
    edicts(r, u); s = Strs(u); wr(u, 0x551EBC, 'i', 0)
    sizebuf(u, 0x3789B0, BUF + 0x600, 0x100, 0, 0); sizebuf(u, 0x62C3E4, BUF + 0xE00, 0x100, 0); sizebuf(u, G_SIGNON, BUF + 0xF00, 0x100, 0)
    def fn(uc, regs, esp): wr(uc, BUF + 0x600, 'I', 0xABCDEF01); wr(uc, 0x3789C0, 'i', 4)
    Stubs(u).add(0x095E10, ['s0', 's1', 'ecx$', 's2', 's3', 'eax', 's4', 's5', 's6'], fn=fn)
    return [ed(2), r.randrange(8), s.add('a.wav'), F(r.uniform(0, 255)), F(r.uniform(0, 4)), r.randrange(512), r.randrange(256), r.choice([2, 3]), r.randrange(1, 50), r.choice([0, V]), 0]
BS_OUT = [(BUF + 0xE00, 0x10, 'bytes'), (BUF + 0xF00, 0x10, 'bytes'), (0x62C3E4, 0x14, 'bytes'), (G_SIGNON, 0x14, 'bytes'), (0x551EB0, 0x10, 'bytes'), logout(2)]
def _physinfo(r, u):
    _cl(r, u); s = Strs(u)
    for i in range(NCL): u.mem_write(cl(i) + 0x4F04, b'\\a\\1\\b\\2\0')
    Stubs(u).add(0x040790, ['s0$']).add(0x065760, ['s0', 's1$', 's2$', 's3'])
    return [ed(r.randrange(0, 6)), s.add(r.choice(['a', 'b', '*x'])), s.add('v')]
def _curplayer(r, u):
    _cl(r, u); wr(u, 0x6CDFEC, 'I', r.choice([cl(0), cl(2), cl(3), CLIENTS - 0x5010, cl(4), 0])); return []
def _baseline(r, u):
    b = SCRATCH + 0xA0000 - 0x8000; wr(u, 0x62B428, 'I', b); u.mem_write(b, b'\0' * 0x4100); wr(u, b, 'i', r.choice([0, 5, 62, 63, 70]))
    u.mem_write(V, bytes(r.randrange(256) for _ in range(251))); return [r.randrange(1000), V]
CASES += [
    dict(orig=0x07ABA0, new='PF_FadeVolume', args=_fade, out=CL_OUT2, n=50),
    dict(orig=0x07AC60, new='PF_SetClientMaxspeed', args=_maxspeed, out=edict_out(0, 6), n=50),
    dict(orig=0x07ACC0, new='PF_GetPlayerUserId', args=_userid, ret='eax', n=50),
    dict(orig=0x07AD10, new='PF_GetPlayerEdictByUserID', args=_byuserid, orig_regs={'esi': 0}, ret='eax', n=50),
    dict(orig=0x07AD50, new='PF_GetPlayerWONId', args=_userid, ret='eax', n=50),
    dict(orig=0x07ADB0, new='PF_GetPlayerAuthId', args=_authid, ret='eax', out=AUTH_OUT, n=100),
    dict(orig=0x07AEA0, new='PF_BuildSoundMsg_I', args=_buildsound, out=BS_OUT, n=30),
    dict(orig=0x07AF00, new='PF_IsDedicatedServer', args=lambda r, u: (wr(u, 0x5EF670, 'i', r.randrange(3)), [])[1], ret='eax', n=5),
    dict(orig=0x07AF10, new='PF_GetPhysicsInfoString', args=_physinfo, ret='eax', out=[logout(1)], n=30),
    dict(orig=0x07AF80, new='PF_GetPhysicsKeyValue', args=_physinfo, ret='eax', out=[logout(1)], n=50),
    dict(orig=0x07B000, new='PF_SetPhysicsKeyValue', args=_physinfo, out=[logout(1)], n=50),
    dict(orig=0x07B0A0, new='PF_GetCurrentPlayer', args=_curplayer, ret='eax', n=30),
    dict(orig=0x07B0D0, new='PF_CanSkipPlayer', args=_physinfo, ret='eax', out=[logout(1)], n=30),
    dict(orig=0x07B140, new='PF_SetGroupMask', args=lambda r, u: [r.randrange(100), r.randrange(3)], out=[(0x551EC8, 8, 'bytes')], n=5),
    dict(orig=0x07B160, new='PF_CreateInstancedBaseline', args=_baseline, ret='eax', out=[(SCRATCH + 0x98000, 0x4100, 'bytes')], n=30),
    dict(orig=0x07B1B0, new='PF_Cvar_DirectSet', args=lambda r, u: (Stubs(u).add(0x041F90, ['s0', 's1']), [5, 6])[1], out=[logout(1)], n=3),
]
CONS = 0x61A10C
NAMES = ['models/player.mdl', 'sprites/x.spr', 'a.wav', 'b.wav']
def _unmod(r, u):
    s = Strs(u); k = r.choice([0, 2, 4, 512]); wr(u, 0x62B42C, 'i', r.choice([1, 1, 2]))
    for i in range(512): wr(u, CONS + 0x2C * i, 'I', s.add(r.choice(NAMES) + ('%d' % i if i >= 4 else '')) if i < k else 0)
    Stubs(u).add(0x05BD30, ['s0$'])
    nm = r.choice(NAMES + ['new.mdl', ' x']); nm = nm.upper() if r.random() < 0.2 else nm
    vec(r, u, V); vec(r, u, V + 12)
    return [r.randrange(3), r.choice([0, V]), r.choice([0, V + 12]), s.add(nm)]
def _stats(r, u):
    edicts(r, u); clients(r, u); wr(u, G_MAXCLIENTS, 'i', 4)
    for i in range(NCL): wr(u, cl(i) + 0x25A0, '2f', r.uniform(0, 1), r.uniform(0, 100))
    Stubs(u).add(0x040790, ['s0$'])
    return [ed(r.randrange(0, 6)), V, V + 4]
CASES += [
    dict(orig=0x07B1C0, new='PF_ForceUnmodified', args=_unmod, out=[(CONS, 0x2C * 8, 'bytes'), logout(2)], n=300),
    dict(orig=0x07B310, new='PF_GetPlayerStats', args=_stats, out=[(V, 8, 'bytes'), logout(1)], n=100),
]
def _edfields(r, u, rnd=True):
    edicts(r, u)
    for i in range(NED):
        wr(u, ed(i), 'ii', r.choice([0, 1, 1]), r.randrange(100)); wr(u, ed(i) + 0x78, 'fI', r.choice([0.5, 1.0, 5.0, r.uniform(0, 100)]), r.choice([0, 0x1000 + i]))
        wr(u, ed(i) + 8, 'II', 0, 0)
    wr(u, 0x5EF7D0, 'd', r.uniform(0, 100)); wr(u, G_MAXCLIENTS, 'i', r.randrange(0, 4))
    wr(u, 0x5EF4C0, 'I', r.choice([0, fake(3)]))
    Stubs(u).add(0x22C609, ['s0']).add(fake(3), ['s0']).add(0x0AC090, ['s0$'])
def _edalloc(r, u):
    _edfields(r, u); wr(u, G_SV_NUM_EDICTS, 'ii', r.randrange(4, NED), NED); return []
def _edfree(r, u):
    _edfields(r, u); e = ed(r.randrange(NED))
    if r.random() < 0.5: wr(u, e + 8, 'II', ed(1) + 8, ed(2) + 8)
    return [e]
ED_OUT = [(EDICTS, EDSZ * NED, 'bytes'), (G_SV_NUM_EDICTS, 4, 'bytes'), logout(4)]
def _newstring(r, u):
    s = Strs(u); Stubs(u).add(0x0C8EE0, ['eax'], eax=BUF)
    return [s.add(r.choice(['abc', 'a\\nb', 'x\\\\y\\', '\\q\\n\\n', '']))]
CASES += [
    dict(orig=0x07B3B0, new='ED_Alloc', args=_edalloc, ret='eax', out=ED_OUT, n=200),
    dict(orig=0x07B4D0, new='ED_Free', args=_edfree, orig_regs={'esi': 0}, out=ED_OUT, n=200),
    dict(orig=0x07B5C0, new='ED_NewString', args=_newstring, orig_regs={'ebx': 0}, ret='eax', out=[(BUF, 0x20, 'bytes'), logout(1)], n=50),
]
from w4util import patch_heap
def _priv(r, u):
    _edfields(r, u); return [ed(r.randrange(NED))]
def _alloc_priv(r, u):
    _edfields(r, u); Stubs(u).add(0x22D86A, ['s0'], eax=BUF); u.mem_write(BUF, b'\x77' * 0x40)
    return [ed(r.randrange(NED)), r.choice([-1, 0, 5, 0x20])]
PRIV_OUT = [(EDICTS, EDSZ * NED, 'bytes'), (BUF, 0x40, 'bytes'), logout(3)]
def _freeall(r, u): _edfields(r, u); wr(u, G_SV_NUM_EDICTS, 'i', r.randrange(0, NED)); return []
def _idx(r, u):
    edicts(r, u); wr(u, G_SV_NUM_EDICTS, 'ii', 10, 12); wr(u, G_MAXCLIENTS, 'i', 4)
    for i in range(NED): wr(u, ed(i), 'i', r.choice([0, 1])); wr(u, ed(i) + 0x7C, 'I', r.choice([0, 5]))
    return [r.randrange(-2, 15)]
def _cvarget(r, u):
    s = Strs(u); cv = MISC + 0x700; wr(u, cv, 'IIifI', s.add('sv_x'), s.add(r.choice(['1.5', '-3', 'abc', '100000'])), 0, 0.0, 0)
    Stubs(u).add(0x041F20, ['s0$'], eax=r.choice([0, cv])); return [s.add('sv_x')]
def _cvargetf(r, u): a = _cvarget(r, u); ftramp(u, 0x07BDC0, 'CVarGetFloat'); return a
CASES += [
    dict(orig=0x07BBB0, new='PvAllocEntPrivateData', args=_alloc_priv, ret='eax', out=PRIV_OUT, n=100),
    dict(orig=0x07BC20, new='PvEntPrivateData', args=lambda r, u: (_edfields(r, u), [r.choice([0, ed(3)])])[1], ret='eax', n=10),
    dict(orig=0x07BC30, new='FreeEntPrivateData', args=_priv, out=PRIV_OUT, n=50),
    dict(orig=0x07BC60, new='FreeAllEntPrivateData', args=_freeall, out=PRIV_OUT, n=50),
    dict(orig=0x07BCC0, new='PEntityOfEntOffset', args=lambda r, u: (edicts(r, u, rnd=False), [r.randrange(0, 0x3000)])[1], ret='eax', n=10),
    dict(orig=0x07BCD0, new='EntOffsetOfPEntity', args=lambda r, u: (edicts(r, u, rnd=False), [ed(r.randrange(NED))])[1], ret='eax', n=10),
    dict(orig=0x07BCE0, new='IndexOfEdict', args=lambda r, u: (edicts(r, u, rnd=False), [r.choice([0, ed(r.randrange(NED))])])[1], ret='eax', n=30),
    dict(orig=0x07BD20, new='PEntityOfEntIndex', args=_idx, ret='eax', n=200),
    dict(orig=0x07BD60, new='SzFromIndex', args=lambda r, u: [r.randrange(1000)], ret='eax', n=5),
    dict(orig=0x07BD70, new='GetVarsOfEnt', args=lambda r, u: [ed(2)], ret='eax', n=2),
    dict(orig=0x07BD80, new='FindEntityByVars', args=lambda r, u: (edicts(r, u, rnd=False), wr(u, G_SV_NUM_EDICTS, 'i', 8), [r.choice([ed(r.randrange(NED)) + 0x80, ed(2), 0])])[2], ret='eax', n=50),
    dict(orig=FT_O, new='w3_ftramp', name='CVarGetFloat', args=_cvargetf, out=[(OUTF, 4, 'bytes'), logout(1)], n=30),
    dict(orig=0x07BDE0, new='CVarGetString', args=_cvarget, ret='eax', out=[logout(1)], n=20),
    dict(orig=0x07BE00, new='CVarSetFloat', args=lambda r, u: (Stubs(u).add(0x0421F0, ['s0', 's1']), [5, F(r.uniform(0, 9))])[1], out=[logout(1)], n=5),
    dict(orig=0x07BE10, new='CVarSetString', args=lambda r, u: (Stubs(u).add(0x041F20, ['s0'], eax=r.choice([0, 0x99])).add(0x041F90, ['s0', 's1']), [5, 6])[1], out=[logout(2)], n=10),
    dict(orig=0x07BE30, new='PF_CVarRegister', args=lambda r, u: (Stubs(u).add(0x0422A0, ['s0']), wr(u, V, 'IIi', 1, 2, r.randrange(16)), [r.choice([0, V])])[2], out=[logout(1), (V, 12, 'bytes')], n=10),
    dict(orig=0x07BE50, new='AllocEngineString', args=lambda r, u: (Stubs(u).add(0x0C8EE0, ['eax'], eax=BUF), wr(u, G_PRSTRINGS, 'I', STR), [Strs(u).add('a\\nb')])[2], ret='eax', out=[(BUF, 8, 'bytes')], n=5),
    dict(orig=0x07BE70, new='SaveSpawnParms', args=lambda r, u: (edicts(r, u, rnd=False), wr(u, G_MAXCLIENTS, 'i', 4), Stubs(u).add(0x05BD30, ['s0$']), [ed(r.randrange(NED))])[3], out=[logout(1)], n=30),
    dict(orig=0x07BEC0, new='GetModelPtr', args=lambda r, u: (edicts(r, u), wr(u, ed(3) + 0x134, 'i', 2), wr(u, G_MODELS + 8, 'I', 0x4321), Stubs(u).add(0x048D60, ['s0'], eax=7), [r.choice([0, ed(3)])])[4], ret='eax', out=[logout(1)], n=10),
]
