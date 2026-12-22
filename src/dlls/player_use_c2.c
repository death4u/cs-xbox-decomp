/* player_use_c2.c - CBasePlayer: use key, jumping, score, buying (decompiled from default.xbe; ReGameDLL player.cpp) */
#include "player_c2.h"

static void PlayUseSound(CBasePlayer *self, const char *sample, float volume)
{
    EMIT_SOUND_DYN(sample, ENT(self->pev), CHAN_ITEM, volume, ATTN_NORM, 0, PITCH_NORM);
}

/* 11C9E0: CBasePlayer_FindUseEntity (the usable entity closest to the line of sight) */
CBaseEntity *CBasePlayer_FindUseEntity(CBasePlayer *self)
{
    entvars_t *pev = self->pev;
    CBaseEntity *pObject = NULL, *pClosest = NULL;
    float flMaxDot = 0.7f;
    globalvars_t *globals = g_bClientDllCall ? g_pClientGlobals : gpGlobals;
    g_pfnAngleVectors(pev->v_angle, globals->v_forward, globals->v_right, globals->v_up);
    if (g_bClientDllCall) g_pfnAngleVectors(pev->v_angle, g_pClientGlobals->v_forward, g_pClientGlobals->v_right, g_pClientGlobals->v_up);

    for (;;) {
        edict_t *pent = g_engfuncs.pfnFindEntityInSphere(pObject ? ENT(pObject->pev) : NULL, pev->origin, 64);
        if (FNullEnt(pent) || !(pObject = PRIVATE(pent))) return pClosest;
        if (!(V_CBaseEntity_ObjectCaps(pObject) & (FCAP_IMPULSE_USE | FCAP_CONTINUOUS_USE | FCAP_ONOFF_USE))) continue;
        if (!(V_CBaseEntity_CanBeUsedBy(pObject, self) & 0xFF)) continue;

        /* entities that must be aimed at exactly are measured at the origin, others at the center of the box */
        entvars_t *pevObject = pObject->pev;
        float target[3], eyeToObject[3], halfSize[3], los[3];
        if (V_CBaseEntity_GetUseMinDot(pObject) > 0.7f) for (int i = 0; i < 3; i++) target[i] = pevObject->origin[i];
        else for (int i = 0; i < 3; i++) target[i] = (xreal)pevObject->size[i] * 0.5f + pevObject->absmin[i];
        for (int i = 0; i < 3; i++) eyeToObject[i] = target[i] - ((xreal)pev->origin[i] + pev->view_ofs[i]);
        if (V_CBaseEntity_GetUseMaxDistance(pObject) > 0) {
            float distance = Vector_Length(eyeToObject);
            if (V_CBaseEntity_GetUseMaxDistance(pObject) < distance) continue;
        }

        for (int i = 0; i < 3; i++) halfSize[i] = pevObject->size[i] * 0.5f;
        UTIL_ClampVectorToBox(eyeToObject, halfSize, los);
        const float *forward = (g_bClientDllCall ? g_pClientGlobals : gpGlobals)->v_forward;
        float flDot = (xreal)los[2] * forward[2] + (xreal)los[1] * forward[1] + (xreal)los[0] * forward[0];
        if (V_CBaseEntity_GetUseMinDot(pObject) < flDot && FStrEq(STRING(pevObject->model), "models/w_c4.mdl")) return pObject;   /* the bomb comes first */
        if ((flDot > flMaxDot || !pClosest) && V_CBaseEntity_GetUseMinDot(pObject) < flDot) {
            pClosest = pObject;
            flMaxDot = flDot;
        }
    }
}

/* 11CD10: CBasePlayer_PlayerUse */
void CBasePlayer_PlayerUse(CBasePlayer *self)
{
    entvars_t *pev = self->pev;
    if (g_bClientDllCall || !((pev->button | self->m_afButtonPressed | self->m_afButtonReleased) & IN_USE)) return;

    if (self->m_afButtonPressed & IN_USE) {
        if (EHANDLE_IsValid(&self->m_pTank)) {      /* stop controlling the gun */
            edict_t *tank = self->m_pTank.m_pent;
            V_CBaseEntity_Use(PRIVATE(tank), self, self, USE_OFF, 0);
            self->m_pTank.m_pent = NULL;
            self->m_pTank.m_serialnumber = 0;
            return;
        }
        CBaseEntity *pTrain;
        if (self->m_afPhysicsFlags & PFLAG_ONTRAIN) {      /* let go of the train */
            self->m_afPhysicsFlags &= ~PFLAG_ONTRAIN;
            self->m_iTrain = TRAIN_NEW | TRAIN_OFF;
            pTrain = CBaseEntity_InstanceEdict(pev->groundentity);
            if (pTrain && V_CBaseEntity_Classify(pTrain) == CLASS_VEHICLE) ((CFuncVehicle *)pTrain)->m_pDriver = NULL;
            return;
        }
        pTrain = CBaseEntity_InstanceEdict(pev->groundentity);
        if (pTrain && !(pev->button & IN_JUMP) && (pev->flags & FL_ONGROUND) && (V_CBaseEntity_ObjectCaps(pTrain) & FCAP_DIRECTIONAL_USE) &&
                V_CBaseEntity_OnControls(pTrain, pev)) {
            self->m_afPhysicsFlags |= PFLAG_ONTRAIN;
            self->m_iTrain = TrainSpeed((int)pTrain->pev->speed, pTrain->pev->impulse) | TRAIN_NEW;
            if (V_CBaseEntity_Classify(pTrain) == CLASS_VEHICLE) {
                PlayUseSound(self, "plats/vehicle_ignition.wav", 0.8f);
                ((CFuncVehicle *)pTrain)->m_pDriver = (CBaseEntity *)self;
            } else PlayUseSound(self, "plats/train_use1.wav", 0.8f);
            return;
        }
    }

    CBaseEntity *pObject = CBasePlayer_FindUseEntity(self);
    if (!pObject) {
        if (self->m_afButtonPressed & IN_USE) PlayUseSound(self, "common/wpn_denyselect.wav", 0.4f);
        return;
    }
    int caps = V_CBaseEntity_ObjectCaps(pObject);
    if (self->m_afButtonPressed & IN_USE) PlayUseSound(self, "common/wpn_select.wav", 0.4f);
    if (((pev->button & IN_USE) && (caps & FCAP_CONTINUOUS_USE)) || ((self->m_afButtonPressed & IN_USE) && (caps & (FCAP_IMPULSE_USE | FCAP_ONOFF_USE)))) {
        if (caps & FCAP_CONTINUOUS_USE) self->m_afPhysicsFlags |= PFLAG_USING;
        V_CBaseEntity_Use(pObject, self, self, USE_SET, 1);
        pev->button &= ~IN_RELOAD;      /* the use and reload keys share a button on the Xbox */
    } else if ((self->m_afButtonReleased & IN_USE) && (V_CBaseEntity_ObjectCaps(pObject) & FCAP_ONOFF_USE)) {
        V_CBaseEntity_Use(pObject, self, self, USE_SET, 0);
    }
}

/* 11CFF0: CBasePlayer_HostageUsed */
void CBasePlayer_HostageUsed(CBasePlayer *self, int bStay)
{
    if (!(self->m_flDisplayHistory & DHF_HOSTAGE_USED)) {
        if (self->m_iTeam == TERRORIST) CBasePlayer_HintMessage(self, "#Hint_use_hostage_to_stop_him", FALSE);
        else if (self->m_iTeam == CT) {
            CBasePlayer_HintMessage(self, "#Hint_lead_hostage_to_rescue_point", FALSE);
            if (IsTrainingMap()) ClientUI_Command("open Tutorial_CT_Hostage_Follow");
        }
        self->m_flDisplayHistory |= DHF_HOSTAGE_USED;
    }
    if (!(self->m_flDisplayHistory & DHF_HOSTAGE_CTMOVE) && !bStay && self->m_iTeam == CT) {
        Tutorial_HostageStay();
        self->m_flDisplayHistory |= DHF_HOSTAGE_CTMOVE;
    }
}

/* 11D130: CBasePlayer_Jump */
void CBasePlayer_Jump(CBasePlayer *self)
{
    entvars_t *pev = self->pev;
    if (g_bClientDllCall || (pev->flags & FL_WATERJUMP) || pev->waterlevel >= 2) return;
    if (!(self->m_afButtonPressed & IN_JUMP) || !(pev->flags & FL_ONGROUND) || !pev->groundentity) return;     /* only on the press */
    UTIL_MakeVectors(pev->angles);
    CBasePlayer_SetAnimation(PLAYER_JUMP, self);
    if (((pev->flags & FL_DUCKING) || (self->m_afPhysicsFlags & PFLAG_DUCKING)) && self->m_fLongJump && (pev->button & IN_DUCK) &&
            (xreal)gpGlobals->time - self->m_flDuckTime < 1.0f && Vector_Length(pev->velocity) > 50.0f)
        CBasePlayer_SetAnimation(PLAYER_SUPERJUMP, self);

    /* take over the speed of what the player stands on */
    entvars_t *pevGround = VARS(pev->groundentity);
    if (pevGround->flags & FL_CONVEYOR)
        for (int i = 0; i < 3; i++) pev->velocity[i] = (xreal)pev->velocity[i] + pev->basevelocity[i];
    const char *ground = STRING(pevGround->classname);
    if (FStrEq(ground, "func_tracktrain") || FStrEq(ground, "func_train") || FStrEq(ground, "func_vehicle"))
        for (int i = 0; i < 3; i++) pev->velocity[i] = (xreal)pev->velocity[i] + pevGround->velocity[i];
}

/* 11D2F0: CBasePlayer_Duck */
void CBasePlayer_Duck(CBasePlayer *self)
{
    if (!g_bClientDllCall && (self->pev->button & IN_DUCK)) CBasePlayer_SetAnimation(PLAYER_WALK, self);
}

/* 11D320: CBasePlayer_Classify */
int CBasePlayer_Classify(CBasePlayer *self) { return g_bClientDllCall ? 0 : CLASS_PLAYER; }

/* 11D340: CBasePlayer_AddPoints */
void CBasePlayer_AddPoints(CBasePlayer *self, int score, int bAllowNegativeScore)
{
    entvars_t *pev = self->pev;
    if (g_bClientDllCall) return;
    if (score < 0 && !bAllowNegativeScore) {
        if (pev->frags < 0) return;                      /* can't go more negative */
        if (-score > pev->frags) score = (int)-pev->frags;      /* sum will be 0 */
    }
    pev->frags += (xreal)score;
    MESSAGE_BEGIN(MSG_BROADCAST, gmsgScoreInfo, NULL, NULL);
    WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(pev)));
    WRITE_SHORT((int)pev->frags);
    WRITE_SHORT(self->m_iDeaths);
    WRITE_SHORT(0);
    WRITE_SHORT(self->m_iTeam);
    MESSAGE_END();
}

static void SendWeather(CBasePlayer *self, int type)
{
    MESSAGE_BEGIN(MSG_ONE, gmsgReceiveW, NULL, ENT(self->pev));
    WRITE_BYTE(type);
    MESSAGE_END();
}

/* 11D430: CBasePlayer_SendWeatherInfo */
void CBasePlayer_SendWeatherInfo(CBasePlayer *self)
{
    if (g_bClientDllCall) return;
    CBaseEntity *pPoint = UTIL_FindEntityByClassname(NULL, "env_rain");
    CBaseEntity *pBrush = UTIL_FindEntityByClassname(NULL, "func_rain");
    if (pPoint || pBrush) {
        SendWeather(self, 1);
        return;
    }
    pPoint = UTIL_FindEntityByClassname(NULL, "env_snow");
    pBrush = UTIL_FindEntityByClassname(NULL, "func_snow");
    if (pPoint || pBrush) SendWeather(self, 2);
}

/* 11D530: CBasePlayer_AddPointsToTeam */
void CBasePlayer_AddPointsToTeam(CBasePlayer *self, int score, int bAllowNegativeScore)
{
    if (g_bClientDllCall) return;
    int index = g_engfuncs.pfnIndexOfEdict(ENT(self->pev));
    for (int i = 1; i <= gpGlobals->maxClients; i++) {
        CBasePlayer *pPlayer = UTIL_PlayerByIndex(i);
        if (pPlayer && i != index && V_CHalfLifeMultiplay_PlayerRelationship(g_pGameRules, self, pPlayer) == GR_TEAMMATE)
            V_CBaseEntity_AddPoints(pPlayer, score, bAllowNegativeScore);
    }
}

/* mp_buytime in seconds, at least 15 */
static int GetBuyTime(void)
{
    int buyTime = (int)((xreal)g_engfuncs.pfnCVarGetFloat("mp_buytime") * 60.0f);
    if (buyTime < 15) {
        buyTime = 15;
        g_engfuncs.pfnCVarSetFloat("mp_buytime", 0.25f);
    }
    return buyTime;
}

static int IsBuyTimeOver(CHalfLifeMultiplay *rules, int buyTime) { return (xreal)gpGlobals->time - rules->m_fRoundStartTime > buyTime; }

static void PrintBuyTimeOver(CBasePlayer *self, int buyTime)
{
    sprintf(g_szDtos1, "%d", buyTime);
    ClientPrintLine(self->pev, HUD_PRINTCENTER, "#Cant_buy", g_szDtos1);
}

/* 11D5E0: CBasePlayer_AutoShowBuyMenu (Xbox: opens the buy menu by itself while buying is allowed) */
void CBasePlayer_AutoShowBuyMenu(CBasePlayer *self, int bDisplay)
{
    if (!self->m_bShowBuyMenu) return;
    CHalfLifeMultiplay *rules = g_pGameRules;
    int buyTime = GetBuyTime();
    if (IsBuyTimeOver(rules, buyTime)) {
        if (bDisplay == TRUE) PrintBuyTimeOver(self, buyTime);
        return;
    }
    MESSAGE_BEGIN(MSG_ONE, gmsgSrtBuyMenu, NULL, ENT(self->pev));
    MESSAGE_END();
}

/* 11D6F0: CBasePlayer_CanPlayerBuy */
int CBasePlayer_CanPlayerBuy(CBasePlayer *self, int bDisplay)
{
    if (!V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules)) return self->m_signals.m_flState & SIGNAL_BUY;
    CHalfLifeMultiplay *rules = g_pGameRules;
    int buyTime = GetBuyTime();
    const char *reason;
    if (IsBuyTimeOver(rules, buyTime)) {
        if (bDisplay == TRUE) PrintBuyTimeOver(self, buyTime);
        return FALSE;
    }
    if (self->m_bIsVIP) reason = "#VIP_cant_buy";
    else if (rules->m_bCTCantBuy == TRUE && self->m_iTeam == CT) reason = "#CT_cant_buy";
    else if (rules->m_bTCantBuy == TRUE && self->m_iTeam == TERRORIST) reason = "#Terrorist_cant_buy";
    else return TRUE;
    if (bDisplay == TRUE) ClientPrintLine(self->pev, HUD_PRINTCENTER, reason, NULL);
    return FALSE;
}

/* 11D8E0: PrintHostKicked */
void PrintHostKicked(const char *playerName)
{
    if (g_bClientDllCall) return;
    MESSAGE_BEGIN(MSG_ALL, gmsgTextMsg, NULL, NULL);
    WRITE_BYTE(HUD_PRINTCONSOLE);
    WRITE_STRING("#Game_host_has_kicked");
    if (playerName) WRITE_STRING(playerName);
    MESSAGE_END();
}
