/* hostage_c2.c - CHostage, the scientists of the cs_ maps (decompiled from default.xbe; ReGameDLL hostage.cpp) */
#include "player_c2.h"

enum { FOLLOW, STAND };                                 /* CHostage::m_State */
enum { PTRAVELS_EMPTY, PTRAVELS_SLOPE, PTRAVELS_STEP, PTRAVELS_STEPJUMPABLE };      /* CLocalNav::PathTraversable */
enum { ACT_SMALL_FLINCH = 26, ACT_FLINCH_LEFTARM = 73, ACT_FLINCH_RIGHTARM, ACT_FLINCH_LEFTLEG, ACT_FLINCH_RIGHTLEG };
enum { EVENT_HOSTAGE_USED = 25, EVENT_HOSTAGE_RESCUED };                            /* CBotManager::OnEvent */
#define DHF_HOSTAGE_CTONLY (1 << 21)                    /* "Only CTs can move hostages" has been shown */
#define SF_MONSTER_HITMONSTERCLIP 4
#define FL_MONSTER 0x20
#define FL_MONSTERCLIP 0x800000
#define CLASS_VEHICLE 14
#define SVC_DIRECTOR 51
#define DRC_CMD_EVENT 2
#define FCAP_ACROSS_TRANSITION 2
#define HOSTAGE_STEPSIZE 26.0
#define RESCUEZONE_RADIUS 256
#define SCALED_FAR 9999.0f

GLOBAL(int, g_iHostageNumber);                          /* 552B4C */
GLOBAL(float, m_flStepSize);                            /* 552B30: CHostage::m_flStepSize = sv_stepsize */
GLOBAL(const char *, g_pszHostageModel);                /* 5520C4: the model for all hostages of this map, or NULL */
GLOBAL(cvar_c2_t *, g_psv_gravity);                     /* 552AE0 */

double sqrt(double);
void *EHANDLE_Set(EHANDLE *self, void *entity);
void UTIL_SetOrigin(entvars_t *pev, const float *vecOrigin);
void UTIL_LogPrintf(const char *fmt, ...);
int FClassnameIs(entvars_t *pev, const char *name);
float *Vector_Normalize(const float *vec, float *result);
int LookupActivity(void *pmodel, int activity);
float SetController(void *pmodel, entvars_t *pev, int iController, float flValue);
void CBaseAnimating_DispatchAnimEvents(void *self);
CBasePlayer *GetClassPtr_CBasePlayer(entvars_t *pev);
void CareerTasks_OnHostageRescued(void);
void CHalfLifeTraining_HostageDied(void);
void Broadcast(const char *sentence);
CLocalNav *CLocalNav_CLocalNav(CLocalNav *self, void *pOwner);
void CLocalNav_RequestNav(CHostage *pCaller);
int CLocalNav_SetupPathNodes(CLocalNav *self, int nindex, vec3_t *vecNodes);
int CLocalNav_GetFurthestTraversableNode(CLocalNav *self, const float *vecStartingLoc, vec3_t *vecNodes, int nTotalNodes, int fNoMonsters);
int CLocalNav_FindPath(CLocalNav *self, const float *vecStart, float *vecDest, float flTargetRadius, int fNoMonsters);
int CLocalNav_PathTraversable(CLocalNav *self, const float *vecSource, float *vecDest, int fNoMonsters);
unsigned char CHostage_IsFollowingSomeone(CHostage *self);
CHostage *CHostage_GetClassPtr(entvars_t *pev);

void CHostage_IdleThink(CHostage *self);
void CHostage_Remove(CHostage *self);
void CHostage_DoFollow(CHostage *self);
void CHostage_Wiggle(CHostage *self);
void CHostage_SendHostagePositionMsg(CHostage *self);
void CHostage_SendHostageEventMsg(CHostage *self);
void CHostage_GiveCTTouchBonus(CHostage *self, CBasePlayer *pPlayer);

static inline void VectorCopy(const float *a_, float *b_) { /* Vita: may point into packed Xbox structs */ typedef float __attribute__((aligned(1))) vcf_u; const vcf_u *a = a_; vcf_u *b = b_; b[0] = a[0]; b[1] = a[1]; b[2] = a[2]; }
static inline void VectorSet(float *v, float x, float y, float z) { v[0] = x; v[1] = y; v[2] = z; }
static inline void VectorSubtract(const float *a, const float *b, float *out) { for (int i = 0; i < 3; i++) out[i] = (xreal)a[i] - b[i]; }
static inline xreal Length(const float *v) { return sqrt((xreal)v[2] * v[2] + (xreal)v[1] * v[1] + (xreal)v[0] * v[0]); }
static inline xreal Length2D(const float *v) { return sqrt((xreal)v[1] * v[1] + (xreal)v[0] * v[0]); }
static xreal Distance(const float *a, const float *b)
{
    xreal x = (xreal)a[0] - b[0], y = (xreal)a[1] - b[1], z = (xreal)a[2] - b[2];
    return sqrt(z * z + y * y + x * x);
}
static xreal Distance2D(const float *a, const float *b)
{
    xreal x = (xreal)a[0] - b[0], y = (xreal)a[1] - b[1];
    return sqrt(y * y + x * x);
}
static inline void PRECACHE_SOUND(const char *name) { if (!g_bClientDllCall) g_engfuncs.pfnPrecacheSound(name); }
static inline void PRECACHE_MODEL(const char *name) { if (!g_bClientDllCall) g_engfuncs.pfnPrecacheModel(name); }
static inline void SetBounds(entvars_t *pev) { g_engfuncs.pfnSetSize(ENT(pev), (vec3_t){ -10, -10, 0 }, (vec3_t){ 10, 10, 62 }); }
static CBaseEntity *FollowedEntity(CHostage *self) { return GetClassPtr_CBaseEntity(((CBaseEntity *)EHANDLE_Get(&self->m_hTargetEnt))->pev); }
static inline void ClearHandle(EHANDLE *h) { h->m_pent = NULL; h->m_serialnumber = 0; }

/* 16F100: hostage_entity (monster_scientist too) */
void hostage_entity(entvars_t *pev) { CHostage_GetClassPtr(pev); }

/* 16F600: CHostage_SetActivity */
void CHostage_SetActivity(CHostage *self, int act)
{
    if (self->m_hostageActivity == act) return;
    int sequence = LookupActivity(g_engfuncs.pfnGetModelPtr(ENT(self->pev)), act);
    if (sequence == -1) return;
    if (self->pev->sequence != sequence) {
        /* walking and running change into each other without a jump */
        if (!((self->m_hostageActivity == ACT_WALK || self->m_hostageActivity == ACT_RUN) && (act == ACT_WALK || act == ACT_RUN))) self->pev->frame = 0;
        self->pev->sequence = sequence;
    }
    self->m_hostageActivity = act;
    CBaseAnimating_ResetSequenceInfo(self);
}

/* 16F110: CHostage_Spawn */
void CHostage_Spawn(CHostage *self)
{
    V_CBaseEntity_Precache(self);
    self->pev->classname = MAKE_STRING("hostage_entity");
    self->pev->movetype = MOVETYPE_STEP;
    self->pev->solid = SOLID_SLIDEBOX;
    self->pev->takedamage = 1;
    self->pev->flags |= FL_MONSTER;
    self->pev->deadflag = DEAD_NO;
    self->pev->max_health = 100;
    self->pev->health = self->pev->max_health;
    self->pev->gravity = 1;
    VectorSet(self->pev->view_ofs, 0, 0, 12);
    VectorSet(self->pev->velocity, 0, 0, 0);
    if (self->pev->spawnflags & SF_MONSTER_HITMONSTERCLIP) self->pev->flags |= FL_MONSTERCLIP;
    if (self->pev->skin < 0) self->pev->skin = 0;
    if (!g_bClientDllCall) g_engfuncs.pfnSetModel(ENT(self->pev), STRING(self->pev->model));
    CHostage_SetActivity(self, ACT_IDLE);

    self->m_flNextChange = 0;
    self->m_State = STAND;
    ClearHandle(&self->m_hTargetEnt);
    ClearHandle(&self->m_hStoppedTargetEnt);
    VectorSet(self->m_vPathToFollow[0], 0, 0, 0);
    self->m_flFlinchTime = 0;
    self->m_bRescueMe = FALSE;
    SetBounds(self->pev);

    /* turn the head: bone controller 0 */
    globalvars_t *globals = g_bClientDllCall ? g_pClientGlobals : gpGlobals;
    g_pfnAngleVectors(self->pev->v_angle, globals->v_forward, globals->v_right, globals->v_up);
    float yaw = g_engfuncs.pfnVecToYaw(gpGlobals->v_forward);
    SetController(g_engfuncs.pfnGetModelPtr(ENT(self->pev)), self->pev, 0, yaw);
    g_engfuncs.pfnDropToFloor(ENT(self->pev));

    self->m_pfnThink = CHostage_IdleThink;
    self->pev->nextthink = (xreal)g_engfuncs.pfnRandomFloat(0.1f, 0.2f) + gpGlobals->time;
    self->m_flNextFullThink = (xreal)g_engfuncs.pfnRandomFloat(0.1f, 0.2f) + gpGlobals->time;
    VectorCopy(self->pev->origin, self->m_vStart);
    VectorCopy(self->pev->angles, self->m_vStartAngles);
    VectorSet(self->m_vOldPos, SCALED_FAR, SCALED_FAR, SCALED_FAR);
    self->m_iHostageIndex = ++g_iHostageNumber;
    self->m_flNextRadarTime = (xreal)g_engfuncs.pfnRandomFloat(0, 1) + gpGlobals->time;
    self->nTargetNode = -1;
    self->m_fHasPath = FALSE;
    self->m_flLastPathCheck = -1;
    self->m_flPathAcquired = -1;
    self->m_flPathCheckInterval = 0.1f;
    CLocalNav *nav = malloc(sizeof(CLocalNav));
    self->m_LocalNav = nav ? CLocalNav_CLocalNav(nav, self) : NULL;
    self->m_bStuck = FALSE;
    self->m_flStuckTime = 0;
}

/* 16F510: CHostage_Precache */
void CHostage_Precache(CHostage *self)
{
    if (!self->pev->model) self->pev->model = MAKE_STRING("models/scientist.mdl");
    if (g_pszHostageModel) self->pev->model = MAKE_STRING(g_pszHostageModel);
    PRECACHE_MODEL(STRING(self->pev->model));
    PRECACHE_SOUND("hostage/hos1.wav");
    PRECACHE_SOUND("hostage/hos2.wav");
    PRECACHE_SOUND("hostage/hos3.wav");
    PRECACHE_SOUND("hostage/hos4.wav");
    PRECACHE_SOUND("hostage/hos5.wav");
    PRECACHE_MODEL("sprites/smoke.spr");
}

/* is the hostage near an entity of this class? */
static int IsNearSpot(CHostage *self, const char *classname)
{
    CBaseEntity *pSpot = NULL;
    while ((pSpot = UTIL_FindEntityByClassname(pSpot, classname)))
        if (Distance(pSpot->pev->origin, self->pev->origin) < RESCUEZONE_RADIUS) return TRUE;
    return FALSE;
}

/* the spectators' camera should look at a hostage and the player who did something to him */
static void DirectorEvent(CBasePlayer *player, CHostage *hostage)
{
    MESSAGE_BEGIN(MSG_SPEC, SVC_DIRECTOR, NULL, NULL);
    WRITE_BYTE(9);                              /* command length in bytes */
    WRITE_BYTE(DRC_CMD_EVENT);
    WRITE_SHORT(g_engfuncs.pfnIndexOfEdict(ENT(player->pev)));      /* index number of primary entity */
    WRITE_SHORT(g_engfuncs.pfnIndexOfEdict(ENT(hostage->pev)));     /* index number of secondary entity */
    WRITE_LONG(15);                             /* eventflags (priority and flags) */
    MESSAGE_END();
}

/* the hostage has reached a rescue zone with the player whom he follows */
static void Rescued(CHostage *self, CBasePlayer *pPlayer)
{
    V_CBotManager_OnEvent(TheBots, EVENT_HOSTAGE_RESCUED, pPlayer, NULL);
    if (UTIL_GetLocalPlayer() && ENT(pPlayer->pev) == ENT(UTIL_GetLocalPlayer()->pev)) CareerTasks_OnHostageRescued();
    self->pev->deadflag = DEAD_RESPAWNABLE;
    CBasePlayer_AddAccount(pPlayer, 1000, TRUE);
    edict_t *ed = ENT(pPlayer->pev);
    const char *authId = g_engfuncs.pfnGetPlayerAuthId(ed);
    int userId = g_engfuncs.pfnGetPlayerUserId(ed);
    UTIL_LogPrintf("\"%s<%i><%s><CT>\" triggered \"Rescued_A_Hostage\"\n", STRING(pPlayer->pev->netname), userId, authId);
    CHostage_SendHostageEventMsg(self);
    DirectorEvent(pPlayer, self);
    self->pev->effects |= EF_NODRAW;
    CHostage_Remove(self);
    g_pGameRules->m_iHostagesRescued++;
    V_CHalfLifeMultiplay_CheckWinConditions(g_pGameRules);
    Broadcast("rescued");
}

/* 16F670: CHostage_IdleThink */
void CHostage_IdleThink(CHostage *self)
{
    self->pev->nextthink = gpGlobals->time + (1.0 / 30.0);
    CBaseAnimating_StudioFrameAdvance(self, 0);
    CBaseAnimating_DispatchAnimEvents(self);
    if (self->m_flNextFullThink > gpGlobals->time) return;
    self->m_flNextFullThink = gpGlobals->time + 0.1;

    if (self->pev->deadflag == DEAD_DEAD) {
        g_engfuncs.pfnSetSize(ENT(self->pev), (vec3_t){ 0, 0, 0 }, (vec3_t){ 0, 0, 0 });
        return;
    }
    /* stop to follow a player who is dead or whom he cannot reach */
    if (EHANDLE_IsValid(&self->m_hTargetEnt) && ((self->m_bStuck && (xreal)gpGlobals->time - self->m_flStuckTime > 5) ||
                                                 ((CBaseEntity *)EHANDLE_Get(&self->m_hTargetEnt))->pev->deadflag != DEAD_NO)) {
        self->m_State = STAND;
        ClearHandle(&self->m_hTargetEnt);
        self->m_bStuck = FALSE;
    }
    if (EHANDLE_IsValid(&self->m_hTargetEnt)) {
        CBasePlayer *pPlayer = GetClassPtr_CBasePlayer(((CBaseEntity *)EHANDLE_Get(&self->m_hTargetEnt))->pev);
        if (pPlayer->m_iTeam == CT) {
            if (!g_pGameRules->m_bMapHasRescueZone) {       /* an old map without func_hostage_rescue */
                int bResQ = UTIL_FindEntityByClassname(NULL, "info_hostage_rescue") != NULL;
                if (IsNearSpot(self, "info_hostage_rescue")) self->m_bRescueMe = TRUE;
                if (!bResQ && IsNearSpot(self, "info_player_start")) self->m_bRescueMe = TRUE;
            }
            if (self->m_bRescueMe) Rescued(self, pPlayer);
        }
    }
    CHostage_DoFollow(self);

    if (self->pev->deadflag != DEAD_DEAD && !(self->pev->effects & EF_NODRAW) && gpGlobals->time >= self->m_flNextRadarTime) {
        if (Distance(self->m_vOldPos, self->pev->origin) > 1) {
            VectorCopy(self->pev->origin, self->m_vOldPos);
            if (g_pGameRules->m_flRestartRoundTime == 0) CHostage_SendHostagePositionMsg(self);
        }
        self->m_flNextRadarTime = gpGlobals->time + 1.0;
    }
    if (gpGlobals->time >= self->m_flFlinchTime) {
        if (Length(self->pev->velocity) > 160) CHostage_SetActivity(self, ACT_RUN);
        else if (Length(self->pev->velocity) > 15) CHostage_SetActivity(self, ACT_WALK);
        else CHostage_SetActivity(self, ACT_IDLE);
    }
}

/* 16FC00: CHostage_Remove */
void CHostage_Remove(CHostage *self)
{
    self->pev->movetype = MOVETYPE_NONE;
    self->pev->solid = SOLID_NOT;
    self->pev->takedamage = 0;
    g_engfuncs.pfnSetSize(ENT(self->pev), (vec3_t){ 0, 0, 0 }, (vec3_t){ 0, 0, 0 });
    self->pev->nextthink = -1;
    self->m_flNextFullThink = -1;
}

/* 16FC80: CHostage_RePosition (at the start of a round) */
void CHostage_RePosition(CHostage *self)
{
    self->pev->health = self->pev->max_health;
    self->pev->movetype = MOVETYPE_STEP;
    self->pev->solid = SOLID_SLIDEBOX;
    self->pev->takedamage = 1;
    self->pev->deadflag = DEAD_NO;
    VectorSet(self->pev->velocity, 0, 0, 0);
    VectorCopy(self->m_vStartAngles, self->pev->angles);
    self->pev->effects &= ~EF_NODRAW;
    ClearHandle(&self->m_hTargetEnt);
    ClearHandle(&self->m_hStoppedTargetEnt);
    VectorSet(self->m_vOldPos, SCALED_FAR, SCALED_FAR, SCALED_FAR);
    self->m_bTouched = FALSE;
    self->m_bRescueMe = FALSE;
    self->m_flNextRadarTime = 0;
    if (!g_bClientDllCall) g_engfuncs.pfnSetOrigin(ENT(self->pev), self->m_vStart);
    SetBounds(self->pev);
    g_engfuncs.pfnDropToFloor(ENT(self->pev));
    CHostage_SetActivity(self, ACT_IDLE);
    self->m_pfnThink = CHostage_IdleThink;
    self->pev->nextthink = (xreal)g_engfuncs.pfnRandomFloat(0.1f, 0.2f) + gpGlobals->time;
    self->m_flNextFullThink = (xreal)g_engfuncs.pfnRandomFloat(0.1f, 0.2f) + gpGlobals->time;
    self->m_fHasPath = FALSE;
    self->nTargetNode = -1;
    self->m_flLastPathCheck = -1;
    self->m_flPathAcquired = -1;
    self->m_flPathCheckInterval = 0.1f;
}

/* 170130: CHostage_GetModifiedDamage */
float CHostage_GetModifiedDamage(int nHitGroup, float flDamage)
{
    switch (nHitGroup) {
    case HITGROUP_GENERIC: return flDamage * 1.75;
    case HITGROUP_HEAD: return flDamage * 2.5;
    case HITGROUP_CHEST: return flDamage * 1.5;
    case HITGROUP_STOMACH: return flDamage * 1.75;
    case HITGROUP_LEFTARM:
    case HITGROUP_RIGHTARM: return flDamage * 0.75;
    case HITGROUP_LEFTLEG:
    case HITGROUP_RIGHTLEG: return flDamage * 0.6;
    default: return flDamage * 1.5;
    }
}

/* 1701A0: CHostage_PlayPainSound */
void CHostage_PlayPainSound(CHostage *self)
{
    static const char *const headshot[] = { "player/headshot1.wav", "player/headshot2.wav", "player/headshot3.wav" };
    static const char *const flesh[] = { "player/bhit_flesh-1.wav", "player/bhit_flesh-2.wav", "player/bhit_flesh-3.wav" };
    int sound = g_engfuncs.pfnRandomLong(0, 2);
    EMIT_SOUND_DYN((self->m_LastHitGroup == HITGROUP_HEAD ? headshot : flesh)[sound], ENT(self->pev), CHAN_VOICE, 1, 0.8f, 0, 100);
}

/* 1702E0: CHostage_SetFlinchActivity */
void CHostage_SetFlinchActivity(CHostage *self)
{
    int activity;
    self->m_flFlinchTime = gpGlobals->time + 0.75;
    switch (self->m_LastHitGroup) {
    case HITGROUP_LEFTARM: activity = ACT_FLINCH_LEFTARM; break;
    case HITGROUP_RIGHTARM: activity = ACT_FLINCH_RIGHTARM; break;
    case HITGROUP_LEFTLEG: activity = ACT_FLINCH_LEFTLEG; break;
    case HITGROUP_RIGHTLEG: activity = ACT_FLINCH_RIGHTLEG; break;
    default: activity = ACT_SMALL_FLINCH;
    }
    CHostage_SetActivity(self, activity);
}

/* 1703D0: CHostage_SetDeathActivity */
void CHostage_SetDeathActivity(CHostage *self)
{
    int activity;
    switch (self->m_LastHitGroup) {
    case HITGROUP_CHEST:
    case HITGROUP_RIGHTARM: activity = ACT_DIESIMPLE; break;
    case HITGROUP_LEFTARM:
    case HITGROUP_LEFTLEG: activity = ACT_DIEBACKWARD; break;
    case HITGROUP_STOMACH:
    case HITGROUP_RIGHTLEG: activity = ACT_DIEFORWARD; break;
    default: activity = ACT_DIE_HEADSHOT;       /* generic and head */
    }
    CHostage_SetActivity(self, activity);
}

/* 1704A0: CHostage_AnnounceDeath */
void CHostage_AnnounceDeath(CHostage *self, CBasePlayer *pAttacker)
{
    ClientPrintLine(pAttacker->pev, HUD_PRINTCENTER, "#Killed_Hostage", NULL);
    if (!(pAttacker->m_flDisplayHistory & DHF_HOSTAGE_KILLED)) {
        CBasePlayer_HintMessage(pAttacker, "#Hint_lost_money", FALSE);
        pAttacker->m_flDisplayHistory |= DHF_HOSTAGE_KILLED;
    }
    if (!V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules)) CHalfLifeTraining_HostageDied();
    const char *team = GetTeam(pAttacker->m_iTeam);
    edict_t *ed = ENT(pAttacker->pev);
    const char *authId = g_engfuncs.pfnGetPlayerAuthId(ed);
    int userId = g_engfuncs.pfnGetPlayerUserId(ed);
    UTIL_LogPrintf("\"%s<%i><%s><%s>\" triggered \"Killed_A_Hostage\"\n", STRING(pAttacker->pev->netname), userId, authId, team);
    DirectorEvent(pAttacker, self);
}

/* 16FEC0: CHostage_TakeDamage */
int CHostage_TakeDamage(CHostage *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType)
{
    float flActualDamage = CHostage_GetModifiedDamage(self->m_LastHitGroup, flDamage);
    if (flActualDamage > self->pev->health) flActualDamage = self->pev->health;
    self->pev->health = (xreal)self->pev->health - flActualDamage;
    CHostage_PlayPainSound(self);

    CBasePlayer *pAttacker = NULL;
    if (pevAttacker) {
        CBaseEntity *pAttackingEnt = GetClassPtr_CBaseEntity(pevAttacker);
        if (V_CBaseEntity_Classify(pAttackingEnt) == CLASS_VEHICLE) {
            CBaseEntity *pDriver = ((CFuncVehicle *)pAttackingEnt)->m_pDriver;
            if (pDriver) pevAttacker = pDriver->pev;
        }
        if (V_CBaseEntity_IsPlayer(pAttackingEnt)) pAttacker = GetClassPtr_CBasePlayer(pevAttacker);
    }

    if (self->pev->health > 0) {
        CHostage_SetFlinchActivity(self);
        if (!pAttacker) return FALSE;
        CBasePlayer_AddAccount(pAttacker, -20 * (int)flActualDamage, TRUE);
        ClientPrintLine(pAttacker->pev, HUD_PRINTCENTER, "#Injured_Hostage", NULL);
        if (!(pAttacker->m_flDisplayHistory & DHF_HOSTAGE_INJURED)) {
            CBasePlayer_HintMessage(pAttacker, "#Hint_careful_around_hostages", FALSE);
            pAttacker->m_flDisplayHistory |= DHF_HOSTAGE_INJURED;
        }
        return TRUE;
    }
    self->pev->health = 0;
    self->pev->movetype = MOVETYPE_TOSS;
    self->pev->flags &= ~FL_ONGROUND;
    CHostage_SetDeathActivity(self);
    if (pAttacker) {
        CBasePlayer_AddAccount(pAttacker, 20 * (-25 - (int)flActualDamage), TRUE);
        CHostage_AnnounceDeath(self, pAttacker);
        if (pAttacker->m_iTeam == TERRORIST && (int)g_engfuncs.pfnCVarGetFloat("mp_hostagepenalty")) pAttacker->m_iHostagesKilled++;     /* ApplyHostagePenalty */
    }
    self->pev->takedamage = 0;
    self->pev->deadflag = DEAD_DEAD;
    self->pev->solid = SOLID_NOT;
    V_CHalfLifeMultiplay_CheckWinConditions(g_pGameRules);
    if (g_pGameRules->m_flRestartRoundTime == 0) CHostage_SendHostageEventMsg(self);
    self->pev->nextthink = (xreal)gpGlobals->time + 3;
    self->m_pfnThink = CHostage_Remove;
    return FALSE;
}

/* 170830: CHostage_PlayFollowRescueSound */
void CHostage_PlayFollowRescueSound(CHostage *self)
{
    static const char *const sounds[] = { "hostage/hos1.wav", "hostage/hos2.wav", "hostage/hos3.wav", "hostage/hos4.wav", "hostage/hos5.wav" };
    EMIT_SOUND_DYN(sounds[g_engfuncs.pfnRandomLong(0, 4)], ENT(self->pev), CHAN_VOICE, 1, 0.8f, 0, 100);
}

/* 170630: CHostage_Use */
void CHostage_Use(CHostage *self, CBasePlayer *pActivator, void *pCaller, int useType, float value)
{
    if (!V_CBaseEntity_IsPlayer(pActivator) || self->pev->takedamage == 0) return;
    if (pActivator->m_iTeam != CT) {
        if (!(pActivator->m_flDisplayHistory & DHF_HOSTAGE_CTONLY)) {
            pActivator->m_flDisplayHistory |= DHF_HOSTAGE_CTONLY;
            if (V_CBaseEntity_IsAlive(pActivator)) CBasePlayer_HintMessageOverride(pActivator, "#Only_CT_Can_Move_Hostages");
        }
        return;
    }
    if (gpGlobals->time < self->m_flNextChange) return;
    self->m_flNextChange = (xreal)gpGlobals->time + 1;
    self->m_flPathAcquired = gpGlobals->time;
    if (EHANDLE_Get(&self->m_hTargetEnt) != pActivator) {
        self->m_State = FOLLOW;
        EHANDLE_Set(&self->m_hTargetEnt, pActivator);
        ClearHandle(&self->m_hStoppedTargetEnt);
    } else if (self->m_State == FOLLOW) {
        self->m_State = STAND;
        ClearHandle(&self->m_hTargetEnt);
        EHANDLE_Set(&self->m_hStoppedTargetEnt, pActivator);
    } else
        self->m_State = FOLLOW;

    if (self->m_State == FOLLOW) {
        CHostage_PlayFollowRescueSound(self);
        V_CBotManager_OnEvent(TheBots, EVENT_HOSTAGE_USED, pActivator, NULL);
        ClientPrintLine(pActivator->pev, HUD_PRINTCENTER, "This hostage will now follow you", NULL);
    } else
        ClientPrintLine(pActivator->pev, HUD_PRINTCENTER, "This hostage is no longer following you", NULL);
    CHostage_GiveCTTouchBonus(self, pActivator);
    CBasePlayer_HostageUsed(pActivator, self->m_State == FOLLOW);
}

/* 170930: CHostage_GiveCTTouchBonus */
void CHostage_GiveCTTouchBonus(CHostage *self, CBasePlayer *pPlayer)
{
    if (self->m_bTouched == TRUE) return;
    self->m_bTouched = TRUE;
    g_pGameRules->m_iAccountCT += 100;
    CBasePlayer_AddAccount(pPlayer, 150, TRUE);
    edict_t *ed = ENT(pPlayer->pev);
    const char *authId = g_engfuncs.pfnGetPlayerAuthId(ed);
    int userId = g_engfuncs.pfnGetPlayerUserId(ed);
    UTIL_LogPrintf("\"%s<%i><%s><CT>\" triggered \"Touched_A_Hostage\"\n", STRING(pPlayer->pev->netname), userId, authId);
}

/* 1709A0: CHostage_ObjectCaps */
int CHostage_ObjectCaps(CHostage *self) { return FCAP_ACROSS_TRANSITION | FCAP_MUST_SPAWN | FCAP_ONOFF_USE; }

/* 1709B0: CHostage_Touch (counter-terrorists and other hostages push him away) */
void CHostage_Touch(CHostage *self, CBasePlayer *pOther)
{
    if (V_CBaseEntity_IsPlayer(pOther) == TRUE) {
        if (pOther->m_iTeam != CT) return;
    } else if (!FClassnameIs(pOther->pev, "hostage_entity"))
        return;
    vec3_t push;
    VectorSubtract(self->pev->origin, pOther->pev->origin, push);
    push[2] = 0;
    xreal scale = 1 / Length(push);
    for (int i = 0; i < 3; i++) push[i] = push[i] * scale;
    for (int i = 0; i < 3; i++) self->pev->velocity[i] = (xreal)push[i] * 50 + self->pev->velocity[i];
}

/* 170E30: CHostage_PointAt */
void CHostage_PointAt(CHostage *self, const float *vecLoc)
{
    vec3_t direction, angles;
    self->pev->angles[0] = 0;
    VectorSubtract(vecLoc, self->pev->origin, direction);
    VectorAngles(direction, angles);
    self->pev->angles[1] = angles[1];
    self->pev->angles[2] = 0;
}

/* 170E90: CHostage_MoveToward */
void CHostage_MoveToward(CHostage *self, const float *vecLoc)
{
    CBaseEntity *pFollowing = FollowedEntity(self);
    vec3_t vecMove, vecAng, vecFwd, vecStep, vecDest;
    VectorSubtract(vecLoc, self->pev->origin, vecMove);
    VectorAngles(vecMove, vecAng);
    vecAng[0] = 0;
    vecAng[2] = 0;
    g_engfuncs.pfnAngleVectors(vecAng, vecFwd, NULL, NULL);

    /* one step, or less if the goal is nearer */
    const float *origin = self->pev->origin;
    vecStep[0] = (xreal)vecFwd[0] * m_flStepSize;
    vecStep[1] = (xreal)vecFwd[1] * m_flStepSize;
    xreal distance = Length2D(vecStep), toGoal = Distance2D(vecLoc, origin);
    if (distance > toGoal) distance = toGoal;
    for (int i = 0; i < 3; i++) vecDest[i] = (xreal)(float)(vecFwd[i] * distance) + origin[i];
    int travel = CLocalNav_PathTraversable(self->m_LocalNav, origin, vecDest, FALSE);
    if (travel == PTRAVELS_EMPTY) return;

    xreal flSpeed = 250;
    if (self->pev->flags & FL_ONGROUND) {       /* the nearer to the player the slower */
        vec3_t vecFeet;
        VectorCopy(pFollowing->pev->origin, vecFeet);
        vecFeet[2] = (xreal)vecFeet[2] + pFollowing->pev->mins[2];
        flSpeed = Distance(vecFeet, self->pev->origin);
        if (flSpeed >= 110) flSpeed = flSpeed < 250 ? 300 : 400;
    }
    self->pev->velocity[0] = vecFwd[0] * flSpeed;
    self->pev->velocity[1] = vecFwd[1] * flSpeed;
    if (travel == PTRAVELS_STEPJUMPABLE && self->pev->flags & FL_ONGROUND) self->pev->velocity[2] = 270;       /* jump! */
}

/* 170B10: CHostage_DoFollow */
void CHostage_DoFollow(CHostage *self)
{
    if (!EHANDLE_IsValid(&self->m_hTargetEnt)) return;
    CBaseEntity *pFollowing = FollowedEntity(self);
    self->m_LocalNav->m_pTargetEnt = pFollowing ? ENT(pFollowing->pev) : NULL;
    vec3_t vecDest;
    VectorCopy(pFollowing->pev->origin, vecDest);
    vecDest[2] = (xreal)vecDest[2] + pFollowing->pev->mins[2];
    float flDistToDest = Distance(vecDest, self->pev->origin);
    if (flDistToDest < 80 && (self->m_fHasPath || CLocalNav_PathTraversable(self->m_LocalNav, self->pev->origin, vecDest, TRUE))) return;

    /* time for a new path? */
    if (self->pev->flags & FL_ONGROUND && (xreal)self->m_flPathCheckInterval + self->m_flLastPathCheck < gpGlobals->time &&
        (!self->m_fHasPath || Length2D(pFollowing->pev->velocity) > 1)) {
        self->m_flLastPathCheck = gpGlobals->time;
        CLocalNav_RequestNav(self);
    }
    if (self->m_fHasPath) {
        self->nTargetNode = CLocalNav_GetFurthestTraversableNode(self->m_LocalNav, self->pev->origin, self->vecNodes, self->m_nPathNodes, TRUE);
        if (self->nTargetNode == 0 && Distance2D(self->vecNodes[0], self->pev->origin) < HOSTAGE_STEPSIZE) self->nTargetNode = -1;
        if (self->nTargetNode == -1) {
            self->m_fHasPath = FALSE;
            self->m_flPathCheckInterval = 0.1f;
        }
    }
    if (gpGlobals->time < self->m_flFlinchTime) return;

    if (self->nTargetNode != -1) {
        if (self->pev->flags & FL_ONGROUND) CHostage_PointAt(self, self->vecNodes[self->nTargetNode]);
        if (self->pev->movetype == MOVETYPE_FLY) self->pev->v_angle[0] = -60;       /* on a ladder */
        CHostage_MoveToward(self, self->vecNodes[self->nTargetNode]);
        self->m_bStuck = FALSE;
    } else if (CHostage_IsFollowingSomeone(self) && !self->m_bStuck && flDistToDest > 200) {
        self->m_bStuck = TRUE;
        self->m_flStuckTime = gpGlobals->time;
    }
    if (self->pev->flags & FL_ONGROUND && self->m_flPathAcquired != -1 && self->m_flPathAcquired + 2.0 > gpGlobals->time &&
        (Length2D(self->pev->velocity) < 1.0 || self->nTargetNode == -1))
        CHostage_Wiggle(self);
}

/* 171110: CHostage_NavReady (it is his turn to look for a path) */
void CHostage_NavReady(CHostage *self)
{
    if (!EHANDLE_IsValid(&self->m_hTargetEnt)) return;
    CBaseEntity *pFollowing = FollowedEntity(self);
    vec3_t vecDest;
    VectorCopy(pFollowing->pev->origin, vecDest);
    if (!(pFollowing->pev->flags & FL_ONGROUND)) {      /* he is in the air: go to the point below him */
        TraceResult tr;
        vec3_t vecBelow;
        VectorCopy(pFollowing->pev->origin, vecBelow);
        vecBelow[2] = (xreal)vecBelow[2] - 300;
        if (!g_bClientDllCall) g_engfuncs.pfnTraceHull(vecDest, vecBelow, 1, 1, ENT(pFollowing->pev), &tr);     /* ignore_monsters, human_hull */
        if (tr.fStartSolid || tr.flFraction == 1.0) return;
        VectorCopy(tr.vecEndPos, vecDest);
    }
    vecDest[2] = (xreal)vecDest[2] + pFollowing->pev->mins[2];
    self->m_LocalNav->m_pTargetEnt = ENT(pFollowing->pev);
    int nindexPath = CLocalNav_FindPath(self->m_LocalNav, self->pev->origin, vecDest, 40, TRUE);
    if (nindexPath != -1) {
        self->m_fHasPath = TRUE;
        self->nTargetNode = -1;
        self->m_flPathAcquired = gpGlobals->time;
        self->m_flPathCheckInterval = 0.5f;
        self->m_nPathNodes = CLocalNav_SetupPathNodes(self->m_LocalNav, nindexPath, self->vecNodes);
    } else if (!self->m_fHasPath) {
        xreal flInterval = self->m_flPathCheckInterval + 0.1;
        self->m_flPathCheckInterval = flInterval < 0.5 ? flInterval : 0.5;
    }
}

/* the next living counter-terrorist after pEntity (NULL: the first), or NULL */
static CBaseEntity *NextPlayer(CBaseEntity *pEntity)
{
    edict_t *ed = g_engfuncs.pfnFindEntityByString(pEntity ? ENT(pEntity->pev) : NULL, "classname", "player");
    return FNullEnt(ed) ? NULL : ed->pvPrivateData;
}
static int IsLivingCT(CBaseEntity *pEntity)
{
    if (!V_CBaseEntity_IsPlayer(pEntity) || pEntity->pev->flags == FL_DORMANT) return FALSE;
    CBasePlayer *pPlayer = GetClassPtr_CBasePlayer(pEntity->pev);
    return pPlayer->pev->deadflag == DEAD_NO && pPlayer->m_iTeam == CT;
}

/* 1712E0: CHostage_SendHostagePositionMsg (show him on the radar of the counter-terrorists) */
void CHostage_SendHostagePositionMsg(CHostage *self)
{
    for (CBaseEntity *pEntity = NextPlayer(NULL); pEntity && !FNullEnt(ENT(pEntity->pev)); pEntity = NextPlayer(pEntity)) {
        if (!IsLivingCT(pEntity)) continue;
        MESSAGE_BEGIN(MSG_ONE, gmsgHostagePos, NULL, ENT(pEntity->pev));
        WRITE_BYTE(0);
        WRITE_BYTE(self->m_iHostageIndex);
        for (int i = 0; i < 3; i++) WRITE_COORD(self->pev->origin[i]);
        MESSAGE_END();
    }
}

/* 171420: CHostage_SendHostageEventMsg (take him off the radar) */
void CHostage_SendHostageEventMsg(CHostage *self)
{
    for (CBaseEntity *pEntity = NextPlayer(NULL); pEntity && !FNullEnt(ENT(pEntity->pev)); pEntity = NextPlayer(pEntity)) {
        if (!IsLivingCT(pEntity)) continue;
        MESSAGE_BEGIN(MSG_ONE, gmsgHostageK, NULL, ENT(pEntity->pev));
        WRITE_BYTE(self->m_iHostageIndex);
        MESSAGE_END();
    }
}

/* 171530: CHostage_Wiggle (try to get free: away from everything that is near) */
void CHostage_Wiggle(CHostage *self)
{
    static const vec3_t wiggle_directions[8] = {
        { 50, 0, 0 }, { -50, 0, 0 }, { 0, 50, 0 }, { 0, -50, 0 }, { 50, 50, 0 }, { 50, -50, 0 }, { -50, 50, 0 }, { -50, -50, 0 },
    };
    vec3_t vecPush = { 0, 0, 0 }, dir;
    for (int i = 0; i < 8; i++) {
        vec3_t vecDest;
        for (int j = 0; j < 3; j++) vecDest[j] = (xreal)wiggle_directions[i][j] + self->pev->origin[j];
        if (!CLocalNav_PathTraversable(self->m_LocalNav, self->pev->origin, vecDest, TRUE))
            for (int j = 0; j < 3; j++) vecPush[j] = (xreal)vecPush[j] - wiggle_directions[i][j];
    }
    float y = g_engfuncs.pfnRandomFloat(-3, 3), x = g_engfuncs.pfnRandomFloat(-3, 3);
    vecPush[0] = (xreal)vecPush[0] + x;
    vecPush[1] = (xreal)vecPush[1] + y;
    const float *push = Vector_Normalize(vecPush, dir);
    for (int i = 0; i < 3; i++) self->pev->velocity[i] = (xreal)push[i] * 100 + self->pev->velocity[i];
}

/* 171770: CHostage_PreThink (every frame: climb a step that stops him) */
void CHostage_PreThink(CHostage *self)
{
    float flInterval = gpGlobals->frametime;
    entvars_t *pev = self->pev;
    if (!(pev->flags & FL_ONGROUND) || Length2D(pev->velocity) < 1) return;
    TraceResult tr;
    vec3_t vecSrc, vecDest, dir;
    VectorCopy(pev->origin, vecSrc);
    for (int i = 0; i < 2; i++) vecDest[i] = (xreal)flInterval * pev->velocity[i] + vecSrc[i];
    vecDest[2] = vecSrc[2];
    /* is there something in his way that he cannot walk up? */
    g_engfuncs.pfnTraceMonsterHull(ENT(pev), vecSrc, vecDest, 0, ENT(pev), &tr);
    if (tr.fStartSolid || tr.flFraction == 1.0 || tr.vecPlaneNormal[2] > 0.7) return;
    float flOrigDistX = (xreal)tr.vecEndPos[0] - self->pev->origin[0], flOrigDistY = (xreal)tr.vecEndPos[1] - self->pev->origin[1];

    /* the same a step higher */
    vecSrc[2] = (xreal)vecSrc[2] + m_flStepSize;
    const float *move = Vector_Normalize(self->pev->velocity, dir);
    for (int i = 0; i < 2; i++) vecDest[i] = (xreal)move[i] * 0.1f + vecSrc[i];
    vecDest[2] = vecSrc[2];
    g_engfuncs.pfnTraceMonsterHull(ENT(self->pev), vecSrc, vecDest, 0, ENT(self->pev), &tr);
    if (tr.fStartSolid) return;
    /* and down to the step */
    VectorCopy(tr.vecEndPos, vecSrc);
    VectorCopy(vecSrc, vecDest);
    vecDest[2] = (xreal)vecDest[2] - m_flStepSize;
    g_engfuncs.pfnTraceMonsterHull(ENT(self->pev), vecSrc, vecDest, 0, ENT(self->pev), &tr);
    if (tr.vecPlaneNormal[2] < 0.7) return;
    /* put him on the step if he gets farther there */
    xreal flOrigDist = sqrt((xreal)flOrigDistY * flOrigDistY + (xreal)flOrigDistX * flOrigDistX);
    if (Distance2D(tr.vecEndPos, self->pev->origin) > flOrigDist) {
        vec3_t vecNewOrigin = { self->pev->origin[0], self->pev->origin[1], tr.vecEndPos[2] };
        UTIL_SetOrigin(self->pev, vecNewOrigin);
        self->pev->velocity[2] = (xreal)self->pev->gravity * g_psv_gravity->value * flInterval + self->pev->velocity[2];
    }
}
