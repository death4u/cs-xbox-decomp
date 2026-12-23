/* weaponbox_c2.c - dropped weapons and ammunition, armoury (decompiled from default.xbe; ReGameDLL weapons.cpp) */
#include "weapons_c2.h"

/* --- CBasePlayerAmmo --- */

/* 138F30: CBasePlayerAmmo_Spawn */
void CBasePlayerAmmo_Spawn(CBaseEntity *self)
{
    static const vec3_t mins = { -16, -16, 0 }, maxs = { 16, 16, 16 };
    self->pev->movetype = MOVETYPE_TOSS;
    self->pev->solid = SOLID_TRIGGER;
    g_engfuncs.pfnSetSize(ENT(self->pev), mins, maxs);
    SET_ORIGIN(ENT(self->pev), self->pev->origin);
    self->m_pfnTouch = CBasePlayerAmmo_DefaultTouch;
    if (V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules)) {
        self->m_pfnThink = CBaseEntity_SUB_Remove;
        self->pev->nextthink = gpGlobals->time + 2;
    }
}

/* 139000: CBasePlayerAmmo_Respawn */
CBaseEntity *CBasePlayerAmmo_Respawn(CBaseEntity *self)
{
    vec3_t spot;
    self->pev->effects |= EF_NODRAW;
    self->m_pfnTouch = NULL;
    SET_ORIGIN(ENT(self->pev), V_CHalfLifeMultiplay_VecAmmoRespawnSpot(g_pGameRules, spot, self));
    self->m_pfnThink = CBasePlayerAmmo_Materialize;
    self->pev->nextthink = V_CHalfLifeMultiplay_FlAmmoRespawnTime(g_pGameRules, self);
    return self;
}

/* 139080: CBasePlayerAmmo_Materialize */
void CBasePlayerAmmo_Materialize(CBaseEntity *self)
{
    if (self->pev->effects & EF_NODRAW) {
        if (V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules))
            EMIT_SOUND_DYN("items/suitchargeok1.wav", ENT(self->pev), CHAN_WEAPON, 1, ATTN_NORM, 0, 150);
        self->pev->effects &= ~EF_NODRAW;
        self->pev->effects |= 2;                /* EF_MUZZLEFLASH */
    }
    self->m_pfnTouch = CBasePlayerAmmo_DefaultTouch;
}

/* 1390F0: CBasePlayerAmmo_DefaultTouch */
void CBasePlayerAmmo_DefaultTouch(CBaseEntity *self, CBaseEntity *other)
{
    if (!V_CBaseEntity_IsPlayer(other)) return;
    if (V_CBasePlayerAmmo_AddAmmo(self, other)) {
        if (V_CHalfLifeMultiplay_AmmoShouldRespawn(g_pGameRules, self) == GR_AMMO_RESPAWN_YES) {
            V_CBaseEntity_Respawn(self);
            return;
        }
    } else if (!gEvilImpulse101)
        return;
    self->m_pfnTouch = NULL;
    self->m_pfnThink = CBaseEntity_SUB_Remove;
    self->pev->nextthink = gpGlobals->time + 0.1;
}

/* --- weaponbox --- */
GLOBAL(TYPEDESCRIPTION, CWeaponBox_m_SaveData[4]);

/* 1392B0: CWeaponBox_Save */
int CWeaponBox_Save(CWeaponBox *self, void *save)
{
    if (!CBaseEntity_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CWeaponBox", self, CWeaponBox_m_SaveData, 4);
}

/* 139310: CWeaponBox_Restore */
int CWeaponBox_Restore(CWeaponBox *self, void *restore)
{
    if (!CBaseEntity_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CWeaponBox", self, CWeaponBox_m_SaveData, 4);
}

/* 1376C0: CWeaponBox_ObjectCaps (also CCycler_ObjectCaps) */
int CWeaponBox_ObjectCaps(CWeaponBox *self) { return 0x0A; }     /* FCAP_IMPULSE_USE | FCAP_CUSTOMSAVE */

/* 1376D0: CWeaponBox_PickupDot (Xbox: how exactly the player must look at the box to use it) */
float CWeaponBox_PickupDot(CWeaponBox *self) { return g_engfuncs.pfnCVarGetFloat("weapon_pickupdot"); }

/* 1376E0: CWeaponBox_PickupRadius */
float CWeaponBox_PickupRadius(CWeaponBox *self) { return g_engfuncs.pfnCVarGetFloat("weapon_pickupradius"); }

/* 1376F0: CWeaponBox_Use */
void CWeaponBox_Use(CWeaponBox *self, CBasePlayer *activator, void *caller, int useType, float value)
{
    CBasePlayerItem *item = CWeaponBox_PickUp(self, activator, TRUE);
    if (item) CBasePlayer_SwitchWeapon(activator, item);
}

/* 139340: CWeaponBox_Precache */
void CWeaponBox_Precache(CWeaponBox *self) { PRECACHE_MODEL("models/w_weaponbox.mdl"); }

/* 139360: CWeaponBox_KeyValue */
void CWeaponBox_KeyValue(CWeaponBox *self, KeyValueData *pkvd)
{
    if (self->m_cAmmoTypes < MAX_AMMO_SLOTS) {
        int count = atoi(pkvd->szValue);
        CWeaponBox_PackAmmo(self, g_engfuncs.pfnAllocString(pkvd->szKeyName), count);
        self->m_cAmmoTypes++;           /* count this new ammo type */
        pkvd->fHandled = TRUE;
    } else
        g_engfuncs.pfnAlertMessage(at_console, "WeaponBox too full! only %d ammotypes allowed\n", MAX_AMMO_SLOTS);
}

/* 1393D0: CWeaponBox_Spawn */
void CWeaponBox_Spawn(CWeaponBox *self)
{
    V_CBaseEntity_Precache(self);
    self->pev->movetype = MOVETYPE_TOSS;
    self->pev->solid = SOLID_TRIGGER;
    g_engfuncs.pfnSetSize(ENT(self->pev), g_vecZero, g_vecZero);
    SET_MODEL(ENT(self->pev), "models/w_weaponbox.mdl");
}

/* 139440: CWeaponBox_Kill */
void CWeaponBox_Kill(CWeaponBox *self)
{
    for (int i = 0; i < MAX_ITEM_TYPES; i++)
        for (CBasePlayerItem *weapon = self->m_rgpPlayerItems[i]; weapon; weapon = weapon->m_pNext) {
            weapon->m_pfnThink = CBaseEntity_SUB_Remove;
            weapon->pev->nextthink = gpGlobals->time + 0.1;
        }
    if (self) UTIL_RemoveNow(self);
}

/* 1394C0: CWeaponBox_Touch */
void CWeaponBox_Touch(CWeaponBox *self, CBaseEntity *other) { CWeaponBox_PickUp(self, (CBasePlayer *)other, FALSE); }

static CBaseEntity *NextPlayer(CBaseEntity *entity)
{
    edict_t *ed = g_engfuncs.pfnFindEntityByString(entity ? ENT(entity->pev) : NULL, "classname", "player");
    return ENT_IS_NULL(ed) ? NULL : ed->pvPrivateData;
}

/* a terrorist picks up the bomb: messages, log and events */
static void BombPickedUp(CWeaponBox *self, CBasePlayer *player)
{
    if (player->m_bShowHints && !(player->m_flDisplayHistory & 0x1000)) {       /* DHF_BOMB_RETRIEVED */
        player->m_flDisplayHistory |= 0x1000;
        CBasePlayer_HintMessage(player, "#Hint_you_have_the_bomb", FALSE);
    } else if (!g_bClientDllCall) {
        MESSAGE_BEGIN(MSG_ONE, gmsgTextMsg, NULL, ENT(player->pev));
        WRITE_BYTE(HUD_PRINTCENTER);
        WRITE_STRING("#Got_bomb");
        MESSAGE_END();
    }

    edict_t *ed = ENT(player->pev);
    const char *authId = g_engfuncs.pfnGetPlayerAuthId(ed);
    int userId = g_engfuncs.pfnGetPlayerUserId(ed);
    UTIL_LogPrintf("\"%s<%i><%s><TERRORIST>\" triggered \"Got_The_Bomb\"\n", STRING(player->pev->netname), userId, authId);

    MESSAGE_BEGIN(MSG_SPEC, 51, NULL, NULL);    /* SVC_DIRECTOR */
    WRITE_BYTE(9);                              /* command length in bytes */
    WRITE_BYTE(2);                              /* DRC_CMD_EVENT */
    WRITE_SHORT(g_engfuncs.pfnIndexOfEdict(ENT(player->pev)));
    WRITE_SHORT(g_engfuncs.pfnIndexOfEdict(ENT(self->pev)));
    WRITE_LONG(6);                              /* flags */
    MESSAGE_END();

    player->m_bHasC4 = TRUE;
    CBasePlayer_SetBombIcon(player, FALSE);
    player->pev->body = 1;

    for (CBaseEntity *entity = NextPlayer(NULL); entity; entity = NextPlayer(entity)) {
        if (ENT_IS_NULL(ENT(entity->pev))) break;
        if (!V_CBaseEntity_IsPlayer(entity) || entity->pev->flags == FL_DORMANT) continue;
        CBasePlayer *mate = GetClassPtr_CBasePlayer(entity->pev);
        if (mate->pev->deadflag != DEAD_NO || mate->m_iTeam != TERRORIST) continue;
        if (mate != player) {
            const char *name = STRING(player->pev->netname);
            if (!g_bClientDllCall) {
                MESSAGE_BEGIN(MSG_ONE, gmsgTextMsg, NULL, ENT(mate->pev));
                WRITE_BYTE(HUD_PRINTCENTER);
                WRITE_STRING("#Game_bomb_pickup");
                if (name) WRITE_STRING(name);
                MESSAGE_END();
            }
        }
        MESSAGE_BEGIN(MSG_ONE, gmsgBombPickup, NULL, ENT(mate->pev));
        MESSAGE_END();
    }
    TheBots->m_x4 = 0;
    TheBots->m_x8 = 0;
    TheBots->m_xC = 0;
    V_CBotManager_OnEvent(TheBots, 19, player, NULL);      /* EVENT_BOMB_PICKED_UP */
}

static int IsPistolOrShield(int id)
{
    return id == WEAPON_USP || id == WEAPON_GLOCK18 || id == WEAPON_P228 || id == WEAPON_DEAGLE || id == WEAPON_ELITE || id == WEAPON_FIVESEVEN || id == WEAPON_SHIELDGUN;
}

/* 1394D0: CWeaponBox_PickUp (hand the contents to the player; returns the last weapon taken.  bUse: the player pressed the
 * use button and swaps weapons) */
CBasePlayerItem *CWeaponBox_PickUp(CWeaponBox *self, CBasePlayer *player, int bUse)
{
    CBasePlayerItem *taken = NULL;
    int remove = TRUE, sound = FALSE, bomb = FALSE;
    if (!(self->pev->flags & FL_ONGROUND) || !V_CBaseEntity_IsPlayer(player) || !V_CBaseEntity_IsAlive(player) || player->m_bIsVIP == 1) return NULL;

    for (int i = 0; i < MAX_ITEM_TYPES; i++) {
        CBasePlayerItem *item = self->m_rgpPlayerItems[i];
        while (item) {
            /* a pistol replaces the one that goes with the shield */
            if (HasShield(player) && IsPistolOrShield(item->m_iId)) {
                if (!bUse) return NULL;
                CBasePlayer_DropPlayerItem(player, STRING(((CBasePlayerItem *)player->m_rgpPlayerItems[PRIMARY_WEAPON_SLOT])->pev->classname), TRUE);
            }
            if (HasShield(player) && item->m_iId == WEAPON_ELITE) return NULL;
            CBasePlayerItem *pistol = player->m_rgpPlayerItems[PISTOL_SLOT];
            if (pistol && pistol->m_iId == WEAPON_ELITE && item->m_iId == WEAPON_SHIELDGUN) return NULL;

            if (FStrEq(STRING(item->pev->classname), "weapon_c4")) {
                if (player->m_iTeam != TERRORIST || player->pev->deadflag != DEAD_NO) return NULL;
                bomb = TRUE;
                BombPickedUp(self, player);
            }

            /* one primary weapon and one pistol at a time */
            if (i > 0 && i < KNIFE_SLOT && player->m_rgpPlayerItems[i]) {
                if (bUse) CBasePlayer_DropPlayerItem(player, STRING(((CBasePlayerItem *)player->m_rgpPlayerItems[i])->pev->classname), TRUE);
                if (!bUse || player->m_rgpPlayerItems[i]) {
                    item = ((CBasePlayerItem *)self->m_rgpPlayerItems[i])->m_pNext;
                    remove = FALSE;
                    continue;
                }
            }

            sound = TRUE;
            if (V_CBaseEntity_AddPlayerItem(player, item)) {
                V_CBasePlayerItem_AttachToPlayer(item, player);
                taken = item;
                pistol = player->m_rgpPlayerItems[PISTOL_SLOT];
                if (pistol && item->m_iId == WEAPON_SHIELDGUN) CBasePlayer_DropPlayerItem(player, STRING(pistol->pev->classname), TRUE);
            }
            self->m_rgpPlayerItems[i] = ((CBasePlayerItem *)self->m_rgpPlayerItems[i])->m_pNext;
            item = self->m_rgpPlayerItems[i];
        }
    }

    if (remove)
        for (int n = 0; n < MAX_AMMO_SLOTS; n++) {
            if (!self->m_rgiszAmmo[n]) continue;
            int max = MaxAmmoCarry(self->m_rgiszAmmo[n]);
            V_CBaseEntity_GiveAmmo(player, self->m_rgAmmo[n], STRING(self->m_rgiszAmmo[n]), max);
            self->m_rgiszAmmo[n] = 0;
            self->m_rgAmmo[n] = 0;
        }
    if (sound) EMIT_SOUND_NORM(ENT(player->pev), CHAN_ITEM, bomb ? "weapon/bombpu.wav" : "items/gunpickup2.wav", 1, ATTN_NORM);
    if (remove) {
        self->m_pfnTouch = NULL;
        UTIL_RemoveNow(self);
    }
    return taken;
}

/* 139B40: CWeaponBox_PackWeapon */
int CWeaponBox_PackWeapon(CWeaponBox *self, CBasePlayerItem *weapon)
{
    if (CWeaponBox_HasWeapon(self, weapon)) return FALSE;       /* box can only hold one of each weapon type */
    if (weapon->m_pPlayer) {
        if (weapon->m_pPlayer->m_pActiveItem == weapon) V_CBasePlayerItem_Holster(weapon, 0);
        if (!V_CBaseEntity_RemovePlayerItem(weapon->m_pPlayer, weapon)) return FALSE;     /* failed to unhook the weapon from the player */
    }

    int slot = V_CBasePlayerItem_iItemSlot(weapon);
    if (self->m_rgpPlayerItems[slot]) {
        weapon->m_pNext = self->m_rgpPlayerItems[slot];
        self->m_rgpPlayerItems[slot] = weapon;
    } else {
        self->m_rgpPlayerItems[slot] = weapon;
        weapon->m_pNext = NULL;
    }

    weapon->pev->spawnflags |= 1 << 30;         /* SF_NORESPAWN: never respawn */
    weapon->pev->movetype = MOVETYPE_NONE;
    weapon->pev->solid = SOLID_NOT;
    weapon->pev->effects = EF_NODRAW;
    weapon->pev->modelindex = 0;
    weapon->pev->model = 0;
    weapon->pev->owner = ENT(self->pev);
    weapon->m_pfnThink = NULL;
    weapon->m_pfnTouch = NULL;
    weapon->m_pPlayer = NULL;
    return TRUE;
}

/* 139C20: CWeaponBox_PackAmmo */
int CWeaponBox_PackAmmo(CWeaponBox *self, string_t iszName, int iCount)
{
    if (!iszName) {
        g_engfuncs.pfnAlertMessage(at_console, "NULL String in PackAmmo!\n");
        return FALSE;
    }
    int iMaxCarry = MaxAmmoCarry(iszName);
    if (iMaxCarry == -1 || iCount <= 0) return FALSE;
    CWeaponBox_GiveAmmo(self, iCount, STRING(iszName), iMaxCarry, NULL);
    return TRUE;
}

/* 139C70: CWeaponBox_GiveAmmo */
int CWeaponBox_GiveAmmo(CWeaponBox *self, int iCount, const char *szName, int iMax, int *pIndex)
{
    int i;
    for (i = 1; i < MAX_AMMO_SLOTS && self->m_rgiszAmmo[i]; i++) {
        if (stricmp(szName, STRING(self->m_rgiszAmmo[i])) != 0) continue;
        if (pIndex) *pIndex = i;
        int iAdd = iCount < iMax - self->m_rgAmmo[i] ? iCount : iMax - self->m_rgAmmo[i];
        if (iCount == 0 || iAdd > 0) {
            self->m_rgAmmo[i] += iAdd;
            return i;
        }
        return -1;
    }
    if (i < MAX_AMMO_SLOTS) {
        if (pIndex) *pIndex = i;
        self->m_rgiszAmmo[i] = MAKE_STRING(szName);
        self->m_rgAmmo[i] = iCount;
        return i;
    }
    g_engfuncs.pfnAlertMessage(at_console, "out of named ammo slots\n");
    return i;
}

/* 139D40: CWeaponBox_HasWeapon */
int CWeaponBox_HasWeapon(CWeaponBox *self, CBasePlayerItem *check)
{
    for (CBasePlayerItem *item = self->m_rgpPlayerItems[V_CBasePlayerItem_iItemSlot(check)]; item; item = item->m_pNext)
        if (FStrEq(STRING(item->pev->classname), STRING(check->pev->classname))) return TRUE;
    return FALSE;
}

/* 139DD0: CWeaponBox_SetObjectCollisionBox */
void CWeaponBox_SetObjectCollisionBox(CWeaponBox *self)
{
    entvars_t *pev = self->pev;
    VectorSet(pev->absmin, pev->origin[0] - 16, pev->origin[1] - 16, pev->origin[2]);
    VectorSet(pev->absmax, pev->origin[0] + 16, pev->origin[1] + 16, pev->origin[2] + 16);
}

/* --- armoury_entity: weapons that lie around on the map --- */
enum { ARMOURY_MP5NAVY, ARMOURY_TMP, ARMOURY_P90, ARMOURY_MAC10, ARMOURY_AK47, ARMOURY_SG552, ARMOURY_M4A1, ARMOURY_AUG, ARMOURY_SCOUT, ARMOURY_G3SG1,
       ARMOURY_AWP, ARMOURY_M3, ARMOURY_XM1014, ARMOURY_M249, ARMOURY_FLASHBANG, ARMOURY_HEGRENADE, ARMOURY_KEVLAR, ARMOURY_ASSAULT, ARMOURY_SMOKEGRENADE,
       ARMOURY_COUNT };

/* the world model; unknown items look like a kevlar vest */
static const char *ArmouryModel(int item)
{
    static const char *const models[ARMOURY_COUNT] = {
        "models/w_mp5.mdl", "models/w_tmp.mdl", "models/w_p90.mdl", "models/w_mac10.mdl", "models/w_ak47.mdl", "models/w_sg552.mdl", "models/w_m4a1.mdl",
        "models/w_aug.mdl", "models/w_scout.mdl", "models/w_g3sg1.mdl", "models/w_awp.mdl", "models/w_m3.mdl", "models/w_xm1014.mdl", "models/w_m249.mdl",
        "models/w_flashbang.mdl", "models/w_hegrenade.mdl", "models/w_kevlar.mdl", "models/w_assault.mdl", "models/w_smokegrenade.mdl",
    };
    return item >= 0 && item < ARMOURY_COUNT ? models[item] : "models/w_kevlar.mdl";
}

/* 139E60: CArmoury_Spawn */
void CArmoury_Spawn(CArmoury *self)
{
    static const vec3_t mins = { -16, -16, 0 }, maxs = { 16, 16, 16 };
    V_CBaseEntity_Precache(self);
    self->pev->movetype = MOVETYPE_TOSS;
    self->pev->solid = SOLID_TRIGGER;
    g_engfuncs.pfnSetSize(ENT(self->pev), mins, maxs);
    SET_ORIGIN(ENT(self->pev), self->pev->origin);
    self->m_pfnTouch = CArmoury_ArmouryTouch;
    SET_MODEL(ENT(self->pev), ArmouryModel(self->m_iItem));

    if (self->m_iCount <= 0) self->m_iCount = 1;
    self->m_iInitialCount = self->m_iCount;
    self->m_bAlreadyCounted = FALSE;
}

/* 13A140: CArmoury_Restart (share the weapons of the map out among the terrorists) */
void CArmoury_Restart(CArmoury *self)
{
    int *total;
    if (self->m_iItem == ARMOURY_FLASHBANG || self->m_iItem == ARMOURY_HEGRENADE) total = &g_pGameRules->m_iTotalGrenadeCount;
    else if (self->m_iItem == ARMOURY_KEVLAR || self->m_iItem == ARMOURY_ASSAULT) total = &g_pGameRules->m_iTotalArmourCount;
    else total = &g_pGameRules->m_iTotalGunCount;

    if (!self->m_bAlreadyCounted) {
        self->m_bAlreadyCounted = TRUE;
        *total += self->m_iInitialCount;
        self->m_iCount = self->m_iInitialCount;
    } else {
        xreal count = (xreal)(self->m_iInitialCount / *total) * g_pGameRules->m_iNumTerrorist;
        if (total == &g_pGameRules->m_iTotalGrenadeCount) count *= 1.75;
        else if (total == &g_pGameRules->m_iTotalGunCount) count *= 0.85;
        self->m_iCount = (int)count;
        if (self->m_iCount < 1) self->m_iCount = 1;
    }
    self->pev->effects &= ~EF_NODRAW;
}

/* 13A280: CArmoury_Precache */
void CArmoury_Precache(CArmoury *self) { PRECACHE_MODEL(ArmouryModel(self->m_iItem)); }

/* 13A500: CArmoury_ArmouryTouch */
void CArmoury_ArmouryTouch(CArmoury *self, CBaseEntity *other)
{
    static const struct { const char *weapon, *ammo; int count, maxCarry; } guns[] = {
        { "weapon_mp5navy", "9mm", 60, 120 }, { "weapon_tmp", "9mm", 60, 120 }, { "weapon_p90", "57mm", 50, 100 }, { "weapon_mac10", "45acp", 60, 100 },
        { "weapon_ak47", "762Nato", 60, 90 }, { "weapon_sg552", "556Nato", 60, 90 }, { "weapon_m4a1", "556Nato", 60, 90 }, { "weapon_aug", "556Nato", 60, 90 },
        { "weapon_scout", "762Nato", 30, 90 }, { "weapon_g3sg1", "762Nato", 30, 90 }, { "weapon_awp", "338Magnum", 20, 30 }, { "weapon_m3", "buckshot", 24, 32 },
        { "weapon_xm1014", "buckshot", 24, 32 }, { "weapon_m249", "556NatoBox", 60, 200 },
    };
    if (!V_CBaseEntity_IsPlayer(other)) return;
    CBasePlayer *player = (CBasePlayer *)other;
    if (player->m_bIsVIP == 1) return;

    if (self->m_iCount > 0 && self->m_iItem <= ARMOURY_M249) {
        if (player->m_bHasPrimary == 1) return;
        self->m_iCount--;
        if (self->m_iItem >= 0) {
            CBasePlayer_GiveNamedItem(player, guns[self->m_iItem].weapon);
            V_CBaseEntity_GiveAmmo(player, guns[self->m_iItem].count, guns[self->m_iItem].ammo, guns[self->m_iItem].maxCarry);
        }
    } else if (self->m_iCount > 0) {
        const char *name = NULL;
        switch (self->m_iItem) {
        case ARMOURY_FLASHBANG:
            if (CBasePlayer_AmmoInventory(player, CBasePlayer_GetAmmoIndex("Flashbang")) >= 2) return;
            name = "weapon_flashbang";
            break;
        case ARMOURY_HEGRENADE:
            if (CBasePlayer_AmmoInventory(player, CBasePlayer_GetAmmoIndex("HEGrenade")) >= 1) return;
            name = "weapon_hegrenade";
            break;
        case ARMOURY_KEVLAR:
            if (player->m_iKevlar == ARMOR_KEVLAR) return;
            name = "item_kevlar";
            break;
        case ARMOURY_ASSAULT:
            if (player->m_iKevlar == ARMOR_VESTHELM) return;
            name = "item_assaultsuit";
            break;
        case ARMOURY_SMOKEGRENADE:
            if (CBasePlayer_AmmoInventory(player, CBasePlayer_GetAmmoIndex("SmokeGrenade")) >= 1) return;
            name = "weapon_smokegrenade";
            break;
        }
        if (name) {
            CBasePlayer_GiveNamedItem(player, name);
            self->m_iCount--;
        }
    }
    if (!self->m_iCount) self->pev->effects |= EF_NODRAW;
}

/* 1392A0: weaponbox */
void weaponbox(entvars_t *pev) { GetClassPtr_CWeaponBox(pev); }

int strcmp(const char *a, const char *b);

/* 13A850: CArmoury_KeyValue (agent p4) */
void CArmoury_KeyValue(CArmoury *self, KeyValueData *pkvd)
{
    if (!strcmp(pkvd->szKeyName, "item")) {
        self->m_iItem = atoi(pkvd->szValue);
        pkvd->fHandled = TRUE;
    } else if (!strcmp(pkvd->szKeyName, "count")) {
        self->m_iCount = atoi(pkvd->szValue);
        pkvd->fHandled = TRUE;
    } else
        pkvd->fHandled = FALSE;
}
