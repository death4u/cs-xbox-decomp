/* player_c2.c - CBasePlayer: messages, damage and death (decompiled from default.xbe; ReGameDLL player.cpp) */
#include "player_c2.h"

GLOBAL(cvar_c2_t, cv_mp_logdetail);              /* 37D63C */

GLOBAL(short, g_sModelIndexRadio);               /* 527D30 */

/* 116AA0: LinkUserMessages */
void LinkUserMessages(void)
{
    if (gmsgCurWeapon) return;
    gmsgCurWeapon = g_engfuncs.pfnRegUserMsg("CurWeapon", 3);
    gmsgGeiger = g_engfuncs.pfnRegUserMsg("Geiger", 1);
    gmsgFlashlight = g_engfuncs.pfnRegUserMsg("Flashlight", 2);
    gmsgFlashBat = g_engfuncs.pfnRegUserMsg("FlashBat", 1);
    gmsgHealth = g_engfuncs.pfnRegUserMsg("Health", 1);
    gmsgDamage = g_engfuncs.pfnRegUserMsg("Damage", 12);
    gmsgBattery = g_engfuncs.pfnRegUserMsg("Battery", 2);
    gmsgTrain = g_engfuncs.pfnRegUserMsg("Train", 1);
    gmsgHudText = g_engfuncs.pfnRegUserMsg("HudText", -1);
    gmsgTextMsg = g_engfuncs.pfnRegUserMsg("TextMsg", -1);
    gmsgWeaponList = g_engfuncs.pfnRegUserMsg("WeaponList", -1);
    gmsgResetHUD = g_engfuncs.pfnRegUserMsg("ResetHUD", 0);
    gmsgInitHUD = g_engfuncs.pfnRegUserMsg("InitHUD", 0);
    gmsgViewMode = g_engfuncs.pfnRegUserMsg("ViewMode", 0);
    gmsgGameTitle = g_engfuncs.pfnRegUserMsg("GameTitle", 1);
    gmsgDeathMsg = g_engfuncs.pfnRegUserMsg("DeathMsg", -1);
    gmsgScoreAttrib = g_engfuncs.pfnRegUserMsg("ScoreAttrib", 2);
    gmsgScoreInfo = g_engfuncs.pfnRegUserMsg("ScoreInfo", 9);
    gmsgTeamInfo = g_engfuncs.pfnRegUserMsg("TeamInfo", -1);
    gmsgTeamScore = g_engfuncs.pfnRegUserMsg("TeamScore", -1);
    gmsgGameMode = g_engfuncs.pfnRegUserMsg("GameMode", 1);
    gmsgMOTD = g_engfuncs.pfnRegUserMsg("MOTD", -1);
    gmsgServerName = g_engfuncs.pfnRegUserMsg("ServerName", -1);
    gmsgAmmoPickup = g_engfuncs.pfnRegUserMsg("AmmoPickup", 2);
    gmsgWeapPickup = g_engfuncs.pfnRegUserMsg("WeapPickup", 1);
    gmsgItemPickup = g_engfuncs.pfnRegUserMsg("ItemPickup", -1);
    gmsgHideWeapon = g_engfuncs.pfnRegUserMsg("HideWeapon", 1);
    gmsgSetFOV = g_engfuncs.pfnRegUserMsg("SetFOV", 1);
    gmsgShowMenu = g_engfuncs.pfnRegUserMsg("ShowMenu", -1);
    gmsgScreenShake = g_engfuncs.pfnRegUserMsg("ScreenShake", 6);
    gmsgScreenFade = g_engfuncs.pfnRegUserMsg("ScreenFade", 10);
    gmsgAmmoX = g_engfuncs.pfnRegUserMsg("AmmoX", 2);
    gmsgSendAudio = g_engfuncs.pfnRegUserMsg("SendAudio", -1);
    gmsgBotRadio = g_engfuncs.pfnRegUserMsg("BotRadio", -1);
    gmsgRoundTime = g_engfuncs.pfnRegUserMsg("RoundTime", 3);
    gmsgMoney = g_engfuncs.pfnRegUserMsg("Money", 5);
    gmsgSrtBuyMenu = g_engfuncs.pfnRegUserMsg("SrtBuyMenu", 0);
    gmsgArmorType = g_engfuncs.pfnRegUserMsg("ArmorType", 1);
    gmsgBlinkAcct = g_engfuncs.pfnRegUserMsg("BlinkAcct", 1);
    gmsgStatusValue = g_engfuncs.pfnRegUserMsg("StatusValue", -1);
    gmsgStatusText = g_engfuncs.pfnRegUserMsg("StatusText", -1);
    gmsgStatusIcon = g_engfuncs.pfnRegUserMsg("StatusIcon", -1);
    gmsgBarTime = g_engfuncs.pfnRegUserMsg("BarTime", 2);
    gmsgReloadSound = g_engfuncs.pfnRegUserMsg("ReloadSound", 2);
    gmsgCrosshair = g_engfuncs.pfnRegUserMsg("Crosshair", 1);
    gmsgNVGToggle = g_engfuncs.pfnRegUserMsg("NVGToggle", 1);
    gmsgRadar = g_engfuncs.pfnRegUserMsg("Radar", 7);
    gmsgSpectator = g_engfuncs.pfnRegUserMsg("Spectator", 2);
    gmsgVGUIMenu = g_engfuncs.pfnRegUserMsg("VGUIMenu", -1);
    gmsgAllowSpec = g_engfuncs.pfnRegUserMsg("AllowSpec", 1);
    gmsgBombDrop = g_engfuncs.pfnRegUserMsg("BombDrop", 6);
    gmsgBombPickup = g_engfuncs.pfnRegUserMsg("BombPickup", 0);
    gmsgClCorpse = g_engfuncs.pfnRegUserMsg("ClCorpse", -1);
    gmsgHostagePos = g_engfuncs.pfnRegUserMsg("HostagePos", 8);
    gmsgHostageK = g_engfuncs.pfnRegUserMsg("HostageK", 1);
    gmsgHLTV = g_engfuncs.pfnRegUserMsg("HLTV", 2);
    gmsgStatShot = g_engfuncs.pfnRegUserMsg("StatShot", 7);
    gmsgStatDcon = g_engfuncs.pfnRegUserMsg("StatDcon", 1);
    gmsgRoundEnd = g_engfuncs.pfnRegUserMsg("RoundEnd", 0);
    gmsgRoundWin = g_engfuncs.pfnRegUserMsg("RoundWin", 3);
    gmsgMatchReset = g_engfuncs.pfnRegUserMsg("MatchReset", 0);
    gmsgReportStats = g_engfuncs.pfnRegUserMsg("ReportStats", 1);
    gmsgReceiveW = g_engfuncs.pfnRegUserMsg("ReceiveW", 1);
    gmsgMapHasBomb = g_engfuncs.pfnRegUserMsg("MapHasBomb", 1);
}

/* 116F60: GetCSModelName */
const char *GetCSModelName(int item_id)
{
    switch (item_id) {
    case WEAPON_P228: return "models/w_p228.mdl";
    case WEAPON_SHIELDGUN: return "models/w_shield.mdl";
    case WEAPON_SCOUT: return "models/w_scout.mdl";
    case WEAPON_HEGRENADE: return "models/w_hegrenade.mdl";
    case WEAPON_XM1014: return "models/w_xm1014.mdl";
    case WEAPON_C4: return "models/w_backpack.mdl";
    case WEAPON_MAC10: return "models/w_mac10.mdl";
    case WEAPON_AUG: return "models/w_aug.mdl";
    case WEAPON_SMOKEGRENADE: return "models/w_smokegrenade.mdl";
    case WEAPON_ELITE: return "models/w_elite.mdl";
    case WEAPON_FIVESEVEN: return "models/w_fiveseven.mdl";
    case WEAPON_UMP45: return "models/w_ump45.mdl";
    case WEAPON_SG550: return "models/w_sg550.mdl";
    case WEAPON_GALIL: return "models/w_galil.mdl";
    case WEAPON_FAMAS: return "models/w_famas.mdl";
    case WEAPON_USP: return "models/w_usp.mdl";
    case WEAPON_GLOCK18: return "models/w_glock18.mdl";
    case WEAPON_AWP: return "models/w_awp.mdl";
    case WEAPON_MP5N: return "models/w_mp5.mdl";
    case WEAPON_M249: return "models/w_m249.mdl";
    case WEAPON_M3: return "models/w_m3.mdl";
    case WEAPON_M4A1: return "models/w_m4a1.mdl";
    case WEAPON_TMP: return "models/w_tmp.mdl";
    case WEAPON_G3SG1: return "models/w_g3sg1.mdl";
    case WEAPON_FLASHBANG: return "models/w_flashbang.mdl";
    case WEAPON_DEAGLE: return "models/w_deagle.mdl";
    case WEAPON_SG552: return "models/w_sg552.mdl";
    case WEAPON_AK47: return "models/w_ak47.mdl";
    case WEAPON_KNIFE: return "models/w_knife.mdl";
    case WEAPON_P90: return "models/w_p90.mdl";
    }
    g_engfuncs.pfnAlertMessage(at_console, "CBasePlayer::PackDeadPlayerItems(): Unhandled item- not creating weaponbox\n");
    return NULL;
}

/* 117110: CBasePlayer_SetPlayerModel */
void CBasePlayer_SetPlayerModel(CBasePlayer *self)
{
    char *infobuffer = g_engfuncs.pfnGetInfoKeyBuffer(ENT(self->pev));
    const char *model = "urban";
    if (self->m_iTeam == CT) {
        switch (self->m_iModelName) {
        case MODEL_GSG9: model = "gsg9"; break;
        case MODEL_GIGN: model = "gign"; break;
        case MODEL_SAS: model = "sas"; break;
        case MODEL_VIP: model = "vip"; break;
        }
    } else if (self->m_iTeam == TERRORIST) {
        switch (self->m_iModelName) {
        case MODEL_LEET: model = "leet"; break;
        case MODEL_ARCTIC: model = "arctic"; break;
        case MODEL_GUERILLA: model = "guerilla"; break;
        default: model = "terror"; break;
        }
    }
    if (!FStrEq(g_engfuncs.pfnInfoKeyValue(infobuffer, "model"), model))
        g_engfuncs.pfnSetClientKeyValue(g_engfuncs.pfnIndexOfEdict(ENT(self->pev)), infobuffer, "model", model);
}

/* 117250: CBasePlayer_Radio */
void CBasePlayer_Radio(CBasePlayer *self, const char *msg_id, const char *msg_verbose, int floodCheck)
{
    if (g_bClientDllCall || !V_CBaseEntity_IsPlayer(self)) return;
    if (floodCheck) {
        if (self->m_flRadioFloodTime != 0 && (xreal)gpGlobals->time - self->m_flRadioFloodTime < 5.0f) return;
        self->m_flRadioFloodTime = gpGlobals->time;
    }
    int gmsgAudio = V_CBasePlayer_IsBot(self) ? gmsgBotRadio : gmsgSendAudio;

    CBaseEntity *pEntity = UTIL_FindEntityByClassname(NULL, "player");
    while (pEntity && !FNullEnt(ENT(pEntity->pev))) {
        if (V_CBaseEntity_IsPlayer(pEntity) && pEntity->pev->flags != FL_DORMANT) {
            CBasePlayer *pPlayer = GetClassPtr_CBasePlayer(pEntity->pev);
            if (pPlayer->pev->deadflag == DEAD_NO && pPlayer->m_iTeam == self->m_iTeam && !pPlayer->m_bIgnoreRadio) {
                if (msg_verbose) {
                    const char *name = STRING(self->pev->netname);
                    if (!g_bClientDllCall) {
                        MESSAGE_BEGIN(MSG_ONE, gmsgTextMsg, NULL, ENT(pEntity->pev));
                        WRITE_BYTE(HUD_PRINTTALK);
                        WRITE_STRING("#Game_radio");
                        if (name) WRITE_STRING(name);
                        WRITE_STRING(msg_verbose);
                        MESSAGE_END();
                    }
                }
                MESSAGE_BEGIN(MSG_ONE, gmsgAudio, NULL, ENT(pEntity->pev));
                WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(self->pev)));
                WRITE_STRING(msg_id);
                MESSAGE_END();
                if (msg_verbose) {   /* the radio icon over the speaker's head */
                    MESSAGE_BEGIN(MSG_ONE, SVC_TEMPENTITY, NULL, ENT(pEntity->pev));
                    WRITE_BYTE(TE_PLAYERATTACHMENT);
                    WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(self->pev)));
                    WRITE_COORD(35);
                    WRITE_SHORT(g_sModelIndexRadio);
                    WRITE_SHORT(15);
                    MESSAGE_END();
                }
            }
        }
        edict_t *pent = g_engfuncs.pfnFindEntityByString(ENT(pEntity->pev), "classname", "player");
        pEntity = FNullEnt(pent) ? NULL : PRIVATE(pent);
    }
}

static void EmitVoice(CBasePlayer *self, const char *sample)
{
    EMIT_SOUND_DYN(sample, ENT(self->pev), CHAN_VOICE, 1.0f, ATTN_NORM, 0, PITCH_NORM);
}

/* 1174D0: CBasePlayer_Pain */
void CBasePlayer_Pain(CBasePlayer *self, int hitgroup, int hasArmour)
{
    int which = g_engfuncs.pfnRandomLong(0, 2);
    if (hitgroup == HITGROUP_HEAD) {
        if (self->m_iKevlar == ARMOR_VESTHELM) EmitVoice(self, "player/bhit_helmet-1.wav");
        else if (which == 0) EmitVoice(self, "player/headshot1.wav");
        else if (which == 1) EmitVoice(self, "player/headshot2.wav");
        else EmitVoice(self, "player/headshot3.wav");
        return;
    }
    if (hitgroup != HITGROUP_LEFTLEG && hitgroup != HITGROUP_RIGHTLEG && hasArmour) {
        EmitVoice(self, "player/bhit_kevlar-1.wav");
        return;
    }
    if (which == 0) EmitVoice(self, "player/bhit_flesh-1.wav");
    else if (which == 1) EmitVoice(self, "player/bhit_flesh-2.wav");
    else EmitVoice(self, "player/bhit_flesh-3.wav");
}

/* 117680: TrainSpeed */
int TrainSpeed(int iSpeed, int iMax)
{
    float fSpeed = (xreal)iSpeed / iMax;
    if (iSpeed < 0) return TRAIN_BACK;
    if (iSpeed == 0) return TRAIN_NEUTRAL;
    if (fSpeed < 0.33) return TRAIN_SLOW;
    if (fSpeed < 0.66) return TRAIN_MEDIUM;
    return TRAIN_FAST;
}

/* 1176E0: CBasePlayer_DeathSound */
void CBasePlayer_DeathSound(CBasePlayer *self)
{
    if (g_bClientDllCall) return;
    switch (g_engfuncs.pfnRandomLong(1, 4)) {
    case 1: EmitVoice(self, "player/die1.wav"); break;
    case 2: EmitVoice(self, "player/die2.wav"); break;
    case 3: EmitVoice(self, "player/die3.wav"); break;
    case 4: EmitVoice(self, "player/death6.wav"); break;
    }
}

/* 1177C0: CBasePlayer_TakeHealth */
int CBasePlayer_TakeHealth(CBasePlayer *self, float flHealth, int bitsDamageType)
{
    if (g_bClientDllCall) return 0;
    return CBaseMonster_TakeHealth((CBaseMonster *)self, flHealth, bitsDamageType);
}

/* 1177E0: CBasePlayer_GetGunPosition */
float *CBasePlayer_GetGunPosition(CBasePlayer *self, float *result)
{
    entvars_t *pev = self->pev;
    if (g_bClientDllCall) return ClientSide_GetGunPosition(result, pev->origin[0], pev->origin[1], pev->origin[2]);
    for (int i = 0; i < 3; i++) result[i] = pev->view_ofs[i] + pev->origin[i];
    return result;
}

/* 117880: CBasePlayer_TraceAttack */
void CBasePlayer_TraceAttack(CBasePlayer *self, entvars_t *pevAttacker, float flDamage, float vecDirX, float vecDirY, float vecDirZ,
                             TraceResult *ptr, int bitsDamageType)
{
    if (g_bClientDllCall) return;
    CBasePlayer *pAttacker = (CBasePlayer *)CBaseEntity_InstanceVars(pevAttacker);
    int bShouldBleed = TRUE, bShouldSpark = FALSE;
    if (g_engfuncs.pfnCVarGetFloat("mp_friendlyfire") == 0 && self->m_iTeam == pAttacker->m_iTeam) bShouldBleed = FALSE;
    entvars_t *pev = self->pev;
    if (pev->takedamage == 0) return;

    self->m_LastHitGroup = ptr->iHitgroup;
    switch (ptr->iHitgroup) {
    case HITGROUP_HEAD:
        if (self->m_iKevlar == ARMOR_VESTHELM) {
            bShouldBleed = FALSE;
            bShouldSpark = TRUE;
        }
        flDamage *= 4.0f;
        if (bShouldBleed) {
            pev->punchangle[0] = flDamage * -0.5;
            if (pev->punchangle[0] < -12.0f) pev->punchangle[0] = -12.0f;
            pev->punchangle[2] = (xreal)g_engfuncs.pfnRandomFloat(-1, 1) * flDamage;
            if (pev->punchangle[2] < -9.0f) pev->punchangle[2] = -9.0f;
            else if (pev->punchangle[2] > 9.0f) pev->punchangle[2] = 9.0f;
        }
        break;
    case HITGROUP_CHEST:
        if (self->m_iKevlar != ARMOR_NONE) bShouldBleed = FALSE;
        else if (bShouldBleed) {
            pev->punchangle[0] = flDamage * -0.1;
            if (pev->punchangle[0] < -4.0f) pev->punchangle[0] = -4.0f;
        }
        break;
    case HITGROUP_STOMACH:
        if (self->m_iKevlar != ARMOR_NONE) bShouldBleed = FALSE;
        flDamage *= 1.25;
        if (bShouldBleed) {
            pev->punchangle[0] = flDamage * -0.1;
            if (pev->punchangle[0] < -4.0f) pev->punchangle[0] = -4.0f;
        }
        break;
    case HITGROUP_LEFTARM:
    case HITGROUP_RIGHTARM:
        if (self->m_iKevlar != ARMOR_NONE) bShouldBleed = FALSE;
        break;
    case HITGROUP_LEFTLEG:
    case HITGROUP_RIGHTLEG:
        flDamage *= 0.75;
        break;
    case HITGROUP_SHIELD:
        EMIT_SOUND_DYN(g_engfuncs.pfnRandomLong(0, 1) ? "weapons/ric_metal-1.wav" : "weapons/ric_metal-2.wav", ENT(pev), CHAN_VOICE, 1.0f, ATTN_NORM, 0, PITCH_NORM);
        UTIL_Sparks(ptr->vecEndPos);
        pev->punchangle[0] = (xreal)g_engfuncs.pfnRandomFloat(-0.15f, 0.15f) * flDamage;
        pev->punchangle[2] = (xreal)g_engfuncs.pfnRandomFloat(-0.15f, 0.15f) * flDamage;
        if (pev->punchangle[0] < 4.0f) pev->punchangle[0] = -4.0f;     /* sic: 4, not -4 */
        if (pev->punchangle[2] < -5.0f) pev->punchangle[2] = -5.0f;
        else if (pev->punchangle[2] > 5.0f) pev->punchangle[2] = 5.0f;
        flDamage = 0;
        bShouldBleed = FALSE;
        break;
    }

    if (bShouldBleed) {
        float vecDir[3] = { vecDirX, vecDirY, vecDirZ }, vecEnd[3];
        CBaseMonster_BloodSplat(ptr->vecEndPos, vecDir, ptr->iHitgroup, flDamage * 5.0f);
        for (int i = 0; i < 3; i++) vecEnd[i] = ptr->vecEndPos[i];
        int color = V_CBaseEntity_BloodColor(self);
        UTIL_BloodDrips(vecEnd, color, flDamage);     /* SpawnBlood */
        V_CBaseEntity_TraceBleed(self, flDamage, vecDirX, vecDirY, vecDirZ, ptr, bitsDamageType);
    } else if (ptr->iHitgroup == HITGROUP_HEAD && bShouldSpark) {      /* helmet: a streak of sparks */
        float normal[3] = { ptr->vecPlaneNormal[0], ptr->vecPlaneNormal[1], ptr->vecPlaneNormal[2] };
        MESSAGE_BEGIN(MSG_PVS, SVC_TEMPENTITY, ptr->vecEndPos, NULL);
        WRITE_BYTE(TE_STREAK_SPLASH);
        WRITE_COORD(ptr->vecEndPos[0]);
        WRITE_COORD(ptr->vecEndPos[1]);
        WRITE_COORD(ptr->vecEndPos[2]);
        WRITE_COORD(normal[0]);
        WRITE_COORD(normal[1]);
        WRITE_COORD(normal[2]);
        WRITE_BYTE(5);
        WRITE_SHORT(22);
        WRITE_SHORT(25);
        WRITE_SHORT(65);
        MESSAGE_END();
    }
    AddMultiDamage(pevAttacker, (CBaseEntity *)self, flDamage, bitsDamageType);
}

/* 117D00: GetKillerWeaponName */
const char *GetKillerWeaponName(entvars_t *pevInflictor, entvars_t *pevKiller)
{
    const char *name = "world";
    if (pevKiller->flags & FL_CLIENT) {
        g_engfuncs.pfnIndexOfEdict(ENT(pevKiller));
        if (pevInflictor) {
            if (pevInflictor == pevKiller) {
                CBasePlayer *pAttacker = (CBasePlayer *)CBaseEntity_InstanceVars(pevKiller);
                if (pAttacker && pAttacker->m_pActiveItem)
                    name = g_ItemInfoArray[((CBasePlayerItem *)pAttacker->m_pActiveItem)->m_iId].pszName;
            } else name = STRING(pevInflictor->classname);
        }
    } else name = STRING(pevInflictor->classname);

    if (strncmp(name, "weapon_", 7) == 0) return name + 7;
    if (strncmp(name, "monster_", 8) == 0) return name + 8;
    if (strncmp(name, "func_", 5) == 0) return name + 5;
    return name;
}

/* 117DC0: LogAttack */
void LogAttack(CBasePlayer *pAttacker, CBasePlayer *pVictim, int teamAttack, int healthHit, int armorHit, int newHealth, int newArmor, const char *weaponName)
{
    int detail = (int)cv_mp_logdetail.value;
    if (!detail || !pAttacker || !pVictim) return;
    if (!(detail & (teamAttack ? LOG_TEAMMATEATTACK : LOG_ENEMYATTACK))) return;
    edict_t *attacker = ENT(pAttacker->pev), *victim = ENT(pVictim->pev);
    const char *victimTeam = GetTeam(pVictim->m_iTeam);
    const char *victimAuth = g_engfuncs.pfnGetPlayerAuthId(victim);
    int victimId = g_engfuncs.pfnGetPlayerUserId(victim);
    const char *victimName = STRING(pVictim->pev->netname), *attackerTeam = GetTeam(pAttacker->m_iTeam);
    const char *attackerAuth = g_engfuncs.pfnGetPlayerAuthId(attacker);
    int attackerId = g_engfuncs.pfnGetPlayerUserId(attacker);
    UTIL_LogPrintf("\"%s<%i><%s><%s>\" attacked \"%s<%i><%s><%s>\" with \"%s\" (damage \"%d\") (damage_armor \"%d\") (health \"%d\") (armor \"%d\")\n",
        STRING(pAttacker->pev->netname), attackerId, attackerAuth, attackerTeam, victimName, victimId, victimAuth, victimTeam,
        weaponName, healthHit, armorHit, newHealth, newArmor);
}

/* the damage event for HLTV and spectators, and the new health for HLTV */
static void TakeDamageMessages(CBasePlayer *self, entvars_t *pevInflictor)
{
    MESSAGE_BEGIN(MSG_SPEC, SVC_DIRECTOR, NULL, NULL);
    WRITE_BYTE(9);
    WRITE_BYTE(DRC_CMD_EVENT);
    WRITE_SHORT(g_engfuncs.pfnIndexOfEdict(ENT(self->pev)));
    WRITE_SHORT(g_engfuncs.pfnIndexOfEdict(ENT(pevInflictor)));
    WRITE_LONG(5);
    MESSAGE_END();
    MESSAGE_BEGIN(MSG_SPEC, gmsgHLTV, NULL, NULL);
    WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(self->pev)));
    WRITE_BYTE((int)(self->pev->health > 0 ? self->pev->health : 0) | 0x80);
    MESSAGE_END();
}

/* damage-over-time countdowns restart for every type of damage taken */
static void ResetTimeBasedDamage(CBasePlayer *self, int bitsDamageType)
{
    for (int i = 0; i < 8; i++)
        if (bitsDamageType & (DMG_PARALYZE << i)) self->m_rgbTimeBasedDamage[i] = 0;
}

/* 117EB0: CBasePlayer_TakeDamage */
int CBasePlayer_TakeDamage(CBasePlayer *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType)
{
    entvars_t *pev = self->pev;
    float flRatio = 0.5f, flBonus = 0.5f, flShieldRatio = 0;
    int bTeamAttack = FALSE, armorHit = 0, damage;
    CBasePlayer *pAttack = NULL;

    if (g_bClientDllCall) return 0;
    if (self->m_LastHitGroup == HITGROUP_SHIELD && !(bitsDamageType & (DMG_EXPLOSION | DMG_BLAST))) return 0;
    if (bitsDamageType & (DMG_EXPLOSION | DMG_BLAST | DMG_FALL)) self->m_LastHitGroup = HITGROUP_GENERIC;
    if (pev->weapons & (1 << WEAPON_SHIELDGUN)) flShieldRatio = 0.2f;
    if (self->m_bIsVIP == TRUE) flRatio = 0.25f;

    if (bitsDamageType & (DMG_EXPLOSION | DMG_BLAST)) {
        if (!V_CBaseEntity_IsAlive(self)) return 0;
        if ((bitsDamageType & DMG_EXPLOSION) && FStrEq(STRING(GetClassPtr_CBaseEntity(pevInflictor)->pev->classname), "grenade")) {
            CGrenade *pGrenade = GetClassPtr_CGrenade(pevInflictor);
            if (g_engfuncs.pfnCVarGetFloat("mp_friendlyfire") != 0) {
                if (pGrenade->m_iTeam == self->m_iTeam) bTeamAttack = TRUE;
                pAttack = (CBasePlayer *)CBaseEntity_InstanceVars(pevAttacker);
            } else if (pGrenade->m_iTeam == self->m_iTeam && VARS(ENT(pev)) != pevAttacker) return 0;
        }
        if (!FNullEnt(ENT(pevInflictor)))
            for (int i = 0; i < 3; i++) self->m_vBlastVector[i] = pev->origin[i] - pevInflictor->origin[i];

        if (pev->armorvalue != 0 && CBasePlayer_IsArmored(self, self->m_LastHitGroup)) {
            xreal flNew = (xreal)flRatio * flDamage;
            float flArmor = (flDamage - flNew) * 0.5f;
            if (flArmor > pev->armorvalue) {     /* more than the armor can take */
                armorHit = (int)flArmor;
                flNew = (xreal)flDamage - pev->armorvalue;
                pev->armorvalue = 0;
            } else {
                int oldArmor = (int)pev->armorvalue;
                pev->armorvalue = (xreal)pev->armorvalue - flArmor;
                armorHit = oldArmor - (int)pev->armorvalue;
            }
            flDamage = flNew;
            if (pev->armorvalue <= 0) self->m_iKevlar = ARMOR_NONE;
            CBasePlayer_Pain(self, self->m_LastHitGroup, TRUE);
        } else CBasePlayer_Pain(self, self->m_LastHitGroup, FALSE);

        damage = (int)flDamage;
        self->m_lastDamageAmount = damage;
        if (damage < pev->health) {
            CBasePlayer_SetAnimation(self, PLAYER_FLINCH);
            CBasePlayer_Pain(self, self->m_LastHitGroup, FALSE);
        } else if (bitsDamageType & DMG_BLAST) self->m_bKilledByBomb = TRUE;
        else if (bitsDamageType & DMG_EXPLOSION) self->m_bKilledByGrenade = TRUE;

        const char *weapon = GetKillerWeaponName(pevInflictor, pevAttacker);
        LogAttack(pAttack, self, bTeamAttack, damage, armorHit, (int)pev->health - damage, (int)pev->armorvalue, weapon);
        int bTookDamage = CBaseMonster_TakeDamage((CBaseMonster *)self, pevInflictor, pevAttacker, damage, bitsDamageType);
        ResetTimeBasedDamage(self, bitsDamageType);
        V_CShotStats_AddHit(g_pShotStats, self, damage);
        TakeDamageMessages(self, pevInflictor);
        g_engfuncs.pfnAlertMessage(at_console, "EXPLOSION DAMAGE\n");
        return bTookDamage;
    }

    CBaseEntity *pAttacker = CBaseEntity_InstanceVars(pevAttacker);
    if (!V_CHalfLifeMultiplay_FPlayerCanTakeDamage(g_pGameRules, self, pAttacker) && !FStrEq(STRING(pevInflictor->classname), "grenade")) return 0;
    if ((bitsDamageType & DMG_BLAST) && V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules)) flBonus = 1.0f;     /* never: handled above */
    if (!V_CBaseEntity_IsAlive(self)) return 0;

    pAttacker = GetClassPtr_CBaseEntity(pevAttacker);
    if (pAttacker && V_CBaseEntity_IsPlayer(pAttacker)) {
        pAttack = GetClassPtr_CBasePlayer(pevAttacker);
        if (pAttack->m_iTeam == self->m_iTeam) {
            if (!(self->m_flDisplayHistory & DHF_FRIEND_INJURED)) {
                self->m_flDisplayHistory |= DHF_FRIEND_INJURED;
                CBasePlayer_HintMessage(pAttack, "#Hint_try_not_to_injure_teammates", FALSE);
            }
            bTeamAttack = TRUE;
            if (pAttack->m_flLastAttackedTeammate + 0.6 < gpGlobals->time) {
                pAttack->m_flLastAttackedTeammate = gpGlobals->time;
                CBaseEntity *pEntity = NULL;
                while ((pEntity = UTIL_FindEntityByClassname(pEntity, "player")) != NULL && !FNullEnt(ENT(pEntity->pev))) {
                    CBasePlayer *pPlayer = GetClassPtr_CBasePlayer(pEntity->pev);
                    if (pPlayer->m_iTeam != self->m_iTeam) continue;
                    const char *name = STRING(pAttack->pev->netname);
                    if (g_bClientDllCall) continue;
                    MESSAGE_BEGIN(MSG_ONE, gmsgTextMsg, NULL, ENT(pPlayer->pev));
                    WRITE_BYTE(HUD_PRINTTALK);
                    WRITE_STRING("#Game_teammate_attack");
                    if (name) WRITE_STRING(name);
                    MESSAGE_END();
                }
            }
        }
        if (pAttack->m_iTeam == self->m_iTeam) flDamage *= 0.35;

        int iGunType = 0;    /* sic: uninitialized in the original without an active item */
        if (pAttack->m_pActiveItem) {     /* armor penetration */
            iGunType = ((CBasePlayerItem *)pAttack->m_pActiveItem)->m_iId;
            flRatio += flShieldRatio;
            switch (iGunType) {
            case WEAPON_AUG:
            case WEAPON_FAMAS:
            case WEAPON_M4A1:
            case WEAPON_SG552: flRatio *= 1.4; break;
            case WEAPON_AWP: flRatio *= 1.95; break;
            case WEAPON_G3SG1: flRatio *= 1.65; break;
            case WEAPON_SG550: flRatio *= 1.45; break;
            case WEAPON_ELITE:
            case WEAPON_GLOCK18: flRatio *= 1.05; break;
            case WEAPON_MAC10: flRatio *= 0.95; break;
            case WEAPON_P228: flRatio *= 1.25; break;
            case WEAPON_SCOUT:
            case WEAPON_KNIFE: flRatio *= 1.7; break;
            case WEAPON_GALIL:
            case WEAPON_AK47: flRatio *= 1.55; break;
            case WEAPON_SHIELDGUN:
            case WEAPON_FIVESEVEN:
            case WEAPON_M249:
            case WEAPON_DEAGLE:
            case WEAPON_P90: flRatio *= 1.5; break;
            }
        }

        int hitgroup = self->m_LastHitGroup;
        if (CBasePlayer_ShouldDoLargeFlinch(self, hitgroup, iGunType)) {
            if (Vector_Length(pev->velocity) < 300.0f) {      /* knock the victim back */
                float direction[3], push[3];
                for (int i = 0; i < 3; i++) direction[i] = pev->origin[i] - pAttack->pev->origin[i];
                Vector_Normalize(direction, push);
                self->m_flVelocityModifier = 0.65f;
                for (int i = 0; i < 3; i++) {
                    push[i] *= 170.0f;
                    pev->velocity[i] += push[i];
                }
            }
            CBasePlayer_SetAnimation(self, PLAYER_LARGE_FLINCH);
        } else {
            self->m_flVelocityModifier = 0.5f;
            self->m_bHighDamage = flDamage > (hitgroup == HITGROUP_HEAD ? 60.0f : 20.0f);
            CBasePlayer_SetAnimation(self, PLAYER_FLINCH);
        }
    }

    self->m_lastDamageAmount = (int)flDamage;
    if (pev->armorvalue != 0 && !(bitsDamageType & (DMG_FALL | DMG_DROWN)) && CBasePlayer_IsArmored(self, self->m_LastHitGroup)) {
        xreal flNew = (xreal)flRatio * flDamage;
        float flArmor = (flDamage - flNew) * flBonus;
        if (flArmor > pev->armorvalue) {
            armorHit = (int)flArmor;
            flNew = flDamage - 1.0f / (xreal)flBonus * pev->armorvalue;
            pev->armorvalue = 0;
        } else {
            int oldArmor = (int)pev->armorvalue;
            if (flArmor < 0) flArmor = 1.0f;
            pev->armorvalue = (xreal)pev->armorvalue - flArmor;
            armorHit = oldArmor - (int)pev->armorvalue;
        }
        flDamage = flNew;
        if (pev->armorvalue <= 0) self->m_iKevlar = ARMOR_NONE;
        CBasePlayer_Pain(self, self->m_LastHitGroup, TRUE);
    } else CBasePlayer_Pain(self, self->m_LastHitGroup, FALSE);

    damage = (int)flDamage;
    const char *weapon = GetKillerWeaponName(pevInflictor, pevAttacker);
    LogAttack(pAttack, self, bTeamAttack, damage, armorHit, (int)pev->health - damage, (int)pev->armorvalue, weapon);
    int bTookDamage = CBaseMonster_TakeDamage((CBaseMonster *)self, pevInflictor, pevAttacker, damage, bitsDamageType);
    ResetTimeBasedDamage(self, bitsDamageType);
    TakeDamageMessages(self, pevInflictor);
    self->m_bitsDamageType |= bitsDamageType;
    self->m_bitsHUDDamage = -1;      /* make the health update the damage display */
    V_CShotStats_AddHit(g_pShotStats, self, damage);
    return bTookDamage;
}
