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
#endif
