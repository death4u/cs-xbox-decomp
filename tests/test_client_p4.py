"""p4: ClientUserInfoChanged (src/dlls/client_engine_c2.c).  Names of 32 characters or more leave szName unterminated
(MSVC _snprintf), on both sides: the stack garbage after it differs, so the cases stay below 32"""
from c23lib import *
NAMES = ['Player', 'Player2', 'a%b%%c', '', 'x' * 31, 'Gordon']
def _uic(e):
    p = e.player(); ed = e.edict(p)
    e.wi(ed + 0x7C, p if B(e, .9) else 0)
    e.set(e.pev(p), 'entvars_t', netname=e.string(e.r.choice(NAMES)) if B(e, .9) else 0, deadflag=e.r.choice([0, 0, 1, 2]))
    nm = e.r.choice(NAMES)
    e.engine('InfoKeyValue', e.cstr(nm)); e.engine('IndexOfEdict', 3); e.engine('SetClientKeyValue')
    g = rules(e, rnd=False); e.virtual(g, RULES, 'ClientUserInfoChanged')
    e.stub('GetClassPtr_CBasePlayer', p); e.wi(0x7D6D4C, B(e, .2)); e.wi(0x5529EC, 77)
    return [ed, e.cstr('\\name\\' + nm)]
CASES = [case('ClientUserInfoChanged', _uic, n=300)]
def _decal(e):
    o = e.ent('CBreakable'); e.set(o, 'CBreakable', m_Material=e.r.choice([0, 0, 7, 1, 2, 3, 8])); e.set(e.pev(o), 'entvars_t', rendermode=e.r.choice([0, 0, 4, 1, 5]))
    e.engine('RandomLong', lambda a: (a[0] + a[1]) // 2 + e.rs.randrange(2)); return [o, e.r.choice([2, 64])]
def _kv(e):
    o = e.ent('CArmoury'); k = e.alloc(16); e.wu(k, e.cstr('armoury_entity'), e.cstr(e.r.choice(['item', 'count', 'items', 'origin', 'it', ''])), e.cstr(e.r.choice(['5', '12', 'x', '-3'])), 7); return [o, k]
CASES += [case('CBreakable_DamageDecal', _decal, n=80), case('CArmoury_KeyValue', _kv, n=80)]
def _bve(e):
    m = e.ent('CBaseMonster', origin=vec(e)); rel = {}
    e.virtual(m, 'CBaseMonster', 'IRelationship', lambda a: rel.get(a[0], 0))
    prev = m
    for i in range(e.r.choice([0, 1, 3, 6])):
        o = e.ent('CBaseEntity', origin=vec(e) if B(e, .8) else e.get(e.pev(m), 'entvars_t', 'origin'))
        e.virtual(o, 'CBaseEntity', 'IsAlive', B(e, .8) * 1); rel[o] = e.r.choice([-2, 0, 1, 1, 2, 3])
        e.set(prev, 'CBaseEntity', m_pLink=o); prev = o
    e.set(prev, 'CBaseEntity', m_pLink=0)
    return [m]
CASES += [case('CBaseMonster_BestVisibleEnemy', _bve, n=200)]
