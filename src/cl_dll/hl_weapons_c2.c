/* hl_weapons_c2.c: weapon prediction of the client DLL (hlsdk cl_dll/hl/hl_weapons.cpp): the server's weapon classes run here
 * with a local player object and the client's copy of the globals */
#include "cl_dll_c2.h"
GLOBAL(entvars_t, ev[32]);                   /* 563FC8: entvars of the player and the weapons */
GLOBAL(int, num_ents);                       /* 552B98 */
GLOBAL(CBasePlayerWeapon *, g_pWpns[32]);    /* 543360: by weapon id */
GLOBAL(CBasePlayer, cl_player);               /* 3A0AC0 */
GLOBAL(globalvars_t, g_ClientGlobals);       /* 5692E0 */
GLOBAL(enginefuncs_t, g_ClientEngineFuncs);  /* 5433E8 */
GLOBAL(int, g_bWeaponsInitialized);          /* 5BDA60 */
GLOBAL(char, s_szAlertBuffer[]);             /* 5BDCA0 */
GLOBAL(int, g_runfuncs);                     /* 552C68: first prediction of the command: run sounds and effects */
GLOBAL(local_state_t *, g_finalstate);       /* 552C6C */
GLOBAL(int, g_currentanim);                  /* 545A68 */
GLOBAL(float, g_lastFOV);                    /* 552C64 */
GLOBAL(byte, g_bShotFired);                  /* 552B9D (name guessed) */
GLOBAL(float, g_flLastTraceFraction);        /* 3A4CAC: used when effects are not run */
GLOBAL(int, g_iWeaponFlags); GLOBAL(int, g_iPlayerFlags); GLOBAL(float, g_flPlayerSpeed); GLOBAL(vec3_t, g_vPlayerVelocity);
GLOBAL(int, g_iFreezeTimeOver); GLOBAL(byte, g_bInBombZone); GLOBAL(byte, g_bHoldingShield);
GLOBAL(int, lasthealth);                     /* 5D34E4 */
GLOBAL(vec3_t, v_angles);                    /* 56D690 */
GLOBAL(int, g_iPlayerSequence); GLOBAL(int, g_iPlayerGaitSequence); GLOBAL(vec3_t, g_vecPlayerOrigin); GLOBAL(vec3_t, g_vecPlayerAngles);
/* what the player looks at: a trace from the predicted eyes, for the aim assistance */
GLOBAL(pmtrace_t, g_AimTrace);               /* 56D628 */
GLOBAL(vec3_t, g_vecAimForward); GLOBAL(vec3_t, g_vecAimRight); GLOBAL(vec3_t, g_vecAimStart);
#define MAX_WEAPON_SLOTS 5
#define MAX_WEAPON_POSITIONS 21
GLOBAL(WEAPON *, g_rgWeaponSlots[MAX_WEAPON_SLOTS][MAX_WEAPON_POSITIONS + 1]);   /* 548488: gWR.rgSlots */
WEAPON *WeaponsResource_GetNextActivePos(int iSlot, int iSlotPos);
int stub_PrecacheModel(const char *s); const char *stub_NameForFunction(unsigned long function);
void CBaseEntity_SUB_DoNothing(void);
void CLIENT_PlaybackEvent(int flags, const edict_t *pInvoker, int eventindex, float delay, const float *origin, const float *angles, float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2);
float UTIL_SharedRandomFloat(unsigned seed, float low, float high);
void CBasePlayer_SetAnimation(CBasePlayer *self, int playerAnim); void CBasePlayer_Killed(CBasePlayer *self, entvars_t *pevAttacker, int iGib); void CBasePlayer_Spawn(CBasePlayer *self);
#include <stdarg.h>
int vsprintf(char *, const char *, va_list);
#ifndef EF_MUZZLEFLASH
#define EF_MUZZLEFLASH 2
#define FEV_NOTHOST 1
#endif
enum { IUSER3_CANSHOOT = 1, IUSER3_FREEZETIMEOVER = 2, IUSER3_INBOMBZONE = 4, IUSER3_HOLDINGSHIELD = 8 };
/* the weapon objects of the prediction */
GLOBAL(CBasePlayerWeapon, g_USP); GLOBAL(CBasePlayerWeapon, g_ELITE); GLOBAL(CBasePlayerWeapon, g_UMP45); GLOBAL(CBasePlayerWeapon, g_FiveSeven); GLOBAL(CBasePlayerWeapon, g_MP5N);
GLOBAL(CBasePlayerWeapon, g_SG552); GLOBAL(CBasePlayerWeapon, g_AK47); GLOBAL(CBasePlayerWeapon, g_AUG); GLOBAL(CBasePlayerWeapon, g_AWP); GLOBAL(CBasePlayerWeapon, g_C4);
GLOBAL(CBasePlayerWeapon, g_DEAGLE); GLOBAL(CBasePlayerWeapon, g_Flashbang); GLOBAL(CBasePlayerWeapon, g_SmokeGrenade); GLOBAL(CBasePlayerWeapon, g_G3SG1); GLOBAL(CBasePlayerWeapon, g_SG550);
GLOBAL(CBasePlayerWeapon, g_GLOCK18); GLOBAL(CBasePlayerWeapon, g_HEGrenade); GLOBAL(CBasePlayerWeapon, g_Knife); GLOBAL(CBasePlayerWeapon, g_M249); GLOBAL(CBasePlayerWeapon, g_M3);
GLOBAL(CBasePlayerWeapon, g_M4A1); GLOBAL(CBasePlayerWeapon, g_MAC10); GLOBAL(CBasePlayerWeapon, g_P228); GLOBAL(CBasePlayerWeapon, g_P90); GLOBAL(CBasePlayerWeapon, g_SCOUT);
GLOBAL(CBasePlayerWeapon, g_TMP); GLOBAL(CBasePlayerWeapon, g_XM1014); GLOBAL(CBasePlayerWeapon, g_Galil); GLOBAL(CBasePlayerWeapon, g_Famas); GLOBAL(CBasePlayerWeapon, g_Shield);

/* 18D450: CBaseEntity_Return2 (ObjectCaps_AcrossTransition, return 2; folded: many ObjectCaps, item slots ...) */
int CBaseEntity_Return2(void *self) { return 2; }
/* 18D460: CBaseEntity_ReturnTRUE (folded: every method that returns 1) */
int CBaseEntity_ReturnTRUE(void *self) { return 1; }
/* 18D470: CSMG_GetMaxSpeed (folded: c4, elite, mac10, mp5navy, tmp, ump45) */
float CSMG_GetMaxSpeed(void *self) { return 250; }
/* 18D480: CAK47_GetMaxSpeed */
float CAK47_GetMaxSpeed(void *self) { return 221; }
/* 18D490: CAUG_GetMaxSpeed (folded: aug, famas, galil, xm1014) */
float CAUG_GetMaxSpeed(void *self) { return 240; }
/* 18D4A0: CC4_iItemSlot */
int CC4_iItemSlot(void *self) { return C4_SLOT; }
/* 18D4B0: CHEGrenade_iItemSlot (folded: the grenades; CDeadHEV::Classify) */
int CHEGrenade_iItemSlot(void *self) { return GRENADE_SLOT; }
/* 18D4C0: CKnife_iItemSlot (folded: Classify of the hostages) */
int CKnife_iItemSlot(void *self) { return KNIFE_SLOT; }
/* 18D4D0: CM249_GetMaxSpeed */
float CM249_GetMaxSpeed(void *self) { return 220; }
/* 18D4E0: CM3_GetMaxSpeed (folded: m3, m4a1) */
float CM3_GetMaxSpeed(void *self) { return 230; }
/* 18D4F0: CP90_GetMaxSpeed */
float CP90_GetMaxSpeed(void *self) { return 245; }
/* 18D500: CWeapon_GetMaxSpeed (folded: the pistols, grenades and the knife: the field at F4) */
float CWeapon_GetMaxSpeed(CBasePlayerWeapon *self) { return self->m_fMaxSpeed; }
/* 18D510: CShield_GetMaxSpeed */
float CShield_GetMaxSpeed(CShieldGun *self) { return self->m_fShieldSpeed; }

/* 18D520: ClientAlertMessage (of the client: print debug messages to the console) */
void ClientAlertMessage(int atype, const char *szFmt, ...)
{
    __builtin_va_list argptr;
    __builtin_va_start(argptr, szFmt);
    vsprintf(s_szAlertBuffer, szFmt, argptr);
    __builtin_va_end(argptr);
    gEngfuncs.Con_Printf("cl:  ");
    gEngfuncs.Con_Printf(s_szAlertBuffer);
}

/* 18D550: HUD_PrepEntity (give an entity its entvars; a weapon also its owner) */
void HUD_PrepEntity(CBaseEntity *pEntity, CBasePlayer *pWeaponOwner)
{
    memset(&ev[num_ents], 0, sizeof(entvars_t));
    pEntity->pev = &ev[num_ents++];
    V_CBaseEntity_Precache(pEntity);
    V_CBaseEntity_Spawn(pEntity);
    if (pWeaponOwner) {
        ItemInfo info;
        CBasePlayerWeapon *weapon = (CBasePlayerWeapon *)pEntity;
        memset(&info, 0, sizeof(info));
        weapon->m_pPlayer = pWeaponOwner;
        if (V_CBasePlayerItem_GetItemInfo(weapon, &info))
            g_ItemInfoArray[info.iId] = info;
        g_pWpns[info.iId] = weapon;
    }
}

/* 18D5E0: CBaseEntity_KilledClient (an entity killed by the weapon code only disappears) */
void CBaseEntity_KilledClient(CBaseEntity *self, entvars_t *pevAttacker, int iGib) { self->pev->effects |= EF_NODRAW; }

/* 18D5F0: ClientSide_DefaultReload (CBasePlayerWeapon::DefaultReload on the client) */
int ClientSide_DefaultReload(CBasePlayerWeapon *self, int iClipSize, int iAnim, float fDelay)
{
    if (!cl_player.m_pActiveItem)
        return FALSE;
    CBasePlayerWeapon *active = g_pWpns[((CBasePlayerItem *)cl_player.m_pActiveItem)->m_iId];
    int ammo = cl_player.m_rgAmmo[active->m_iPrimaryAmmoType];
    if (ammo <= 0)
        return FALSE;
    int j = iClipSize - active->m_iClip;
    if (j >= ammo) j = ammo;
    if (!j)
        return FALSE;
    self->m_pPlayer->m_flNextAttack = fDelay;
    V_CBasePlayerWeapon_SendWeaponAnimClient(self, iAnim, V_CBasePlayerItem_UseDecrement(self) != FALSE);
    self->m_fInReload = TRUE;
    self->m_flTimeWeaponIdle = fDelay + 0.5;
    return TRUE;
}

/* 18D690: ClientSide_DefaultDeploy */
int ClientSide_DefaultDeploy(CBasePlayerWeapon *self, const char *szViewModel, int iAnim, int skiplocal)
{
    if (!V_CBasePlayerItem_CanDeployClient(self))
        return FALSE;
    gEngfuncs.CL_LoadModel(szViewModel, (int *)&self->m_pPlayer->pev->viewmodel);
    V_CBasePlayerWeapon_SendWeaponAnimClient(self, iAnim, skiplocal);
    self->m_pPlayer->m_flNextAttack = 0.75f;
    self->m_flTimeWeaponIdle = 1.5f;
    return TRUE;
}

/* 18D700: CBasePlayerWeapon_HolsterClient */
void CBasePlayerWeapon_HolsterClient(CBasePlayerWeapon *self, int skiplocal)
{
    self->m_fInReload = FALSE;               /* cancel any reload in progress */
    self->m_pPlayer->pev->viewmodel = 0;
}

/* 18D720: ClientSide_FireBullets3 (only produce the random numbers the server gets) */
float *ClientSide_FireBullets3(float *result, entvars_t *pevAttacker, int shared_rand, float srcX, float srcY, float srcZ, float dirX, float dirY, float dirZ, float vecSpread)
{
    float x, y0; xreal y;
    g_bShotFired = 1;
    if (pevAttacker) {                       /* the player's random seed: circular gaussian spread */
        y0 = UTIL_SharedRandomFloat(shared_rand + 1, -0.5f, 0.5f);
        x = UTIL_SharedRandomFloat(shared_rand, -0.5f, 0.5f) + (xreal)y0;
        y0 = UTIL_SharedRandomFloat(shared_rand + 3, -0.5f, 0.5f);
        y = UTIL_SharedRandomFloat(shared_rand + 2, -0.5f, 0.5f) + (xreal)y0;
    } else
        do {
            x = g_engfuncs.pfnRandomFloat(-0.5f, 0.5f);
            x = g_engfuncs.pfnRandomFloat(-0.5f, 0.5f) + (xreal)x;
            y0 = g_engfuncs.pfnRandomFloat(-0.5f, 0.5f);
            y = g_engfuncs.pfnRandomFloat(-0.5f, 0.5f) + (xreal)y0;
        } while (y * y + (xreal)x * x > 1.0f);
    result[2] = 0;
    result[0] = (xreal)x * vecSpread;
    result[1] = y * vecSpread;
    return result;
}

/* HUD_SendWeaponAnim: change the weapon animation, if effects are run */
static void HUD_SendWeaponAnim(int iAnim, int body, int force)
{
    if (!g_runfuncs && !force)
        return;
    g_currentanim = iAnim;
    gEngfuncs.pfnWeaponAnim(iAnim, body);
}

/* 18D840: CBasePlayerWeapon_SendWeaponAnimClient */
void CBasePlayerWeapon_SendWeaponAnimClient(CBasePlayerWeapon *self, int iAnim, int skiplocal)
{
    if (!skiplocal)
        return;
    self->m_pPlayer->pev->weaponanim = iAnim;
    HUD_SendWeaponAnim(iAnim, 0, 0);
}

/* 18D880: CBasePlayerWeapon_FireRemainingClient (the remaining shots of a burst) */
void CBasePlayerWeapon_FireRemainingClient(CBasePlayerWeapon *self, int *shotsFired, float *shootTime, int bIsGlock)
{
    vec3_t angles, vecSrc, vecDir;
    self->m_iClip--;
    if (self->m_iClip < 0) {
        self->m_iClip = 0;
        *shotsFired = 3;
        *shootTime = 0;
        return;
    }
    entvars_t *pev = self->m_pPlayer->pev;
    angles[0] = pev->punchangle[0] + (xreal)pev->v_angle[0];
    angles[1] = pev->punchangle[1] + (xreal)pev->v_angle[1];
    angles[2] = pev->punchangle[2] + (xreal)pev->v_angle[2];
    UTIL_MakeVectors(angles);
    V_CBasePlayer_GetGunPosition(self->m_pPlayer, vecSrc);
    const float *aim = g_pClientGlobals->v_forward;
    ClientSide_FireBullets3(vecDir, self->m_pPlayer->pev, self->m_pPlayer->random_seed, vecSrc[0], vecSrc[1], vecSrc[2], aim[0], aim[1], aim[2], bIsGlock ? 0.05f : self->m_fBurstSpread);
    pev = self->m_pPlayer->pev;
    PLAYBACK_EVENT_FULL(FEV_NOTHOST, ENT(pev), bIsGlock ? self->m_usFireGlock18 : self->m_usFireFamas, 0, g_vecZero, g_vecZero, vecDir[0], vecDir[1],
                        (int)((xreal)pev->punchangle[0] * 10000000.0f), (int)((xreal)pev->punchangle[1] * 10000000.0f), bIsGlock ? self->m_iClip == 0 : 0, FALSE);
    self->m_pPlayer->pev->effects |= EF_MUZZLEFLASH;
    CBasePlayer_SetAnimation(self->m_pPlayer, PLAYER_ATTACK1);
    if (++*shotsFired == 3)
        *shootTime = 0;
    else
        *shootTime = (xreal)g_pClientGlobals->time + 0.1f;
}

/* 18DB10: CBasePlayerWeapon_ItemPostFrameClient */
void CBasePlayerWeapon_ItemPostFrameClient(CBasePlayerWeapon *self)
{
    if (self->m_fInReload && self->m_pPlayer->m_flNextAttack <= 0) {   /* complete the reload */
        int j = g_ItemInfoArray[self->m_iId].iMaxClip - self->m_iClip;
        if (j >= cl_player.m_rgAmmo[self->m_iPrimaryAmmoType]) j = cl_player.m_rgAmmo[self->m_iPrimaryAmmoType];
        self->m_iClip += j;
        cl_player.m_rgAmmo[g_pWpns[((CBasePlayerItem *)cl_player.m_pActiveItem)->m_iId]->m_iPrimaryAmmoType] -= j;
        self->m_fInReload = FALSE;
    }
    if (self->m_flGlock18Shoot != 0)
        CBasePlayerWeapon_FireRemainingClient(self, &self->m_iGlock18ShotsFired, &self->m_flGlock18Shoot, TRUE);
    else if (g_pClientGlobals->time > self->m_flFamasShoot && self->m_flFamasShoot != 0)
        CBasePlayerWeapon_FireRemainingClient(self, &self->m_iFamasShotsFired, &self->m_flFamasShoot, FALSE);
    CBasePlayer *owner = self->m_pPlayer;
    if (self->m_flNextPrimaryAttack <= 0 && owner->m_bResumeZoom == TRUE) {   /* zoom back in after the shot */
        owner->m_iFOV = owner->m_iLastZoom;
        if (self->m_pPlayer->m_iFOV == self->m_pPlayer->m_iLastZoom) {
            cl_entity_t *view = gEngfuncs.GetViewModel();
            view->baseline.effects |= EF_NODRAW;
            view->curstate.effects |= EF_NODRAW;
            self->m_pPlayer->m_bResumeZoom = FALSE;
        }
    }
    owner = self->m_pPlayer;
    int button = owner->pev->button;
    if (button & IN_RELOAD && g_ItemInfoArray[self->m_iId].iMaxClip != WEAPON_NOCLIP && !self->m_fInReload && self->m_flNextPrimaryAttack < 0
        && self->m_flFamasShoot == 0 && self->m_flGlock18Shoot == 0) {
        if (!(self->m_iWeaponState & WPNSTATE_SHIELD_DRAWN))
            V_CBasePlayerWeapon_Reload(self);
    } else if (button & IN_ATTACK && self->m_flNextPrimaryAttack <= 0) {
        if ((!self->m_iClip && g_ItemInfoArray[self->m_iId].pszAmmo1) || (g_ItemInfoArray[self->m_iId].iMaxClip == WEAPON_NOCLIP && !cl_player.m_rgAmmo[self->m_iPrimaryAmmoType]))
            self->m_fFireOnEmpty = TRUE;
        if (self->m_iWeaponState & WPNSTATE_SHIELD_DRAWN)
            return;
        if (owner->m_bCanShoot == TRUE)
            V_CBasePlayerWeapon_PrimaryAttack(self);
    } else if (button & IN_ATTACK2 && self->m_flNextSecondaryAttack <= 0) {
        if (g_ItemInfoArray[self->m_iId].pszAmmo2 && !cl_player.m_rgAmmo[self->m_iSecondaryAmmoType])
            self->m_fFireOnEmpty = TRUE;
        V_CBasePlayerWeapon_SecondaryAttack(self);
        self->m_pPlayer->pev->button &= ~IN_ATTACK2;
    } else if (!(button & (IN_ATTACK | IN_ATTACK2))) {   /* no fire buttons down */
        if (self->m_bDelayFire == TRUE) {
            self->m_bDelayFire = FALSE;
            if (self->m_iShotsFired < 16)
                self->m_iShotsFired += 4;
        }
        if (self->m_iId == WEAPON_USP || self->m_iId == WEAPON_GLOCK18 || self->m_iId == WEAPON_P228 || self->m_iId == WEAPON_DEAGLE || self->m_iId == WEAPON_ELITE
            || self->m_iId == WEAPON_FIVESEVEN || self->m_iId == WEAPON_SHIELDGUN)
            self->m_iShotsFired = 0;
        self->m_fFireOnEmpty = FALSE;
        /* reload if empty and the weapon has waited as long as it has to after firing */
        if (!self->m_iClip && !(g_ItemInfoArray[self->m_iId].iFlags & ITEM_FLAG_NOAUTORELOAD) && self->m_flNextPrimaryAttack < 0
            && self->m_flFamasShoot == 0 && self->m_flGlock18Shoot == 0) {
            if (!(self->m_iWeaponState & WPNSTATE_SHIELD_DRAWN))
                V_CBasePlayerWeapon_Reload(self);
            return;
        }
        V_CBasePlayerWeapon_WeaponIdle(self);
        return;
    }
    if (V_CBasePlayerWeapon_ShouldWeaponIdle(self))
        V_CBasePlayerWeapon_WeaponIdle(self);
}

/* 18DED0: ClientSide_SelectLastItem */
void ClientSide_SelectLastItem(CBasePlayer *self)
{
    if (!self->m_pLastItem || (self->m_pActiveItem && !V_CBasePlayerItem_CanHolster(self->m_pActiveItem)))
        return;
    if (self->m_pActiveItem)
        V_CBasePlayerItem_HolsterClient(self->m_pActiveItem, 0);
    void *last = self->m_pActiveItem;
    self->m_pActiveItem = self->m_pLastItem;
    self->m_pLastItem = last;
    V_CBasePlayerItem_DeployClient(self->m_pActiveItem);
}

/* 18DF30: CBasePlayer_ClientKilled (holster the weapon at once, to let it clean up) */
void CBasePlayer_ClientKilled(CBasePlayer *self, entvars_t *pevAttacker, int iGib)
{
    if (self->m_pActiveItem)
        V_CBasePlayerItem_HolsterClient(self->m_pActiveItem, 0);
}

/* 18DF50: CBasePlayer_ClientSpawn */
void CBasePlayer_ClientSpawn(CBasePlayer *self)
{
    if (self->m_pActiveItem)
        V_CBasePlayerItem_Deploy(self->m_pActiveItem);
}

/* 18DF70: UTIL_MakeVectors */
void UTIL_MakeVectors(const float *angles)
{
    globalvars_t *g = g_bClientDllCall ? g_pClientGlobals : gpGlobals;
    gEngfuncs.pfnAngleVectors(angles, g->v_forward, g->v_right, g->v_up);
}

/* 18DFA0: ClientSide_GetGunPosition */
float *ClientSide_GetGunPosition(float *result, float originX, float originY, float originZ)
{
    vec3_t view_ofs = {0, 0, 17};
    gEngfuncs.pEventAPI->EV_LocalPlayerViewheight(view_ofs);
    result[0] = (xreal)view_ofs[0] + originX;
    result[1] = (xreal)originY + view_ofs[1];
    result[2] = (xreal)originZ + view_ofs[2];
    return result;
}

/* 18E020: ClientSide_TraceLine (only while effects are run; otherwise repeat the fraction of the last trace) */
void ClientSide_TraceLine(const float *start, const float *end, TraceResult *ptr)
{
    memset(ptr, 0, sizeof(*ptr));
    if (!g_runfuncs) {
        ptr->flFraction = g_flLastTraceFraction;
        return;
    }
    vec3_t vecStart, vecEnd;
    pmtrace_t pmtrace;
    VectorCopy(start, vecStart);
    VectorCopy(end, vecEnd);
    gEngfuncs.pEventAPI->EV_SetTraceHull(0);
    gEngfuncs.pEventAPI->EV_PlayerTrace(vecStart, vecEnd, 0, -1, &pmtrace);
    ptr->flFraction = pmtrace.fraction;
    VectorCopy(pmtrace.endpos, ptr->vecEndPos);
    g_flLastTraceFraction = pmtrace.fraction;
}

/* 18E0D0: SET_MODEL_ */
void SET_MODEL_(edict_t *ed, const char *name)
{
    if (!g_bClientDllCall)
        g_engfuncs.pfnSetModel(ed, name);
}

/* 18E0F0: PLAYBACK_EVENT_FULL */
void PLAYBACK_EVENT_FULL(int flags, edict_t *pInvoker, int eventindex, float delay, const float *origin, const float *angles, float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2)
{
    if (g_bClientDllCall)
        CLIENT_PlaybackEvent(flags, pInvoker, eventindex, delay, origin, angles, fparam1, fparam2, iparam1, iparam2, bparam1, bparam2);
    else
        g_engfuncs.pfnPlaybackEvent(flags, pInvoker, eventindex, delay, (float *)origin, (float *)angles, fparam1, fparam2, iparam1, iparam2, bparam1, bparam2);
}

/* 18E160: HUD_InitClientWeapons (set up the weapons, the player and the functions used to run weapon code on the client) */
void HUD_InitClientWeapons(void)
{
    if (g_bWeaponsInitialized)
        return;
    g_bWeaponsInitialized = TRUE;
    g_pClientGlobals = &g_ClientGlobals;
    g_pClientGlobals->time = gEngfuncs.GetClientTime();
    /* the engine functions the weapon code may use, with the client's versions or stubs */
    g_ClientEngineFuncs.pfnPrecacheEvent = (void *)gEngfuncs.pfnPrecacheEvent;
    g_ClientEngineFuncs.pfnRandomLong = (void *)gEngfuncs.pfnRandomLong;
    g_ClientEngineFuncs.pfnPrecacheModel = (void *)stub_PrecacheModel;
    g_ClientEngineFuncs.pfnPrecacheSound = (void *)stub_PrecacheModel;
    g_ClientEngineFuncs.pfnNameForFunction = (void *)stub_NameForFunction;
    g_ClientEngineFuncs.pfnSetModel = (void *)CBaseEntity_SUB_DoNothing;
    g_ClientEngineFuncs.pfnSetClientMaxspeed = (void *)CBaseEntity_SUB_DoNothing;
    g_ClientEngineFuncs.pfnPlaybackEvent = (void *)CLIENT_PlaybackEvent;
    g_ClientEngineFuncs.pfnAlertMessage = (void *)ClientAlertMessage;
    g_ClientEngineFuncs.pfnRandomFloat = (void *)gEngfuncs.pfnRandomFloat;
    if (!gpGlobals) {                        /* no server in this process */
        gpGlobals = g_pClientGlobals;
        if (!g_engfuncs.pfnPrecacheEvent)
            g_engfuncs = g_ClientEngineFuncs;
    }
    HUD_PrepEntity((CBaseEntity *)&cl_player, NULL);
    HUD_PrepEntity((CBaseEntity *)&g_USP, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_ELITE, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_UMP45, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_FiveSeven, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_MP5N, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_SG552, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_AK47, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_AUG, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_AWP, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_C4, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_DEAGLE, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_Flashbang, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_SmokeGrenade, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_G3SG1, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_SG550, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_GLOCK18, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_HEGrenade, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_Knife, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_M249, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_M3, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_M4A1, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_MAC10, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_P228, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_P90, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_SCOUT, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_TMP, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_XM1014, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_Galil, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_Famas, &cl_player);
    HUD_PrepEntity((CBaseEntity *)&g_Shield, &cl_player);
}

static CBasePlayerWeapon *HUD_WeaponForId(int id)
{
    switch (id) {
    case WEAPON_P228: return &g_P228;
    case WEAPON_SHIELDGUN: return &g_Shield;
    case WEAPON_SCOUT: return &g_SCOUT;
    case WEAPON_HEGRENADE: return &g_HEGrenade;
    case WEAPON_XM1014: return &g_XM1014;
    case WEAPON_C4: return &g_C4;
    case WEAPON_MAC10: return &g_MAC10;
    case WEAPON_AUG: return &g_AUG;
    case WEAPON_SMOKEGRENADE: return &g_SmokeGrenade;
    case WEAPON_ELITE: return &g_ELITE;
    case WEAPON_FIVESEVEN: return &g_FiveSeven;
    case WEAPON_UMP45: return &g_UMP45;
    case WEAPON_SG550: return &g_SG550;
    case WEAPON_GALIL: return &g_Galil;
    case WEAPON_FAMAS: return &g_Famas;
    case WEAPON_USP: return &g_USP;
    case WEAPON_GLOCK18: return &g_GLOCK18;
    case WEAPON_AWP: return &g_AWP;
    case WEAPON_MP5N: return &g_MP5N;
    case WEAPON_M249: return &g_M249;
    case WEAPON_M3: return &g_M3;
    case WEAPON_M4A1: return &g_M4A1;
    case WEAPON_TMP: return &g_TMP;
    case WEAPON_G3SG1: return &g_G3SG1;
    case WEAPON_FLASHBANG: return &g_Flashbang;
    case WEAPON_DEAGLE: return &g_DEAGLE;
    case WEAPON_SG552: return &g_SG552;
    case WEAPON_AK47: return &g_AK47;
    case WEAPON_KNIFE: return &g_Knife;
    case WEAPON_P90: return &g_P90;
    }
    return NULL;
}

/* 18E430: HUD_WeaponsPostThink (run the weapon firing code on the client) */
void HUD_WeaponsPostThink(local_state_t *from, local_state_t *to, const usercmd_t *cmd, double time, unsigned random_seed)
{
    int i, flags;
    HUD_InitClientWeapons();
    g_pClientGlobals->time = time;
    CBasePlayerWeapon *pWeapon = HUD_WeaponForId(from->client.m_iId);
    if (!pWeapon)
        return;
    for (i = 0; i < 32; i++) {
        CBasePlayerWeapon *pCurrent = g_pWpns[i];
        const weapon_data_t *pfrom = &from->weapondata[i];
        if (!pCurrent)
            continue;
        pCurrent->m_fInReload = pfrom->m_fInReload;
        pCurrent->m_fInSpecialReload = pfrom->m_fInSpecialReload;
        pCurrent->m_iClip = pfrom->m_iClip;
        pCurrent->m_flNextPrimaryAttack = pfrom->m_flNextPrimaryAttack;
        pCurrent->m_flNextSecondaryAttack = pfrom->m_flNextSecondaryAttack;
        pCurrent->m_flNextReload = pfrom->m_flNextReload;
        pCurrent->m_flTimeWeaponIdle = pfrom->m_flTimeWeaponIdle;
        pCurrent->m_iShotsFired = pfrom->m_fInZoom;
        pCurrent->m_flStartThrow = pfrom->fuser2;
        pCurrent->m_flReleaseThrow = pfrom->fuser3;
        pCurrent->m_iSwing = pfrom->iuser1;
        pCurrent->m_iWeaponState = pfrom->m_iWeaponState;
        pCurrent->m_flLastFire = pfrom->m_fAimedDamage;
    }
    pWeapon->m_iPrimaryAmmoType = (int)from->client.vuser4[0];
    cl_player.m_rgAmmo[pWeapon->m_iPrimaryAmmoType] = (int)from->client.vuser4[1];
    cl_player.random_seed = random_seed;
    g_iWeaponFlags = pWeapon->m_iWeaponState;
    cl_player.m_afButtonLast = from->playerstate.oldbuttons;
    int buttonsChanged = cl_player.m_afButtonLast ^ cmd->buttons;
    cl_player.m_afButtonPressed = buttonsChanged & cmd->buttons;       /* the changed ones still down are "pressed" */
    cl_player.m_afButtonReleased = buttonsChanged & ~cmd->buttons;     /* the ones not down are "released" */
    cl_player.pev->button = cmd->buttons;
    VectorCopy(from->client.velocity, cl_player.pev->velocity);
    cl_player.pev->flags = from->client.flags;
    cl_player.pev->deadflag = from->client.deadflag;
    g_iPlayerFlags = cl_player.pev->flags;
    cl_player.pev->waterlevel = from->client.waterlevel;
    cl_player.pev->maxspeed = from->client.maxspeed;
    VectorCopy(from->client.punchangle, cl_player.pev->punchangle);
    cl_player.pev->fov = from->client.fov;
    cl_player.pev->weaponanim = from->client.weaponanim;
    cl_player.pev->viewmodel = from->client.viewmodel;
    cl_player.m_flNextAttack = from->client.m_flNextAttack;
    const float *v = cl_player.pev->velocity;
    g_flPlayerSpeed = sqrtl((xreal)v[0] * v[0] + (xreal)v[1] * v[1] + (xreal)v[2] * v[2]);
    if (gEngfuncs.GetLocalPlayer()) {
        VectorCopy(from->client.origin, cl_player.pev->origin);
        VectorCopy(v_angles, cl_player.pev->v_angle);
        VectorCopy(gEngfuncs.GetLocalPlayer()->angles, cl_player.pev->angles);
        UTIL_MakeVectors(cl_player.pev->angles);
        const float *forward = g_pClientGlobals->v_forward;
        vec3_t vecEnd;
        vecEnd[0] = (xreal)forward[0] * 1000.0f + from->client.origin[0];
        vecEnd[1] = (xreal)forward[1] * 1000.0f + from->client.origin[1];
        vecEnd[2] = (xreal)forward[2] * 1000.0f + from->client.origin[2];
        VectorCopy(cl_player.pev->origin, g_vecAimStart);
        VectorCopy(g_pClientGlobals->v_forward, g_vecAimForward);
        VectorCopy(g_pClientGlobals->v_right, g_vecAimRight);
        gEngfuncs.pEventAPI->EV_SetTraceHull(2);
        gEngfuncs.pEventAPI->EV_PlayerTrace(g_vecAimStart, vecEnd, 2, -1, &g_AimTrace);
    }
    flags = from->client.iuser3;
    cl_player.m_bCanShoot = (flags & IUSER3_CANSHOOT) != 0;
    g_iFreezeTimeOver = !(flags & IUSER3_FREEZETIMEOVER);
    g_bInBombZone = (flags & IUSER3_INBOMBZONE) != 0;
    g_bClientHasShield = (flags & IUSER3_HOLDINGSHIELD) != 0;
    VectorCopy(cl_player.pev->velocity, g_vPlayerVelocity);
    cl_player.ammo_buckshot = from->client.ammo_shells;
    cl_player.ammo_9mm = from->client.ammo_nails;
    cl_player.ammo_556nato = from->client.ammo_cells;
    cl_player.ammo_556natobox = from->client.ammo_rockets;
    cl_player.ammo_762nato = (int)from->client.vuser2[0];
    cl_player.ammo_45acp = (int)from->client.vuser2[1];
    cl_player.ammo_50ae = (int)from->client.vuser2[2];
    cl_player.ammo_338mag = (int)from->client.vuser3[0];
    cl_player.ammo_57mm = (int)from->client.vuser3[1];
    cl_player.ammo_357sig = (int)from->client.vuser3[2];
    if (from->client.m_iId)
        cl_player.m_pActiveItem = g_pWpns[from->client.m_iId];
    g_bHoldingShield = pWeapon->m_iId == WEAPON_SHIELDGUN;
    g_finalstate = to;
    /* no firing for the dead and spectators, or without a weapon model */
    if (cl_player.pev->deadflag != DEAD_DISCARDBODY + 1 && gHUD.m_iHealth > 0 && cl_player.pev->viewmodel && !g_iUser1 && cl_player.m_flNextAttack <= 0) {
        if (g_bClientDllCall)
            V_CBasePlayerItem_ItemPostFrameClient(pWeapon);
        else
            V_CBasePlayerItem_ItemPostFrame(pWeapon);
    }
    if (g_runfuncs) {                        /* did we die or respawn since the last frame? */
        if (to->client.health <= 0 && lasthealth > 0)
            CBasePlayer_Killed(&cl_player, NULL, 0);
        else if (to->client.health > 0 && lasthealth <= 0)
            CBasePlayer_Spawn(&cl_player);
        lasthealth = (int)to->client.health;
    }
    to->client.m_iId = from->client.m_iId;   /* assume that we are not going to switch weapons */
    if (cmd->weaponselect && cl_player.pev->deadflag != DEAD_DISCARDBODY + 1 && from->weapondata[cmd->weaponselect].m_iId == cmd->weaponselect) {
        CBasePlayerWeapon *pNew = g_pWpns[cmd->weaponselect];
        if (pNew && pNew != pWeapon) {
            if (cl_player.m_pActiveItem)        /* put the old weapon away */
                V_CBasePlayerItem_Holster(cl_player.m_pActiveItem, 0);
            cl_player.m_pLastItem = cl_player.m_pActiveItem;
            cl_player.m_pActiveItem = pNew;
            V_CBasePlayerItem_Deploy(pNew);
            to->client.m_iId = cmd->weaponselect;
        }
    }
    /* copy the results of the prediction */
    to->client.viewmodel = cl_player.pev->viewmodel;
    to->client.fov = cl_player.pev->fov;
    to->client.weaponanim = cl_player.pev->weaponanim;
    to->client.m_flNextAttack = cl_player.m_flNextAttack;
    to->client.maxspeed = cl_player.pev->maxspeed;
    VectorCopy(cl_player.pev->punchangle, to->client.punchangle);
    to->client.ammo_shells = cl_player.ammo_buckshot;
    to->client.ammo_nails = cl_player.ammo_9mm;
    to->client.ammo_cells = cl_player.ammo_556nato;
    to->client.ammo_rockets = cl_player.ammo_556natobox;
    to->client.vuser2[0] = cl_player.ammo_762nato;
    to->client.vuser2[1] = cl_player.ammo_45acp;
    to->client.vuser2[2] = cl_player.ammo_50ae;
    to->client.vuser3[0] = cl_player.ammo_338mag;
    to->client.vuser3[1] = cl_player.ammo_57mm;
    to->client.iuser3 = flags;
    to->client.vuser3[2] = cl_player.ammo_357sig;
    /* make sure that the weapon animation matches what the game DLL tells us */
    if (g_runfuncs && g_currentanim != to->client.weaponanim)
        HUD_SendWeaponAnim(to->client.weaponanim, 2, 1);
    to->client.vuser4[0] = pWeapon->m_iPrimaryAmmoType;
    to->client.vuser4[1] = cl_player.m_rgAmmo[pWeapon->m_iPrimaryAmmoType];
    /* p4 (round 7): cmd->msec * 0.001 once (the same value each time, kept in xreal as the expression was: cmd is not one of the structures written in
     * the loop, but with -fno-strict-aliasing the compiler reloaded and converted it after every float store) */
    const xreal dec = cmd->msec * 0.001;
    for (i = 0; i < 32; i++) {
        CBasePlayerWeapon *pCurrent = g_pWpns[i];
        weapon_data_t *pto = &to->weapondata[i];
        if (!pCurrent) {
            /* p4 (round 7): the same zero bytes as memset(pto, 0, sizeof(*pto)), stored inline (the original's own
             * code inlines this memset as rep stosd); most of the 32 slots are empty, every prediction step */
            unsigned *z = (unsigned *)pto;
            for (unsigned k = 0; k < sizeof(*pto) / 4; k++) z[k] = 0;
            continue;
        }
        pto->m_fInReload = pCurrent->m_fInReload;
        pto->m_fInSpecialReload = pCurrent->m_fInSpecialReload;
        pto->m_iClip = pCurrent->m_iClip;
        pto->m_flNextPrimaryAttack = pCurrent->m_flNextPrimaryAttack;
        pto->m_flNextSecondaryAttack = pCurrent->m_flNextSecondaryAttack;
        pto->m_flNextReload = pCurrent->m_flNextReload;
        pto->m_flTimeWeaponIdle = pCurrent->m_flTimeWeaponIdle;
        pto->m_iWeaponState = pCurrent->m_iWeaponState;
        pto->m_fInZoom = pCurrent->m_iShotsFired;
        pto->m_fAimedDamage = pCurrent->m_flLastFire;
        pto->fuser2 = pCurrent->m_flStartThrow;
        pto->fuser3 = pCurrent->m_flReleaseThrow;
        pto->iuser1 = pCurrent->m_iSwing;
        /* decrement the weapon counters; the server does this at the same time */
        pto->m_flNextReload -= dec;
        pto->m_fNextAimBonus -= dec;
        pto->m_flNextPrimaryAttack -= dec;
        pto->m_flNextSecondaryAttack -= dec;
        pto->m_flTimeWeaponIdle -= dec;
        if (pto->m_flPumpTime != -9999.0f) {
            xreal pump = pto->m_flPumpTime - dec;
            pto->m_flPumpTime = pump;
            if (pump < -0.001)
                pto->m_flPumpTime = -0.001f;
        }
        if (pto->m_fNextAimBonus < -1.0)
            pto->m_fNextAimBonus = -1.0f;
        if (pto->m_flNextPrimaryAttack < -1.0)
            pto->m_flNextPrimaryAttack = -1.0f;
        if (pto->m_flNextSecondaryAttack < -0.001)
            pto->m_flNextSecondaryAttack = -0.001f;
        if (pto->m_flTimeWeaponIdle < -0.001)
            pto->m_flTimeWeaponIdle = -0.001f;
        if (pto->m_flNextReload < -0.001)
            pto->m_flNextReload = -0.001f;
    }
    xreal next = to->client.m_flNextAttack - cmd->msec * 0.001;
    to->client.m_flNextAttack = next;
    if (next < -0.001)
        to->client.m_flNextAttack = -0.001f;
    g_finalstate = NULL;
}

/* 18F330: HUD_PostRunCmd (called during prediction, after the player moved; runfuncs: the first time for this command) */
void HUD_PostRunCmd(local_state_t *from, local_state_t *to, const usercmd_t *cmd, int runfuncs, double time, unsigned random_seed)
{
    g_runfuncs = runfuncs;
    HUD_WeaponsPostThink(from, to, cmd, time, random_seed);
    to->client.fov = g_lastFOV;
    if (g_runfuncs) {                        /* for the player model of the third person view */
        g_iPlayerSequence = to->playerstate.sequence;
        g_iPlayerGaitSequence = to->playerstate.gaitsequence;
        VectorCopy(to->playerstate.origin, g_vecPlayerOrigin);
        VectorCopy(cmd->viewangles, g_vecPlayerAngles);
    }
    g_lastFOV = to->client.fov;
}

/* 18F410: ClientSide_RetireWeapon (switch to the best other weapon) */
int ClientSide_RetireWeapon(CBasePlayer *pPlayer, CBasePlayerWeapon *pCurrentWeapon)
{
    int iBestWeight = -1;
    WEAPON *pBest = NULL;
    if (!V_CBasePlayerItem_CanHolster(pCurrentWeapon))
        return FALSE;
    for (int slot = 0; slot < MAX_WEAPON_SLOTS; slot++) {
        WEAPON *p = NULL;
        for (int pos = 0; pos < MAX_WEAPON_POSITIONS; pos++)
            if (g_rgWeaponSlots[slot][pos]) {
                p = g_rgWeaponSlots[slot][pos];
                break;
            }
        while (p) {
            int id = p->iId;
            if (g_pWpns[id]) {
                ItemInfo info;
                V_CBasePlayerItem_GetItemInfo(g_pWpns[id], &info);
                if (info.iWeight > iBestWeight && id != pCurrentWeapon->m_iId) {
                    iBestWeight = info.iWeight;
                    pBest = p;
                }
            }
            if (p->iSlotPos >= MAX_WEAPON_POSITIONS)
                break;
            int next = p->iSlotPos + 1;
            p = g_rgWeaponSlots[slot][next];
            if (!p)
                p = WeaponsResource_GetNextActivePos(slot, next);
        }
    }
    if (!pBest)
        return FALSE;
    CBasePlayerWeapon *weapon = g_pWpns[pBest->iId];
    if (pPlayer && weapon && V_CBasePlayerItem_CanDeployClient(weapon)) {
        if (pPlayer->m_pActiveItem)
            V_CBasePlayerItem_Holster(pPlayer->m_pActiveItem, 0);
        pPlayer->m_pActiveItem = weapon;
        V_CBasePlayerItem_DeployClient(weapon);
    }
    return TRUE;
}
