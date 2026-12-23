"""sounds by name (src/engine/xbox_sound_cues_c2.c)"""
from eng24lib import *
from test_xbox_util_c24 import clock
S = 0x553ED8
def sound(e):
    clock(e); vector(e, S + 0x34, 4, e.r.randrange(4), lambda e, p, k: e.wu(p, bank(e, k))); e.f(S + 0x2F8, *vec(e, 500)); e.wu(S + 0x48, e.r.choice([0, 0x99])); e.wi(S + 0x50, 5, 6); e.b(S + 0x58, B(e)); e.f(S + 0x28, 9)
    def lock(u):   # CAutoLock of XACT around the search: part of the library call
        sp = u.reg_read(UC_X86_REG_ESP); e.u.mem_write(u.reg_read(UC_X86_REG_ESI), bytes(4)); u.reg_write(UC_X86_REG_EIP, e.ru(sp)); u.reg_write(UC_X86_REG_ESP, sp + 4)
    e.mc.hook(0x2F915E, lock); e.stub('XACTSoundBank_GetSoundCueIndexFromFriendlyName', lambda a: e.rs.choice([0, -1, -1, 1]), fn=lambda e, a: e.u.mem_write(a[2], struct.pack('<I', e.rs.randrange(99))))
    for n in ('SoundSystem_StartRinging', 'SoundSystem_PlayCue', 'SoundSystem_PlayCue3D', 'SoundSystem_StopCue'): e.stub(n)
def bank(e, k): p = e.alloc(0x14); e.wu(p + 0x10, 0x700 + k); return p
def name(e): return 0 if B(e, .05) else e.cstr(e.r.choice(['weapons/debris1.wav', 'weapons/flashbang-1.wav', 'weapons/debri', 'weapons/ak47-1.wav', 'a.b/c.wav', 'x', '', 'player\\x/y', 'weapons/flash']))
def _listener(e):
    r = []
    for _ in range(3): a = e.alloc(12); e.f(a, *vec(e)); r.append(a)
    return r
def _2d(e): sound(e); return [name(e), e.r.choice([0, 1, 256])]
def _3d(e):
    sound(e); a = e.alloc(12); o = e.rv(S + 0x2F8); e.f(a, *e.r.choice([[x + e.r.uniform(-900, 900) for x in o], [x + e.r.uniform(-2000, 2000) for x in o], o, [o[0] + 2000, o[1], o[2]]])); return [name(e), a, e.r.random()]
def _stop(e): sound(e); return [name(e)]
CASES = [case('S_SetListener', _listener), case('S_Play2D', _2d), case('S_Play3D', _3d, n=400), case('S_StopByName', _stop)]
