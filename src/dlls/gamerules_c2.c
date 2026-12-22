/* gamerules_c2.c - CGameRules: rules shared by all game modes (decompiled from default.xbe; ReGameDLL gamerules.cpp) */
#include "gamerules_c2.h"

/* the value of a skill variable for the current skill level, e.g. sk_agrunt_health2 */
static float GetSkillCvar(const char *pName)
{
    char szBuffer[64];
    sprintf(szBuffer, "%s%d", pName, gSkillData.iSkillLevel);
    return g_engfuncs.pfnCVarGetFloat(szBuffer);
}

/* 14D0E0: CGameRules_CanHaveAmmo */
BOOL CGameRules_CanHaveAmmo(CHalfLifeMultiplay *self, CBasePlayer *pPlayer, const char *pszAmmoName, int iMaxCarry)
{
    if (!pszAmmoName) return FALSE;
    int iAmmoIndex = CBasePlayer_GetAmmoIndex(pszAmmoName);
    if (iAmmoIndex <= -1) return FALSE;
    int iAmmo = g_fClientSide ? -1 : pPlayer->m_rgAmmo[iAmmoIndex];
    return iAmmo < iMaxCarry;   /* player has room for more of this type of ammo */
}

/* 14D130: CGameRules_GetPlayerSpawnSpot */
edict_t *CGameRules_GetPlayerSpawnSpot(CHalfLifeMultiplay *self, CBasePlayer *pPlayer)
{
    edict_t *pentSpawnSpot = EntSelectSpawnPoint(pPlayer);
    entvars_t *spot = pentSpawnSpot ? VARS(pentSpawnSpot) : NULL;
    float origin[3] = { spot->origin[0], spot->origin[1], (xreal)spot->origin[2] + 1 };
    SetVec(pPlayer->pev->origin, origin);
    SetVec(pPlayer->pev->v_angle, g_vecZero);
    SetVec(pPlayer->pev->velocity, g_vecZero);
    SetVec(pPlayer->pev->angles, spot->angles);
    SetVec(pPlayer->pev->punchangle, g_vecZero);
    pPlayer->pev->fixangle = 1;
    return pentSpawnSpot;
}

/* 14D230: CGameRules_CanHavePlayerItem */
BOOL CGameRules_CanHavePlayerItem(CHalfLifeMultiplay *self, CBasePlayer *pPlayer, CBasePlayerItem *pWeapon)
{
    /* only living players can have items */
    if (pPlayer->pev->deadflag != DEAD_NO) return FALSE;
    const ItemInfo *info = &g_ItemInfoArray[pWeapon->m_iId];
    /* we can't carry anymore ammo for this gun: we can only have the gun if we aren't already carrying one of this type */
    if (info->pszAmmo1 && V_CHalfLifeMultiplay_CanHaveAmmo(self, pPlayer, info->pszAmmo1, info->iMaxAmmo1)) return TRUE;
    /* weapon doesn't use ammo, don't take another if you already have it */
    return !CBasePlayer_HasPlayerItem(pPlayer, pWeapon);
}

/* 14D2B0: CGameRules_RefreshSkillData (load the SkillData struct with the proper values based on the skill level) */
void CGameRules_RefreshSkillData(CHalfLifeMultiplay *self)
{
    int iSkill = (int)g_engfuncs.pfnCVarGetFloat("skill");
    if (iSkill < 1) iSkill = 1;
    else if (iSkill > 3) iSkill = 3;
    gSkillData.iSkillLevel = iSkill;
    g_engfuncs.pfnAlertMessage(AT_CONSOLE, "\nGAME SKILL LEVEL:%d\n", iSkill);
    gSkillData.agruntHealth = GetSkillCvar("sk_agrunt_health");
    gSkillData.agruntDmgPunch = GetSkillCvar("sk_agrunt_dmg_punch");
    gSkillData.apacheHealth = GetSkillCvar("sk_apache_health");
    gSkillData.barneyHealth = GetSkillCvar("sk_barney_health");
    gSkillData.bigmommaHealthFactor = GetSkillCvar("sk_bigmomma_health_factor");
    gSkillData.bigmommaDmgSlash = GetSkillCvar("sk_bigmomma_dmg_slash");
    gSkillData.bigmommaDmgBlast = GetSkillCvar("sk_bigmomma_dmg_blast");
    gSkillData.bigmommaRadiusBlast = GetSkillCvar("sk_bigmomma_radius_blast");
    gSkillData.bullsquidHealth = GetSkillCvar("sk_bullsquid_health");
    gSkillData.bullsquidDmgBite = GetSkillCvar("sk_bullsquid_dmg_bite");
    gSkillData.bullsquidDmgWhip = GetSkillCvar("sk_bullsquid_dmg_whip");
    gSkillData.bullsquidDmgSpit = GetSkillCvar("sk_bullsquid_dmg_spit");
    gSkillData.gargantuaHealth = GetSkillCvar("sk_gargantua_health");
    gSkillData.gargantuaDmgSlash = GetSkillCvar("sk_gargantua_dmg_slash");
    gSkillData.gargantuaDmgFire = GetSkillCvar("sk_gargantua_dmg_fire");
    gSkillData.gargantuaDmgStomp = GetSkillCvar("sk_gargantua_dmg_stomp");
    gSkillData.hassassinHealth = GetSkillCvar("sk_hassassin_health");
    gSkillData.headcrabHealth = GetSkillCvar("sk_headcrab_health");
    gSkillData.headcrabDmgBite = GetSkillCvar("sk_headcrab_dmg_bite");
    gSkillData.hgruntHealth = GetSkillCvar("sk_hgrunt_health");
    gSkillData.hgruntDmgKick = GetSkillCvar("sk_hgrunt_kick");
    gSkillData.hgruntShotgunPellets = GetSkillCvar("sk_hgrunt_pellets");
    gSkillData.hgruntGrenadeSpeed = GetSkillCvar("sk_hgrunt_gspeed");
    gSkillData.houndeyeHealth = GetSkillCvar("sk_houndeye_health");
    gSkillData.houndeyeDmgBlast = GetSkillCvar("sk_houndeye_dmg_blast");
    gSkillData.slaveHealth = GetSkillCvar("sk_islave_health");
    gSkillData.slaveDmgClaw = GetSkillCvar("sk_islave_dmg_claw");
    gSkillData.slaveDmgClawrake = GetSkillCvar("sk_islave_dmg_clawrake");
    gSkillData.slaveDmgZap = GetSkillCvar("sk_islave_dmg_zap");
    gSkillData.ichthyosaurHealth = GetSkillCvar("sk_ichthyosaur_health");
    gSkillData.ichthyosaurDmgShake = GetSkillCvar("sk_ichthyosaur_shake");
    gSkillData.leechHealth = GetSkillCvar("sk_leech_health");
    gSkillData.leechDmgBite = GetSkillCvar("sk_leech_dmg_bite");
    gSkillData.controllerHealth = GetSkillCvar("sk_controller_health");
    gSkillData.controllerDmgZap = GetSkillCvar("sk_controller_dmgzap");
    gSkillData.controllerSpeedBall = GetSkillCvar("sk_controller_speedball");
    gSkillData.controllerDmgBall = GetSkillCvar("sk_controller_dmgball");
    gSkillData.nihilanthHealth = GetSkillCvar("sk_nihilanth_health");
    gSkillData.nihilanthZap = GetSkillCvar("sk_nihilanth_zap");
    gSkillData.scientistHealth = GetSkillCvar("sk_scientist_health");
    gSkillData.snarkHealth = GetSkillCvar("sk_snark_health");
    gSkillData.snarkDmgBite = GetSkillCvar("sk_snark_dmg_bite");
    gSkillData.snarkDmgPop = GetSkillCvar("sk_snark_dmg_pop");
    gSkillData.zombieHealth = GetSkillCvar("sk_zombie_health");
    gSkillData.zombieDmgOneSlash = GetSkillCvar("sk_zombie_dmg_one_slash");
    gSkillData.zombieDmgBothSlash = GetSkillCvar("sk_zombie_dmg_both_slash");
    gSkillData.turretHealth = GetSkillCvar("sk_turret_health");
    gSkillData.miniturretHealth = GetSkillCvar("sk_miniturret_health");
    gSkillData.sentryHealth = GetSkillCvar("sk_sentry_health");
    gSkillData.plrDmgCrowbar = GetSkillCvar("sk_plr_crowbar");
    gSkillData.plrDmg9MM = GetSkillCvar("sk_plr_9mm_bullet");
    gSkillData.plrDmg357 = GetSkillCvar("sk_plr_357_bullet");
    gSkillData.plrDmgMP5 = GetSkillCvar("sk_plr_9mmAR_bullet");
    gSkillData.plrDmgM203Grenade = GetSkillCvar("sk_plr_9mmAR_grenade");
    gSkillData.plrDmgBuckshot = GetSkillCvar("sk_plr_buckshot");
    gSkillData.plrDmgCrossbowClient = GetSkillCvar("sk_plr_xbow_bolt_client");
    gSkillData.plrDmgCrossbowMonster = GetSkillCvar("sk_plr_xbow_bolt_monster");
    gSkillData.plrDmgRPG = GetSkillCvar("sk_plr_rpg");
    gSkillData.plrDmgGauss = GetSkillCvar("sk_plr_gauss");
    gSkillData.plrDmgEgonNarrow = GetSkillCvar("sk_plr_egon_narrow");
    gSkillData.plrDmgEgonWide = GetSkillCvar("sk_plr_egon_wide");
    gSkillData.plrDmgHornet = 7;
    gSkillData.plrDmgHandGrenade = GetSkillCvar("sk_plr_hand_grenade");
    gSkillData.plrDmgSatchel = GetSkillCvar("sk_plr_satchel");
    gSkillData.plrDmgTripmine = GetSkillCvar("sk_plr_tripmine");
    gSkillData.monDmg12MM = GetSkillCvar("sk_12mm_bullet");
    gSkillData.monDmgMP5 = GetSkillCvar("sk_9mmAR_bullet");
    gSkillData.monDmg9MM = GetSkillCvar("sk_9mm_bullet");
    gSkillData.monDmgHornet = GetSkillCvar("sk_hornet_dmg");
    gSkillData.suitchargerCapacity = GetSkillCvar("sk_suitcharger");
    gSkillData.batteryCapacity = GetSkillCvar("sk_battery");
    gSkillData.healthchargerCapacity = GetSkillCvar("sk_healthcharger");
    gSkillData.healthkitCapacity = GetSkillCvar("sk_healthkit");
    gSkillData.scientistHeal = GetSkillCvar("sk_scientist_heal");
    gSkillData.monHead = GetSkillCvar("sk_monster_head");
    gSkillData.monChest = GetSkillCvar("sk_monster_chest");
    gSkillData.monStomach = GetSkillCvar("sk_monster_stomach");
    gSkillData.monLeg = GetSkillCvar("sk_monster_leg");
    gSkillData.monArm = GetSkillCvar("sk_monster_arm");
    gSkillData.plrHead = GetSkillCvar("sk_player_head");
    gSkillData.plrChest = GetSkillCvar("sk_player_chest");
    gSkillData.plrStomach = GetSkillCvar("sk_player_stomach");
    gSkillData.plrLeg = GetSkillCvar("sk_player_leg");
    gSkillData.plrArm = GetSkillCvar("sk_player_arm");
}

/* 14E150: InstallGameRules (instantiate the proper game rules object) */
CHalfLifeMultiplay *InstallGameRules(void)
{
    g_engfuncs.pfnServerCommand("exec game.cfg\n");
    g_engfuncs.pfnServerExecute();
    void *mem;
    if (gpGlobals->deathmatch == 0) {
        mem = malloc(0x2D8);
        return mem ? CHalfLifeTraining_CHalfLifeTraining(mem) : NULL;
    }
    mem = malloc(0x2C0);
    return mem ? CHalfLifeMultiplay_CHalfLifeMultiplay(mem) : NULL;
}

/* 14E210: GetRoundTimeLeft (seconds shown by the round timer) */
float GetRoundTimeLeft(void)
{
    if (!V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules)) return 0;
    CHalfLifeMultiplay *rules = g_pGameRules;
    xreal flRemaining = (xreal)rules->m_iRoundTimeSecs - gpGlobals->time + rules->m_fRoundStartTime;
    return !rules->m_bRoundTerminating && flRemaining > 0 ? flRemaining : 0;
}
