/* monsters_c2.c - what is left of the Half-Life monsters (decompiled from default.xbe; ReGameDLL monsters.cpp) */
#include "gamerules_c2.h"

GLOBAL(const int, g_iEnemy[14][14]);   /* 3A4890: relationship of the classes */
enum { R_AL = -2 /* (ALLY) pals. Good alternative to R_NO when applicable */, R_FR /* (FEAR) will run */, R_NO /* (NO RELATIONSHIP) disregard */, R_DL /* (DISLIKE) will attack */, R_HT /* (HATE) will attack this
    character instead of any visible DISLIKEd characters */, R_NM /* (NEMESIS) A monster Will ALWAYS attack its nemsis, no matter what */ };
enum { bits_COND_SEE_HATE = 2, bits_COND_SEE_FEAR = 4, bits_COND_SEE_DISLIKE = 8, bits_COND_SEE_ENEMY = 0x10, bits_COND_SEE_CLIENT = 0x200000, bits_COND_SEE_NEMESIS = 0x400000, FL_MONSTER = 0x20, FL_NOTARGET = 0x80 };
void CBaseAnimating_InitBoneControllers(CBaseAnimating *self);
void CBaseAnimating_ResetSequenceInfo(CBaseAnimating *self);

/* 15B420: CBaseMonster_ChangeYaw */
float CBaseMonster_ChangeYaw(CBaseMonster *self, int speed) { return 0; }

/* 15B430: CBaseMonster_MonsterInitDead (call after animation/pose is set up) */
void CBaseMonster_MonsterInitDead(CBaseMonster *self)
{
    entvars_t *pev = self->pev;
    CBaseAnimating_InitBoneControllers((CBaseAnimating *)self);
    pev->solid = SOLID_BBOX;
    pev->movetype = MOVETYPE_TOSS;   /* so he'll fall to ground */
    pev->frame = 0;
    CBaseAnimating_ResetSequenceInfo((CBaseAnimating *)self);
    pev->framerate = 0;
    /* copy health */
    pev->max_health = pev->health;
    pev->deadflag = DEAD_DEAD;
    g_engfuncs.pfnSetSize(ENT(pev), g_vecZero, g_vecZero);
    if (!g_fClientSide) g_engfuncs.pfnSetOrigin(ENT(pev), pev->origin);
    /* setup health counters, etc. */
    V_CBaseMonster_BecomeDead(self);
    self->m_pfnThink = CBaseEntity_SUB_Remove;
    pev->nextthink = gpGlobals->time + 0.5;
}

/* 15B500: CBaseMonster_KeyValue */
void CBaseMonster_KeyValue(CBaseMonster *self, KeyValueData *pkvd) { CBaseToggle_KeyValue((CBaseToggle *)self, pkvd); }

/* 15B510: CBaseMonster_IRelationship (returns an integer that describes the relationship between two types of monster) */
int CBaseMonster_IRelationship(CBaseMonster *self, CBaseEntity *pTarget)
{
    int own = V_CBaseEntity_Classify(self);
    return g_iEnemy[own][V_CBaseEntity_Classify(pTarget)];
}

/* 15B540: CBaseMonster_Look (builds a list of the things this monster sees within the distance, and sets the conditions for them.  Look for enemies, prey...) */
void CBaseMonster_Look(CBaseMonster *self, int iDistance)
{
    int iSighted = 0;
    /* DON'T let visibility information from last frame sit around! */
    self->m_afConditions &= ~(bits_COND_SEE_HATE | bits_COND_SEE_DISLIKE | bits_COND_SEE_ENEMY | bits_COND_SEE_FEAR | bits_COND_SEE_NEMESIS | bits_COND_SEE_CLIENT);
    self->m_pLink = NULL;
    CBaseEntity *pList[100];
    float mins[3], maxs[3];
    for (int i = 0; i < 3; i++) {
        maxs[i] = (xreal)self->pev->origin[i] + iDistance;
        mins[i] = (xreal)self->pev->origin[i] - iDistance;
    }
    /* find only monsters/clients in box, NOT limited to PVS */
    int count = UTIL_EntitiesInBox(pList, 100, mins, maxs, FL_CLIENT | FL_MONSTER);
    for (int i = 0; i < count; i++) {
        CBaseEntity *pSightEnt = pList[i];
        /* the looker will want to consider this entity.  Don't check anything else about an entity that can't be seen, or an entity that you don't care about */
        if (pSightEnt == (CBaseEntity *)self || !(pSightEnt->pev->health > 0) || V_CBaseMonster_IRelationship(self, pSightEnt) == R_NO || !V_CBaseMonster_FInViewConeEntity(self, pSightEnt)
            || (pSightEnt->pev->flags & FL_NOTARGET) || !V_CBaseEntity_FVisible(self, pSightEnt)) continue;
        if (V_CBaseEntity_IsPlayer(pSightEnt)) iSighted |= bits_COND_SEE_CLIENT;   /* if we see a client, remember that (mostly for scripted AI) */
        pSightEnt->m_pLink = self->m_pLink;
        self->m_pLink = pSightEnt;
        /* we know this ent is visible, so if it also happens to be our enemy, store that now */
        if (pSightEnt == EHANDLE_Get(&self->m_hEnemy)) iSighted |= bits_COND_SEE_ENEMY;
        /* don't add the Enemy's relationship to the conditions.  We only want to worry about conditions when we see monsters other than the Enemy */
        switch (V_CBaseMonster_IRelationship(self, pSightEnt)) {
        case R_NM: iSighted |= bits_COND_SEE_NEMESIS; break;
        case R_HT: iSighted |= bits_COND_SEE_HATE; break;
        case R_DL: iSighted |= bits_COND_SEE_DISLIKE; break;
        case R_FR: iSighted |= bits_COND_SEE_FEAR; break;
        }
    }
    self->m_afConditions |= iSighted;
}

/* 15B6F0: CBaseMonster_BestVisibleEnemy (agent p4) - of the living things in the Look list, the one of the strongest
 * relationship, the nearest of those */
#ifdef XREAL_X87
#define BVE_SQRT(x) __builtin_sqrtl(x)
#else
#define BVE_SQRT(x) sqrt(x)
#endif
static inline int BVE_Distance(const float *a, const float *b)
{
    xreal x = (xreal)a[0] - b[0], y = (xreal)a[1] - b[1], z = (xreal)a[2] - b[2];
    return (int)BVE_SQRT(z * z + y * y + x * x);
}
CBaseEntity *CBaseMonster_BestVisibleEnemy(CBaseMonster *self)
{
    CBaseEntity *pReturn = NULL, *pNextEnt;
    int iNearest = 8192, iDist, iBestRelationship = 0;   /* R_NO */
    for (pNextEnt = self->m_pLink; pNextEnt; pNextEnt = pNextEnt->m_pLink) {
        if (!V_CBaseEntity_IsAlive(pNextEnt)) continue;
        if (V_CBaseMonster_IRelationship(self, pNextEnt) > iBestRelationship) {
            iBestRelationship = V_CBaseMonster_IRelationship(self, pNextEnt);
            iNearest = BVE_Distance(pNextEnt->pev->origin, self->pev->origin);
            pReturn = pNextEnt;
        } else if (V_CBaseMonster_IRelationship(self, pNextEnt) == iBestRelationship) {
            iDist = BVE_Distance(pNextEnt->pev->origin, self->pev->origin);
            if (iDist <= iNearest) {
                iNearest = iDist;
                iBestRelationship = V_CBaseMonster_IRelationship(self, pNextEnt);
                pReturn = pNextEnt;
            }
        }
    }
    return pReturn;
}
