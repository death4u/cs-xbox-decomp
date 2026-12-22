/* player_aim_c2.c - CBasePlayer: auto-aim, the status bar ("who am I looking at"), dropping weapons and switching teams (decompiled from
 * default.xbe; ReGameDLL player.cpp.  The auto-aim is the Xbox version with an aim assist that wears off during a burst) */
#include "player_c2.h"
int strcmp(const char *a, const char *b);
char *strcpy(char *to, const char *from);
__SIZE_TYPE__ strlen(const char *s);
double acos(double x);

GLOBAL(cvar_c2_t, cv_sv_assistmindistance);      /* 37C6F0 */
GLOBAL(cvar_c2_t, cv_sv_assistmaxdistance);      /* 37C704 */
GLOBAL(cvar_c2_t, cv_mp_playerid);               /* 37D718: 0 = everybody, 1 = team only, 2 = off */
#define NEXT_EDICT(ed) ((edict_t *)((char *)(ed) + 0x318))   /* sizeof(edict_t) in the engine's array */
#define MAX_ID_RANGE 2048
#define MAX_SPEC_ID_RANGE 8192
enum { SBAR_ID_TARGETTYPE = 1, SBAR_ID_TARGETNAME, SBAR_ID_TARGETHEALTH, SBAR_END };
enum { SBAR_TARGETTYPE_TEAMMATE = 1, SBAR_TARGETTYPE_ENEMY, SBAR_TARGETTYPE_HOSTAGE };
enum { EVENT_BOMB_DROPPED = 18 };
enum { OBS_CHASE_LOCKED = 1, OBS_MAP_CHASE = 6 };

/* UTIL_MakeVectors, inlined */
static void MakeVectors(const float *angles)
{
    globalvars_t *globals = g_bClientDllCall ? g_pClientGlobals : gpGlobals;
    g_pfnAngleVectors(angles, globals->v_forward, globals->v_right, globals->v_up);
}

static void MakeViewVectors(entvars_t *pev)
{
    float angles[3];
    for (int i = 0; i < 3; i++) angles[i] = (xreal)pev->v_angle[i] + pev->punchangle[i];
    MakeVectors(angles);
}

/* 122950: CBasePlayer_GetAutoaimVector: the direction to shoot in */
float *CBasePlayer_GetAutoaimVector(CBasePlayer *self, float *result, float flDelta)
{
    entvars_t *pev = self->pev;
    if (g_bClientDllCall) {
        for (int i = 0; i < 3; i++) result[i] = g_vecZero[i];
        return result;
    }
    if (pev->flags & FL_FAKECLIENT) {
        MakeViewVectors(pev);
    } else {
        float vecSrc[3], angles[3];
        V_CBasePlayer_GetGunPosition(self, vecSrc);
        int oldOnTarget = self->m_fOnTarget;
        CBasePlayer_AutoaimDeflection(vecSrc, self, angles, flDelta);
        if (!V_CHalfLifeMultiplay_AllowAutoTargetCrosshair(g_pGameRules)) self->m_fOnTarget = FALSE;
        if (oldOnTarget != self->m_fOnTarget) V_CBasePlayerItem_UpdateItemInfo(self->m_pActiveItem);
        int shotsFired = 0;
        if (V_CBasePlayerItem_IsWeapon(self->m_pActiveItem)) shotsFired = ((CBasePlayerWeapon *)self->m_pActiveItem)->m_iShotsFired;

        for (int i = 0; i < 2; i++) {
            if (angles[i] > 180) angles[i] -= 360;
            if (angles[i] < -180) angles[i] += 360;
        }
        if (angles[0] > 25) angles[0] = 25;
        else if (angles[0] < -25) angles[0] = -25;
        if (angles[1] > 12) angles[1] = 12;
        else if (angles[1] < -12) angles[1] = -12;

        /* Xbox: the longer the burst the weaker the assistance */
        if (shotsFired > self->m_iAutoaimShotsFired) {
            self->m_flAutoaimScale -= g_engfuncs.pfnCVarGetFloat("sv_aimassistfalloff");
            if (self->m_flAutoaimScale < 0) self->m_flAutoaimScale = 0;
        } else {
            self->m_flAutoaimScale = 1;
        }
        self->m_iAutoaimShotsFired = shotsFired;

        int id = ((CBasePlayerItem *)self->m_pActiveItem)->m_iId;
        int isSniper = id == WEAPON_AWP || id == WEAPON_SCOUT || id == WEAPON_G3SG1 || id == WEAPON_SG550;
        for (int i = 0; i < 3; i++) self->m_vecAutoAim[i] = isSniper ? 0 : angles[i] * self->m_flAutoaimScale;
        for (int i = 0; i < 2; i++) angles[i] = (xreal)pev->v_angle[i] + pev->punchangle[i] + self->m_vecAutoAim[i];
        angles[2] = pev->v_angle[2] + pev->punchangle[2];
        angles[2] += self->m_vecAutoAim[2];
        MakeVectors(angles);
    }
    for (int i = 0; i < 3; i++) result[i] = gpGlobals->v_forward[i];
    return result;
}

/* the auto-aim cone gets narrower in the far half of the range; nothing within the minimum distance */
static float AutoaimLimit(float dist, float flDelta)
{
    float half = cv_sv_assistmaxdistance.value * 0.5;
    if (dist <= cv_sv_assistmindistance.value) return 0;
    if (dist <= half) return flDelta;
    return (1 - ((xreal)dist - half) / half) * flDelta;
}

/* 122C60: CBasePlayer_AutoaimDeflection: the angles from the crosshair to the best target */
float *CBasePlayer_AutoaimDeflection(const float *vecSrc, CBasePlayer *self, float *result, float flDelta)
{
    if (g_bClientDllCall) {
        for (int i = 0; i < 3; i++) result[i] = g_vecZero[i];
        return result;
    }
    edict_t *pEdict = g_engfuncs.pfnPEntityOfEntIndex(1);
    edict_t *bestent = NULL;
    entvars_t *pev = self->pev;
    MakeViewVectors(pev);
    float bestdir[3];
    for (int i = 0; i < 3; i++) bestdir[i] = gpGlobals->v_forward[i];
    float bestdot = flDelta;    /* sic: an angle at first, later the cosine of one */
    self->m_fOnTarget = FALSE;

    for (int i = 1; i < gpGlobals->maxEntities; i++, pEdict = NEXT_EDICT(pEdict)) {
        if (pEdict->free || pEdict->v.takedamage != DAMAGE_AIM || pEdict == ENT(self->pev)) continue;
        if (!V_CHalfLifeMultiplay_ShouldAutoAim(g_pGameRules, self, pEdict)) continue;
        CBaseEntity *pEntity = PRIVATE(pEdict);
        if (!pEntity || !V_CBaseEntity_IsAlive(pEntity)) continue;
        /* don't look through water */
        if (self->pev->waterlevel != 3 && pEntity->pev->waterlevel == 3) continue;
        if (self->pev->waterlevel == 3 && pEntity->pev->waterlevel == 0) continue;

        float target[3], center[3], vec[3], dir[3];
        const float *body = V_CBaseEntity_BodyTarget(pEntity, target, vecSrc);
        for (int k = 0; k < 3; k++) center[k] = body[k];
        for (int k = 0; k < 3; k++) vec[k] = center[k] - vecSrc[k];
        Vector_Normalize(vec, dir);
        float dist = Vector_Length(vec);
        if (dist > cv_sv_assistmaxdistance.value) continue;
        float *forward = gpGlobals->v_forward;
        float dot = (xreal)dir[1] * forward[1] + (xreal)dir[2] * forward[2] + (xreal)dir[0] * forward[0];
        if (dot < 0) continue;
        xreal angle = acos(dot);
        if (angle > AutoaimLimit(dist, flDelta) || angle > bestdot) continue;

        TraceResult tr;
        UTIL_TraceLineIgnoring(vecSrc, center, 0, ENT(self->pev), &tr);
        if (tr.flFraction != 1 && tr.pHit != pEdict) continue;
        if (V_CBaseEntity_IsPlayer(pEntity) && ((CBasePlayer *)pEntity)->m_iTeam == self->m_iTeam) continue;
        bestdot = dot;
        bestent = pEdict;
        for (int k = 0; k < 3; k++) bestdir[k] = dir[k];
    }

    if (!bestent) {
        self->m_pAutoaimTarget = NULL;
        result[0] = result[1] = result[2] = 0;
        return result;
    }
    float angles[3];
    VectorAngles(bestdir, angles);
    pev = self->pev;
    result[0] = -(xreal)angles[0] - pev->punchangle[0] - pev->v_angle[0];
    result[1] = (xreal)angles[1] - pev->punchangle[1] - pev->v_angle[1];
    float roll = angles[2] - pev->punchangle[2];
    result[2] = roll - pev->v_angle[2];
    if (bestent->v.takedamage == DAMAGE_AIM) self->m_fOnTarget = TRUE;
    self->m_pAutoaimTarget = PRIVATE(bestent);
    return result;
}

/* 123140: CBasePlayer_ResetAutoaim */
void CBasePlayer_ResetAutoaim(CBasePlayer *self)
{
    if (g_bClientDllCall) return;
    if (self->m_vecAutoAim[0] != 0 || self->m_vecAutoAim[1] != 0) {
        for (int i = 0; i < 3; i++) self->m_vecAutoAim[i] = 0;
        g_engfuncs.pfnCrosshairAngle(ENT(self->pev), 0, 0);
    }
    self->m_fOnTarget = FALSE;
}

/* 1231D0: CBasePlayer_SetCustomDecalFrames (-1: no custom spray) */
void CBasePlayer_SetCustomDecalFrames(CBasePlayer *self, int nFrames)
{
    if (g_bClientDllCall) return;
    self->m_nCustomSprayFrames = nFrames > 0 && nFrames < 8 ? nFrames : -1;
}

static int HealthPercent(CBaseEntity *pEntity) { return (int)((xreal)pEntity->pev->health / pEntity->pev->max_health * 100); }

/* the crosshair is on another player */
static void StatusBar_Player(CBasePlayer *self, CBasePlayer *pTarget, int *state, char *text)
{
    entvars_t *pev = self->pev;
    int sameTeam = pTarget->m_iTeam == self->m_iTeam;
    state[SBAR_ID_TARGETNAME] = g_engfuncs.pfnIndexOfEdict(ENT(pTarget->pev));
    state[SBAR_ID_TARGETTYPE] = sameTeam ? SBAR_TARGETTYPE_TEAMMATE : SBAR_TARGETTYPE_ENEMY;
    if (sameTeam || pev->iuser1) {
        strcpy(text, cv_mp_playerid.value == 2 && !pev->iuser1 ? " " : "1 %c1: %p2\n2  %h: %i3%%");
        state[SBAR_ID_TARGETHEALTH] = HealthPercent((CBaseEntity *)pTarget);
        if (!(self->m_flDisplayHistory & DHF_FRIEND_SEEN) && !(self->pev->flags & FL_SPECTATOR)) {
            self->m_flDisplayHistory |= DHF_FRIEND_SEEN;
            CBasePlayer_HintMessage(self, "#Hint_spotted_a_friend", FALSE);
        }
    } else {
        strcpy(text, cv_mp_playerid.value == 1 || cv_mp_playerid.value == 2 ? " " : "1 %c1: %p2");
        if (!(self->m_flDisplayHistory & DHF_ENEMY_SEEN)) {
            self->m_flDisplayHistory |= DHF_ENEMY_SEEN;
            CBasePlayer_HintMessage(self, "#Hint_spotted_an_enemy", FALSE);
        }
    }
}

/* the crosshair is on a hostage */
static void StatusBar_Hostage(CBasePlayer *self, CBaseEntity *pHostage, float flFraction, int *state, char *text)
{
    strcpy(text, cv_mp_playerid.value == 2 && !self->pev->iuser1 ? " " : "1 %c1  %h: %i3%%");
    state[SBAR_ID_TARGETTYPE] = SBAR_TARGETTYPE_HOSTAGE;
    state[SBAR_ID_TARGETHEALTH] = HealthPercent(pHostage);
    if (!(self->m_flDisplayHistory & DHF_HOSTAGE_SEEN_FAR) && flFraction > 0.1) {
        self->m_flDisplayHistory |= DHF_HOSTAGE_SEEN_FAR;
        if (self->m_iTeam == TERRORIST) CBasePlayer_HintMessage(self, "#Hint_prevent_hostage_rescue", TRUE);
        else if (self->m_iTeam == CT) CBasePlayer_HintMessage(self, "#Hint_rescue_the_hostages", TRUE);
    } else if (self->m_iTeam == CT && !(self->m_flDisplayHistory & DHF_HOSTAGE_SEEN_NEAR) && flFraction <= 0.1) {
        self->m_flDisplayHistory |= DHF_HOSTAGE_SEEN_NEAR | DHF_HOSTAGE_SEEN_FAR;
        CBasePlayer_HintMessage(self, "#Hint_press_use_so_hostage_will_follow", FALSE);
        Tutorial_FoundHostage();
    }
}

static void KeepStatusBar(CBasePlayer *self, int *state)
{
    if (self->m_flStatusBarDisappearDelay > gpGlobals->time)
        for (int i = 1; i < SBAR_END; i++) state[i] = self->m_izSBarState[i];
}

/* a changed line of the status bar goes to the client; returns whether it did */
static int SendStatusText(CBasePlayer *self, int line, const char *text, char *lastText)
{
    if (strcmp(text, lastText) == 0) return FALSE;
    MESSAGE_BEGIN(MSG_ONE, gmsgStatusText, NULL, ENT(self->pev));
    WRITE_BYTE(line);
    WRITE_STRING(text);
    MESSAGE_END();
    strcpy(lastText, text);
    return TRUE;
}

/* 123200: CBasePlayer_UpdateStatusBar */
void CBasePlayer_UpdateStatusBar(CBasePlayer *self)
{
    int newSBarState[SBAR_END] = { 0 };
    char sbuf0[128], sbuf1[128];
    strcpy(sbuf0, self->m_SbarString0);
    strcpy(sbuf1, self->m_SbarString1);
    edict_t *observed = self->m_hObserverTarget.m_pent;
    int mode = self->pev->iuser1;
    if (observed && observed->serialnumber == self->m_hObserverTarget.m_serialnumber &&
        (mode == OBS_CHASE_LOCKED || mode == OBS_CHASE_FREE || mode == OBS_IN_EYE || mode == OBS_MAP_CHASE)) {
        CBasePlayer *pTarget = UTIL_PlayerByIndex(g_engfuncs.pfnIndexOfEdict(ENT(((CBaseEntity *)EHANDLE_Get(&self->m_hObserverTarget))->pev)));
        if (pTarget && !FNullEnt(ENT(pTarget->pev))) {
            strcpy(sbuf1, "1 %c1: %p2\n2  %h: %i3%%");
            newSBarState[SBAR_ID_TARGETNAME] = g_engfuncs.pfnIndexOfEdict(ENT(pTarget->pev));
            newSBarState[SBAR_ID_TARGETTYPE] = pTarget->m_iTeam == self->m_iTeam ? SBAR_TARGETTYPE_TEAMMATE : SBAR_TARGETTYPE_ENEMY;
            newSBarState[SBAR_ID_TARGETHEALTH] = HealthPercent((CBaseEntity *)pTarget);
        } else {
            KeepStatusBar(self, newSBarState);
        }
        self->m_flStatusBarDisappearDelay = gpGlobals->time + 10.0;
    } else {
        float vecSrc[3], vecEnd[3], range[3];
        TraceResult tr;
        MakeViewVectors(self->pev);
        V_CBaseEntity_EyePosition(self, vecSrc);
        int dist = self->pev->flags & FL_SPECTATOR ? MAX_SPEC_ID_RANGE : MAX_ID_RANGE;
        range[1] = dist * gpGlobals->v_forward[1];
        range[2] = dist * gpGlobals->v_forward[2];
        vecEnd[0] = vecSrc[0] + (xreal)dist * gpGlobals->v_forward[0];
        vecEnd[1] = vecSrc[1] + range[1];
        vecEnd[2] = vecSrc[2] + range[2];
        UTIL_TraceLineIgnoring(vecSrc, vecEnd, 0, ENT(self->pev), &tr);
        if (tr.flFraction == 1) {
            KeepStatusBar(self, newSBarState);
        } else if (!FNullEnt(tr.pHit)) {
            CBaseEntity *pEntity = PRIVATE(tr.pHit);
            if (V_CBaseEntity_Classify(pEntity) == CLASS_PLAYER) StatusBar_Player(self, (CBasePlayer *)pEntity, newSBarState, sbuf1);
            else if (V_CBaseEntity_Classify(pEntity) == CLASS_HUMAN_PASSIVE) StatusBar_Hostage(self, pEntity, tr.flFraction, newSBarState, sbuf1);
            self->m_flStatusBarDisappearDelay = gpGlobals->time + 10.0;
        }
    }

    int bForceResend = SendStatusText(self, 0, sbuf0, self->m_SbarString0);
    bForceResend |= SendStatusText(self, 1, sbuf1, self->m_SbarString1);
    for (int i = 1; i < SBAR_END; i++) {     /* the values are sent again with a new text */
        if (newSBarState[i] == self->m_izSBarState[i] && !bForceResend) continue;
        MESSAGE_BEGIN(MSG_ONE, gmsgStatusValue, NULL, ENT(self->pev));
        WRITE_BYTE(i);
        WRITE_SHORT(newSBarState[i]);
        MESSAGE_END();
        self->m_izSBarState[i] = newSBarState[i];
    }
}

/* the C4 has been dropped: the log and the other terrorists are told */
static void AnnounceBombDrop(CBasePlayer *self, int bForced)
{
    edict_t *client = ENT(self->pev);
    const char *id = g_engfuncs.pfnGetPlayerAuthId(client);
    int userId = g_engfuncs.pfnGetPlayerUserId(client);
    UTIL_LogPrintf("\"%s<%i><%s><TERRORIST>\" triggered \"Dropped_The_Bomb\"\n", STRING(self->pev->netname), userId, id);
    CBaseEntity *pEntity = NULL;
    while ((pEntity = UTIL_FindEntityByClassname(pEntity, "player")) != NULL && !FNullEnt(ENT(pEntity->pev))) {
        if (!V_CBaseEntity_IsPlayer(pEntity) || pEntity->pev->flags == FL_DORMANT) continue;
        CBasePlayer *pOther = GetClassPtr_CBasePlayer(pEntity->pev);
        if (pOther->pev->deadflag != DEAD_NO || pOther->m_iTeam != TERRORIST) continue;
        if (bForced) ClientPrintLine(pOther->pev, HUD_PRINTCENTER, "#Game_bomb_drop", STRING(self->pev->netname));
        MESSAGE_BEGIN(MSG_ONE, gmsgBombDrop, NULL, ENT(pOther->pev));
        WRITE_COORD(self->pev->origin[0]);
        WRITE_COORD(self->pev->origin[1]);
        WRITE_COORD(self->pev->origin[2]);
        MESSAGE_END();
    }
}

/* 123C00: CBasePlayer_DropPlayerItem: throw a weapon away ("" = the active one) in a weapon box */
void CBasePlayer_DropPlayerItem(CBasePlayer *self, const char *pszItemName, int bForced)
{
    if (g_bClientDllCall) return;
    if (!strlen(pszItemName)) pszItemName = NULL;
    if (self->m_bIsVIP) {
        ClientPrintLine(self->pev, HUD_PRINTCENTER, "#Weapon_Cannot_Be_Dropped", NULL);
        return;
    }
    CBasePlayerItem *pWeapon = NULL;
    for (int i = 0; i < MAX_ITEM_TYPES && !pWeapon; i++)
        for (pWeapon = self->m_rgpPlayerItems[i]; pWeapon; pWeapon = pWeapon->m_pNext)
            if (pszItemName ? !strcmp(pszItemName, STRING(pWeapon->pev->classname)) : pWeapon == self->m_pActiveItem) break;
    if (!pWeapon) return;
    if (!V_CBasePlayerItem_CanDrop(pWeapon)) {
        ClientPrintLine(self->pev, HUD_PRINTCENTER, "#Weapon_Cannot_Be_Dropped", NULL);
        return;
    }

    if (pWeapon->m_iId == WEAPON_SHIELDGUN || !strcmp(STRING(pWeapon->pev->classname), "weapon_shieldgun")) {     /* CBasePlayer::RemoveShield */
        self->m_iHideHUD &= ~HIDEHUD_CROSSHAIR;
        self->pev->gamestate = 1;
        self->m_bShieldDrawn = FALSE;
    }
    self->pev->weapons &= ~(1 << pWeapon->m_iId);     /* take the item off the hud */
    V_CHalfLifeMultiplay_GetNextBestWeapon(g_pGameRules, self, pWeapon);
    MakeVectors(self->pev->angles);
    if (V_CBasePlayerItem_iItemSlot(pWeapon) == PRIMARY_WEAPON_SLOT) self->m_bHasPrimary = FALSE;
    if (!strcmp(STRING(pWeapon->pev->classname), "weapon_c4")) {
        self->m_bHasC4 = FALSE;
        self->pev->body = 0;
        CBasePlayer_SetBombIcon(self, FALSE);
        CBasePlayer_SetProgressBarTime(pWeapon->m_pPlayer, 0);
        if (g_pGameRules->m_flRestartRoundTime == 0) AnnounceBombDrop(self, bForced);
    }

    entvars_t *pev = self->pev;
    float origin[3], forwardZ = gpGlobals->v_forward[2] * 10;
    origin[0] = (xreal)gpGlobals->v_forward[0] * 10 + pev->origin[0];
    origin[1] = (xreal)gpGlobals->v_forward[1] * 10 + pev->origin[1];
    origin[2] = forwardZ + pev->origin[2];
    CWeaponBox *pWeaponBox = (CWeaponBox *)CBaseEntity_Create("weaponbox", origin, pev->angles, ENT(pev));
    pWeaponBox->pev->angles[0] = 0;      /* don't let weaponbox tilt */
    pWeaponBox->pev->angles[2] = 0;
    pWeaponBox->m_pfnThink = CWeaponBox_Kill;
    pWeaponBox->pev->nextthink = gpGlobals->time + 300.0f;
    CWeaponBox_PackWeapon(pWeaponBox, pWeapon);
    for (int i = 0; i < 3; i++) pWeaponBox->pev->velocity[i] = gpGlobals->v_forward[i] * 400;

    if (!strcmp(STRING(pWeapon->pev->classname), "weapon_c4")) {
        CCSBotManager_SetLooseBomb(TheBots, (CBaseEntity *)pWeaponBox);
        V_CBotManager_OnEvent(TheBots, EVENT_BOMB_DROPPED, NULL, NULL);
    }
    if (g_ItemInfoArray[pWeapon->m_iId].iFlags & ITEM_FLAG_EXHAUSTIBLE) {     /* drop all the ammo of a grenade */
        int iAmmoIndex = CBasePlayer_GetAmmoIndex(g_ItemInfoArray[pWeapon->m_iId].pszAmmo1);
        if (iAmmoIndex != -1) {
            CWeaponBox_PackAmmo(pWeaponBox, MAKE_STRING(g_ItemInfoArray[pWeapon->m_iId].pszAmmo1), self->m_rgAmmo[iAmmoIndex] > 0);
            self->m_rgAmmo[iAmmoIndex] = 0;
        }
    }
    const char *modelname = GetCSModelName(pWeapon->m_iId);
    if (modelname && !g_bClientDllCall) g_engfuncs.pfnSetModel(ENT(pWeaponBox->pev), modelname);
    EMIT_SOUND_DYN("weapon/dropweapon.wav", ENT(self->pev), CHAN_ITEM, 1, ATTN_NORM, 0, PITCH_NORM);
}

/* 124240: CBasePlayer_HasPlayerItem */
int CBasePlayer_HasPlayerItem(CBasePlayer *self, CBasePlayerItem *pCheckItem)
{
    if (g_bClientDllCall) return FALSE;
    CBasePlayerItem *pItem = self->m_rgpPlayerItems[V_CBasePlayerItem_iItemSlot(pCheckItem)];
    for (; pItem; pItem = pItem->m_pNext)
        if (!strcmp(STRING(pItem->pev->classname), STRING(pCheckItem->pev->classname))) return TRUE;
    return FALSE;
}

/* 1242E0: CBasePlayer_HasNamedPlayerItem */
int CBasePlayer_HasNamedPlayerItem(CBasePlayer *self, const char *pszItemName)
{
    for (int i = 0; i < MAX_ITEM_TYPES; i++)
        for (CBasePlayerItem *pItem = self->m_rgpPlayerItems[i]; pItem; pItem = pItem->m_pNext)
            if (!strcmp(pszItemName, STRING(pItem->pev->classname))) return TRUE;
    return FALSE;
}

static const char *TeamLogName(int team) { return team == TERRORIST ? "TERRORIST" : team == CT ? "CT" : team == SPECTATOR ? "SPECTATOR" : ""; }

/* every model has its counterpart in the other team */
static const char *SwapModel(CBasePlayer *self, int toTeam)
{
    if (toTeam == TERRORIST) {
        switch (self->m_iModelName) {
        case MODEL_URBAN: self->m_iModelName = MODEL_LEET; return "leet";
        case MODEL_GIGN: self->m_iModelName = MODEL_GUERILLA; return "guerilla";
        case MODEL_SAS: self->m_iModelName = MODEL_ARCTIC; return "arctic";
        default: self->m_iModelName = MODEL_TERROR; return "terror";
        }
    }
    switch (self->m_iModelName) {
    case MODEL_TERROR: self->m_iModelName = MODEL_GSG9; return "gsg9";
    case MODEL_LEET: self->m_iModelName = MODEL_URBAN; return "urban";
    case MODEL_ARCTIC: self->m_iModelName = MODEL_SAS; return "sas";
    case MODEL_GUERILLA: self->m_iModelName = MODEL_GIGN; return "gign";
    default: self->m_iModelName = MODEL_URBAN; return "urban";
    }
}

/* 124390: CBasePlayer_SwitchTeam (auto-balance) */
void CBasePlayer_SwitchTeam(CBasePlayer *self)
{
    int oldTeam = self->m_iTeam;
    if (oldTeam == CT || oldTeam == TERRORIST) {
        CHalfLifeMultiplay *rules = g_pGameRules;
        self->m_iTeam = oldTeam == CT ? TERRORIST : CT;
        self->pev->health = (oldTeam == CT ? rules->m_flTerroristHealthScale : rules->m_flCTHealthScale) * 100;
        edict_t *client = ENT(self->pev);
        int oldModel = self->m_iModelName;
        const char *model = SwapModel(self, self->m_iTeam);
        char *infobuffer;
        int index;
        if (self->m_iTeam == CT && (oldModel == MODEL_TERROR || oldModel == MODEL_LEET || oldModel == MODEL_ARCTIC || oldModel == MODEL_GUERILLA)) {
            infobuffer = g_engfuncs.pfnGetInfoKeyBuffer(client);
            index = ENTINDEX_short(self);
        } else {
            index = g_engfuncs.pfnIndexOfEdict(client);
            infobuffer = g_engfuncs.pfnGetInfoKeyBuffer(client);
        }
        g_engfuncs.pfnSetClientKeyValue(index, infobuffer, "model", (char *)model);
    }

    MESSAGE_BEGIN(MSG_ALL, gmsgTeamInfo, NULL, NULL);
    WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(self->pev)));
    WRITE_STRING(self->m_iTeam == CT ? "CT" : self->m_iTeam == TERRORIST ? "TERRORIST" : self->m_iTeam == SPECTATOR ? "SPECTATOR" : "UNASSIGNED");
    MESSAGE_END();
    if (self->m_iTeam != UNASSIGNED) CBasePlayer_SetScoreboardAttributes(self, NULL);
    const char *name = self->pev->netname ? STRING(self->pev->netname) : "";
    if (!*name) name = "<unconnected>";
    ClientPrintAll(HUD_PRINTNOTIFY, self->m_iTeam == TERRORIST ? "#Game_join_terrorist_auto" : "#Game_join_ct_auto", name);

    if (self->m_bHasDefuser) {
        self->m_bHasDefuser = FALSE;
        self->pev->body = 0;
        MESSAGE_BEGIN(MSG_ONE, gmsgStatusIcon, NULL, ENT(self->pev));
        WRITE_BYTE(STATUSICON_HIDE);
        WRITE_STRING("defuser");
        MESSAGE_END();
        CBasePlayer_SetProgressBarTime(self, 0);
        for (int i = 0; i < MAX_ITEM_TYPES; i++) {
            CBasePlayerItem *pItem = self->m_rgpPlayerItems[i];
            self->m_pActiveItem = pItem;
            if (pItem && !strcmp(STRING(pItem->pev->classname), "item_thighpack")) {
                V_CBasePlayerItem_Drop(pItem);
                self->m_rgpPlayerItems[i] = NULL;
            }
        }
    }

    const char *szOldTeam = TeamLogName(oldTeam), *szNewTeam = TeamLogName(self->m_iTeam);
    edict_t *client = ENT(self->pev);
    const char *id = g_engfuncs.pfnGetPlayerAuthId(client);
    int userId = g_engfuncs.pfnGetPlayerUserId(client);
    UTIL_LogPrintf("\"%s<%i><%s><%s>\" joined team \"%s\" (auto)\n", STRING(self->pev->netname), userId, id, szOldTeam, szNewTeam);
    userId = g_engfuncs.pfnGetPlayerUserId(ENT(self->pev));
    GameSession_SetPlayer(g_GameSession, userId, self);
    GameSession_SendPlayerState(g_GameSession, userId, self->m_iTeam, self->pev->deadflag);
    GameSession_PlayerSpawned(g_GameSession, userId);
}
