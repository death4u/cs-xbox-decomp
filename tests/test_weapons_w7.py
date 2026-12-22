"""weapon tests (agent w7; continues tests/test_weapons_w3.py, whose helpers it uses).  ONLY=name,name runs a subset."""
import os
from w3lib import *
from test_weapons_w3 import (eng, w_fields, OBJ, spawn, precache, iteminfo, deploy, std, II, fire_setup, fire, fire_caller,
                             fact, maxspeed, reload_zoom, grenade_setup, grenade, grenade_arg, weapon_basics, rifle, rifle2,
                             deploy_rnd, msg_setup)
CASES = []
def fire4(r, u):
    fire_setup(r, u)
    return [W, f2i(r.uniform(0, 0.5)), f2i(r.choice([0.1, 0.0825, 0.25])), r.choice([0, 1, 1, 2])]

CASES += weapon_basics('CFamas', 0x1C73C0, 0x1C75A0, 0x1C7600, 0x1C7660, 0x1C7D20, 0x1C7440) + [
    std(0x1C76B0, 'CFamas_SecondaryAttack', msg_setup, ret=None),
    std(0x1C7770, 'CFamas_PrimaryAttack', fire_caller, ret=None),
    dict(std(0x1C7850, 'CFamas_FamasFire', fire4, ret=None), orig_regs={}),
    std(0x1C7CB0, 'CFamas_Reload', reload_zoom, ret=None),
]

CASES += weapon_basics('CM4A1', 0x1C7D80, 0x1C7F80, 0x1C7FE0, 0x1C8060, 0x1C8900, 0x1C7E00) + rifle('CM4A1', 0x1C8160, 0x1C8270, 0x1C8820) + [
    std(0x1C80D0, 'CM4A1_SecondaryAttack', grenade, ret=None), std(0x1C8890, 'CM4A1_WeaponIdle', grenade, ret=None)]

CASES += weapon_basics('CDEAGLE', 0x1C8960, 0x1C8AE0, 0x1C8B80, 0x1C8B40, 0x1C9060, 0x1C89D0) + rifle2('CDEAGLE', 0x1C8BC0, 0x1C8C70, 0x1C8FE0, 0x1C9030)

_only = os.environ.get('ONLY')
if _only: CASES = [c for c in CASES if any(k.lower() in c.get('name', c['new']).lower() for k in _only.split(','))]
