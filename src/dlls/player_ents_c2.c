/* player_ents_c2.c - the small entities of player.cpp (dead HEV suits, player_weaponstrip, player_loadsaved, info_intermission) and the
 * GetClassPtr functions of the file (decompiled from default.xbe; ReGameDLL player.cpp) */
#include "basedll_c22.h"
GLOBAL(void *, vtbl_CBasePlayer[]);              /* 3460F8 */
GLOBAL(void *, vtbl_CGrenade[]);                 /* 346560 */
GLOBAL(void *, vtbl_CBaseEntity[]);              /* 346460 */
GLOBAL(void *, vtbl_CStripWeapons[]);            /* 346360 */
GLOBAL(void *, vtbl_CSprayCan[]);                /* 346260 */
GLOBAL(void *, vtbl_CDeadHEV[]);                 /* 345FB0 */
GLOBAL(void *, vtbl_CInfoIntermission[]);        /* 345DB0 */
GLOBAL(void *, vtbl_CRevertSaved[]);             /* 345CB0 */
GLOBAL(const char *, CDeadHEV_m_szPoses[4]);     /* 37BD58: "deadback", "deadsitting", "deadstomach", "deadtable" */
GLOBAL(TYPEDESCRIPTION, CRevertSaved_m_SaveData[2]);     /* 37BD68: m_messageTime, m_loadTime */
GLOBAL(TYPEDESCRIPTION, CBaseEntity_m_SaveData[5]);
void CRevertSaved_MessageThink(CRevertSaved *self);
void CRevertSaved_LoadThink(CRevertSaved *self);
int LookupSequence(void *pmodel, const char *label);
void CBasePlayer_RemoveAllItems(CBasePlayer *self, int removeSuit);
void CBaseToggle_KeyValue(CBaseEntity *self, KeyValueData *pkvd);
void UTIL_ScreenFadeAll(const float *color, float fadeTime, float fadeHold, int alpha, int flags);
void UTIL_ShowMessageAll(const char *pString);
int FStrEq_(const char *a, const char *b);
int atol(const char *s);
float *Vector_Normalize(const float *vec, float *result);
void VectorAngles(const float *forward, float *angles);

/* GetClassPtr: the object of an entity, made if there is none yet */
/* 125AD0: GetClassPtr_CBasePlayer */
CBasePlayer *GetClassPtr_CBasePlayer(entvars_t *pev)
{
    if (!pev) {
        edict_t *ed = g_engfuncs.pfnCreateEntity();
        if (ed) pev = VARS(ed);
    }
    edict_t *ed = ENT(pev);
    if (ed && ed->pvPrivateData) return ed->pvPrivateData;
    CBasePlayer *player = g_engfuncs.pfnPvAllocEntPrivateData(ed, 0x8B4);
    if (player) {       /* the constructor */
        player->m_bShowBuyMenu = FALSE;
        player->vtbl = vtbl_CBasePlayer;
        player->m_signals.m_flSignal = 0;
        player->m_signals.m_flState = 0;
        player->m_pAutoaimTarget = NULL;
        player->m_iAutoaimShotsFired = 0;
        player->m_flAutoaimScale = 1;
    }
    player->pev = pev;
    return player;
}
/* 125B50: GetClassPtr_CBaseEntity */
CBaseEntity *GetClassPtr_CBaseEntity(entvars_t *pev) { return GetClassPtr(pev, 0x94, vtbl_CBaseEntity); }
/* 125BA0: GetClassPtr_CGrenade */
CGrenade *GetClassPtr_CGrenade(entvars_t *pev) { return GetClassPtr(pev, 0x1E8, vtbl_CGrenade); }
/* 125C10: GetClassPtr_CSprayCan */
CBaseEntity *GetClassPtr_CSprayCan(entvars_t *pev) { return GetClassPtr(pev, 0x94, vtbl_CSprayCan); }
/* 125C60: GetClassPtr_CDeadHEV */
CDeadHEV *GetClassPtr_CDeadHEV(entvars_t *pev) { return GetClassPtr(pev, 0x194, vtbl_CDeadHEV); }
/* 125CB0: GetClassPtr_CStripWeapons */
CBaseEntity *GetClassPtr_CStripWeapons(entvars_t *pev) { return GetClassPtr(pev, 0x94, vtbl_CStripWeapons); }
/* 125D00: GetClassPtr_CRevertSaved */
CRevertSaved *GetClassPtr_CRevertSaved(entvars_t *pev) { return GetClassPtr(pev, 0x9C, vtbl_CRevertSaved); }
/* 125D50: GetClassPtr_CInfoIntermission */
CBaseEntity *GetClassPtr_CInfoIntermission(entvars_t *pev) { return GetClassPtr(pev, 0x94, vtbl_CInfoIntermission); }

/* the entity factories (LINK_ENTITY_TO_CLASS) */
/* 116F50: player */
void player(entvars_t *pev) { GetClassPtr_CBasePlayer(pev); }
/* 124AE0: monster_hevsuit_dead */
void monster_hevsuit_dead(entvars_t *pev) { GetClassPtr_CDeadHEV(pev); }
/* 124BF0: player_weaponstrip */
void player_weaponstrip(entvars_t *pev) { GetClassPtr_CStripWeapons(pev); }
/* 124C60: player_loadsaved */
void player_loadsaved(entvars_t *pev) { GetClassPtr_CRevertSaved(pev); }
/* 125050: info_intermission */
void info_intermission(entvars_t *pev) { GetClassPtr_CInfoIntermission(pev); }

/* 124A90: CDeadHEV_KeyValue */
void CDeadHEV_KeyValue(CDeadHEV *self, KeyValueData *pkvd)
{
    if (FStrEq_(pkvd->szKeyName, "pose")) {
        self->m_iPose = atol(pkvd->szValue);
        pkvd->fHandled = TRUE;
    } else {
        CBaseToggle_KeyValue((CBaseEntity *)self, pkvd);
    }
}

/* 124AF0: CDeadHEV_Spawn */
void CDeadHEV_Spawn(CDeadHEV *self)
{
    PRECACHE_MODEL("models/player.mdl");
    SET_MODEL(ENT(self->pev), "models/player.mdl");
    entvars_t *pev = self->pev;
    pev->effects = 0;
    pev->yaw_speed = 8;
    pev->sequence = 0;
    pev->body = 1;
    self->m_bloodColor = 247;     /* BLOOD_COLOR_RED */
    const char *pose = CDeadHEV_m_szPoses[self->m_iPose];
    pev->sequence = LookupSequence(g_engfuncs.pfnGetModelPtr(ENT(pev)), pose);
    if (pev->sequence == -1) {
        g_engfuncs.pfnAlertMessage(at_console, "Dead hevsuit with bad pose\n");
        pev->sequence = 0;
        pev->effects = 1;         /* EF_BRIGHTFIELD */
    }
    pev->health = 8;              /* corpses have less health */
    V_CBaseMonster_MonsterInitDead(self);
}

/* 124C00: CStripWeapons_Use */
void CStripWeapons_Use(CBaseEntity *self, CBaseEntity *pActivator, CBaseEntity *pCaller, int useType, float value)
{
    CBasePlayer *pPlayer = NULL;
    if (pActivator && V_CBaseEntity_IsPlayer(pActivator)) pPlayer = (CBasePlayer *)pActivator;
    else if (!V_CHalfLifeMultiplay_IsDeathmatch(g_pGameRules)) pPlayer = (CBasePlayer *)Instance(g_engfuncs.pfnPEntityOfEntIndex(1));
    if (pPlayer) CBasePlayer_RemoveAllItems(pPlayer, FALSE);
}

/* 124C70: CRevertSaved_Save */
int CRevertSaved_Save(CRevertSaved *self, CSave *save)
{
    if (!CSave_WriteFields(save, "ENTVARS", self->pev, gEntvarsDescription, ENTVARS_COUNT)) return 0;
    if (!CSave_WriteFields(save, "BASE", self, CBaseEntity_m_SaveData, 5)) return 0;
    return CSave_WriteFields(save, "CRevertSaved", self, CRevertSaved_m_SaveData, 2);
}

/* 124CD0: CRevertSaved_Restore */
int CRevertSaved_Restore(CRevertSaved *self, CRestore *restore)
{
    if (!CBaseEntity_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CRevertSaved", self, CRevertSaved_m_SaveData, 2);
}

/* 124D00: CRevertSaved_KeyValue (dmg_take and dmg_save hold the fade times) */
void CRevertSaved_KeyValue(CRevertSaved *self, KeyValueData *pkvd)
{
    float *target;
    if (FStrEq_(pkvd->szKeyName, "duration")) target = &self->pev->dmg_take;
    else if (FStrEq_(pkvd->szKeyName, "holdtime")) target = &self->pev->dmg_save;
    else if (FStrEq_(pkvd->szKeyName, "messagetime")) target = &self->m_messageTime;
    else if (FStrEq_(pkvd->szKeyName, "loadtime")) target = &self->m_loadTime;
    else {
        pkvd->fHandled = FALSE;
        return;
    }
    *target = atof(pkvd->szValue);
    pkvd->fHandled = TRUE;
}

/* 124E00: CRevertSaved_Use */
void CRevertSaved_Use(CRevertSaved *self, CBaseEntity *pActivator, CBaseEntity *pCaller, int useType, float value)
{
    entvars_t *pev = self->pev;
    UTIL_ScreenFadeAll(pev->rendercolor, pev->dmg_take, pev->dmg_save, (int)pev->renderamt, 1 /* FFADE_OUT */);
    pev->nextthink = gpGlobals->time + self->m_messageTime;
    self->m_pfnThink = CRevertSaved_MessageThink;
}

static void ReloadSinglePlayer(void)
{
    if (!gpGlobals->deathmatch) g_engfuncs.pfnServerCommand("reload\n");
}

/* 124E60: CRevertSaved_MessageThink */
void CRevertSaved_MessageThink(CRevertSaved *self)
{
    UTIL_ShowMessageAll(STRING(self->pev->message));
    xreal nextThink = (xreal)self->m_loadTime - self->m_messageTime;
    if (nextThink > 0) {
        self->pev->nextthink = nextThink + gpGlobals->time;
        self->m_pfnThink = CRevertSaved_LoadThink;
    } else {
        ReloadSinglePlayer();
    }
}

/* 124EE0: CRevertSaved_LoadThink */
void CRevertSaved_LoadThink(CRevertSaved *self) { ReloadSinglePlayer(); }

/* 124F10: CInfoIntermission_Spawn */
void CInfoIntermission_Spawn(CBaseEntity *self)
{
    entvars_t *pev = self->pev;
    SET_ORIGIN(ENT(pev), pev->origin);
    pev->solid = 0;               /* SOLID_NOT */
    pev->effects = 128;           /* EF_NODRAW */
    VectorCopy(g_vecZero, pev->v_angle);
    pev->nextthink = gpGlobals->time + 2;     /* let targets spawn! */
}

/* 124F90: CInfoIntermission_Think: look at the target */
void CInfoIntermission_Think(CBaseEntity *self)
{
    entvars_t *pev = self->pev;
    edict_t *pTarget = g_engfuncs.pfnFindEntityByString(NULL, "targetname", STRING(pev->target));
    if (ENT_IS_NULL(pTarget)) return;
    float dir[3], normal[3], angles[3];
    for (int i = 0; i < 3; i++) dir[i] = pTarget->v.origin[i] - pev->origin[i];
    VectorAngles(Vector_Normalize(dir, normal), angles);
    VectorCopy(angles, pev->v_angle);
    pev->v_angle[0] = -pev->v_angle[0];
}
