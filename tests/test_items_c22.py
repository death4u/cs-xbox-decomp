from c22lib import *
sizes(F12ACC0=163, F12ADF0=111, F12AAC0=9, F12AF50=9, F12B130=9, F12B1C0=9, F12B250=9, F12B360=9, F12B460=9, F12B590=9, F12B700=9)
def item(e, cls='CItem', **kw): return e.ent(cls, classname='item_suit', origin=vec(e), angles=vec(e, 90), targetname=e.string('it'), target=e.string('tgt'), spawnflags=e.r.randrange(4), **kw)
def _wkv(e): return [e.ent('CWorldItem'), keyvalue(e, ['type'])]
def _wspawn(e):
    o = item(e, 'CWorldItem'); n = item(e); e.set(o, 'CWorldItem', m_iType=e.r.randrange(40, 48)); e.stub('CBaseEntity_Create', e.r.choice([0, n, n])); return [o]
def _ispawn(e): client(e); e.engine('DropToFloor', e.r.randrange(2)); return [item(e, flags=e.r.randrange(2))]
def rules(e, o):
    g = e.gamerules(); v = lambda n, r, **k: e.virtual(g, 'CHalfLifeMultiplay', n, r, **k)
    v('CanHaveItem', chance(e, 0.8)); v('ItemShouldRespawn', e.r.choice([5, 5, 6, 4])); v('IsMultiplayer', chance(e)); v('FlItemRespawnTime', e.r.uniform(0, 50))
    p = vec(e); v('VecItemRespawnSpot', lambda a: a[1], fn=lambda e, a: e.u.mem_write(a[1], struct.pack('<3f', *p)))
def _touch(e):
    o = item(e); p = e.player(deadflag=e.r.choice([0, 0, 0, 1])); rules(e, o); e.wi(0x527A90, chance(e))
    e.virtual(p, 'CBaseEntity', 'IsPlayer', chance(e, 0.9)); e.virtual(o, 'CItem', 'MyTouch', chance(e, 0.7)); return [o, p]
def _respawn(e): client(e); o = item(e, effects=e.r.randrange(4)); rules(e, o); return [o]
def _mat(e): o = item(e, effects=e.r.choice([0, 0x80, 0x81])); rules(e, o); return [o]
def _spawn(e): client(e); return [item(e)]
def _my(e):
    client(e); o = item(e); p = e.player(weapons=e.r.choice([0, 0x80000000, 0x80000003]), armorvalue=e.r.choice([0.0, 20.0, 57.3, 99.0, 100.0, 120.0]), body=0); e.f(0x542B1C, e.r.choice([15.0, 1.0]))
    e.set(p, 'CBasePlayer', m_iHideHUD=e.r.choice([0, 0x28, 0xFF]), m_rgItems=[1, 2, 3, 4], m_fLongJump=chance(e), m_iKevlar=e.r.randrange(3), m_iTeam=e.r.choice([1, 2, 2]), m_bHasDefuser=chance(e))
    e.cvar(suitvolume=0.5); return [o, p]
CASES = [
    case('CWorldItem_KeyValue', _wkv, n=60), case('CWorldItem_Spawn', _wspawn), case('CItem_Spawn', _ispawn, n=60), case('CItem_ItemTouch', _touch), case('CItem_Respawn', _respawn, n=60),
    case('CItem_Materialize', _mat, n=60)]
CASES += [case(n, _spawn, n=30) for n in ['CItemSuit_Spawn', 'CItemBattery_Spawn', 'CItemAntidote_Spawn', 'CItemSecurity_Spawn', 'CItemLongJump_Spawn', 'CItemAssaultSuit_Spawn', 'CItemThighPack_Spawn', 'CItemSuit_Precache', 'CItemBattery_Precache', 'CItemAntidote_Precache', 'CItemSecurity_Precache', 'CItemLongJump_Precache', 'CItemKevlar_Precache', 'CItemAssaultSuit_Precache', 'CItemThighPack_Precache']]
CASES += [case(n, _my) for n in ['CItemSuit_MyTouch', 'CItemBattery_MyTouch', 'CItemAntidote_MyTouch', 'CItemSecurity_MyTouch', 'CItemLongJump_MyTouch', 'CItemKevlar_MyTouch', 'CItemAssaultSuit_MyTouch', 'CItemThighPack_MyTouch']]
CASES += class_cases('GetClassPtr_CWorldItem', 'world_items', 'GetClassPtr_CItemSuit', 'item_suit', 'GetClassPtr_CItemBattery', 'item_battery', 'GetClassPtr_CItemAntidote', 'item_antidote', 'GetClassPtr_CItemSecurity', 'item_security', 'GetClassPtr_CItemLongJump', 'item_longjump', 'GetClassPtr_CItemKevlar', 'item_kevlar', 'GetClassPtr_CItemAssaultSuit', 'item_assaultsuit', 'GetClassPtr_CItemThighPack', 'item_thighpack')
