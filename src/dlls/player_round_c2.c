/* player_round_c2.c - CBasePlayer: joining, dying, respawning, water, account (decompiled from default.xbe; ReGameDLL player.cpp) */
#include "player_c2.h"

GLOBAL(cvar_c2_t, cv_mp_startmoney);             /* 37D650 */

static void EnvironmentDamage(CBasePlayer *self, float damage, int bitsDamageType)
{
    entvars_t *attacker = VARS_EntOffset(0), *inflictor = VARS_EntOffset(0);
    V_CBaseEntity_TakeDamage(self, inflictor, attacker, damage, bitsDamageType);
}

/* 11B340: CBasePlayer_WaterMove */
void CBasePlayer_WaterMove(CBasePlayer *self)
{
    static const char *const swimSounds[4] = { "player/pl_swim1.wav", "player/pl_swim2.wav", "player/pl_swim3.wav", "player/pl_swim4.wav" };
    entvars_t *pev = self->pev;
    if (g_bClientDllCall || pev->movetype == MOVETYPE_NOCLIP || pev->movetype == MOVETYPE_NONE || pev->health < 0) return;

    if (pev->waterlevel != 3) {      /* head above water */
        if (pev->air_finished < gpGlobals->time) EMIT_SOUND_DYN("player/pl_wade1.wav", ENT(pev), CHAN_VOICE, 1.0f, ATTN_NORM, 0, PITCH_NORM);
        else if (pev->air_finished < (xreal)gpGlobals->time + 9.0f) EMIT_SOUND_DYN("player/pl_wade2.wav", ENT(pev), CHAN_VOICE, 1.0f, ATTN_NORM, 0, PITCH_NORM);
        pev->air_finished = gpGlobals->time + 12.0f;
        pev->dmg = 2;
        if (self->m_idrowndmg > self->m_idrownrestored) {    /* give back the health lost to drowning */
            self->m_bitsDamageType |= DMG_DROWNRECOVER;
            self->m_bitsDamageType &= ~DMG_DROWN;
            self->m_rgbTimeBasedDamage[itbd_DrownRecover] = 0;
        }
    } else {
        self->m_bitsDamageType &= ~DMG_DROWNRECOVER;
        self->m_rgbTimeBasedDamage[itbd_DrownRecover] = 0;
        if (pev->air_finished < gpGlobals->time) {     /* drowning */
            if (pev->pain_finished < gpGlobals->time) {
                pev->dmg += 1.0f;
                if (pev->dmg > 5.0f) pev->dmg = 5.0f;
                EnvironmentDamage(self, pev->dmg, DMG_DROWN);
                pev->pain_finished = gpGlobals->time + 1.0f;
                self->m_idrowndmg = (int)((xreal)self->m_idrowndmg + pev->dmg);
            }
        } else self->m_bitsDamageType &= ~DMG_DROWN;
    }

    if (!pev->waterlevel) {
        if (pev->flags & FL_INWATER) pev->flags &= ~FL_INWATER;
        return;
    }

    /* bubbles: more often as the air runs out */
    int air = (int)((xreal)pev->air_finished - gpGlobals->time);
    if (!g_engfuncs.pfnRandomLong(0, 31) && g_engfuncs.pfnRandomLong(0, 11) >= air) {
        unsigned n = g_engfuncs.pfnRandomLong(0, 3);
        if (n < 4) EMIT_SOUND_DYN(swimSounds[n], ENT(pev), CHAN_BODY, 0.8f, ATTN_NORM, 0, PITCH_NORM);
    }
    if (pev->watertype == CONTENTS_LAVA) {
        if (pev->dmgtime < gpGlobals->time) EnvironmentDamage(self, 10 * pev->waterlevel, DMG_BURN);
    } else if (pev->watertype == CONTENTS_SLIME) {
        pev->dmgtime = gpGlobals->time + 1.0f;
        EnvironmentDamage(self, 4 * pev->waterlevel, DMG_ACID);
    }
    if (!(pev->flags & FL_INWATER)) {
        pev->flags |= FL_INWATER;
        pev->dmgtime = 0;
    }
}

/* 11B6E0: CBasePlayer_IsOnLadder */
int CBasePlayer_IsOnLadder(CBasePlayer *self) { return g_bClientDllCall ? FALSE : self->pev->movetype == MOVETYPE_FLY; }

/* 11B710: CBasePlayer_AddAccount */
void CBasePlayer_AddAccount(CBasePlayer *self, int amount, int bTrackChange)
{
    self->m_iAccount += amount;
    if (self->m_iAccount < 0) self->m_iAccount = 0;
    else if (self->m_iAccount > MAX_ACCOUNT) self->m_iAccount = MAX_ACCOUNT;
    MESSAGE_BEGIN(MSG_ONE, gmsgMoney, NULL, ENT(self->pev));
    WRITE_LONG(self->m_iAccount);
    WRITE_BYTE(bTrackChange);
    MESSAGE_END();
}

/* 11B780: CBasePlayer_SyncRoundTimer */
void CBasePlayer_SyncRoundTimer(CBasePlayer *self, int bStart)
{
    float remaining = 0;
    if (V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules)) remaining = CHalfLifeMultiplay_GetRoundRemainingTime(g_pGameRules);
    MESSAGE_BEGIN(MSG_ONE, gmsgRoundTime, NULL, ENT(self->pev));
    WRITE_SHORT((int)remaining < 0 ? 0 : (int)remaining);
    WRITE_BYTE(bStart);
    MESSAGE_END();
}

/* 11B820: ResetMenu */
void ResetMenu(CBasePlayer *player)
{
    MESSAGE_BEGIN(MSG_ONE, gmsgShowMenu, NULL, ENT(player->pev));
    WRITE_SHORT(0);
    WRITE_CHAR(0);
    WRITE_BYTE(0);
    WRITE_STRING("");
    MESSAGE_END();
}

static void MenuPrintPart(CBasePlayer *player, const char *text, int bMore)
{
    MESSAGE_BEGIN(MSG_ONE, gmsgShowMenu, NULL, ENT(player->pev));
    WRITE_SHORT(0xFFFF);
    WRITE_CHAR(-1);
    WRITE_BYTE(bMore);
    WRITE_STRING(text);
    MESSAGE_END();
}

/* 11B870: MenuPrint */
void MenuPrint(CBasePlayer *player, const char *msg)
{
    char part[51];
    while (strlen_(msg) >= 50) {
        strncpy(part, msg, 50);
        part[50] = '\0';
        msg += 50;
        MenuPrintPart(player, part, TRUE);
    }
    MenuPrintPart(player, msg, FALSE);
}

/* 11B960: CBasePlayer_MakeVIP */
void CBasePlayer_MakeVIP(CBasePlayer *self)
{
    self->pev->body = 0;
    self->m_iModelName = MODEL_VIP;
    edict_t *client = ENT(self->pev);
    int index = g_engfuncs.pfnIndexOfEdict(client);
    g_engfuncs.pfnSetClientKeyValue(index, g_engfuncs.pfnGetInfoKeyBuffer(client), "model", "vip");
    client = ENT(self->pev);
    const char *authId = g_engfuncs.pfnGetPlayerAuthId(client);
    UTIL_LogPrintf("\"%s<%i><%s><CT>\" triggered \"Became_VIP\"\n", STRING(self->pev->netname), g_engfuncs.pfnGetPlayerUserId(client), authId);
    self->m_iTeam = CT;
    self->m_bIsVIP = TRUE;
    self->m_bNotKilled = FALSE;
    g_pGameRules->m_pVIP = self;
    g_pGameRules->m_iConsecutiveVIP = 1;
}

/* the player has chosen a team and a model: into the game, or watching until the next round */
static void EnterGame(CBasePlayer *self)
{
    self->m_iMenu = Menu_OFF;
    self->m_bNotKilled = FALSE;
    self->m_iIgnoreGlobalChat = 0;
    self->m_iTeamKills = 0;
    self->m_iFOV = 90;
    self->m_bJustConnected = FALSE;
    V_CBasePlayer_ResetMaxSpeed(self);
    self->m_iJoiningState = JOINED;

    CHalfLifeMultiplay *rules = g_pGameRules;
    if (rules->m_bMapHasEscapeZone == TRUE && self->m_iTeam == CT) {
        self->m_iAccount = 0;
        CheckStartMoney();
        CBasePlayer_AddAccount(self, (int)cv_mp_startmoney.value, TRUE);
    }

    if (V_CHalfLifeMultiplay_FPlayerCanRespawn(g_pGameRules, self)) {
        V_CBaseEntity_Spawn(self);
        V_CHalfLifeMultiplay_CheckWinConditions(rules);
        if (rules->m_flRestartRoundTime == 0 && rules->m_bMapHasBombTarget && !CHalfLifeMultiplay_IsThereABomber() && !CHalfLifeMultiplay_IsThereABomb())
            V_CHalfLifeMultiplay_GiveC4(rules);
        if (self->m_iTeam == TERRORIST) rules->m_iNumEscapers++;
        return;
    }

    entvars_t *pev = self->pev;
    pev->deadflag = DEAD_RESPAWNABLE;
    pev->classname = MAKE_STRING("player");
    pev->flags &= FL_FAKECLIENT | FL_CUSTOMENTITY;
    pev->flags |= FL_CLIENT | FL_SPECTATOR;
    edict_t *pentSpawnSpot = V_CHalfLifeMultiplay_GetPlayerSpawnSpot(rules, self);
    entvars_t *pevSpot = pentSpawnSpot ? VARS(pentSpawnSpot) : NULL;
    CBasePlayer_StartObserver(self, pev->origin[0], pev->origin[1], pev->origin[2], pevSpot->angles[0], pevSpot->angles[1], pevSpot->angles[2]);
    V_CHalfLifeMultiplay_CheckWinConditions(rules);

    MESSAGE_BEGIN(MSG_ALL, gmsgTeamInfo, NULL, NULL);
    WRITE_BYTE(ENTINDEX_Entity(self));
    WRITE_STRING(self->m_iTeam == CT ? "CT" : self->m_iTeam == TERRORIST ? "TERRORIST" : self->m_iTeam == SPECTATOR ? "SPECTATOR" : "UNASSIGNED");
    MESSAGE_END();
    MESSAGE_BEGIN(MSG_ALL, gmsgScoreInfo, NULL, NULL);
    WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(pev)));
    WRITE_SHORT((int)pev->frags);
    WRITE_SHORT(self->m_iDeaths);
    WRITE_SHORT(0);
    WRITE_SHORT(self->m_iTeam);
    MESSAGE_END();
}

/* 11BA20: CBasePlayer_JoiningThink */
void CBasePlayer_JoiningThink(CBasePlayer *self)
{
    entvars_t *pev = self->pev;
    switch (self->m_iJoiningState) {
    case JOINED: return;
    case SHOWLTEXT:
        ResetMenu(self);
        self->m_iJoiningState = SHOWTEAMSELECT;
        MESSAGE_BEGIN(MSG_ONE, gmsgStatusIcon, NULL, ENT(pev));
        WRITE_BYTE(STATUSICON_HIDE);
        WRITE_STRING("defuser");
        MESSAGE_END();
        self->m_bHasDefuser = FALSE;
        self->m_fLastMovement = gpGlobals->time;
        self->m_bMissionBriefing = FALSE;
        break;
    case READINGLTEXT:
        if (self->m_afButtonPressed & (IN_ATTACK | IN_ATTACK2 | IN_JUMP)) {
            self->m_afButtonPressed &= ~(IN_ATTACK | IN_ATTACK2 | IN_JUMP);
            ResetMenu(self);
            self->m_iJoiningState = SHOWTEAMSELECT;
        }
        break;
    case PICKINGTEAM:
    case GETINTOGAME:
        if (self->m_iTeam != UNASSIGNED) {
            EnterGame(self);
            return;
        }
        break;
    }

    /* meanwhile show the map through its trigger_cameras, 6 seconds each */
    if (!self->m_pIntroCamera || !(gpGlobals->time >= self->m_fIntroCamTime)) return;
    self->m_pIntroCamera = UTIL_FindEntityByClassname(self->m_pIntroCamera, "trigger_camera");
    if (!self->m_pIntroCamera) self->m_pIntroCamera = UTIL_FindEntityByClassname(NULL, "trigger_camera");
    edict_t *pent = g_engfuncs.pfnFindEntityByString(NULL, "targetname", STRING(self->m_pIntroCamera->pev->target));
    CBaseEntity *pTarget = FNullEnt(pent) ? NULL : PRIVATE(pent);
    if (!pTarget) {
        self->m_pIntroCamera = NULL;
        return;
    }
    float direction[3], forward[3], angles[3];
    const float *origin = self->m_pIntroCamera->pev->origin;
    for (int i = 0; i < 3; i++) direction[i] = pTarget->pev->origin[i] - origin[i];
    Vector_Normalize(direction, forward);
    VectorAngles(forward, angles);
    angles[0] = -angles[0];
    if (!g_bClientDllCall) g_engfuncs.pfnSetOrigin(ENT(pev), origin);
    for (int i = 0; i < 3; i++) {
        pev->angles[i] = angles[i];
        pev->v_angle[i] = angles[i];
        pev->velocity[i] = g_vecZero[i];
        pev->punchangle[i] = g_vecZero[i];
        pev->view_ofs[i] = g_vecZero[i];
    }
    pev->fixangle = 1;
    self->m_fIntroCamTime = gpGlobals->time + 6.0f;
}

/* 11BF50: CBasePlayer_Disappear (the VIP has escaped: out of the round without dying) */
void CBasePlayer_Disappear(CBasePlayer *self)
{
    entvars_t *pev = self->pev;
    CBasePlayer_DetachTank(self);
    CSound *pSound = CSoundEnt_SoundPointerForIndex(g_engfuncs.pfnIndexOfEdict(ENT(pev)) - 1);
    if (pSound) CSound_Reset(pSound);

    self->m_fSequenceFinished = TRUE;
    pev->modelindex = g_ulModelIndexPlayer;
    pev->view_ofs[0] = 0;
    pev->view_ofs[1] = 0;
    pev->view_ofs[2] = -8;
    pev->deadflag = DEAD_DYING;
    pev->solid = SOLID_NOT;
    pev->flags &= ~FL_ONGROUND;
    self->m_iClientHealth = 0;
    MESSAGE_BEGIN(MSG_ONE, gmsgHealth, NULL, ENT(pev));
    WRITE_BYTE(self->m_iClientHealth);
    MESSAGE_END();
    CBasePlayer_ClearCurWeapon(self);
    CBasePlayer_SendFOV(self, 0);
    V_CHalfLifeMultiplay_CheckWinConditions(g_pGameRules);
    self->m_bNotKilled = FALSE;
    if (self->m_bHasC4 == TRUE) {
        CBasePlayer_DropPlayerItem("weapon_c4", self, TRUE);
        CBasePlayer_SetProgressBarTime(self, 0);
    } else if (self->m_bHasDefuser == TRUE) CBasePlayer_DropDefuser(self);
    BuyZoneIcon_Clear(self);
    self->m_pfnThink = CBasePlayer_PlayerDeathThink;
    pev->nextthink = gpGlobals->time + 0.1;
    pev->angles[0] = 0;
    pev->angles[2] = 0;
}

/* 11C1F0: CBasePlayer_PlayerDeathThink */
void CBasePlayer_PlayerDeathThink(CBasePlayer *self)
{
    entvars_t *pev = self->pev;
    if (g_bClientDllCall || self->m_iJoiningState != JOINED) return;
    if (pev->flags & FL_ONGROUND) {      /* the body slides to a stop */
        float flForward = sqrt((xreal)pev->velocity[0] * pev->velocity[0] + (xreal)pev->velocity[2] * pev->velocity[2] + (xreal)pev->velocity[1] * pev->velocity[1]) - 20.0f;
        if (flForward <= 0) {
            for (int i = 0; i < 3; i++) pev->velocity[i] = g_vecZero[i];
        } else {
            float direction[3];
            Vector_Normalize(pev->velocity, direction);
            for (int i = 0; i < 3; i++) pev->velocity[i] = flForward * direction[i];
        }
    }
    if (CBasePlayer_HasWeapons(self)) CBasePlayer_PackDeadPlayerItems(self);

    if (pev->modelindex && !self->m_fSequenceFinished && pev->deadflag == DEAD_DYING) {
        CBaseAnimating_StudioFrameAdvance(self, 0);
        return;
    }
    /* once the body lies on the ground it stays there */
    if (pev->movetype != MOVETYPE_NONE && (pev->flags & FL_ONGROUND)) pev->movetype = MOVETYPE_NONE;
    if (pev->deadflag == DEAD_DYING) {
        self->m_fDeadTime = gpGlobals->time;
        pev->deadflag = DEAD_DEAD;
    }
    pev->framerate = 0;
    pev->effects |= EF_NOINTERP;
    int fAnyButtonDown = pev->button & ~IN_SCORE;

    if (V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules) && self->m_fDeadTime + (xreal)3.0f < gpGlobals->time && !(self->m_afPhysicsFlags & PFLAG_OBSERVER)) {
        CopyToBodyQue(self);
        CBasePlayer_StartDeathCam(self);
    }

    if (pev->deadflag == DEAD_DEAD && self->m_iTeam != UNASSIGNED && self->m_iTeam != SPECTATOR) {
        pev->movetype = MOVETYPE_NONE;
        if (fAnyButtonDown) return;
        if (V_CHalfLifeMultiplay_FPlayerCanRespawn(g_pGameRules, self)) {
            pev->deadflag = DEAD_RESPAWNABLE;
            if (V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules)) V_CHalfLifeMultiplay_CheckWinConditions(g_pGameRules);
        }
        pev->nextthink = gpGlobals->time + 0.1;
    } else if (pev->deadflag == DEAD_RESPAWNABLE) {
        respawn(pev, FALSE);
        pev->button = 0;
        pev->nextthink = -1;
    }
}

/* 11C460: CBasePlayer_RoundRespawn */
void CBasePlayer_RoundRespawn(CBasePlayer *self)
{
    if (self->m_bJustKilledTeammate == TRUE && g_engfuncs.pfnCVarGetFloat("mp_tkpunish") != 0) {
        self->m_bJustKilledTeammate = FALSE;
        g_engfuncs.pfnClientCommand(ENT(self->pev), "kill\n");
        self->m_bPunishedForTK = TRUE;
    }

    if (self->m_iMenu != Menu_ChooseAppearance) {      /* respawn(pev) */
        if (gpGlobals->coop != 0 || gpGlobals->deathmatch != 0) V_CBaseEntity_Spawn(GetClassPtr_CBasePlayer(self->pev));
        else if (self->pev->deadflag > DEAD_NO) g_engfuncs.pfnServerCommand("reload\n");
        self->pev->button = 0;
        self->pev->nextthink = -1;
    }

    /* put a drawn shield away */
    if (CBasePlayer_HasShield(self)) {
        for (int i = 0; i < 6; i++) {
            for (CBasePlayerWeapon *pWeapon = self->m_rgpPlayerItems[i]; pWeapon; pWeapon = pWeapon->m_pNext) {
                if (FStrEq(STRING(pWeapon->pev->classname), "weapon_shieldgun") && (pWeapon->m_iWeaponState & WPNSTATE_SHIELD_DRAWN))
                    V_CBasePlayerWeapon_SecondaryAttack(pWeapon);
            }
        }
    }

    /* take the best weapon in hand (SwitchWeapon) */
    for (int i = 1; i <= 3; i++) {
        CBasePlayerItem *pWeapon = self->m_rgpPlayerItems[i];
        if (!pWeapon) continue;
        if (!g_bClientDllCall && V_CBasePlayerItem_CanDeploy(pWeapon)) {
            CBasePlayer_ResetAutoaim(self);
            if (self->m_pActiveItem) V_CBasePlayerItem_Holster(self->m_pActiveItem, 0);
            self->m_pActiveItem = pWeapon;
            V_CBasePlayerItem_Deploy(pWeapon);
            if (pWeapon->m_pPlayer) V_CBasePlayer_ResetMaxSpeed(pWeapon->m_pPlayer);
        }
        break;
    }
    self->m_iWeaponsLeft = (int)cv_mp_maxplayerweapons.value;
    g_iTeamWeaponsLeft[0] = g_iTeamWeaponsLeft[1] = (int)cv_mp_maxteamweapons.value;
}

/* 11C670: CBasePlayer_CanBuyMoreWeapons (Xbox: mp_maxplayerweapons, mp_maxteamweapons; 0 = no limit) */
byte CBasePlayer_CanBuyMoreWeapons(CBasePlayer *self)
{
    if (cv_mp_maxplayerweapons.value != 0 && self->m_iWeaponsLeft < 1) return FALSE;
    if ((self->m_iTeam == TERRORIST || self->m_iTeam == CT) && cv_mp_maxteamweapons.value != 0 && g_iTeamWeaponsLeft[self->m_iTeam - 1] < 1) return FALSE;
    return TRUE;
}

/* 11C6D0: CBasePlayer_CountWeaponPurchase */
void CBasePlayer_CountWeaponPurchase(CBasePlayer *self)
{
    self->m_iWeaponsLeft--;
    if (self->m_iTeam == TERRORIST || self->m_iTeam == CT) g_iTeamWeaponsLeft[self->m_iTeam - 1]--;
}

/* 11C6F0: CBasePlayer_StartDeathCam */
void CBasePlayer_StartDeathCam(CBasePlayer *self)
{
    entvars_t *pev = self->pev;
    if (g_bClientDllCall) return;
    if (pev->view_ofs[0] == g_vecZero[0] && pev->view_ofs[1] == g_vecZero[1] && pev->view_ofs[2] == g_vecZero[2]) return;     /* already watching */
    CBasePlayer_StartObserver(self, pev->origin[0], pev->origin[1], pev->origin[2], pev->angles[0], pev->angles[1], pev->angles[2]);
}

/* 11C780: CBasePlayer_StartObserver */
void CBasePlayer_StartObserver(CBasePlayer *self, float posX, float posY, float posZ, float viewX, float viewY, float viewZ)
{
    entvars_t *pev = self->pev;
    float origin[3] = { posX, posY, posZ };
    if (g_bClientDllCall) return;
    MESSAGE_BEGIN(MSG_PAS, SVC_TEMPENTITY, pev->origin, NULL);
    WRITE_BYTE(TE_KILLPLAYERATTACHMENTS);
    WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(pev)));
    MESSAGE_END();
    if (self->m_pActiveItem) V_CBasePlayerItem_Holster(self->m_pActiveItem, 0);
    CBasePlayer_DetachTank(self);
    CBasePlayer_ClearCurWeapon(self);
    CBasePlayer_SendFOV(self, 0);

    self->m_iHideHUD = HIDEHUD_WEAPONS | HIDEHUD_HEALTH;
    self->m_afPhysicsFlags |= PFLAG_OBSERVER;
    pev->effects = EF_NODRAW;
    for (int i = 0; i < 3; i++) pev->view_ofs[i] = g_vecZero[i];
    pev->v_angle[0] = viewX;
    pev->v_angle[1] = viewY;
    pev->v_angle[2] = viewZ;
    for (int i = 0; i < 3; i++) pev->angles[i] = pev->v_angle[i];
    pev->fixangle = 1;
    pev->solid = SOLID_NOT;
    pev->takedamage = 0;
    pev->movetype = MOVETYPE_NONE;
    g_engfuncs.pfnSetOrigin(ENT(pev), origin);
    self->m_afPhysicsFlags &= ~PFLAG_DUCKING;
    pev->flags &= ~FL_DUCKING;
    pev->health = 1;

    self->m_iObserverC4State = 0;
    self->m_bObserverHasDefuser = FALSE;
    self->m_iObserverWeapon = 0;
    self->m_flNextObserverInput = 0;
    pev->iuser1 = 0;
    CBasePlayer_Observer_SetMode(self, self->m_iObserverLastMode);
    V_CBasePlayer_ResetMaxSpeed(self);
    MESSAGE_BEGIN(MSG_ALL, gmsgSpectator, NULL, NULL);
    WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(pev)));
    WRITE_BYTE(1);
    MESSAGE_END();
}
