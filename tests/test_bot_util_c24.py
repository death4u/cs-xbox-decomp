from botlib_c24 import *
from test_hostage_localnav_c24 import tracer
def crowd(e):
    b, r = players(e)
    for p in r:
        e.set(e.pev(p), 'entvars_t', flags=e.r.choice([8, 0x2008])); e.virtual(p, 'CBaseEntity', 'EyePosition', lambda a: a[1], fn=lambda e, a: e.u.mem_write(a[1], struct.pack('<3f', *[e.rs.uniform(-99, 99) for _ in range(3)])))
        if flip(e, 0.05) and p != b: e.wu(e.edict(p) + 0x7C, e.alloc(0x3000))     # an object without a pev
        if flip(e, 0.1): e.set(p, 'CBasePlayer', m_iTeam=e.r.choice([0, 3]))
    e.f(0x37772C, e.r.choice([0.0, 1.0]))
    if flip(e, 0.05): e.wi(e.globals + 0x90, 0)
    return r
def _none(e): crowd(e); return []
def _flag(e): crowd(e); return [flip(e) * 1]
def _team(e):
    r = crowd(e); t = e.r.choice([1, 2])
    if flip(e, 0.4):
        for p in r: e.set(e.pev(p), 'entvars_t', flags=0x2008) if e.ru(p + 4) else 0
    return [t]
def _pos(e): crowd(e); a = e.alloc(12); e.f(a, *vec(e)); return [a, e.alloc(4) if flip(e) else 0]
def _vis(e): crowd(e); tracer(e, (), 0, 0.2, 'TraceLine'); a = e.alloc(12); e.f(a, *vec(e)); return [a, e.r.choice([1, 2])]
def _ang(e): return [e.r.choice([0.0, 360.0, 720.0, -360.0, uni(e, -900, 900), uni(e, 0, 360)])]
def _sin(e):
    for i in range(256): e.f(0x542600 + 4 * i, uni(e, -1, 1))
    return [uni(e, -500, 500)]
def _beam(e):
    e.wi(0x5C9228, flip(e) * 1); e.h(0x5C9224, e.r.choice([0, 33])); e.wi(0x7D6D4C, flip(e) * 1); e.engine('PrecacheModel', e.r.choice([0, 12]))
    return vec(e) + vec(e) + [7, 255, 128, 3]
def _ext(e):
    lo = [uni(e, -9, 0) for _ in range(3)]; hi = [uni(e, 0, 9) for _ in range(3)]; a = e.alloc(24); p = e.alloc(12); e.f(a, *lo, *hi)
    v = [e.r.choice([l, h, (l + h) / 2, (l + h) / 2, (l + h) / 2, l - 1, h + 1]) for l, h in zip(lo, hi)]; e.f(p, *v); return [a, p]
def _diff(e): e.f(0x37BF60, e.r.choice([0.0, 0.9, 1.0, 1.9, 2.0, 2.9, 3.0])); return []
def _loc(e):
    crowd(e)
    if flip(e, 0.1): e.wu(G_GLOBALS, 0)
    return []
CASES = [case('NormalizeAnglePositive', _ang), case('UTIL_ClientsInGame', _none), case('UTIL_HumansInGame', _flag), case('UTIL_BotsInGame', _none), case('UTIL_KickBotFromTeam', _team), case('UTIL_IsTeamAllBots', _team),
    case('UTIL_GetClosestPlayer', _pos), case('UTIL_IsVisibleToTeam', _vis), case('UTIL_GetLocalPlayer', _loc), case('UTIL_DrawBeamPoints', _beam, n=60), case('InitBotTrig', lambda e: [], n=1, atol=1e-6, note='cos crosses zero: argument rounded to double'),
    case('BotSIN', _sin), case('Extent_Contains', _ext), case('GetDifficultyLevel', _diff, n=40)]
