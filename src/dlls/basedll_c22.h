#ifndef BASEDLL_C22_H
#define BASEDLL_C22_H
/* basedll_c22.h: declarations shared by the base modules 0x126000-0x13A800 (cbase, items, effects, h_cycler, ammo,
 * lights, doors, weapons). */
#include "cbase_c2.h"

typedef struct { int fieldType; const char *fieldName; int fieldOffset; short fieldSize, flags; } TYPEDESCRIPTION;
typedef struct cvar_s { const char *name, *string; int flags; float value; struct cvar_s *next; } cvar_t;
enum { at_notice, at_console, at_aiconsole, at_warning, at_error, at_logged };
enum { MOVETYPE_NONE, MOVETYPE_WALK = 3, MOVETYPE_STEP, MOVETYPE_FLY, MOVETYPE_TOSS, MOVETYPE_PUSH, MOVETYPE_NOCLIP,
       MOVETYPE_FLYMISSILE, MOVETYPE_BOUNCE, MOVETYPE_BOUNCEMISSILE, MOVETYPE_FOLLOW };
enum { SOLID_NOT, SOLID_TRIGGER, SOLID_BBOX, SOLID_SLIDEBOX, SOLID_BSP };
enum { USE_OFF, USE_ON, USE_SET, USE_TOGGLE };
enum { GLOBAL_OFF, GLOBAL_ON, GLOBAL_DEAD };
enum { kRenderNormal, kRenderTransColor, kRenderTransTexture, kRenderGlow, kRenderTransAlpha, kRenderTransAdd };
#define FL_CLIENT 0x8
#define FL_ONGROUND 0x200
#define FL_KILLME 0x40000000
#define FL_DORMANT 0x80000000
#define EF_NODRAW 0x80
#define EF_NOINTERP 0x20
#define FCAP_MUST_SPAWN 0x4
#define FCAP_DONT_SAVE 0x80000000

GLOBAL(int, g_bClientDllCall);                    /* 7D6D4C: nonzero while the client DLL runs shared code: no engine side effects */
GLOBAL(CGlobalState, gGlobalState);               /* 562318 */
GLOBAL(TYPEDESCRIPTION, gEntvarsDescription[87]); /* 37CE90 */
#define ENTVARS_COUNT 87

static inline void VectorCopy(const float *a, float *b) { b[0] = a[0]; b[1] = a[1]; b[2] = a[2]; }
static inline void VectorSet(float *v, float x, float y, float z) { v[0] = x; v[1] = y; v[2] = z; }
static inline void VectorClear(float *v) { v[0] = v[1] = v[2] = 0; }
/* CBaseEntity::Instance of an edict the engine returned, and of 0 (the world) */
static inline CBaseEntity *GET_PRIVATE(edict_t *ed) { return ed ? ed->pvPrivateData : NULL; }
static inline CBaseEntity *Instance(edict_t *ed) { if (!ed) ed = g_engfuncs.pfnPEntityOfEntOffset(0); return ed ? ed->pvPrivateData : NULL; }
static inline int ENT_IS_NULL(edict_t *ed) { return !ed || !g_engfuncs.pfnEntOffsetOfPEntity(ed); }

/* engine calls that are skipped while the client DLL runs the shared code */
static inline void PRECACHE_MODEL(const char *name) { if (!g_bClientDllCall) g_engfuncs.pfnPrecacheModel(name); }
static inline void PRECACHE_SOUND(const char *name) { if (!g_bClientDllCall) g_engfuncs.pfnPrecacheSound(name); }
static inline void SET_MODEL(edict_t *ed, const char *name) { if (!g_bClientDllCall) g_engfuncs.pfnSetModel(ed, name); }
static inline void SET_ORIGIN(edict_t *ed, const float *org) { if (!g_bClientDllCall) g_engfuncs.pfnSetOrigin(ed, org); }

/* util.cpp, vector.h */
float *Vector_Normalize(const float *self, float *result);
void UTIL_SetOrigin(entvars_t *pev, const float *origin);
float *VecBModelOrigin(entvars_t *pev, float *result);
void UTIL_Remove(void *entity);

/* world.cpp, saverestore */
globalentity_t *CGlobalState_Find(CGlobalState *self, string_t globalname);
void CGlobalState_EntityAdd(CGlobalState *self, string_t globalname, string_t mapName, int state);
void CGlobalState_EntityUpdate(CGlobalState *self, string_t globalname, string_t mapname);
void EntvarsKeyvalue(entvars_t *pev, KeyValueData *pkvd);
int CSave_WriteFields(void *self, const char *pname, void *pBaseData, TYPEDESCRIPTION *pFields, int fieldCount);
int CRestore_ReadFields(void *self, const char *pname, void *pBaseData, TYPEDESCRIPTION *pFields, int fieldCount);

/* cbase.cpp */
int FNullEnt(entvars_t *pev);
void CSaveRestoreBuffer_CSaveRestoreBuffer(CSaveRestoreBuffer *self, SAVERESTOREDATA *pdata);
void CRestore_CRestore(CRestore *self, SAVERESTOREDATA *pdata);
int DispatchSpawn(edict_t *pent);
CBaseEntity *FindGlobalEntity(string_t classname, string_t globalname);
void *EHANDLE_Get(const EHANDLE *self);
void EHANDLE_Set(EHANDLE *self, void *entity);
int EHANDLE_IsValid(const EHANDLE *self);
void SetObjectCollisionBox(entvars_t *pev);
int CBaseEntity_Save(void *self, void *save);
int CBaseEntity_Restore(void *self, void *restore);
void CBaseEntity_MakeDormant(void *self);
CBaseEntity *CBaseEntity_Create(const char *szName, const float *origin, const float *angles, edict_t *pentOwner);
#endif
