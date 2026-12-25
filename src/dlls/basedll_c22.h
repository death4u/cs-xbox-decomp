#ifndef BASEDLL_C22_H
#define BASEDLL_C22_H
/* basedll_c22.h: declarations shared by the base modules 0x126000-0x13A800 (cbase, items, effects, h_cycler, ammo,
 * lights, doors, weapons). */
#include "cbase_c2.h"
#include "cbase_enums_c2.h"

typedef struct cvar_s { const char *name, *string; int flags; float value; struct cvar_s *next; } cvar_t;
enum { GLOBAL_OFF, GLOBAL_ON, GLOBAL_DEAD };
enum { kRenderNormal, kRenderTransColor, kRenderTransTexture, kRenderGlow, kRenderTransAlpha, kRenderTransAdd };

GLOBAL(int, g_bClientDllCall);                    /* 7D6D4C: nonzero while the client DLL runs shared code: no engine side effects */
GLOBAL(CGlobalState, gGlobalState);               /* 562318 */
GLOBAL(TYPEDESCRIPTION, gEntvarsDescription[87]); /* 37CE90 */
#define ENTVARS_COUNT 87
GLOBAL(int, gEvilImpulse101);                     /* 527A90 */
#define WEAPON_SUIT_BIT 0x80000000

/* round an x87 intermediate where the original stores it to a float */
static inline float FloatStore(xreal x) { volatile float f = x; return f; }
static inline void VectorCopy(const float *a_, float *b_) { /* Vita: may point into packed Xbox structs */ typedef float __attribute__((aligned(1))) vcf_u; const vcf_u *a = a_; vcf_u *b = b_; b[0] = a[0]; b[1] = a[1]; b[2] = a[2]; }
static inline void VectorSet(float *v, float x, float y, float z) { v[0] = x; v[1] = y; v[2] = z; }
static inline void VectorClear(float *v) { v[0] = v[1] = v[2] = 0; }
/* CBaseEntity::Instance of an edict the engine returned, and of 0 (the world) */
static inline CBaseEntity *GET_PRIVATE(edict_t *ed) { return ed ? ed->pvPrivateData : NULL; }
static inline CBaseEntity *Instance(edict_t *ed) { if (!ed) ed = g_engfuncs.pfnPEntityOfEntOffset(0); return ed ? ed->pvPrivateData : NULL; }
static inline int ENT_IS_NULL(edict_t *ed) { return !ed || !g_engfuncs.pfnEntOffsetOfPEntity(ed); }

/* GetClassPtr<T>: the object of an entity, created on first use (pev NULL: a new edict) */
static inline void *GetClassPtr(entvars_t *pev, int size, void **vtbl)
{
    if (!pev) {
        edict_t *ed = g_engfuncs.pfnCreateEntity();
        if (ed) pev = VARS(ed);
    }
    edict_t *ed = ENT(pev);
    if (ed && ed->pvPrivateData) return ed->pvPrivateData;
    CBaseEntity *entity = g_engfuncs.pfnPvAllocEntPrivateData(ed, size);
    if (entity) entity->vtbl = vtbl;
    entity->pev = pev;
    return entity;
}

/* engine calls that are skipped while the client DLL runs the shared code */
static inline int PRECACHE_MODEL(const char *name) { return g_bClientDllCall ? 0 : g_engfuncs.pfnPrecacheModel(name); }
static inline void PRECACHE_SOUND(const char *name) { if (!g_bClientDllCall) g_engfuncs.pfnPrecacheSound(name); }
static inline void SET_MODEL(edict_t *ed, const char *name) { if (!g_bClientDllCall) g_engfuncs.pfnSetModel(ed, name); }
static inline void SET_ORIGIN(edict_t *ed, const float *org) { if (!g_bClientDllCall) g_engfuncs.pfnSetOrigin(ed, org); }

/* UTIL_TraceLine: the client DLL has a version of its own that hits everything */
void ClientSide_TraceLine(const float *start, const float *end, TraceResult *tr);
static inline void UTIL_TraceLine(const float *start, const float *end, int ignoreMonsters, edict_t *ignore, TraceResult *tr)
{
    if (g_bClientDllCall) ClientSide_TraceLine(start, end, tr);
    else g_engfuncs.pfnTraceLine(start, end, ignoreMonsters, ignore, tr);
}
/* CBaseEntity::ShouldToggle: does the use type change the current state? */
static inline int ShouldToggle(int useType, int currentState)
{
    if (useType != USE_TOGGLE && useType != USE_SET && (currentState ? useType == USE_ON : useType == USE_OFF)) return 0;
    return 1;
}
static inline float RandomFloat(float low, float high) { return g_engfuncs.pfnRandomFloat(low, high); }

/* util.cpp, vector.h */
float *Vector_Normalize(const float *self, float *result);
void UTIL_SetOrigin(entvars_t *pev, const float *origin);
float *VecBModelOrigin(entvars_t *pev, float *result);
void UTIL_Remove(void *entity);
void CBaseEntity_UpdateOnRemove(void *self);
/* UTIL_Remove as the compiler inlined it */
static inline void UTIL_RemoveNow(void *entity)
{
    entvars_t *pev = ((CBaseEntity *)entity)->pev;
    CBaseEntity_UpdateOnRemove(entity);
    pev->flags |= FL_KILLME;
    pev->targetname = 0;
}

void CBaseEntity_SUB_UseTargets(void *self, void *activator, int useType, float value);
void EMIT_SOUND_DYN(const char *sample, edict_t *entity, int channel, float volume, float attenuation, int flags, int pitch);
/* the original inlined EMIT_SOUND with the default flags and pitch */
static inline void EMIT_SOUND_NORM(edict_t *entity, int channel, const char *sample, float volume, float attenuation) { EMIT_SOUND_DYN(sample, entity, channel, volume, attenuation, 0, 100); }
void EMIT_SOUND_SUIT(edict_t *entity, const char *sample);
#define VOL_NORM 1.0f
#ifndef ATTN_NORM
#define ATTN_NORM 0.8f
#endif
#define ATTN_IDLE 2.0f
#define ATTN_STATIC 1.25f
#ifndef PLAYER_C2_H
#define EMIT_SOUND(entity, channel, sample, volume, attenuation) EMIT_SOUND_DYN(sample, entity, channel, volume, attenuation, 0, 100)
#endif

void CBreakable_MaterialSoundPrecache(int precacheMaterial);
void CBaseDelay_KeyValue(void *self, KeyValueData *pkvd);
int CBaseDelay_Save(void *self, void *save);
int CBaseDelay_Restore(void *self, void *restore);
int CBaseToggle_Save(void *self, CSave *save);
int CBaseToggle_Restore(void *self, void *restore);
void SetMovedir(entvars_t *pev);

/* world.cpp, saverestore */
globalentity_t *CGlobalState_Find(CGlobalState *self, string_t globalname);
void CGlobalState_EntityAdd(CGlobalState *self, string_t globalname, string_t mapName, int state);
void CGlobalState_EntityUpdate(CGlobalState *self, string_t globalname, string_t mapname);
void EntvarsKeyvalue(entvars_t *pev, KeyValueData *pkvd);
int CSave_WriteFields(void *self, const char *pname, void *pBaseData, TYPEDESCRIPTION *pFields, int fieldCount);
int CRestore_ReadFields(void *self, const char *pname, void *pBaseData, TYPEDESCRIPTION *pFields, int fieldCount);

/* combat.cpp, weapons.cpp */
typedef struct { CBaseEntity *pEntity; float amount; int type; } MULTIDAMAGE;
GLOBAL(MULTIDAMAGE, gMultiDamage);                /* 5283D8 */
static inline void ClearMultiDamage(void) { gMultiDamage.pEntity = NULL; gMultiDamage.amount = 0; gMultiDamage.type = 0; }
void ApplyMultiDamage(entvars_t *pevInflictor, entvars_t *pevAttacker);
void UTIL_DecalTrace(TraceResult *tr, int decalNumber);
void UTIL_Sparks(const float *position);
int ENTINDEX_short(void *entity);
void CBaseEntity_SUB_Remove(CBaseEntity *self);

/* cbase.cpp */
int FNullEnt_pev(entvars_t *pev);
void CSaveRestoreBuffer_CSaveRestoreBuffer(CSave *self, SAVERESTOREDATA *pdata);
void CRestore_CRestore(CRestore *self, SAVERESTOREDATA *pdata);
int DispatchSpawn(edict_t *pent);
CBaseEntity *FindGlobalEntity(string_t classname, string_t globalname);
void *EHANDLE_Get(const EHANDLE *self);
void *EHANDLE_Set(EHANDLE *self, void *entity);
int EHANDLE_IsValid(const EHANDLE *self);
void SetObjectCollisionBox(entvars_t *pev);
int CBaseEntity_Save(void *self, void *save);
int CBaseEntity_Restore(void *self, void *restore);
void CBaseEntity_MakeDormant(void *self);
CBaseEntity *CBaseEntity_Create(const char *szName, const float *origin, const float *angles, edict_t *pentOwner);
#endif
