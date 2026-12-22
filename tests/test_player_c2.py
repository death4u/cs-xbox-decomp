from c2lib import *
def _icon(e):
    p = e.player(); e.wi(0x552A1C, 77); e.set(p, 'CBasePlayer', m_iMenu=e.r.randrange(0, 14)); return [p]
def _vec(e):
    p = e.ent(origin=[e.r.uniform(-4000, 4000) for _ in range(3)], view_ofs=[e.r.uniform(-50, 50) for _ in range(3)]); return [p, e.alloc(12)]
def _delay(e):
    p = e.ent('CBaseToggle'); e.set(p, 'CBaseToggle', m_flWait=e.r.uniform(-1, 9)); return [p]
def _sneak(e):
    p = e.player(); e.set(p, 'CBasePlayer', m_tSneaking=e.rf(e.globals) + e.r.choice([-1.0, 0.0, 1.0])); return [p]
CASES = [
    case('BuyZoneIcon_Set', _icon), case('BuyZoneIcon_Clear', _icon), case('CBaseEntity_EyePosition', _vec),
    case('CBaseToggle_GetDelay', _delay), case('CBasePlayer_IsSneaking', _sneak),
]
