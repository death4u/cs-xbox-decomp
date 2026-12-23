"""weapon tests of 0x1BBE50-0x1BD090 (M249, Five-seven, SG550), with the helpers of tests/test_weapons_w3.py; run with tools/difftest.py"""
from w3lib import *
from test_weapons_w3 import spawn, precache, iteminfo, deploy, std, fire_setup, fire, fire_caller, fact, reload_zoom, grenade_setup, weapon_basics, rifle, OBJ, II
from test_weapons_w7 import semi
def zoom(r, u):
    grenade_setup(r, u); wr(u, PL + 0x5E0, 'i', r.choice([90, 90, 40, 15, 55])); return [W]
CASES = weapon_basics('CM249', 0x1BBE50, 0x1BC000, 0x1BC060, 0x1BC0B0, 0x1BC5F0, 0x1BBEC0) + rifle('CM249', 0x1BC0F0, 0x1BC190, 0x1BC590)
CASES += weapon_basics('CFiveSeven', 0x1BC650, 0x1BC7D0, 0x1BC830, 0x1BC870, 0x1BCD20, 0x1BC6C0) + rifle('CFiveSeven', 0x1BC8B0, 0x1BC960, 0x1BCCD0)
CASES += [semi(c) for c in CASES if c['new'] == 'CFiveSeven_FiveSevenFire']
CASES += [std(0x1BCD80, 'CSG550_Spawn', spawn('CSG550'), ret=None), std(0x1BCDE0, 'CSG550_Precache', precache, ret=None), std(0x1BCEF0, 'CSG550_GetItemInfo', iteminfo, out=OBJ + [II]),
          std(0x1BCF50, 'CSG550_Deploy', deploy), std(0x1BCF90, 'CSG550_DeployViewModel', deploy), std(0x1BCFC0, 'CSG550_SecondaryAttack', zoom, ret=None, n=200)]
