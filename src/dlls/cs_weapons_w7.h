#ifndef CS_WEAPONS_W7_H
#define CS_WEAPONS_W7_H
/* cs_weapons_w7.h: additions to cs_weapons.h by agent w7 (candidates to merge into it) */
#include "cs_weapons.h"

/* fsqrt of an x87 intermediate (sqrt() would round it to double first) */
#ifdef XREAL_X87
static inline xreal W_sqrtx(xreal x) { xreal r; __asm__("fsqrt" : "=t"(r) : "0"(x)); return r; }
#else
#define W_sqrtx(x) sqrt(x)
#endif

/* W_ShootBulletEx with the scale of the punch angle in the event's iparams (100 in most weapons) */
static inline void W_ShootBulletPD(CBasePlayerWeapon *w, float flSpread, float flDamage, float flBulletType, int iPenetration,
                                   float flRangeModifier, unsigned short usFireEvent, int bparam1, int bparam2, float punchscale,
                                   float flDistance)
{
    FireBullets3Args args;
    float evangles[3];
    W_FireBullets(w, 1, flSpread, flDamage, flBulletType, iPenetration, flRangeModifier, flDistance, &args, evangles);
    entvars_t *pev = w->m_pPlayer->pev;
    int ipx = (int)(pev->punchangle[0] * punchscale);
    int ipy = (int)(pev->punchangle[1] * punchscale);
    W_Event(w, usFireEvent, evangles, args.vecSpreadRand[0], args.vecSpreadRand[1], ipx, ipy, bparam1, bparam2);
}
#define W_ShootBulletP(w, spread, dmg, type, pen, range, ev, b1, b2, ps) W_ShootBulletPD(w, spread, dmg, type, pen, range, ev, b1, b2, ps, 0.0f)

/* TraceResult (hlsdk) */
typedef struct TraceResult {
    int fAllSolid, fStartSolid, fInOpen, fInWater;  /* 00 */
    float flFraction;           /* 10 */
    float vecEndPos[3];         /* 14 */
    float flPlaneDist;          /* 20 */
    float vecPlaneNormal[3];    /* 24 */
    edict_t *pHit;              /* 30 */
    int iHitgroup;              /* 34 */
} TraceResult;
#define dont_ignore_monsters 0
#define ignore_monsters 1
#define point_hull 0
#define human_hull 1
#define large_hull 2
#define head_hull 3
#define TRACE_LINE_E(v1, v2, nomon, skip, tr) ENGFN(pfnTraceLine, void, const float *, const float *, int, edict_t *, TraceResult *)(v1, v2, nomon, skip, tr)
#define TRACE_HULL(v1, v2, nomon, hull, skip, tr) ENGFN(pfnTraceHull, void, const float *, const float *, int, int, edict_t *, TraceResult *)(v1, v2, nomon, hull, skip, tr)
#define ENT_OFS(ofs) ENGFN(pfnPEntityOfEntOffset, edict_t *, int)(ofs)   /* ENT(offset) */
/* the client side's trace (prediction): a line through the client's world, monsters never ignored */
void CL_TraceLine(const float *start, const float *end, TraceResult *tr);   /* 18E020 */
/* UTIL_TraceLine as inlined in the weapons */
#define W_TraceLine(v1, v2, nomon, skip, tr) do { if (g_bClientWeapons) CL_TraceLine(v1, v2, tr); else TRACE_LINE_E(v1, v2, nomon, skip, tr); } while (0)
/* CBaseEntity::Instance(edict) */
static inline CBaseEntity *W_Instance(edict_t *pent)
{
    if (!pent) { pent = ENT_OFS(0); if (!pent) return 0; }
    return (CBaseEntity *)pent->pvPrivateData;
}
/* entity virtuals */
#define Classify(e) VFN(e, 0x02C, int)(e)
#define TraceAttack(e, pevAttacker, flDamage, vecDir, ptr, bits) VFN(e, 0x034, void, entvars_t *, float, Vector3, TraceResult *, int)(e, pevAttacker, flDamage, vecDir, ptr, bits)
#define TakeDamage(e, pevInflictor, pevAttacker, flDamage, bits) VFN(e, 0x038, int, entvars_t *, entvars_t *, float, int)(e, pevInflictor, pevAttacker, flDamage, bits)
#define IsAlive(e) VFN(e, 0x098, int)(e)
#define IsBSPModel(e) VFN(e, 0x09C, int)(e)
typedef struct Vector3 { float x, y, z; } Vector3;   /* a Vector passed by value */
#define CLASS_NONE 0
#define CLASS_MACHINE 1
#define DMG_BULLET 2
#define DMG_NEVERGIB 0x1000
/* multi-damage (weapons.cpp) */
typedef struct MULTIDAMAGE { CBaseEntity *pEntity; float amount; int type; } MULTIDAMAGE;
GLOBAL(MULTIDAMAGE, gMultiDamage);          /* 5283D8 */
static inline void W_ClearMultiDamage(void) { gMultiDamage.pEntity = 0; gMultiDamage.amount = 0; gMultiDamage.type = 0; }
static inline void W_ApplyMultiDamage(entvars_t *pevInflictor, entvars_t *pevAttacker)
{
    if (!gMultiDamage.pEntity) return;
    TakeDamage(gMultiDamage.pEntity, pevInflictor, pevAttacker, gMultiDamage.amount, gMultiDamage.type);
}
/* the Xbox build's lag compensation for melee traces (server side): Start(player, weapon) / Finish() */
typedef struct CLagCompensation { void **vtbl; } CLagCompensation;
GLOBAL(CLagCompensation *, g_pLagCompensation);   /* 552B08 */
#define LagComp_Start(p, w) VFN(g_pLagCompensation, 0x08, void, CBasePlayer *, void *)(g_pLagCompensation, p, w)
#define LagComp_Finish() VFN(g_pLagCompensation, 0x10, void)(g_pLagCompensation)
float TEXTURETYPE_PlaySound(TraceResult *ptr, Vector3 vecSrc, Vector3 vecEnd, int iBulletType);   /* 152DD0 */
#define BULLET_PLAYER_CROWBAR 5
#define WRITE_SHORT(v) ENGFN(pfnWriteShort, void, int)(v)
#define WRITE_LONG(v) ENGFN(pfnWriteLong, void, int)(v)
#define ENTINDEX(e) ENGFN(pfnIndexOfEdict, int, edict_t *)(e)
#define INDEXENT(i) ENGFN(pfnPEntityOfEntIndex, edict_t *, int)(i)
#define SET_CLIENT_MAXSPEED(e, s) ENGFN(pfnSetClientMaxspeed, void, edict_t *, float)(e, s)
#define GETPLAYERUSERID(e) ENGFN(pfnGetPlayerUserId, int, edict_t *)(e)
/* the Xbox engine table has GetPlayerAuthId at 0x23C (slot 143; the hlsdk layout above names that slot differently) */
#define GETPLAYERAUTHID(e) ENGFN(pfnVoice_GetClientListening, const char *, edict_t *)(e)
#define FIND_ENTITY_BY_STRING(start, field, value) ENGFN(pfnFindEntityByString, edict_t *, edict_t *, const char *, const char *)(start, field, value)
#define OFFSET(e) ENGFN(pfnEntOffsetOfPEntity, int, edict_t *)(e)
#define FNullEnt(e) (!(e) || !OFFSET(e))
#define MSG_BROADCAST 0
#define MSG_ALL 2
#define MSG_SPEC 9
#define SVC_DIRECTOR 51
#define DRC_CMD_EVENT 2
#define DRC_FLAG_FACEPLAYER 128
/* bots and game rules (only the parts the weapons touch) */
typedef struct CBotManager { void **vtbl; } CBotManager;
GLOBAL(CBotManager *, TheBots);             /* 552A8C */
#define EVENT_BOMB_PLANTED 0x11
#define Bots_OnEvent(ev, a, b) VFN(TheBots, 0x24, void, int, void *, void *)(TheBots, ev, a, b)
typedef struct CHalfLifeMultiplay { PADTO(0x00, 0x84); int m_iC4Timer; /* 084 */ } CHalfLifeMultiplay;
GLOBAL(CHalfLifeMultiplay *, g_pGameRules); /* 552ADC */
/* the client side's bomb zone flag (prediction) */
GLOBAL(unsigned char, g_bClientInBombZone); /* 552B9C */
/* CGrenade (the parts the C4 touches) */
typedef struct CGrenade {
    CBASEENTITY_FIELDS
    PADTO(0x088, 0x191);
    unsigned char m_bIsC4;      /* 191 */
    PADTO(0x192, 0x1A8);
    float m_flNextFreq;         /* 1A8 */
} CGrenade;
/* not decompiled here (other ranges) */
void *CGrenade_ShootSatchelCharge(entvars_t *pevOwner, float ox, float oy, float oz, float ax, float ay, float az); /* 15DFC0 */
void Broadcast(const char *sentence);       /* 143920 */
#ifdef DECOMP_TEST
#define Training_BombPlanted w7o_Training_BombPlanted
#endif
void Training_BombPlanted(void);            /* 0E4D30: something for the training map only */
void UTIL_LogPrintf(const char *fmt, ...);  /* 14BC80 */
void CBasePlayer_SetBombIcon(CBasePlayer *p, int bFlash);   /* 119050 */
void CBaseEntity_SUB_Remove(void *e);       /* 14FBA0 */
#endif
