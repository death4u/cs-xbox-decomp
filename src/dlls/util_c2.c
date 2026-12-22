/* util_c2.c - utility functions of the game DLL (decompiled from default.xbe; ReGameDLL util.cpp) */
#include "util_c2.h"

GLOBAL(const unsigned, seed_table[256]);   /* 37CA90 */
GLOBAL(unsigned, glSeed);                  /* 552AD0 */
GLOBAL(const TYPEDESCRIPTION, gEntvarsDescription[87]);   /* 37CE90 */
int vsprintf(char *, const char *, __builtin_va_list);
#define NEXT_EDICT(ed) ((edict_t *)((char *)(ed) + 0x318))   /* sizeof(edict_t) in the engine's array */

static void U_Srand(unsigned seed) { glSeed = seed_table[seed & 0xFF]; }
static unsigned U_Random(void)
{
    glSeed *= 69069;
    glSeed += seed_table[glSeed & 0xFF] + 1;
    return glSeed & 0xFFFFFFF;
}

/* 14AAD0: UTIL_SharedRandomLong */
int UTIL_SharedRandomLong(unsigned seed, int low, int high)
{
    unsigned range = high - low + 1;
    U_Srand(high + low + seed);
    if (range == 1) return low;
    return low + U_Random() % range;
}

/* 14AB30: UTIL_SharedRandomFloat */
float UTIL_SharedRandomFloat(unsigned seed, float low, float high)
{
    unsigned range = (unsigned)(long long)((xreal)high - low);
    U_Srand(seed + *(unsigned *)&low + *(unsigned *)&high);
    U_Random();
    U_Random();
    if (!range) return low;
    int tensixrand = U_Random() & 0xFFFF;
    return low + (xreal)tensixrand / 65536.0 * range;
}

/* 14ABF0: UTIL_UnsetGroupTrace */
void UTIL_UnsetGroupTrace(void)
{
    g_groupmask = 0;
    g_groupop = 0;
    g_engfuncs.pfnSetGroupMask(0, 0);
}

/* 14AC10: UTIL_VecToAngles */
float *UTIL_VecToAngles(float *result, const float *vec)
{
    float angles[3];
    VectorAngles(vec, angles);
    SetVec(result, angles);
    return result;
}

/* 14AC40: UTIL_EntitiesInBox */
int UTIL_EntitiesInBox(CBaseEntity **pList, int listMax, const float *mins, const float *maxs, int flagMask)
{
    edict_t *pEdict = g_engfuncs.pfnPEntityOfEntIndex(1);
    int count = 0;
    if (!pEdict) return 0;
    for (int i = 1; i < gpGlobals->maxEntities; i++, pEdict = NEXT_EDICT(pEdict)) {
        if (EDICT_FREE(pEdict)) continue;
        if (flagMask && !(pEdict->v.flags & flagMask)) continue;
        if (mins[0] > pEdict->v.absmax[0] || mins[1] > pEdict->v.absmax[1] || mins[2] > pEdict->v.absmax[2]
            || maxs[0] < pEdict->v.absmin[0] || maxs[1] < pEdict->v.absmin[1] || maxs[2] < pEdict->v.absmin[2]) continue;
        CBaseEntity *pEntity = CBaseEntity_InstanceEdict(pEdict);
        if (!pEntity) continue;
        pList[count++] = pEntity;
        if (count >= listMax) break;
    }
    return count;
}

/* 14AD30: UTIL_FindEntityInSphere (Xbox: also gives the squared distance from the centre to the entity's box) */
CBaseEntity *UTIL_FindEntityInSphere(CBaseEntity *pStartEntity, const float *vecCenter, float flRadius, float *pflDistSq)
{
    if (pflDistSq) *pflDistSq = 0;
    edict_t *pent = g_engfuncs.pfnFindEntityInSphere(pStartEntity ? ENT(pStartEntity->pev) : NULL, vecCenter, flRadius);
    if (FNullEnt(pent)) return NULL;
    if (pflDistSq) {
        xreal distSq = 0;
        for (int i = 0; i < 3; i++) {
            xreal d = 0;
            if (vecCenter[i] < pent->v.absmin[i]) d = (xreal)vecCenter[i] - pent->v.absmin[i];
            else if (vecCenter[i] > pent->v.absmax[i]) d = (xreal)vecCenter[i] - pent->v.absmax[i];
            distSq += d * d;
        }
        *pflDistSq = distSq;
    }
    return PRIVATE_(pent);
}

/* 14AE70: UTIL_FindEntityByClassname */
CBaseEntity *UTIL_FindEntityByClassname(CBaseEntity *pStartEntity, const char *szName)
{
    edict_t *pent = g_engfuncs.pfnFindEntityByString(pStartEntity ? ENT(pStartEntity->pev) : NULL, "classname", szName);
    return FNullEnt(pent) ? NULL : PRIVATE_(pent);
}

/* 14AEB0: UTIL_PlayerByIndex */
CBaseEntity *UTIL_PlayerByIndex(int playerIndex)
{
    if (gpGlobals && playerIndex > 0 && playerIndex <= gpGlobals->maxClients) {
        edict_t *pent = g_engfuncs.pfnPEntityOfEntIndex(playerIndex);
        if (pent && !EDICT_FREE(pent)) return CBaseEntity_InstanceEdict(pent);
    }
    return NULL;
}

/* 14AEF0: UTIL_GetPlayerUserId (-1: no such player) */
int UTIL_GetPlayerUserId(int playerIndex)
{
    CBaseEntity *pPlayer = UTIL_PlayerByIndex(playerIndex);
    return pPlayer ? g_engfuncs.pfnGetPlayerUserId(ENT(pPlayer->pev)) : -1;
}

/* 14AF40: UTIL_EmitAmbientSound */
void UTIL_EmitAmbientSound(edict_t *entity, const float *vecOrigin, const char *samp, float vol, float attenuation, int fFlags, int pitch)
{
    float origin[3];
    SetVec(origin, vecOrigin);
    if (samp && *samp == '!') {
        char name[32];
        if (SENTENCEG_Lookup(samp, name) >= 0) g_engfuncs.pfnEmitAmbientSound(entity, origin, name, vol, attenuation, fFlags, pitch);
    } else
        g_engfuncs.pfnEmitAmbientSound(entity, origin, samp, vol, attenuation, fFlags, pitch);
}

static unsigned short FixedUnsigned16(float value, float scale)
{
    int output = (int)((xreal)value * scale);
    if (output < 0) output = 0;
    else if (output > 0xFFFF) output = 0xFFFF;
    return output;
}

/* 14AFC0: UTIL_ScreenShake */
void UTIL_ScreenShake(const float *center, float amplitude, float frequency, float duration, float radius)
{
    unsigned short shakeDuration = FixedUnsigned16(duration, 4096);    /* 4.12 fixed */
    unsigned short shakeFrequency = FixedUnsigned16(frequency, 256);   /* 8.8 fixed */
    for (int i = 1; i <= gpGlobals->maxClients; i++) {
        CBaseEntity *pPlayer = NULL;
        edict_t *pent;
        if (i > 0 && (pent = g_engfuncs.pfnPEntityOfEntIndex(i)) && !EDICT_FREE(pent)) pPlayer = PRIVATE_(pent);
        if (!pPlayer || !(pPlayer->pev->flags & FL_ONGROUND)) continue;   /* don't shake if not on the ground */
        float localAmplitude = 0;
        if (radius <= 0) localAmplitude = amplitude;
        else {
            const float *origin = pPlayer->pev->origin;
            xreal dx = (xreal)center[0] - origin[0], dy = (xreal)center[1] - origin[1], dz = (xreal)center[2] - origin[2];
            if (__builtin_sqrtl(dy * dy + dz * dz + dx * dx) < radius) localAmplitude = amplitude;
        }
        if (localAmplitude != 0) {
            unsigned short shakeAmplitude = FixedUnsigned16(localAmplitude, 4096);
            MESSAGE_BEGIN(MSG_ONE, gmsgScreenShake, NULL, ENT(pPlayer->pev));
            WRITE_SHORT(shakeAmplitude);
            WRITE_SHORT(shakeDuration);
            WRITE_SHORT(shakeFrequency);
            MESSAGE_END();
        }
    }
}

/* 14B160: UTIL_ScreenFadeBuild */
void UTIL_ScreenFadeBuild(ScreenFade *fade, const float *color, float fadeTime, float fadeHold, int alpha, int flags)
{
    fade->duration = FixedUnsigned16(fadeTime, 4096);
    fade->holdTime = FixedUnsigned16(fadeHold, 4096);
    fade->r = (int)color[0];
    fade->g = (int)color[1];
    fade->b = (int)color[2];
    fade->a = alpha;
    fade->fadeFlags = flags;
}

/* 14B1E0: UTIL_ScreenFadeWrite */
void UTIL_ScreenFadeWrite(const ScreenFade *fade, CBaseEntity *pEntity)
{
    if (!pEntity || !V_CBaseEntity_IsNetClient(pEntity)) return;
    MESSAGE_BEGIN(MSG_ONE, gmsgScreenFade, NULL, ENT(pEntity->pev));
    WRITE_SHORT(fade->duration);
    WRITE_SHORT(fade->holdTime);
    WRITE_SHORT(fade->fadeFlags);
    WRITE_BYTE(fade->r);
    WRITE_BYTE(fade->g);
    WRITE_BYTE(fade->b);
    WRITE_BYTE(fade->a);
    MESSAGE_END();
}

/* the raw private data of client slot i, NULL for a free slot */
static CBaseEntity *ClientBySlot(int i)
{
    if (i <= 0 || i > gpGlobals->maxClients) return NULL;
    edict_t *pent = g_engfuncs.pfnPEntityOfEntIndex(i);
    return pent && !EDICT_FREE(pent) ? PRIVATE_(pent) : NULL;
}

/* 14B270: UTIL_ScreenFadeAll */
void UTIL_ScreenFadeAll(const float *color, float fadeTime, float fadeHold, int alpha, int flags)
{
    ScreenFade fade;
    UTIL_ScreenFadeBuild(&fade, color, fadeTime, fadeHold, alpha, flags);
    for (int i = 1; i <= gpGlobals->maxClients; i++) UTIL_ScreenFadeWrite(&fade, ClientBySlot(i));
}

/* 14B2F0: UTIL_ScreenFade */
void UTIL_ScreenFade(CBaseEntity *pEntity, const float *color, float fadeTime, float fadeHold, int alpha, int flags)
{
    ScreenFade fade;
    UTIL_ScreenFadeBuild(&fade, color, fadeTime, fadeHold, alpha, flags);
    UTIL_ScreenFadeWrite(&fade, pEntity);
}

GLOBAL(char, dtos1_buf[8]);   /* 5BEAA8 */
GLOBAL(char, dtos2_buf[8]);   /* 5BEAA0 */

/* 14B320: UTIL_dtos1 */
char *UTIL_dtos1(int d) { sprintf(dtos1_buf, "%d", d); return dtos1_buf; }

/* 14B340: UTIL_dtos2 */
char *UTIL_dtos2(int d) { sprintf(dtos2_buf, "%d", d); return dtos2_buf; }

/* 14B360: UTIL_ShowMessage */
void UTIL_ShowMessage(const char *pString, CBaseEntity *pEntity)
{
    if (!pEntity || !V_CBaseEntity_IsNetClient(pEntity)) return;
    MESSAGE_BEGIN(MSG_ONE, gmsgHudText, NULL, ENT(pEntity->pev));
    WRITE_STRING(pString);
    WRITE_BYTE(0);   /* not a hint */
    MESSAGE_END();
}

/* 14B3B0: UTIL_ShowMessageAll */
void UTIL_ShowMessageAll(const char *pString)
{
    for (int i = 1; i <= gpGlobals->maxClients; i++) UTIL_ShowMessage(pString, ClientBySlot(i));
}

/* 14B440: UTIL_SetOrigin */
void UTIL_SetOrigin(entvars_t *pev, const float *vecOrigin)
{
    if (!g_fClientSide) g_engfuncs.pfnSetOrigin(ENT(pev), vecOrigin);
}

/* 14B460: UTIL_Approach */
float UTIL_Approach(float target, float value, float speed)
{
    xreal delta = (xreal)target - value;
    if (delta > speed) return (xreal)value + speed;
    if (delta < -speed) return (xreal)value - speed;
    return target;
}

GLOBAL(char, VarArgs_buf[1024]);   /* 5BE6A0 */

/* 14B4A0: UTIL_VarArgs */
char *UTIL_VarArgs(const char *format, ...)
{
    __builtin_va_list argptr;
    __builtin_va_start(argptr, format);
    vsprintf(VarArgs_buf, format, argptr);
    __builtin_va_end(argptr);
    return VarArgs_buf;
}

/* 14B4C0: UTIL_IsMasterTriggered */
BOOL UTIL_IsMasterTriggered(string_t sMaster, CBaseEntity *pActivator)
{
    if (sMaster) {
        edict_t *pentTarget = g_engfuncs.pfnFindEntityByString(NULL, "targetname", STRING(sMaster));
        if (!FNullEnt(pentTarget)) {
            CBaseEntity *pMaster = PRIVATE_(pentTarget);
            if (pMaster && (V_CBaseEntity_ObjectCaps(pMaster) & FCAP_MASTER)) return V_CBaseEntity_IsTriggered(pMaster, pActivator);
        }
        g_engfuncs.pfnAlertMessage(AT_CONSOLE, "Master was null or not a master!\n");
    }
    return TRUE;   /* if this isn't a master entity, just say yes */
}

static BOOL UTIL_ShouldShowBlood(int color)
{
    if (color == DONT_BLEED) return FALSE;
    return g_engfuncs.pfnCVarGetFloat(color == BLOOD_COLOR_RED ? "violence_hblood" : "violence_ablood") != 0;
}

/* 14B530: UTIL_BloodStream */
void UTIL_BloodStream(const float *origin, const float *direction, int color, int amount)
{
    if (!UTIL_ShouldShowBlood(color)) return;
    if (g_Language == LANGUAGE_GERMAN && color == BLOOD_COLOR_RED) color = 0;
    MESSAGE_BEGIN(MSG_PVS, SVC_TEMPENTITY, origin, NULL);
    WRITE_BYTE(TE_BLOODSTREAM);
    WRITE_COORD(origin[0]);
    WRITE_COORD(origin[1]);
    WRITE_COORD(origin[2]);
    WRITE_COORD(direction[0]);
    WRITE_COORD(direction[1]);
    WRITE_COORD(direction[2]);
    WRITE_BYTE(color);
    WRITE_BYTE(amount < 255 ? amount : 255);
    MESSAGE_END();
}

/* 14B610: UTIL_BloodDrips */
void UTIL_BloodDrips(const float *origin, int color, int amount)
{
    if (g_fClientSide || !UTIL_ShouldShowBlood(color) || amount == 0) return;
    if (g_Language == LANGUAGE_GERMAN && color == BLOOD_COLOR_RED) color = 0;
    if (V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules)) amount *= 2;   /* scale up blood effect in multiplayer for worldpolys */
    if (amount > 255) amount = 255;
    MESSAGE_BEGIN(MSG_PVS, SVC_TEMPENTITY, origin, NULL);
    WRITE_BYTE(TE_BLOODSPRITE);
    WRITE_COORD(origin[0]);
    WRITE_COORD(origin[1]);
    WRITE_COORD(origin[2]);
    WRITE_SHORT(g_sModelIndexBloodSpray);
    WRITE_SHORT(g_sModelIndexBloodDrop);
    WRITE_BYTE(color);
    int size = amount / 10;
    WRITE_BYTE(size < 3 ? 3 : size > 16 ? 16 : size);
    MESSAGE_END();
}

/* 14B740: UTIL_RandomBloodVector */
float *UTIL_RandomBloodVector(float *result)
{
    float x = g_engfuncs.pfnRandomFloat(-1, 1);
    float y = g_engfuncs.pfnRandomFloat(-1, 1);
    result[2] = g_engfuncs.pfnRandomFloat(0, 1);
    result[0] = x;
    result[1] = y;
    return result;
}

/* 14B790: UTIL_BloodDecalTrace */
void UTIL_BloodDecalTrace(TraceResult *pTrace, int bloodColor)
{
    if (!UTIL_ShouldShowBlood(bloodColor)) return;
    UTIL_DecalTrace(pTrace, (bloodColor == BLOOD_COLOR_RED ? DECAL_BLOOD1 : DECAL_YBLOOD1) + g_engfuncs.pfnRandomLong(0, 5));
}

/* 14B810: UTIL_DecalTrace */
void UTIL_DecalTrace(TraceResult *pTrace, int decalNumber)
{
    if (g_fClientSide || decalNumber < 0) return;
    int index = gDecals[decalNumber].index;
    if (index < 0 || pTrace->flFraction == 1.0) return;
    short entityIndex = 0;
    if (pTrace->pHit) {
        /* only decal BSP models */
        CBaseEntity *pEntity = CBaseEntity_InstanceEdict(pTrace->pHit);
        if (pEntity && !V_CBaseEntity_IsBSPModel(pEntity)) return;
        entityIndex = g_engfuncs.pfnIndexOfEdict(pTrace->pHit);
    }
    int message = entityIndex ? TE_DECAL : TE_WORLDDECAL;
    if (index > 255) {
        message = entityIndex ? TE_DECALHIGH : TE_WORLDDECALHIGH;
        index -= 256;
    }
    MESSAGE_BEGIN(MSG_BROADCAST, SVC_TEMPENTITY, NULL, NULL);
    WRITE_BYTE(message);
    WRITE_COORD(pTrace->vecEndPos[0]);
    WRITE_COORD(pTrace->vecEndPos[1]);
    WRITE_COORD(pTrace->vecEndPos[2]);
    WRITE_BYTE(index);
    if (entityIndex) WRITE_SHORT(entityIndex);
    MESSAGE_END();
}

/* 14B910: UTIL_PlayerDecalTrace */
void UTIL_PlayerDecalTrace(TraceResult *pTrace, int playernum, int decalNumber, BOOL bIsCustom)
{
    int index = decalNumber;
    if (!bIsCustom) {
        if (decalNumber < 0) return;
        index = gDecals[decalNumber].index;
        if (index < 0) return;
    }
    if (pTrace->flFraction == 1.0) return;
    MESSAGE_BEGIN(MSG_BROADCAST, SVC_TEMPENTITY, NULL, NULL);
    WRITE_BYTE(TE_PLAYERDECAL);
    WRITE_BYTE(playernum);
    WRITE_COORD(pTrace->vecEndPos[0]);
    WRITE_COORD(pTrace->vecEndPos[1]);
    WRITE_COORD(pTrace->vecEndPos[2]);
    WRITE_SHORT((short)g_engfuncs.pfnIndexOfEdict(pTrace->pHit));
    WRITE_BYTE(index);
    MESSAGE_END();
}

/* 14B9B0: UTIL_Sparks */
void UTIL_Sparks(const float *position)
{
    MESSAGE_BEGIN(MSG_PVS, SVC_TEMPENTITY, position, NULL);
    WRITE_BYTE(TE_SPARKS);
    WRITE_COORD(position[0]);
    WRITE_COORD(position[1]);
    WRITE_COORD(position[2]);
    MESSAGE_END();
}

/* 14B9F0: UTIL_Ricochet */
void UTIL_Ricochet(const float *position, float scale)
{
    MESSAGE_BEGIN(MSG_PVS, SVC_TEMPENTITY, position, NULL);
    WRITE_BYTE(TE_ARMOR_RICOCHET);
    WRITE_COORD(position[0]);
    WRITE_COORD(position[1]);
    WRITE_COORD(position[2]);
    WRITE_BYTE((int)((xreal)scale * 10.0f));
    MESSAGE_END();
}

/* 14BA50: UTIL_StringToVector */
void UTIL_StringToVector(float *pVector, const char *pString)
{
    char tempString[128];
    char *pstr = strcpy_(tempString, pString), *pfront = pstr;
    int j;
    for (j = 0; j < 3; j++) {
        pVector[j] = atof(pfront);
        while (*pstr && *pstr != ' ') pstr++;
        if (!*pstr) break;
        pstr++;
        pfront = pstr;
    }
    if (j < 2)
        for (j++; j < 3; j++) pVector[j] = 0;
}

/* 14BAF0: UTIL_ClampVectorToBox */
float *UTIL_ClampVectorToBox(float *result, const float *input, const float *clampSize)
{
    float sourceVector[3];
    SetVec(sourceVector, input);
    for (int i = 0; i < 3; i++) {
        if (sourceVector[i] > clampSize[i]) sourceVector[i] -= clampSize[i];
        else if (sourceVector[i] < -clampSize[i]) sourceVector[i] += clampSize[i];
        else sourceVector[i] = 0;
    }
    return Vector_Normalize(sourceVector, result);
}

/* 14BBE0: UTIL_Remove */
void UTIL_Remove(CBaseEntity *pEntity)
{
    if (!pEntity) return;
    CBaseEntity_UpdateOnRemove(pEntity);
    pEntity->pev->flags |= FL_KILLME;
    pEntity->pev->targetname = 0;
}

/* 14BC10: UTIL_PrecacheOther */
void UTIL_PrecacheOther(const char *szClassname)
{
    edict_t *pent = g_engfuncs.pfnCreateNamedEntity(MAKE_STRING(szClassname));
    if (FNullEnt(pent)) {
        g_engfuncs.pfnAlertMessage(AT_CONSOLE, "NULL Ent in UTIL_PrecacheOther\n");
        return;
    }
    CBaseEntity *pEntity = CBaseEntity_InstanceEdict(ENT(VARS(pent)));
    if (pEntity) V_CBaseEntity_Precache(pEntity);
    g_engfuncs.pfnRemoveEntity(pent);
}

GLOBAL(char, LogPrintf_buf[1024]);   /* 5C9230 */

/* 14BC80: UTIL_LogPrintf (prints to the server log) */
void UTIL_LogPrintf(const char *fmt, ...)
{
    if (g_fClientSide) return;
    __builtin_va_list argptr;
    __builtin_va_start(argptr, fmt);
    vsprintf(LogPrintf_buf, fmt, argptr);
    __builtin_va_end(argptr);
    g_engfuncs.pfnAlertMessage(AT_LOGGED, "%s", LogPrintf_buf);
}

/* 14BCC0: UTIL_StripToken (for redundant targetnames: copies up to a '#') */
void UTIL_StripToken(const char *pKey, char *pDest)
{
    int i = 0;
    while (pKey[i] && pKey[i] != '#') {
        pDest[i] = pKey[i];
        i++;
    }
    pDest[i] = 0;
}

/* 14C320: EntvarsKeyvalue */
void EntvarsKeyvalue(entvars_t *pev, KeyValueData *pkvd)
{
    for (int i = 0; i < 87; i++) {
        const TYPEDESCRIPTION *pField = &gEntvarsDescription[i];
        if (stricmp(pField->fieldName, pkvd->szKeyName)) continue;
        void *p = (char *)pev + pField->fieldOffset;
        switch (pField->fieldType) {
        case FIELD_STRING: case FIELD_MODELNAME: case FIELD_SOUNDNAME:
            *(int *)p = g_engfuncs.pfnAllocString(pkvd->szValue);
            break;
        case FIELD_FLOAT: case FIELD_TIME:
            *(float *)p = atof(pkvd->szValue);
            break;
        case FIELD_INTEGER:
            *(int *)p = atol(pkvd->szValue);
            break;
        case FIELD_VECTOR: case FIELD_POSITION_VECTOR:
            UTIL_StringToVector(p, pkvd->szValue);
            break;
        default:
            g_engfuncs.pfnAlertMessage(AT_ERROR, "Bad field in entity!!\n");
            break;
        }
        pkvd->fHandled = TRUE;
        return;
    }
}

/* 14CFB0: UTIL_TextureHit (the texture type at the end of a trace; flesh for monsters and players) */
byte UTIL_TextureHit(TraceResult *ptr, float srcx, float srcy, float srcz, float endx, float endy, float endz)
{
    CBaseEntity *pEntity = CBaseEntity_InstanceEdict(ptr->pHit);
    if (pEntity && V_CBaseEntity_Classify(pEntity) != CLASS_NONE && V_CBaseEntity_Classify(pEntity) != CLASS_MACHINE) return CHAR_TEX_FLESH;
    float rgfl1[3] = { srcx, srcy, srcz }, rgfl2[3] = { endx, endy, endz };
    const char *pTextureName = g_engfuncs.pfnTraceTexture(pEntity ? ENT(pEntity->pev) : g_engfuncs.pfnPEntityOfEntOffset(0), rgfl1, rgfl2);
    if (!pTextureName) return 0;
    /* strip leading '-0' or '+0~' or '{' or '!' */
    if (*pTextureName == '-' || *pTextureName == '+') pTextureName += 2;
    if (*pTextureName == '{' || *pTextureName == '!' || *pTextureName == '~' || *pTextureName == ' ') pTextureName++;
    char szbuffer[64];
    strcpy_(szbuffer, pTextureName);
    szbuffer[12] = 0;   /* CBTEXTURENAMEMAX - 1 */
    return TEXTURETYPE_Find(szbuffer);
}
