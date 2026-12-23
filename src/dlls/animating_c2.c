/* animating_c2.c - animation of studio models (decompiled from default.xbe; ReGameDLL animating.cpp) */
#include "gamerules_c2.h"

GLOBAL(TYPEDESCRIPTION, CBaseDelay_m_SaveData[2]);       /* 37EB34 */
GLOBAL(TYPEDESCRIPTION, CBaseAnimating_m_SaveData[5]);   /* 37F968 */
enum { STUDIO_LOOPING = 1, STUDIOHDR_NUMSEQ = 0xA4, STUDIOHDR_SEQINDEX = 0xA8, STUDIOSEQDESC_SIZE = 0xB0, STUDIOSEQDESC_FLAGS = 0x24 };
int LookupActivity(void *pmodel, int activity);
int LookupSequence(void *pmodel, const char *label);
void GetSequenceInfo(void *pmodel, entvars_t *pev, float *pflFrameRate, float *pflGroundSpeed);
int GetAnimationEvent(void *pmodel, entvars_t *pev, MonsterEvent_t *pMonsterEvent, float flStart, float flEnd, int index);
float SetController(void *pmodel, entvars_t *pev, int iController, float flValue);
static void *ModelPtr(CBaseAnimating *self) { return g_engfuncs.pfnGetModelPtr(ENT(self->pev)); }

/* 1599B0: CBaseAnimating_Restore */
int CBaseAnimating_Restore(void *self, CRestore *restore)
{
    if (!CBaseEntity_Restore(self, restore) || !CRestore_ReadFields(restore, "CBaseDelay", self, CBaseDelay_m_SaveData, 2)) return FALSE;
    return CRestore_ReadFields(restore, "CBaseAnimating", self, CBaseAnimating_m_SaveData, 5);
}

/* 159A00: CBaseAnimating_StudioFrameAdvance (advance the animation frame up to the current time.  if an flInterval is passed in, only advance animation that
 * number of seconds) */
float CBaseAnimating_StudioFrameAdvance(CBaseAnimating *self, float flInterval)
{
    entvars_t *pev = self->pev;
    xreal interval = flInterval;
    if (interval == 0) {
        interval = (xreal)gpGlobals->time - pev->animtime;
        if (interval <= 0.001) {
            pev->animtime = gpGlobals->time;
            return 0;
        }
    }
    if (pev->animtime == 0) interval = 0;
    pev->frame = (xreal)pev->framerate * self->m_flFrameRate * interval + pev->frame;
    pev->animtime = gpGlobals->time;
    if (pev->frame < 0.0 || pev->frame >= 256.0) {
        if (self->m_fSequenceLoops) pev->frame = pev->frame - (int)(pev->frame * (xreal)(1.0 / 256.0)) * (xreal)256.0;
        else pev->frame = pev->frame < 0.0 ? 0 : 255;
        self->m_fSequenceFinished = TRUE;   /* just in case it wasn't caught in GetEvents */
    }
    return interval;
}

/* 159B30: CBaseAnimating_LookupActivity */
int CBaseAnimating_LookupActivity(CBaseAnimating *self, int activity) { return LookupActivity(ModelPtr(self), activity); }

/* 159B60: CBaseAnimating_LookupSequence */
int CBaseAnimating_LookupSequence(CBaseAnimating *self, const char *label) { return LookupSequence(ModelPtr(self), label); }

/* 159B90: CBaseAnimating_ResetSequenceInfo */
void CBaseAnimating_ResetSequenceInfo(CBaseAnimating *self)
{
    entvars_t *pev = self->pev;
    int flags = 0;
    GetSequenceInfo(ModelPtr(self), pev, &self->m_flFrameRate, &self->m_flGroundSpeed);
    const char *pmodel = ModelPtr(self);   /* GetSequenceFlags */
    if (pmodel && pev->sequence < *(const int *)(pmodel + STUDIOHDR_NUMSEQ)) flags = *(const int *)(pmodel + *(const int *)(pmodel + STUDIOHDR_SEQINDEX) + pev->sequence * STUDIOSEQDESC_SIZE + STUDIOSEQDESC_FLAGS);
    self->m_fSequenceLoops = (flags & STUDIO_LOOPING) != 0;
    pev->animtime = gpGlobals->time;
    pev->framerate = 1;
    self->m_fSequenceFinished = FALSE;
    self->m_flLastEventCheck = gpGlobals->time;
}

/* 159C30: CBaseAnimating_DispatchAnimEvents */
void CBaseAnimating_DispatchAnimEvents(CBaseAnimating *self)
{
    MonsterEvent_t event;
    entvars_t *pev = self->pev;
    void *pmodel = ModelPtr(self);
    if (!pmodel) {
        g_engfuncs.pfnAlertMessage(AT_AICONSOLE, "Gibbed monster is thinking!\n");
        return;
    }
    float flStart = ((xreal)self->m_flLastEventCheck - pev->animtime) * pev->framerate * self->m_flFrameRate + pev->frame;
    float flEnd = (xreal)pev->framerate * self->m_flFrameRate * 0.1f + pev->frame;
    self->m_fSequenceFinished = FALSE;
    self->m_flLastEventCheck = (xreal)pev->animtime + 0.1f;
    if (flEnd >= 256 || flEnd <= 0.0) self->m_fSequenceFinished = TRUE;
    int index = 0;
    while ((index = GetAnimationEvent(pmodel, pev, &event, flStart, flEnd, index)) != 0) V_CBaseAnimating_HandleAnimEvent(self, &event);
}

/* 159D50: CBaseAnimating_InitBoneControllers */
void CBaseAnimating_InitBoneControllers(CBaseAnimating *self)
{
    void *pmodel = ModelPtr(self);
    SetController(pmodel, self->pev, 0, 0);
    SetController(pmodel, self->pev, 1, 0);
    SetController(pmodel, self->pev, 2, 0);
    SetController(pmodel, self->pev, 3, 0);
}

/* 159DC0: CBaseEntity_SUB_CallUseToggle */
void CBaseEntity_SUB_CallUseToggle(CBaseEntity *self) { V_CBaseEntity_Use(self, self, self, USE_TOGGLE, 0); }
