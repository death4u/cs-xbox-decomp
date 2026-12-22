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

_only = os.environ.get('ONLY')
if _only: CASES = [c for c in CASES if any(k in c.get('name', c['new']) for k in _only.split(','))]
