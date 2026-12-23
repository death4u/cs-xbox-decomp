/* world_c2.c - the world, map decals, corpses and the state of entities that is kept over level changes (decompiled from default.xbe; ReGameDLL world.cpp) */
#include "gamerules_c2.h"

GLOBAL(void *, CDecal_vtbl[]);                    /* 352DF0 */
GLOBAL(void *, CCorpse_vtbl[]);                   /* 349BD8 */
GLOBAL(void *, CWorld_vtbl[]);                    /* 352CF0 */
GLOBAL(edict_t *, g_pBodyQueueHead);              /* 5425E0 */
GLOBAL(CGlobalState, gGlobalState);               /* 562318 */
GLOBAL(const char *, estates[3]);                 /* 3A4880: "Off", "On", "Dead" */
GLOBAL(TYPEDESCRIPTION, CGlobalState_m_SaveData[1]);       /* 37FB08 */
GLOBAL(TYPEDESCRIPTION, gGlobalEntitySaveData[3]);         /* 37FB18 */
GLOBAL(int, gInitHUD);                            /* 37BAD0 */
GLOBAL(int, gDisplayTitle);                       /* 5425D0 */
GLOBAL(float, g_flWeaponCheat);                   /* 5425DC */
GLOBAL(char, g_szMissionBriefing[512]);           /* 527890 */
GLOBAL(CBaseEntity *, g_pLastSpawn);              /* 527888 */
GLOBAL(CBaseEntity *, g_pLastCTSpawn);            /* 52788C */
GLOBAL(CBaseEntity *, g_pLastTerroristSpawn);     /* 527A98 */
GLOBAL(CSoundEnt *, pSoundEnt);                   /* 53811C */
enum { SF_DECAL_NOTINDEATHMATCH = 2048, TE_BSPDECAL = 13, SF_WORLD_DARK = 1, SF_WORLD_TITLE = 2, SF_WORLD_FORCETEAM = 4, kRenderFxDeadPlayer = 17, SF_MESSAGE_ONCE = 1, LANGUAGE_GERMAN_ = 1, DECAL_COUNT = 42 };
void CBaseEntity_SUB_DoNothing(void);
void CBaseEntity_SUB_CallUseToggle(CBaseEntity *self);
CBaseEntity *CBaseEntity_Create(const char *szName, const float *vecOrigin, const float *vecAngles, edict_t *pentOwner);
CSoundEnt *GetClassPtr_CSoundEnt(entvars_t *pev);
void CSaveRestoreBuffer_CSaveRestoreBuffer(CSave *self, SAVERESTOREDATA *pdata);
void CRestore_CRestore(CRestore *self, SAVERESTOREDATA *pdata);
void W_Precache(void);
void ClientPrecache(void);

/* the surface around the decal */
static void TraceDecal(CBaseEntity *self, TraceResult *trace)
{
    float start[3], end[3];
    for (int i = 0; i < 3; i++) {
        start[i] = (xreal)self->pev->origin[i] - 5;
        end[i] = (xreal)self->pev->origin[i] + 5;
    }
    UTIL_TraceLine(start, end, TRUE, ENT(self->pev), trace);
}

/* 159DD0: infodecal */
void infodecal(entvars_t *pev) { GetClassPtr_CDecal(pev); }

/* 159DE0: CDecal_Spawn (UNDONE:  These won't get sent to joining players in multi-player) */
void CDecal_Spawn(CBaseEntity *self)
{
    entvars_t *pev = self->pev;
    if (pev->skin < 0 || (gpGlobals->deathmatch != 0 && (pev->spawnflags & SF_DECAL_NOTINDEATHMATCH))) {
        g_engfuncs.pfnRemoveEntity(ENT(pev));
        return;
    }
    if (!pev->targetname) {
        self->m_pfnThink = CDecal_StaticDecal;
        /* if there's no targetname, the decal will spray itself on as soon as the world is done spawning */
        pev->nextthink = gpGlobals->time;
    } else {
        /* if there IS a targetname, the decal sprays itself on when it is triggered */
        self->m_pfnThink = CBaseEntity_SUB_DoNothing;
        self->m_pfnUse = CDecal_TriggerDecal;
    }
}

/* 159E50: CDecal_TriggerDecal (this is set up as a USE function for infodecals that have targetnames, so that the decal doesn't get applied until it is fired) */
void CDecal_TriggerDecal(CBaseEntity *self, CBaseEntity *pActivator, CBaseEntity *pCaller, int useType, float value)
{
    TraceResult trace;
    TraceDecal(self, &trace);
    MESSAGE_BEGIN(MSG_BROADCAST, SVC_TEMPENTITY, NULL, NULL);
    WRITE_BYTE(TE_BSPDECAL);
    for (int i = 0; i < 3; i++) WRITE_COORD(self->pev->origin[i]);
    WRITE_SHORT(self->pev->skin);
    int entityIndex = (short)g_engfuncs.pfnIndexOfEdict(trace.pHit);
    WRITE_SHORT(entityIndex);
    if (entityIndex) WRITE_SHORT(VARS(trace.pHit)->modelindex);
    MESSAGE_END();
    self->m_pfnThink = CBaseEntity_SUB_Remove;
    self->pev->nextthink = gpGlobals->time + 0.1;
}

/* 159FA0: CDecal_StaticDecal */
void CDecal_StaticDecal(CBaseEntity *self)
{
    TraceResult trace;
    TraceDecal(self, &trace);
    int entityIndex = (short)g_engfuncs.pfnIndexOfEdict(trace.pHit), modelIndex = 0;
    if (entityIndex) modelIndex = VARS(trace.pHit)->modelindex;
    g_engfuncs.pfnStaticDecal(self->pev->origin, self->pev->skin, entityIndex, modelIndex);
    CBaseEntity_SUB_Remove(self);
}

/* 15A090: CDecal_KeyValue */
void CDecal_KeyValue(CBaseEntity *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "texture")) {
        self->pev->skin = g_engfuncs.pfnDecalIndex(pkvd->szValue);
        /* found */
        if (self->pev->skin < 0) g_engfuncs.pfnAlertMessage(AT_CONSOLE, "Can't find decal %s\n", pkvd->szValue);
    } else
        pkvd->fHandled = FALSE;   /* CBaseEntity::KeyValue */
}

/* 15A100: bodyque */
void bodyque(entvars_t *pev) { GetClassPtr_CCorpse(pev); }

/* 15A110: InitBodyQue (a ring of 32 corpses, linked by the owner field) */
void InitBodyQue(void)
{
    string_t istrClassname = MAKE_STRING("bodyque");
    g_pBodyQueueHead = g_engfuncs.pfnCreateNamedEntity(istrClassname);
    entvars_t *pev = VARS(g_pBodyQueueHead);
    /* reserve 31 more slots for dead bodies */
    for (int i = 0; i < 31; i++) {
        pev->owner = g_engfuncs.pfnCreateNamedEntity(istrClassname);
        pev = VARS(pev->owner);
    }
    pev->owner = g_pBodyQueueHead;
}

/* 15A180: CopyToBodyQue (make a body que entry for the given ent so the ent can be respawned elsewhere) */
void CopyToBodyQue(entvars_t *pev)
{
    if (pev->effects & EF_NODRAW) return;
    entvars_t *pevHead = VARS(g_pBodyQueueHead);
    SetVec(pevHead->angles, pev->angles);
    pevHead->model = pev->model;
    pevHead->modelindex = pev->modelindex;
    pevHead->frame = pev->frame;
    pevHead->colormap = pev->colormap;
    pevHead->movetype = MOVETYPE_TOSS;
    SetVec(pevHead->velocity, pev->velocity);
    pevHead->flags = 0;
    pevHead->deadflag = pev->deadflag;
    pevHead->renderfx = kRenderFxDeadPlayer;
    pevHead->renderamt = g_engfuncs.pfnIndexOfEdict(ENT(pev));
    pevHead->effects = pev->effects | EF_NOINTERP;
    pevHead->sequence = pev->sequence;
    pevHead->animtime = pev->animtime;
    if (!g_fClientSide) g_engfuncs.pfnSetOrigin(ENT(pevHead), pev->origin);
    g_engfuncs.pfnSetSize(ENT(pevHead), pev->mins, pev->maxs);
    g_pBodyQueueHead = pevHead->owner;
}

static entvars_t *VarsOrNull(edict_t *ed) { return ed ? VARS(ed) : NULL; }

/* 15A2C0: ClearBodyQue */
void ClearBodyQue(void)
{
    entvars_t *pevHead = VarsOrNull(g_pBodyQueueHead), *pev = pevHead;
    if (!pev) return;
    do {
        pev->model = 0;
        pev->modelindex = 0;
        pev = VarsOrNull(pev->owner);
    } while (pev != pevHead && pev);
}

/* 15A310: CGlobalState_Find */
globalentity_t *CGlobalState_Find(CGlobalState *self, string_t globalname)
{
    if (!globalname) return NULL;
    const char *pEntityName = STRING(globalname);
    globalentity_t *pTest = self->m_pList;
    while (pTest && strcmp_(pEntityName, pTest->name)) pTest = pTest->pNext;
    return pTest;
}

/* 15A370: CGlobalState_DumpGlobals (this is available all the time now on impulse 104, remove later) */
void CGlobalState_DumpGlobals(CGlobalState *self)
{
    g_engfuncs.pfnAlertMessage(AT_CONSOLE, "-- Globals --\n");
    for (globalentity_t *pTest = self->m_pList; pTest; pTest = pTest->pNext) g_engfuncs.pfnAlertMessage(AT_CONSOLE, "%s: %s (%s)\n", pTest->name, pTest->levelName, estates[pTest->state]);
}

/* 15A3C0: CGlobalState_EntityAdd */
void CGlobalState_EntityAdd(CGlobalState *self, string_t globalname, string_t mapName, int state)
{
    globalentity_t *pNewEntity = malloc(sizeof(globalentity_t));
    memset(pNewEntity, 0, sizeof(globalentity_t));
    pNewEntity->pNext = self->m_pList;
    self->m_pList = pNewEntity;
    strcpy_(pNewEntity->name, STRING(globalname));
    strcpy_(pNewEntity->levelName, STRING(mapName));
    pNewEntity->state = state;
    self->m_listCount++;
}

/* 15A430: CGlobalState_Save */
int CGlobalState_Save(CGlobalState *self, CSave *save)
{
    if (!CSave_WriteFields(save, "GLOBAL", self, CGlobalState_m_SaveData, 1)) return FALSE;
    globalentity_t *pEntity = self->m_pList;
    for (int i = 0; i < self->m_listCount && pEntity; i++) {
        if (!CSave_WriteFields(save, "GENT", pEntity, gGlobalEntitySaveData, 3)) return FALSE;
        pEntity = pEntity->pNext;
    }
    return TRUE;
}

static void ClearStates(CGlobalState *self)
{
    globalentity_t *pFree = self->m_pList;
    while (pFree) {
        globalentity_t *pNext = pFree->pNext;
        free(pFree);
        pFree = pNext;
    }
    self->m_pList = NULL;
    self->m_listCount = 0;
}

/* 15A4A0: CGlobalState_Restore */
int CGlobalState_Restore(CGlobalState *self, CRestore *restore)
{
    globalentity_t tmpEntity;
    ClearStates(self);
    if (!CRestore_ReadFields(restore, "GLOBAL", self, CGlobalState_m_SaveData, 1)) return FALSE;
    int listCount = self->m_listCount;   /* get new list count */
    self->m_listCount = 0;               /* clear loaded data */
    for (int i = 0; i < listCount; i++) {
        if (!CRestore_ReadFields(restore, "GENT", &tmpEntity, gGlobalEntitySaveData, 3)) return FALSE;
        CGlobalState_EntityAdd(self, MAKE_STRING(tmpEntity.name), MAKE_STRING(tmpEntity.levelName), tmpEntity.state);
    }
    return TRUE;
}

/* 15A580: CGlobalState_EntityUpdate */
void CGlobalState_EntityUpdate(CGlobalState *self, string_t globalname, string_t mapname)
{
    globalentity_t *pEnt = CGlobalState_Find(self, globalname);
    if (pEnt) strcpy_(pEnt->levelName, STRING(mapname));
}

/* 15A5B0: SaveGlobalState */
void SaveGlobalState(SAVERESTOREDATA *pSaveData)
{
    CSave saveHelper;
    CSaveRestoreBuffer_CSaveRestoreBuffer(&saveHelper, pSaveData);
    CGlobalState_Save(&gGlobalState, &saveHelper);
}

/* 15A5E0: RestoreGlobalState */
void RestoreGlobalState(SAVERESTOREDATA *pSaveData)
{
    CRestore restoreHelper;
    CRestore_CRestore(&restoreHelper, pSaveData);
    CGlobalState_Restore(&gGlobalState, &restoreHelper);
}

/* 15A610: ResetGlobalState */
void ResetGlobalState(void)
{
    ClearStates(&gGlobalState);
    gInitHUD = TRUE;   /* init the HUD on a new game / load game */
}

/* 15A660: worldspawn */
void worldspawn(entvars_t *pev) { GetClassPtr_CWorld(pev); }

/* 15A670: CWorld_Spawn */
void CWorld_Spawn(CBaseEntity *self)
{
    int flength = 0;
    g_fGameOver = FALSE;
    V_CBaseEntity_Precache(self);
    g_flWeaponCheat = g_engfuncs.pfnCVarGetFloat("sv_cheats");   /* is the impulse 101 command allowed? */
    g_szMissionBriefing[0] = 0;
    char *pFile = g_engfuncs.pfnLoadFileForMe(UTIL_VarArgs("maps/%s.txt", STRING(gpGlobals->mapname)), &flength);
    if (pFile && flength) {
        strncpy(g_szMissionBriefing, pFile, sizeof(g_szMissionBriefing) - 2);
        g_engfuncs.pfnPrecacheGeneric(UTIL_VarArgs("maps/%s.txt", STRING(gpGlobals->mapname)));
    } else {
        pFile = g_engfuncs.pfnLoadFileForMe(UTIL_VarArgs("maps/default.txt"), &flength);
        if (pFile && flength) {
            strncpy(g_szMissionBriefing, pFile, sizeof(g_szMissionBriefing) - 2);
            g_engfuncs.pfnPrecacheGeneric(UTIL_VarArgs("maps/default.txt"));
        }
    }
    g_engfuncs.pfnFreeFile(pFile);
}

static void PrecacheSounds(const char *const *names, int count)
{
    for (int i = 0; i < count && !g_fClientSide; i++) g_engfuncs.pfnPrecacheSound(names[i]);
}

/* 15A780: CWorld_Precache */
void CWorld_Precache(CBaseEntity *self)
{
    static const char *const sounds[] = { "common/null.wav" /* clears sound channels */, "items/suitchargeok1.wav" /* temporary sound for respawning weapons */, "items/gunpickup2.wav" /* player picks up a gun */,
        "common/bodydrop3.wav", "common/bodydrop4.wav" /* dead bodies hitting the ground (animation events) */ };
    static const char *const ricochets[] = { "weapons/ric1.wav", "weapons/ric2.wav", "weapons/ric3.wav", "weapons/ric4.wav", "weapons/ric5.wav", "weapons/ric_metal-1.wav", "weapons/ric_metal-2.wav",
        "weapons/ric_conc-1.wav", "weapons/ric_conc-2.wav" };
    /* setup light animation tables. 'a' is total darkness, 'z' is maxbright */
    static const struct { int style; const char *value; } lights[] = {
        { 0, "m" },                                                    /* normal */
        { 1, "mmnmmommommnonmmonqnmmo" },                              /* FLICKER (first variety) */
        { 2, "abcdefghijklmnopqrstuvwxyzyxwvutsrqponmlkjihgfedcba" },  /* SLOW STRONG PULSE */
        { 3, "mmmmmaaaaammmmmaaaaaabcdefgabcdefg" },                   /* CANDLE (first variety) */
        { 4, "mamamamamama" },                                         /* FAST STROBE */
        { 5, "jklmnopqrstuvwxyzyxwvutsrqponmlkj" },                    /* GENTLE PULSE 1 */
        { 6, "nmonqnmomnmomomno" },                                    /* FLICKER (second variety) */
        { 7, "mmmaaaabcdefgmmmmaaaammmaamm" },                         /* CANDLE (second variety) */
        { 8, "mmmaaammmaaammmabcdefaaaammmmabcdefmmmaaaa" },           /* CANDLE (third variety) */
        { 9, "aaaaaaaazzzzzzzz" },                                     /* SLOW STROBE (fourth variety) */
        { 10, "mmamammmmammamamaaamammma" },                           /* FLUORESCENT FLICKER */
        { 11, "abcdefghijklmnopqrrqponmlkjihgfedcba" },                /* SLOW PULSE NOT FADE TO BLACK */
        { 12, "mmnnmmnnnmmnn" },                                       /* UNDERWATER LIGHT MUTATION, this light only distorts the lightmap contribution, used to simulate the effect of water */
        { 63, "a" },                                                   /* 63 testing; styles 32-62 are assigned by the light program for switchable lights */
    };
    g_pLastSpawn = NULL;
    g_pLastCTSpawn = NULL;
    g_pLastTerroristSpawn = NULL;
    g_engfuncs.pfnCVarSetString("sv_gravity", "800");   /* 67ft/sec */
    g_engfuncs.pfnCVarSetString("sv_maxspeed", "900");
    g_engfuncs.pfnCVarSetString("sv_stepsize", "18");
    g_engfuncs.pfnCVarSetString("room_type", "0");      /* clear DSP */
    /* set up game rules */
    if (g_pGameRules) free(g_pGameRules);
    g_pGameRules = InstallGameRules();
    /* UNDONE why is there so much Spawn code in the Precache function? I'll just keep it here */
    pSoundEnt = GetClassPtr_CSoundEnt(NULL);
    V_CBaseEntity_Spawn(pSoundEnt);
    if (!pSoundEnt) g_engfuncs.pfnAlertMessage(AT_CONSOLE, "**COULD NOT CREATE SOUNDENT**\n");
    InitBodyQue();
    SENTENCEG_Init();     /* init sentence group playback stuff from sentences.txt.  ok to call this multiple times, calls after first are ignored */
    TEXTURETYPE_Init();   /* init texture type array from materials.txt */
    W_Precache();         /* the area based ambient sounds MUST be the first precache_sounds; get weapon precaches */
    ClientPrecache();     /* player precaches */
    PrecacheSounds(sounds, sizeof(sounds) / sizeof(sounds[0]));
    g_Language = (int)g_engfuncs.pfnCVarGetFloat("sv_language");
    if (g_Language == LANGUAGE_GERMAN_) {
        if (!g_fClientSide) g_engfuncs.pfnPrecacheModel("models/germangibs.mdl");
    } else {
        if (!g_fClientSide) g_engfuncs.pfnPrecacheModel("models/hgibs.mdl");
        if (!g_fClientSide) g_engfuncs.pfnPrecacheModel("models/agibs.mdl");
    }
    PrecacheSounds(ricochets, sizeof(ricochets) / sizeof(ricochets[0]));
    for (unsigned i = 0; i < sizeof(lights) / sizeof(lights[0]); i++) g_engfuncs.pfnLightStyle(lights[i].style, lights[i].value);
    for (int i = 0; i < DECAL_COUNT; i++) gDecals[i].index = g_engfuncs.pfnDecalIndex(gDecals[i].name);
    g_engfuncs.pfnCVarSetFloat("sv_zmax", self->pev->speed > 0 ? self->pev->speed : 4096);
    if (self->pev->netname) {
        g_engfuncs.pfnAlertMessage(AT_AICONSOLE, "Chapter title: %s\n", STRING(self->pev->netname));
        CBaseEntity *pEntity = CBaseEntity_Create("env_message", g_vecZero, g_vecZero, NULL);
        if (pEntity) {
            pEntity->m_pfnThink = CBaseEntity_SUB_CallUseToggle;
            pEntity->pev->message = self->pev->netname;
            self->pev->netname = 0;
            pEntity->pev->nextthink = gpGlobals->time + 0.3;
            pEntity->pev->spawnflags = SF_MESSAGE_ONCE;
        }
    }
    g_engfuncs.pfnCVarSetFloat("v_dark", self->pev->spawnflags & SF_WORLD_DARK ? 1 : 0);
    gDisplayTitle = (self->pev->spawnflags & SF_WORLD_TITLE) != 0;   /* display the game title if this key is set */
}

/* 15ABD0: CWorld_KeyValue (just to ignore the "wad" field) */
void CWorld_KeyValue(CBaseEntity *self, KeyValueData *pkvd)
{
    entvars_t *pev = self->pev;
    const char *key = pkvd->szKeyName, *value = pkvd->szValue;
    if (FStrEq(key, "skyname")) g_engfuncs.pfnCVarSetString("sv_skyname", value);   /* sent over net now */
    else if (FStrEq(key, "sounds")) gpGlobals->cdAudioTrack = atol(value);
    else if (FStrEq(key, "WaveHeight")) {
        pev->scale = atof(value) * (1.0 / 8.0);   /* sent over net now */
        g_engfuncs.pfnCVarSetFloat("sv_wateramp", pev->scale);
    } else if (FStrEq(key, "MaxRange")) pev->speed = atof(value);
    else if (FStrEq(key, "chaptertitle")) pev->netname = g_engfuncs.pfnAllocString(value);
    else if (FStrEq(key, "startdark")) {
        /* UNDONE: this is a gross hack!!! The CVAR is NOT sent over the client/sever link but it will work for single player */
        if (atol(value)) pev->spawnflags |= SF_WORLD_DARK;
    } else if (FStrEq(key, "newunit")) {
        /* single player only.  Clear save directory if set */
        if (atol(value)) g_engfuncs.pfnCVarSetFloat("sv_newunit", 1);
    } else if (FStrEq(key, "gametitle")) {
        if (atol(value)) pev->spawnflags |= SF_WORLD_TITLE;
    } else if (FStrEq(key, "mapteams")) pev->team = g_engfuncs.pfnAllocString(value);
    else if (FStrEq(key, "defaultteam")) {
        if (atol(value)) pev->spawnflags |= SF_WORLD_FORCETEAM;
    } else {
        pkvd->fHandled = FALSE;   /* CBaseEntity::KeyValue */
        return;
    }
    pkvd->fHandled = TRUE;
}

/* 15AE60: GetClassPtr_CDecal */
CBaseEntity *GetClassPtr_CDecal(entvars_t *pev) { return GetClassPtr(pev, 0x94, CDecal_vtbl); }

/* 15AEB0: GetClassPtr_CCorpse */
CBaseEntity *GetClassPtr_CCorpse(entvars_t *pev) { return GetClassPtr(pev, 0x94, CCorpse_vtbl); }

/* 15AF00: GetClassPtr_CWorld */
CBaseEntity *GetClassPtr_CWorld(entvars_t *pev) { return GetClassPtr(pev, 0x94, CWorld_vtbl); }
