/* util_c2.h: declarations of util.cpp and the save/restore buffers */
#ifndef UTIL_C2_H
#define UTIL_C2_H
#include "cbase_c2.h"
/* 7D6D4C: set while the client runs game-DLL weapon code for prediction: no messages, no entities */
GLOBAL(int, g_fClientSide);
#include "plat_clientside.h"   /* Vita: the server thread has its own copy */
GLOBAL(int, g_groupmask);                 /* 552AD4 */
GLOBAL(int, g_groupop);                   /* 552AD8 */
GLOBAL(int, g_Language);                  /* 5425C8 */
enum { LANGUAGE_ENGLISH, LANGUAGE_GERMAN };
GLOBAL(short, g_sModelIndexBloodSpray);   /* 5283E4 */
GLOBAL(short, g_sModelIndexBloodDrop);    /* 5283D4 */
GLOBAL(DLL_DECALLIST, gDecals[]);         /* 37F9B8 */
enum { DECAL_GUNSHOT1, DECAL_SCORCH1 = 11, DECAL_SCORCH2, DECAL_BLOOD1, DECAL_YBLOOD1 = 19, DECAL_BIGSHOT1 = 28, DECAL_SMALLSCORCH1 = 37 };
enum { DONT_BLEED = -1, BLOOD_COLOR_RED = 247, BLOOD_COLOR_YELLOW = 195 };
enum { AT_NOTICE, AT_CONSOLE, AT_AICONSOLE, AT_WARNING, AT_ERROR, AT_LOGGED };
#define SVC_TEMPENTITY 23
enum { TE_GUNSHOT = 2, TE_EXPLOSION = 3, TE_SMOKE = 5, TE_TRACER = 6, TE_SPARKS = 9, TE_BLOODSTREAM = 101, TE_DECAL = 104, TE_GUNSHOTDECAL = 109, TE_BUBBLES = 113,
    TE_BUBBLETRAIL = 114, TE_BLOODSPRITE = 115, TE_WORLDDECAL = 116, TE_WORLDDECALHIGH = 117, TE_DECALHIGH = 118, TE_PLAYERDECAL = 112, TE_ARMOR_RICOCHET = 111 };
enum { FCAP_CUSTOMSAVE = 1, FCAP_ACROSS_TRANSITION = 2, FCAP_MUST_SPAWN = 4, FCAP_MASTER = 0x80 };
enum { FL_ONGROUND = 0x200, FL_CLIENT = 8, FL_FAKECLIENT = 0x2000, FL_PROXY = 0x100000, FL_GRAPHED = 0x100000, FL_KILLME = 0x40000000, FL_SPECTATOR = 1 << 26, FL_DORMANT = 1 << 31 };
enum { SOLID_NOT, SOLID_TRIGGER, SOLID_BBOX, SOLID_SLIDEBOX, SOLID_BSP };
enum { MOVETYPE_NONE = 0, MOVETYPE_WALK = 3, MOVETYPE_STEP, MOVETYPE_FLY, MOVETYPE_TOSS, MOVETYPE_PUSH, MOVETYPE_NOCLIP, MOVETYPE_FLYMISSILE, MOVETYPE_BOUNCE, MOVETYPE_BOUNCEMISSILE, MOVETYPE_FOLLOW };
enum { EF_NODRAW = 128, EF_NOINTERP = 32 };
enum { DEAD_NO, DEAD_DYING, DEAD_DEAD, DEAD_RESPAWNABLE };
enum { SVC_DIRECTOR = 51, DRC_CMD_EVENT = 2, DRC_FLAG_SIDE = 0x10, DRC_FLAG_DRAMATIC = 0x20, DRC_FLAG_SLOWMOTION = 0x40, DRC_FLAG_FACEPLAYER = 0x80, DRC_FLAG_FINAL = 0x200 };
enum { FEV_RELIABLE = 2, FEV_GLOBAL = 4, FEV_GLOBAL_RELIABLE = 6 };
enum { DAMAGE_NO, DAMAGE_YES, DAMAGE_AIM };
enum { CLASS_NONE, CLASS_MACHINE, CLASS_PLAYER };
enum { CLASS_VEHICLE = 14 };
enum { USE_OFF, USE_ON, USE_SET, USE_TOGGLE };
enum { FFADE_IN = 0, FFADE_OUT = 1, FFADE_MODULATE = 2, FFADE_STAYOUT = 4 };
enum { IN_ATTACK = 1, IN_JUMP = 2, IN_DUCK = 4, IN_FORWARD = 8, IN_BACK = 0x10, IN_USE = 0x20, IN_ATTACK2 = 0x800, IN_RELOAD = 0x2000 };
enum { SVC_INTERMISSION = 30 };
enum { CHAR_TEX_FLESH = 'F' };
enum { FIELD_FLOAT, FIELD_STRING, FIELD_ENTITY, FIELD_CLASSPTR, FIELD_EHANDLE, FIELD_EVARS, FIELD_EDICT, FIELD_VECTOR, FIELD_POSITION_VECTOR,
    FIELD_POINTER, FIELD_INTEGER, FIELD_FUNCTION, FIELD_BOOLEAN, FIELD_SHORT, FIELD_CHARACTER, FIELD_TIME, FIELD_MODELNAME, FIELD_SOUNDNAME };
enum { FTYPEDESC_GLOBAL = 1 };   /* TYPEDESCRIPTION.flags: this field is masked for global entity save/restore */
int atol(const char *);
static inline char *strcat_(char *d, const char *s) { strcpy_(d + strlen_(d), s); return d; }
/* the engine reports "nothing found" as the world (offset 0) */
#define FNullEnt(ed) ((ed) == NULL || g_engfuncs.pfnEntOffsetOfPEntity(ed) == 0)
#define SetVec(d, s) ((d)[0] = (s)[0], (d)[1] = (s)[1], (d)[2] = (s)[2])
static inline CBaseEntity *PRIVATE_(edict_t *ed) { return (CBaseEntity *)ed->pvPrivateData; }
#define NEXT_EDICT(ed) ((edict_t *)((char *)(ed) + 0x318))   /* sizeof(edict_t) in the engine's array */
#define EDICT_FREE(ed) ((ed)->free)
/* EHANDLE: an edict and the serial number it had */
static inline CBaseEntity *EHANDLE_Get(const EHANDLE *h) { edict_t *ed = h->m_pent; return ed && ed->serialnumber == h->m_serialnumber ? PRIVATE_(ed) : NULL; }
static inline void EHANDLE_Set(EHANDLE *h, CBaseEntity *p)
{
    if (p) { edict_t *ed = ENT(p->pev); h->m_pent = ed; if (ed) h->m_serialnumber = ed->serialnumber; }
    else { h->m_pent = NULL; h->m_serialnumber = 0; }
}

/* UTIL_ClientPrintAll / ClientPrint: always inlined by the original's compiler.  params: up to two strings, ended by NULL */
static inline void UTIL_ClientPrintAll(int msg_dest, const char *msg_name, const char *param1, const char *param2)
{
    if (g_fClientSide) return;
    MESSAGE_BEGIN(MSG_ALL, gmsgTextMsg, NULL, NULL);
    WRITE_BYTE(msg_dest);
    WRITE_STRING(msg_name);
    if (param1) WRITE_STRING(param1);
    if (param2) WRITE_STRING(param2);
    MESSAGE_END();
}
static inline void ClientPrint3(entvars_t *client, int msg_dest, const char *msg_name, const char *param1, const char *param2, const char *param3)
{
    if (g_fClientSide) return;
    MESSAGE_BEGIN(MSG_ONE, gmsgTextMsg, NULL, ENT(client));
    WRITE_BYTE(msg_dest);
    WRITE_STRING(msg_name);
    if (param1) WRITE_STRING(param1);
    if (param2) WRITE_STRING(param2);
    if (param3) WRITE_STRING(param3);
    MESSAGE_END();
}
static inline void ClientPrint(entvars_t *client, int msg_dest, const char *msg_name, const char *param1, const char *param2)
{
    ClientPrint3(client, msg_dest, msg_name, param1, param2, NULL);
}

/* GetClassPtr<T>: the object of an entity, created on first use (pev NULL: a new edict) */
static inline void *GetClassPtr(entvars_t *pev, int size, void **vtbl)
{
    if (!pev) {
        edict_t *ed = g_engfuncs.pfnCreateEntity();
        if (ed) pev = VARS(ed);
    }
    if (ENT(pev) && ENT(pev)->pvPrivateData) return ENT(pev)->pvPrivateData;
    CBaseEntity *p = g_engfuncs.pfnPvAllocEntPrivateData(ENT(pev), size);
    if (p) p->vtbl = vtbl;
    p->pev = pev;
    return p;
}
/* UTIL_TraceLine: the client DLL has a version of its own that hits everything */
void ClientSide_TraceLine(const float *start, const float *end, TraceResult *tr);
static inline void UTIL_TraceLine(const float *start, const float *end, int ignoreMonsters, edict_t *ignore, TraceResult *tr)
{
    if (g_fClientSide) ClientSide_TraceLine(start, end, tr);
    else g_engfuncs.pfnTraceLine(start, end, ignoreMonsters, ignore, tr);
}
GLOBAL(TYPEDESCRIPTION, gEntvarsDescription[87]);   /* 37CE90 */
GLOBAL(TYPEDESCRIPTION, CBaseEntity_m_SaveData[5]);        /* 37BE78 */
int CBaseEntity_Restore(void *self, CRestore *restore);

int UTIL_SharedRandomLong(unsigned seed, int low, int high);
float UTIL_SharedRandomFloat(unsigned seed, float low, float high);
void UTIL_UnsetGroupTrace(void);
float *UTIL_VecToAngles(float *result, const float *vec);
int UTIL_EntitiesInBox(CBaseEntity **pList, int listMax, const float *mins, const float *maxs, int flagMask);
CBaseEntity *UTIL_FindEntityInSphere(CBaseEntity *pStartEntity, const float *vecCenter, float flRadius, float *pflDistSq);
CBaseEntity *UTIL_FindEntityByClassname(CBaseEntity *pStartEntity, const char *szName);
CBaseEntity *UTIL_PlayerByIndex(int playerIndex);
int UTIL_GetPlayerUserId(int playerIndex);
void UTIL_EmitAmbientSound(edict_t *entity, const float *vecOrigin, const char *samp, float vol, float attenuation, int fFlags, int pitch);
void UTIL_ScreenShake(const float *center, float amplitude, float frequency, float duration, float radius);
void UTIL_ScreenFadeBuild(ScreenFade *fade, const float *color, float fadeTime, float fadeHold, int alpha, int flags);
void UTIL_ScreenFadeWrite(const ScreenFade *fade, CBaseEntity *pEntity);
void UTIL_ScreenFadeAll(const float *color, float fadeTime, float fadeHold, int alpha, int flags);
void UTIL_ScreenFade(CBaseEntity *pEntity, const float *color, float fadeTime, float fadeHold, int alpha, int flags);
char *UTIL_dtos1(int d);
char *UTIL_dtos2(int d);
void UTIL_ShowMessage(const char *pString, CBaseEntity *pEntity);
void UTIL_ShowMessageAll(const char *pString);
void UTIL_SetOrigin(entvars_t *pev, const float *vecOrigin);
float UTIL_Approach(float target, float value, float speed);
char *UTIL_VarArgs(const char *format, ...);
void UTIL_LogPrintf(const char *fmt, ...);
BOOL UTIL_IsMasterTriggered(string_t sMaster, CBaseEntity *pActivator);
void UTIL_BloodStream(const float *origin, const float *direction, int color, int amount);
void UTIL_BloodDrips(const float *origin, int color, int amount);
float *UTIL_RandomBloodVector(float *result);
void UTIL_BloodDecalTrace(TraceResult *pTrace, int bloodColor);
void UTIL_DecalTrace(TraceResult *pTrace, int decalNumber);
void UTIL_PlayerDecalTrace(TraceResult *pTrace, int playernum, int decalNumber, BOOL bIsCustom);
void UTIL_Sparks(const float *position);
void UTIL_Ricochet(const float *position, float scale);
void UTIL_StringToVector(float *pVector, const char *pString);
float *UTIL_ClampVectorToBox(float *result, const float *input, const float *clampSize);
void UTIL_Remove(CBaseEntity *pEntity);
void UTIL_PrecacheOther(const char *szClassname);
void UTIL_StripToken(const char *pKey, char *pDest);
byte UTIL_TextureHit(TraceResult *ptr, float srcx, float srcy, float srcz, float endx, float endy, float endz);

int CSaveRestoreBuffer_EntityIndexOffset(void *self, int eoLookup);
int CSaveRestoreBuffer_EntityIndex(void *self, edict_t *pentLookup);
edict_t *CSaveRestoreBuffer_EntityFromIndex(void *self, int entityIndex);
int CSaveRestoreBuffer_TokenHash(void *self, const char *pszToken);
void CSave_WriteTime(CSave *self, const char *pname, const float *data, int count);
void CSave_WriteString(CSave *self, const char *pname, const string_t *stringId, int count);
void CSave_WriteVector(CSave *self, const char *pname, const float *value, int count);
void CSave_WritePositionVector(CSave *self, const char *pname, const float *value, int count);
void CSave_WriteFunction(CSave *self, const char *pname, void **data);
void EntvarsKeyvalue(entvars_t *pev, KeyValueData *pkvd);
int CSave_WriteFields(CSave *self, const char *pname, void *pBaseData, TYPEDESCRIPTION *pFields, int fieldCount);
void CSave_BufferField(CSave *self, const char *pname, int size, const void *pdata);
void CSave_BufferData(CSave *self, const void *pdata, int size);
int CRestore_ReadField(CRestore *self, void *pBaseData, TYPEDESCRIPTION *pFields, int fieldCount, int startField, const char *pName, void *pData);
int CRestore_ReadFields(CRestore *self, const char *pname, void *pBaseData, TYPEDESCRIPTION *pFields, int fieldCount);
void CRestore_BufferReadBytes(CRestore *self, char *pOutput, int size);

CBaseEntity *CBaseEntity_InstanceEdict(edict_t *pent);
float *Vector_Normalize(const float *vec, float *result);
void CBaseEntity_UpdateOnRemove(CBaseEntity *self);
int SENTENCEG_Lookup(const char *sample, char *sentencenum);
byte TEXTURETYPE_Find(const char *name);
void VectorAngles(const float *forward, float *angles);
#endif
