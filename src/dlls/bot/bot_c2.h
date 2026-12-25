#ifndef BOT_C2_H
#define BOT_C2_H
/* bot_c2.h: common declarations of the bot sources (ReGameDLL bot.h, bot_util.h, cs_bot.h) */
#include "cbase_c2.h"
#include "bot_cvars_c2.h"
#define true 1
#define false 0
#pragma GCC diagnostic ignored "-Waddress-of-packed-member"

enum { UNASSIGNED, TERRORIST, CT, SPECTATOR };
enum { FL_ONGROUND = 0x200, FL_SPECTATOR = 0x4000000, FL_CLIENT = 0x8, FL_FAKECLIENT = 0x2000 };
enum { OBS_CHASE_LOCKED = 1, OBS_CHASE_FREE = 2, OBS_ROAMING = 3, OBS_IN_EYE = 4 };
enum { IN_ATTACK = 1, IN_JUMP = 2, IN_DUCK = 4, IN_FORWARD = 8, IN_BACK = 0x10, IN_USE = 0x20, IN_MOVELEFT = 0x200, IN_MOVERIGHT = 0x400, IN_ATTACK2 = 0x800, IN_RELOAD = 0x2000 };

typedef struct { int iSlot, iPosition; const char *pszAmmo1; int iMaxAmmo1; const char *pszAmmo2; int iMaxAmmo2; const char *pszName; int iMaxClip, iId, iFlags, iWeight; } ItemInfo;
GLOBAL(float, g_flBotCommandInterval);            /* 380550 */
GLOBAL(float, g_flBotFullThinkInterval);          /* 380554 */
GLOBAL(ItemInfo, g_ItemInfoArray[32]);            /* 527D40: CBasePlayerItem::ItemInfoArray */
GLOBAL(int, g_fClientSide);                       /* 7D6D4C: running client-side prediction */
#include "plat_clientside.h"   /* Vita: the server thread has its own copy */
GLOBAL(globalvars_t *, g_pClientGlobals);         /* 552B94 */
GLOBAL(void, (*g_pfnAngleVectors)(const float *angles, float *forward, float *right, float *up)); /* 543148 */

/* --- util.h helpers the original inlines everywhere */
static inline CBaseEntity *UTIL_PlayerByIndex(int i)
{
    if (i > 0 && i <= gpGlobals->maxClients) {
        edict_t *ed = g_engfuncs.pfnPEntityOfEntIndex(i);
        if (ed && !ed->free) return PRIVATE(ed);
    }
    return NULL;
}
/* !FNullEnt(entity) */
static inline int UTIL_IsValidEntity(void *entity)
{
    CBaseEntity *e = entity;
    return e && e->pev && g_engfuncs.pfnEntOffsetOfPEntity(ENT(e->pev)) != 0;
}
static inline void UTIL_MakeVectors(const float *angles)
{
    globalvars_t *g = g_fClientSide ? g_pClientGlobals : gpGlobals;
    g_pfnAngleVectors(angles, g->v_forward, g->v_right, g->v_up);
}
static inline void VectorCopy(const float *a_, float *o_) { /* Vita: may point into packed Xbox structs */ typedef float __attribute__((aligned(1))) vcf_u; const vcf_u *a = a_; vcf_u *o = o_; o[0] = a[0]; o[1] = a[1]; o[2] = a[2]; }
static inline void VectorSubtract(const float *a, const float *b, float *o) { o[0] = a[0] - b[0]; o[1] = a[1] - b[1]; o[2] = a[2] - b[2]; }
static inline void VectorAdd(const float *a, const float *b, float *o) { o[0] = a[0] + b[0]; o[1] = a[1] + b[1]; o[2] = a[2] + b[2]; }
static inline void VectorSet(float *o, float x, float y, float z) { o[0] = x; o[1] = y; o[2] = z; }
static inline xreal DotProduct(const float *a, const float *b) { return (xreal)a[0] * b[0] + (xreal)a[1] * b[1] + (xreal)a[2] * b[2]; }

/* --- timers (bot_util.h) */
static inline void CountdownTimer_Start(CountdownTimer *t, float duration) { t->m_timestamp = gpGlobals->time + duration; t->m_duration = duration; }
static inline int CountdownTimer_IsElapsed(const CountdownTimer *t) { return gpGlobals->time > t->m_timestamp; }

/* --- EHANDLE (inlined; the stand-alone copies are EHANDLE_Get / _Set / _IsValid in cbase.cpp) */
static inline CBaseEntity *EHandle_Get(const EHANDLE *h)
{
    edict_t *ed = h->m_pent;
    return ed && ed->serialnumber == h->m_serialnumber ? PRIVATE(ed) : NULL;
}
static inline int EHandle_IsValid(const EHANDLE *h) { edict_t *ed = h->m_pent; return ed && ed->serialnumber == h->m_serialnumber; }
static inline void EHandle_Set(EHANDLE *h, void *entity)
{
    CBaseEntity *e = entity;
    h->m_pent = e ? ENT(e->pev) : NULL;
    h->m_serialnumber = h->m_pent ? ((edict_t *)h->m_pent)->serialnumber : 0;
}
#ifdef XREAL_X87
#define xsqrt(x) __builtin_sqrtl(x)
#else
#define xsqrt(x) sqrt(x)
#endif
static inline xreal Length2D(const float *v) { return xsqrt((xreal)v[0] * v[0] + (xreal)v[1] * v[1]); }
static inline xreal Distance2D(const float *a, const float *b) { xreal x = (xreal)a[0] - b[0], y = (xreal)a[1] - b[1]; return xsqrt(x * x + y * y); }
static inline xreal Length(const float *v) { return xsqrt(DotProduct(v, v)); }
static inline xreal Distance(const float *a, const float *b) { xreal x = (xreal)a[0] - b[0], y = (xreal)a[1] - b[1], z = (xreal)a[2] - b[2]; return xsqrt(x * x + y * y + z * z); }
double tan(double); double atan2(double, double); double acos(double);
static inline xreal fabs_(xreal x) { return x < 0 ? -x : x; }

/* --- other modules */
float *Vector_Normalize(const float *v, float *result);
int FClassnameIs(entvars_t *pev, const char *name);
int EHANDLE_IsValid(EHANDLE *self);
CBaseEntity *EHANDLE_Get(EHANDLE *self);
void EHANDLE_Set(EHANDLE *self, void *entity);
float *UTIL_VecToAngles(float *result, const float *vec);
void CONSOLE_ECHO(const char *format, ...);
void CBasePlayer_Spawn(void *self);
int CBasePlayer_TakeDamage(void *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType);
void CBasePlayer_Killed(void *self, entvars_t *pevAttacker, int iGib);
void ClientCommand(edict_t *pEntity);
CBaseEntity *CBaseEntity_InstanceEdict(edict_t *pent);
void VectorAngles(const float *forward, float *angles);
int vsprintf(char *, const char *, __builtin_va_list);

/* --- bot.cpp */
int CBot_TakeDamage(CBot *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType);
void CBot_Killed(CBot *self, entvars_t *pevAttacker, int iGib);
CBot *CBot_CBot(CBot *self);
void CBot_BotThink(CBot *self);
bool CBot_Jump(CBot *self, bool mustJump);
bool CBot_IsJumping(CBot *self);
float CBot_GetActiveWeaponAmmoRatio(CBot *self);
bool CBot_IsActiveWeaponClipEmpty(CBot *self);
bool CBot_IsActiveWeaponOutOfAmmo(CBot *self);
bool CBot_IsUsingScope(CBot *self);
void CBot_ClientCommand(void *self, const char *cmd, const char *arg1, const char *arg2, const char *arg3);
bool CBot_IsEnemy(void *self, void *pEntity);
int CBot_GetEnemiesRemaining(void *self);
int CBot_GetFriendsRemaining(void *self);
bool CBot_IsLocalPlayerWatchingMe(void *self);
void CBot_PrintIfWatched(void *self, const char *format, ...);

/* --- bot_util.cpp */
enum { BOT_EASY, BOT_NORMAL, BOT_HARD, BOT_EXPERT };
enum { dont_ignore_monsters = 0, ignore_monsters = 1, ignore_glass = 0x100 };
enum { SVC_TEMPENTITY = 23 };
typedef struct { vec3_t lo, hi; } Extent;
GLOBAL(float, cosTable[256]);                     /* 542600 */
char *UTIL_VarArgs(const char *format, ...);
float NormalizeAnglePositive(float angle);
int UTIL_ClientsInGame(void);
int UTIL_HumansInGame(bool ignoreSpectators);
int UTIL_BotsInGame(void);
bool UTIL_KickBotFromTeam(int kickTeam);
bool UTIL_IsTeamAllBots(int team);
CBasePlayer *UTIL_GetClosestPlayer(const float *pos, float *distance);
bool UTIL_IsVisibleToTeam(const float *spot, int team);
CBaseEntity *UTIL_GetLocalPlayer(void);
void UTIL_DrawBeamPoints(float x1, float y1, float z1, float x2, float y2, float z2, int iLifetime, byte bRed, byte bGreen, byte bBlue);
void InitBotTrig(void);
float BotSIN(float angle);
int Extent_Contains(const Extent *self, const float *pos);
int GetDifficultyLevel(void);
static inline xreal BotCOS(float angle) { return cosTable[(int)(NormalizeAnglePositive(angle) * (float)(255.0f / 360.0f))]; }
static inline void UTIL_TraceLine(const float *start, const float *end, int flags, edict_t *skip, TraceResult *tr) { g_engfuncs.pfnTraceLine(start, end, flags, skip, tr); }
enum { DEAD_NO, DEAD_DYING, DEAD_DEAD, DEAD_RESPAWNABLE };
enum { NORTH, EAST, SOUTH, WEST, NUM_DIRECTIONS };
enum { WEAPON_P228 = 1, WEAPON_SCOUT = 3, WEAPON_HEGRENADE, WEAPON_XM1014, WEAPON_C4, WEAPON_MAC10, WEAPON_AUG, WEAPON_SMOKEGRENADE, WEAPON_ELITE, WEAPON_FIVESEVEN, WEAPON_UMP45, WEAPON_SG550, WEAPON_GALIL,
       WEAPON_FAMAS, WEAPON_USP, WEAPON_GLOCK18, WEAPON_AWP, WEAPON_MP5N, WEAPON_M249, WEAPON_M3, WEAPON_M4A1, WEAPON_TMP, WEAPON_G3SG1, WEAPON_FLASHBANG, WEAPON_DEAGLE, WEAPON_SG552, WEAPON_AK47, WEAPON_KNIFE, WEAPON_P90 };
GLOBAL(cvar_t, mp_friendlyfire);                  /* 37D498 */
GLOBAL(bool, g_bClientShield);                    /* 552BA8 */
int isspace(int); int tolower(int);
float Vector_NormalizeInPlace(float *self);       /* returns the length */
bool Vector2D_IsLengthLessThan(const float *self, float length);
float Vector2D_NormalizeInPlace(float *self);
bool Vector_IsLengthLessThan(const float *self, float length);
bool Vector_IsLengthGreaterThan(const float *self, float length);
int IsSecondaryWeaponItem(CBasePlayerItem *item);
int CBasePlayer_IsProtectedByShield(CBasePlayer *self);
bool IsNotDead(CBaseEntity *entity);
int OppositeDirection(int dir);
float DirectionToAngle(int dir);
int AngleToDirection(float angle);
float NormalizeAngle(float angle);
bool VectorsAreEqual(const float *a, const float *b, float tolerance);
float GetBotNameSkill(const char *name);
#endif
