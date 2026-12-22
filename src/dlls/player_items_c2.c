/* player_items_c2.c - CBasePlayer: inventory, zone icons, progress bar (decompiled from default.xbe; ReGameDLL player.cpp) */
#include "player_c2.h"

GLOBAL(cvar_c2_t, cv_mp_maxplayerweapons);       /* 37D6B4 */
GLOBAL(cvar_c2_t, cv_mp_maxteamweapons);         /* 37D6C8 */
GLOBAL(int, g_iTeamWeaponsLeft[2]);              /* 55296C: weapons a team may still buy this round (Xbox) */
GLOBAL(unsigned char, g_bTutorialBoughtAmmo);    /* 5523F4: progress of the training map */
GLOBAL(unsigned char, g_bTutorialBoughtPrimary); /* 5523F5 */
GLOBAL(unsigned char, g_bTutorialBoughtEquipment);   /* 5523F6 */

/* CWeaponBox::PackAmmo, inlined here */
static int CWeaponBox_PackAmmoInline(CWeaponBox *self, string_t iszName, int iCount)
{
    if (!iszName) {
        g_engfuncs.pfnAlertMessage(at_console, "NULL String in PackAmmo!\n");
        return FALSE;
    }
    int iMaxCarry = MaxAmmoCarry(iszName);
    if (iMaxCarry != -1 && iCount > 0) {
        CWeaponBox_GiveAmmo(self, iCount, STRING(iszName), iMaxCarry, NULL);
        return TRUE;
    }
    return FALSE;
}

/* 118AF0: CBasePlayer_PackDeadPlayerItems */
void CBasePlayer_PackDeadPlayerItems(CBasePlayer *self)
{
    int bPackGun = V_CHalfLifeMultiplay_DeadPlayerWeapons(g_pGameRules, self) != GR_PLR_DROP_GUN_NO;
    int bPackAmmo = V_CHalfLifeMultiplay_DeadPlayerAmmo(g_pGameRules, self) != GR_PLR_DROP_AMMO_NO;
    if (!bPackGun) {
        CBasePlayer_RemoveAllItems(self, TRUE);
        return;
    }

    /* drop only the best primary or secondary weapon */
    int nBestWeight = 0;
    CBasePlayerItem *pBestItem = NULL;
    for (int n = 0; n < 6; n++) {
        for (CBasePlayerItem *pItem = self->m_rgpPlayerItems[n]; pItem; pItem = pItem->m_pNext) {
            ItemInfo info;
            if (V_CBasePlayerItem_iItemSlot(pItem) >= 3 || !V_CBasePlayerItem_GetItemInfo(pItem, &info)) continue;
            if (info.iWeight > nBestWeight) {
                nBestWeight = info.iWeight;
                pBestItem = pItem;
            }
        }
    }

    const char *modelName;
    if (pBestItem && (modelName = GetCSModelName(pBestItem->m_iId)) != NULL) {
        CWeaponBox *pWeaponBox = (CWeaponBox *)CBaseEntity_Create("weaponbox", self->pev->origin, self->pev->angles, ENT(self->pev));
        pWeaponBox->pev->angles[0] = 0;
        pWeaponBox->pev->angles[2] = 0;
        for (int i = 0; i < 3; i++) pWeaponBox->pev->velocity[i] = self->pev->velocity[i] * 0.75f;
        pWeaponBox->m_pfnThink = CWeaponBox_Kill;
        pWeaponBox->pev->nextthink = gpGlobals->time + 300.0f;
        CWeaponBox_PackWeapon(pWeaponBox, pBestItem);
        if (bPackAmmo) {
            const char *ammoName = g_ItemInfoArray[pBestItem->m_iId].pszAmmo1;
            CWeaponBox_PackAmmoInline(pWeaponBox, MAKE_STRING(ammoName), self->m_rgAmmo[V_CBasePlayerItem_PrimaryAmmoIndex(pBestItem)]);
        }
        if (!g_bClientDllCall) g_engfuncs.pfnSetModel(ENT(pWeaponBox->pev), modelName);
    }
    CBasePlayer_RemoveAllItems(self, TRUE);
}

/* 118D00: CBasePlayer_GiveDefaultItems */
void CBasePlayer_GiveDefaultItems(CBasePlayer *self)
{
    CBasePlayer_RemoveAllItems(self, FALSE);
    self->m_bHasPrimary = FALSE;
    if (self->m_iTeam == CT) {
        CBasePlayer_GiveNamedItem(self, "weapon_knife");
        CBasePlayer_GiveNamedItem(self, "weapon_usp");
        V_CBaseEntity_GiveAmmo(self, self->m_bIsVIP ? 12 : 24, "45acp", 100);
    } else if (self->m_iTeam == TERRORIST) {
        CBasePlayer_GiveNamedItem(self, "weapon_knife");
        CBasePlayer_GiveNamedItem(self, "weapon_glock18");
        V_CBaseEntity_GiveAmmo(self, 40, "9mm", 120);
    }
    self->m_iWeaponsLeft = (int)cv_mp_maxplayerweapons.value;
    g_iTeamWeaponsLeft[0] = g_iTeamWeaponsLeft[1] = (int)cv_mp_maxteamweapons.value;
}

static void ClearStatusIcon(CBasePlayer *self, const char *icon)
{
    MESSAGE_BEGIN(MSG_ONE, gmsgStatusIcon, NULL, ENT(self->pev));
    WRITE_BYTE(STATUSICON_HIDE);
    WRITE_STRING(icon);
    MESSAGE_END();
}

/* 118DB0: CBasePlayer_RemoveAllItems */
void CBasePlayer_RemoveAllItems(CBasePlayer *self, int removeSuit)
{
    int bKillProgBar = FALSE;
    g_bTutorialBoughtAmmo = g_bTutorialBoughtPrimary = g_bTutorialBoughtEquipment = FALSE;
    if (g_bClientDllCall) return;

    if (self->m_bHasDefuser) {
        self->m_bHasDefuser = FALSE;
        self->pev->body = 0;
        ClearStatusIcon(self, "defuser");
        bKillProgBar = TRUE;
    }
    if (self->m_bHasC4) {
        self->m_bHasC4 = FALSE;
        self->pev->body = 0;
        ClearStatusIcon(self, "c4");
        bKillProgBar = TRUE;
    }
    if (bKillProgBar) CBasePlayer_SetProgressBarTime(self, 0);

    if (self->m_pActiveItem) {
        CBasePlayer_ResetAutoaim(self);
        V_CBasePlayerItem_Holster(self->m_pActiveItem, 0);
        self->m_pActiveItem = NULL;
    }
    self->m_pLastItem = NULL;
    for (int i = 0; i < 6; i++) {
        self->m_pActiveItem = self->m_rgpPlayerItems[i];
        while (self->m_pActiveItem) {
            CBasePlayerItem *pPendingItem = ((CBasePlayerItem *)self->m_pActiveItem)->m_pNext;
            V_CBasePlayerItem_Drop(self->m_pActiveItem);
            self->m_pActiveItem = pPendingItem;
        }
        self->m_rgpPlayerItems[i] = NULL;
    }
    self->m_pActiveItem = NULL;
    self->pev->viewmodel = 0;
    self->pev->weaponmodel = 0;
    if (removeSuit) self->pev->weapons = 0;
    else self->pev->weapons &= WEAPON_ALLWEAPONS_MASK;
    for (int i = 0; i < 32; i++) self->m_rgAmmo[i] = 0;
    V_CBasePlayer_UpdateClientData(self);

    MESSAGE_BEGIN(MSG_ONE, gmsgCurWeapon, NULL, ENT(self->pev));
    WRITE_BYTE(0);
    WRITE_BYTE(0);
    WRITE_BYTE(0);
    MESSAGE_END();
}

/* 119050: CBasePlayer_SetBombIcon */
void CBasePlayer_SetBombIcon(CBasePlayer *self, int bFlash)
{
    if (g_bClientDllCall) return;
    if (self->m_bHasC4) {
        MESSAGE_BEGIN(MSG_ONE, gmsgStatusIcon, NULL, ENT(self->pev));
        WRITE_BYTE(bFlash ? STATUSICON_FLASH : STATUSICON_SHOW);
        WRITE_STRING("c4");
        WRITE_BYTE(0);
        WRITE_BYTE(160);
        WRITE_BYTE(0);
        MESSAGE_END();
    } else ClearStatusIcon(self, "c4");
    CBasePlayer_SetScoreboardAttributes(self, NULL);
}

static void WriteBarTime(edict_t *client, int time)
{
    MESSAGE_BEGIN(MSG_ONE, gmsgBarTime, NULL, client);
    WRITE_SHORT(time);
    MESSAGE_END();
}

/* UTIL_FindEntityByClassname(pEntity, "player"), inlined */
static CBaseEntity *NextPlayer(CBaseEntity *pEntity)
{
    edict_t *pent = g_engfuncs.pfnFindEntityByString(pEntity ? ENT(pEntity->pev) : NULL, "classname", "player");
    return FNullEnt(pent) ? NULL : PRIVATE(pent);
}

/* 119120: CBasePlayer_SetProgressBarTime */
void CBasePlayer_SetProgressBarTime(CBasePlayer *self, int time)
{
    WriteBarTime(ENT(self->pev), time);
    /* and to everyone watching this player */
    CBaseEntity *pEntity = NextPlayer(NULL);
    int myIndex = g_engfuncs.pfnIndexOfEdict(ENT(self->pev));
    while (pEntity && !FNullEnt(ENT(pEntity->pev))) {
        entvars_t *pev = GetClassPtr_CBasePlayer(pEntity->pev)->pev;
        if (pev->iuser1 == OBS_IN_EYE && pev->iuser2 == myIndex) WriteBarTime(ENT(pev), time);
        pEntity = NextPlayer(pEntity);
    }
}

/* 119310: BombTargetFlash_Set */
void BombTargetFlash_Set(CBasePlayer *player)
{
    if (player->m_bHasC4 && !(player->m_flDisplayHistory & DHF_IN_TARGET_ZONE)) {
        player->m_flDisplayHistory |= DHF_IN_TARGET_ZONE;
        CBasePlayer_HintMessage(player, "#Hint_you_are_in_targetzone", FALSE);
        if (strncmp(g_pszLevelName + 3, "training", 8) == 0) ClientUI_Command("open Tutorial_T_BombSite");
    }
    CBasePlayer_SetBombIcon(player, TRUE);
}

static void ZoneIcon_Set(CBasePlayer *player, const char *icon)
{
    MESSAGE_BEGIN(MSG_ONE, gmsgStatusIcon, NULL, ENT(player->pev));
    WRITE_BYTE(STATUSICON_SHOW);
    WRITE_STRING(icon);
    WRITE_BYTE(0);
    WRITE_BYTE(160);
    WRITE_BYTE(0);
    MESSAGE_END();
}

/* removes the icon and closes the buy menu */
static void ZoneIcon_Clear(CBasePlayer *player, const char *icon)
{
    ClearStatusIcon(player, icon);
    if (player->m_iMenu >= 4 && player->m_iMenu <= 10) g_engfuncs.pfnClientCommand(ENT(player->pev), "slot10\n");
}

/* 1193D0: RescueZoneIcon_Set */
void RescueZoneIcon_Set(CBasePlayer *player)
{
    ZoneIcon_Set(player, "rescue");
    if (player->m_iTeam == CT && !(player->m_flDisplayHistory & DHF_IN_RESCUE_ZONE)) {
        player->m_flDisplayHistory |= DHF_IN_RESCUE_ZONE;
        CBasePlayer_HintMessage(player, "#Hint_hostage_rescue_zone", FALSE);
    }
}

/* 1194A0: RescueZoneIcon_Clear */
void RescueZoneIcon_Clear(CBasePlayer *player) { ZoneIcon_Clear(player, "rescue"); }

/* 119500: EscapeZoneIcon_Set */
void EscapeZoneIcon_Set(CBasePlayer *player)
{
    ZoneIcon_Set(player, "escape");
    if (player->m_iTeam == CT && !(player->m_flDisplayHistory & DHF_IN_ESCAPE_ZONE)) {
        player->m_flDisplayHistory |= DHF_IN_ESCAPE_ZONE;
        CBasePlayer_HintMessage(player, "#Hint_terrorist_escape_zone", FALSE);
    }
}

/* 1195D0: EscapeZoneIcon_Clear */
void EscapeZoneIcon_Clear(CBasePlayer *player) { ZoneIcon_Clear(player, "escape"); }

/* 119630: VIP_SafetyZoneIcon_Set */
void VIP_SafetyZoneIcon_Set(CBasePlayer *player)
{
    ZoneIcon_Set(player, "vipsafety");
    if (player->m_flDisplayHistory & DHF_IN_VIPSAFETY_ZONE) return;
    if (player->m_iTeam == CT) {
        player->m_flDisplayHistory |= DHF_IN_VIPSAFETY_ZONE;
        CBasePlayer_HintMessage(player, "#Hint_ct_vip_zone", TRUE);
    } else if (player->m_iTeam == TERRORIST) {
        player->m_flDisplayHistory |= DHF_IN_VIPSAFETY_ZONE;
        CBasePlayer_HintMessage(player, "#Hint_terrorist_vip_zone", TRUE);
    }
}

/* 119760: VIP_SafetyZoneIcon_Clear */
void VIP_SafetyZoneIcon_Clear(CBasePlayer *player) { ZoneIcon_Clear(player, "vipsafety"); }

/* 1197C0: CBasePlayer_SendFOV */
void CBasePlayer_SendFOV(CBasePlayer *self, int fov)
{
    self->pev->fov = fov;
    self->m_iClientFOV = self->m_iFOV = (int)self->pev->fov;
    MESSAGE_BEGIN(MSG_ONE, gmsgSetFOV, NULL, ENT(self->pev));
    WRITE_BYTE(fov);
    MESSAGE_END();
}

/* 119820: GetWeaponName */
const char *GetWeaponName(entvars_t *pevInflictor, entvars_t *pevKiller)
{
    if (!ENT(pevKiller)) g_engfuncs.pfnPEntityOfEntOffset(0);    /* CBaseEntity::Instance(pevKiller), result unused */
    return GetKillerWeaponName(pevInflictor, pevKiller);
}
