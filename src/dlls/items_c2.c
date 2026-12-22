/* items_c2.c - pick-up items (decompiled from default.xbe; ReGameDLL items.cpp) */
#include "basedll_c22.h"

GLOBAL(float, gSkillData_batteryCapacity);        /* 542B1C */
#define MAX_NORMAL_BATTERY 100.0f
enum { ITEM_ANTIDOTE = 42, ITEM_SECURITY, ITEM_BATTERY, ITEM_SUIT };
enum { GR_ITEM_RESPAWN_YES = 5, GR_ITEM_RESPAWN_NO };
enum { SLOT_ANTIDOTE = 2, SLOT_SECURITY };        /* CBasePlayer::m_rgItems */
enum { ARMOR_NONE, ARMOR_KEVLAR, ARMOR_VESTHELM };
enum { TEAM_UNASSIGNED, TEAM_TERRORIST, TEAM_CT };
#define EF_MUZZLEFLASH 2
#define HIDEHUD_HEALTH 0x08
#define HIDEHUD_MONEY 0x20

void CItem_ItemTouch(CItem *self, CBaseEntity *other);
void CItem_Materialize(CItem *self);

/* 12AAD0: CWorldItem_KeyValue */
void CWorldItem_KeyValue(CWorldItem *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "type")) {
        self->m_iType = atoi(pkvd->szValue);
        pkvd->fHandled = TRUE;
    } else
        pkvd->fHandled = FALSE;
}

/* 12AB20: CWorldItem_Spawn (a placeholder: replaced by the real item) */
void CWorldItem_Spawn(CWorldItem *self)
{
    const char *name = NULL;
    switch (self->m_iType) {
    case ITEM_ANTIDOTE: name = "item_antidote"; break;
    case ITEM_SECURITY: name = "item_security"; break;
    case ITEM_BATTERY: name = "item_battery"; break;
    case ITEM_SUIT: name = "item_suit"; break;
    }
    CBaseEntity *entity = name ? CBaseEntity_Create(name, self->pev->origin, self->pev->angles, NULL) : NULL;
    if (entity) {
        entity->pev->target = self->pev->target;
        entity->pev->targetname = self->pev->targetname;
        entity->pev->spawnflags = self->pev->spawnflags;
    }
    g_engfuncs.pfnRemoveEntity(ENT(self->pev));
}

/* 12ABF0: CItem_Spawn */
void CItem_Spawn(CItem *self)
{
    static const vec3_t mins = { -16, -16, 0 }, maxs = { 16, 16, 16 };
    self->pev->movetype = MOVETYPE_TOSS;
    self->pev->solid = SOLID_TRIGGER;
    SET_ORIGIN(ENT(self->pev), self->pev->origin);
    g_engfuncs.pfnSetSize(ENT(self->pev), mins, maxs);
    self->m_pfnTouch = CItem_ItemTouch;
    if (!g_engfuncs.pfnDropToFloor(ENT(self->pev))) UTIL_RemoveNow(self);
}

/* 12ACC0: CItem_ItemTouch */
void CItem_ItemTouch(CItem *self, CBaseEntity *other)
{
    if (!V_CBaseEntity_IsPlayer(other) || other->pev->deadflag != 0) return;
    if (!V_CHalfLifeMultiplay_CanHaveItem(g_pGameRules, other, self)) return;

    if (V_CItem_MyTouch(self, other)) {
        CBaseEntity_SUB_UseTargets(self, other, USE_TOGGLE, 0);
        self->m_pfnTouch = NULL;
        V_CHalfLifeMultiplay_PlayerGotItem(g_pGameRules, other, self);
        if (V_CHalfLifeMultiplay_ItemShouldRespawn(g_pGameRules, self) == GR_ITEM_RESPAWN_YES) V_CBaseEntity_Respawn(self);
        else UTIL_Remove(self);
    } else if (gEvilImpulse101)
        UTIL_Remove(self);
}

/* 12AD70: CItem_Respawn */
CBaseEntity *CItem_Respawn(CItem *self)
{
    vec3_t spot;
    self->m_pfnTouch = NULL;
    self->pev->effects |= EF_NODRAW;
    SET_ORIGIN(ENT(self->pev), V_CHalfLifeMultiplay_VecItemRespawnSpot(g_pGameRules, spot, self));
    self->m_pfnThink = CItem_Materialize;
    self->pev->nextthink = V_CHalfLifeMultiplay_FlItemRespawnTime(g_pGameRules, self);
    return (CBaseEntity *)self;
}

/* 12ADF0: CItem_Materialize */
void CItem_Materialize(CItem *self)
{
    if (self->pev->effects & EF_NODRAW) {
        if (V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules))
            EMIT_SOUND_DYN("items/suitchargeok1.wav", ENT(self->pev), CHAN_WEAPON, VOL_NORM, ATTN_NORM, 0, 150);
        self->pev->effects &= ~EF_NODRAW;
        self->pev->effects |= EF_MUZZLEFLASH;
    }
    self->m_pfnTouch = CItem_ItemTouch;
}

/* tell the player's HUD about a picked up item */
static inline void SendItemPickup(CBasePlayer *player, CItem *item)
{
    MESSAGE_BEGIN(MSG_ONE, gmsgItemPickup, NULL, ENT(player->pev));
    WRITE_STRING(STRING(item->pev->classname));
    MESSAGE_END();
}

static inline void SendArmorType(CBasePlayer *player, int helmet)
{
    MESSAGE_BEGIN(MSG_ONE, gmsgArmorType, NULL, ENT(player->pev));
    WRITE_BYTE(helmet);
    MESSAGE_END();
}

/* 12AE60: CItemSuit_Spawn (also CItemKevlar_Spawn) */
void CItemSuit_Spawn(CItem *self)
{
    V_CBaseEntity_Precache(self);
    SET_MODEL(ENT(self->pev), "models/w_kevlar.mdl");
    CItem_Spawn(self);
}

/* 12AEA0: CItemSuit_Precache */
void CItemSuit_Precache(CItem *self)
{
    PRECACHE_MODEL("models/w_kevlar.mdl");
    PRECACHE_SOUND("items/tr_kevlar.wav");
}

/* 12AED0: CItemSuit_MyTouch */
int CItemSuit_MyTouch(CItem *self, CBasePlayer *player)
{
    if (player->pev->weapons & WEAPON_SUIT_BIT) return FALSE;
    EMIT_SOUND(ENT(player->pev), CHAN_VOICE, "items/tr_kevlar.wav", VOL_NORM, ATTN_NORM);
    player->pev->weapons |= WEAPON_SUIT_BIT;
    player->m_iHideHUD &= ~(HIDEHUD_HEALTH | HIDEHUD_MONEY);
    return TRUE;
}

/* 12AF60: CItemBattery_Spawn */
void CItemBattery_Spawn(CItem *self)
{
    V_CBaseEntity_Precache(self);
    SET_MODEL(ENT(self->pev), "models/w_battery.mdl");
    CItem_Spawn(self);
}

/* 12AFA0: CItemBattery_Precache */
void CItemBattery_Precache(CItem *self)
{
    PRECACHE_MODEL("models/w_battery.mdl");
    PRECACHE_SOUND("items/gunpickup2.wav");
}

/* 12AFD0: CItemBattery_MyTouch */
int CItemBattery_MyTouch(CItem *self, CBasePlayer *player)
{
    if (!(player->pev->armorvalue < MAX_NORMAL_BATTERY) || !(player->pev->weapons & WEAPON_SUIT_BIT)) return FALSE;

    player->pev->armorvalue += gSkillData_batteryCapacity;
    player->pev->armorvalue = player->pev->armorvalue < MAX_NORMAL_BATTERY ? player->pev->armorvalue : MAX_NORMAL_BATTERY;
    EMIT_SOUND(ENT(player->pev), CHAN_ITEM, "items/gunpickup2.wav", VOL_NORM, ATTN_NORM);
    SendItemPickup(player, self);

    /* the suit's sentence with the new power level; the Xbox build only formats it */
    char szcharge[64];
    int pct = (int)((xreal)player->pev->armorvalue * 100.0 * 0.01 + 0.5) / 5;
    if (pct > 0) pct--;
    sprintf(szcharge, "!HEV_%1dP", pct);
    return TRUE;
}

/* 12B140: CItemAntidote_Spawn */
void CItemAntidote_Spawn(CItem *self)
{
    V_CBaseEntity_Precache(self);
    SET_MODEL(ENT(self->pev), "models/w_antidote.mdl");
    CItem_Spawn(self);
}

/* 12B180: CItemAntidote_Precache */
void CItemAntidote_Precache(CItem *self)
{
    PRECACHE_MODEL("models/w_antidote.mdl");
}

/* 12B1A0: CItemAntidote_MyTouch */
int CItemAntidote_MyTouch(CItem *self, CBasePlayer *player)
{
    player->m_rgItems[SLOT_ANTIDOTE]++;
    return TRUE;
}

/* 12B1D0: CItemSecurity_Spawn */
void CItemSecurity_Spawn(CItem *self)
{
    V_CBaseEntity_Precache(self);
    SET_MODEL(ENT(self->pev), "models/w_security.mdl");
    CItem_Spawn(self);
}

/* 12B210: CItemSecurity_Precache */
void CItemSecurity_Precache(CItem *self)
{
    PRECACHE_MODEL("models/w_security.mdl");
}

/* 12B230: CItemSecurity_MyTouch */
int CItemSecurity_MyTouch(CItem *self, CBasePlayer *player)
{
    player->m_rgItems[SLOT_SECURITY]++;
    return TRUE;
}

/* 12B260: CItemLongJump_Spawn */
void CItemLongJump_Spawn(CItem *self)
{
    V_CBaseEntity_Precache(self);
    SET_MODEL(ENT(self->pev), "models/w_longjump.mdl");
    CItem_Spawn(self);
}

/* 12B2A0: CItemLongJump_Precache */
void CItemLongJump_Precache(CItem *self)
{
    PRECACHE_MODEL("models/w_longjump.mdl");
}

/* 12B2C0: CItemLongJump_MyTouch */
int CItemLongJump_MyTouch(CItem *self, CBasePlayer *player)
{
    if (player->m_fLongJump || !(player->pev->weapons & WEAPON_SUIT_BIT)) return FALSE;
    player->m_fLongJump = TRUE;
    g_engfuncs.pfnSetPhysicsKeyValue(ENT(player->pev), "slj", "1");
    SendItemPickup(player, self);
    EMIT_SOUND_SUIT(ENT(player->pev), "!HEV_A1");
    return TRUE;
}

/* 12B370: CItemKevlar_Precache */
void CItemKevlar_Precache(CItem *self)
{
    PRECACHE_MODEL("models/w_kevlar.mdl");
}

/* 12B390: CItemKevlar_MyTouch */
int CItemKevlar_MyTouch(CItem *self, CBasePlayer *player)
{
    if (player->m_iKevlar == ARMOR_NONE) player->m_iKevlar = ARMOR_KEVLAR;
    player->pev->armorvalue = 100;
    EMIT_SOUND(ENT(player->pev), CHAN_ITEM, "items/ammopickup2.wav", VOL_NORM, ATTN_NORM);
    SendItemPickup(player, self);
    SendArmorType(player, 0);
    return TRUE;
}

/* 12B470: CItemAssaultSuit_Spawn */
void CItemAssaultSuit_Spawn(CItem *self)
{
    V_CBaseEntity_Precache(self);
    SET_MODEL(ENT(self->pev), "models/w_assault.mdl");
    CItem_Spawn(self);
}

/* 12B4B0: CItemAssaultSuit_Precache */
void CItemAssaultSuit_Precache(CItem *self)
{
    PRECACHE_MODEL("models/w_assault.mdl");
}

/* 12B4D0: CItemAssaultSuit_MyTouch */
int CItemAssaultSuit_MyTouch(CItem *self, CBasePlayer *player)
{
    player->m_iKevlar = ARMOR_VESTHELM;
    player->pev->armorvalue = 100;
    EMIT_SOUND(ENT(player->pev), CHAN_ITEM, "items/ammopickup2.wav", VOL_NORM, ATTN_NORM);
    SendItemPickup(player, self);
    SendArmorType(player, 1);
    return TRUE;
}

/* 12B5A0: CItemThighPack_Spawn */
void CItemThighPack_Spawn(CItem *self)
{
    V_CBaseEntity_Precache(self);
    SET_MODEL(ENT(self->pev), "models/w_thighpack.mdl");
    CItem_Spawn(self);
}

/* 12B5E0: CItemThighPack_Precache */
void CItemThighPack_Precache(CItem *self)
{
    PRECACHE_MODEL("models/w_thighpack.mdl");
}

/* 12B600: CItemThighPack_MyTouch */
int CItemThighPack_MyTouch(CItem *self, CBasePlayer *player)
{
    if (player->m_iTeam != TEAM_CT || player->m_bHasDefuser) return FALSE;
    player->m_bHasDefuser = TRUE;
    player->pev->body = 1;
    if (!g_bClientDllCall) {
        MESSAGE_BEGIN(MSG_ONE, gmsgTextMsg, NULL, ENT(player->pev));
        WRITE_BYTE(4);          /* HUD_PRINTCENTER */
        WRITE_STRING("#Got_defuser");
        MESSAGE_END();
    }
    MESSAGE_BEGIN(MSG_ONE, gmsgStatusIcon, NULL, ENT(player->pev));
    WRITE_BYTE(1);
    WRITE_STRING("defuser");
    WRITE_BYTE(0);
    WRITE_BYTE(160);
    WRITE_BYTE(0);
    MESSAGE_END();
    EMIT_SOUND(ENT(player->pev), CHAN_VOICE, "items/kevlar.wav", VOL_NORM, ATTN_NORM);
    return TRUE;
}

/* entity factories and GetClassPtr<T> */
GLOBAL(void *, CWorldItem_vtbl[]);
GLOBAL(void *, CItemSuit_vtbl[]);
GLOBAL(void *, CItemBattery_vtbl[]);
GLOBAL(void *, CItemAntidote_vtbl[]);
GLOBAL(void *, CItemSecurity_vtbl[]);
GLOBAL(void *, CItemLongJump_vtbl[]);
GLOBAL(void *, CItemKevlar_vtbl[]);
GLOBAL(void *, CItemAssaultSuit_vtbl[]);
GLOBAL(void *, CItemThighPack_vtbl[]);

/* 12B710: GetClassPtr_CWorldItem */
void *GetClassPtr_CWorldItem(entvars_t *pev) { return GetClassPtr(pev, 0x98, CWorldItem_vtbl); }

/* 12AAC0: world_items */
void world_items(entvars_t *pev) { GetClassPtr_CWorldItem(pev); }

/* 12B760: GetClassPtr_CItemSuit */
void *GetClassPtr_CItemSuit(entvars_t *pev) { return GetClassPtr(pev, 0x94, CItemSuit_vtbl); }

/* 12AF50: item_suit */
void item_suit(entvars_t *pev) { GetClassPtr_CItemSuit(pev); }

/* 12B7B0: GetClassPtr_CItemBattery */
void *GetClassPtr_CItemBattery(entvars_t *pev) { return GetClassPtr(pev, 0x94, CItemBattery_vtbl); }

/* 12B130: item_battery */
void item_battery(entvars_t *pev) { GetClassPtr_CItemBattery(pev); }

/* 12B800: GetClassPtr_CItemAntidote */
void *GetClassPtr_CItemAntidote(entvars_t *pev) { return GetClassPtr(pev, 0x94, CItemAntidote_vtbl); }

/* 12B1C0: item_antidote */
void item_antidote(entvars_t *pev) { GetClassPtr_CItemAntidote(pev); }

/* 12B850: GetClassPtr_CItemSecurity */
void *GetClassPtr_CItemSecurity(entvars_t *pev) { return GetClassPtr(pev, 0x94, CItemSecurity_vtbl); }

/* 12B250: item_security */
void item_security(entvars_t *pev) { GetClassPtr_CItemSecurity(pev); }

/* 12B8A0: GetClassPtr_CItemLongJump */
void *GetClassPtr_CItemLongJump(entvars_t *pev) { return GetClassPtr(pev, 0x94, CItemLongJump_vtbl); }

/* 12B360: item_longjump */
void item_longjump(entvars_t *pev) { GetClassPtr_CItemLongJump(pev); }

/* 12B8F0: GetClassPtr_CItemKevlar */
void *GetClassPtr_CItemKevlar(entvars_t *pev) { return GetClassPtr(pev, 0x94, CItemKevlar_vtbl); }

/* 12B460: item_kevlar */
void item_kevlar(entvars_t *pev) { GetClassPtr_CItemKevlar(pev); }

/* 12B940: GetClassPtr_CItemAssaultSuit */
void *GetClassPtr_CItemAssaultSuit(entvars_t *pev) { return GetClassPtr(pev, 0x94, CItemAssaultSuit_vtbl); }

/* 12B590: item_assaultsuit */
void item_assaultsuit(entvars_t *pev) { GetClassPtr_CItemAssaultSuit(pev); }

/* 12B990: GetClassPtr_CItemThighPack */
void *GetClassPtr_CItemThighPack(entvars_t *pev) { return GetClassPtr(pev, 0x94, CItemThighPack_vtbl); }

/* 12B700: item_thighpack */
void item_thighpack(entvars_t *pev) { GetClassPtr_CItemThighPack(pev); }
