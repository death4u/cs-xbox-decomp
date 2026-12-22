/* sv_phys_w1.c - server physics (GoldSrc sv_phys.c), decompiled from default.xbe */
#include "sv_world_w1.h"
#ifdef XREAL_X87
#pragma GCC optimize ("excess-precision=standard")
#endif

void Con_Printf(const char *fmt, ...);
void ED_Free(edict_t *ed);
extern char *pr_strings;
extern double sv_time;
extern globalvars_t gGlobalVariables;
extern DLL_FUNCTIONS_w1 gEntityInterface;

GLOBAL(int, nanmask);                           /* 3784B8: 255 << 23 */
GLOBAL(cvar_t, sv_maxvelocity);                 /* 379A0C */
GLOBAL(double, host_frametime);                 /* 6CE0E0 */
#define IS_NAN(x) ((*(int *)&(x) & nanmask) == nanmask)
#define FL_KILLME (1 << 30)

/* 0A3B00: SV_CheckVelocity (edi = ent) */
void SV_CheckVelocity(edict_t *ent)
{
    for (int i = 0; i < 3; i++) {
        if (IS_NAN(ent->v.velocity[i])) {
            Con_Printf("Got a NaN velocity on %s\n", pr_strings + ent->v.classname);
            ent->v.velocity[i] = 0;
        }
        if (IS_NAN(ent->v.origin[i])) {
            Con_Printf("Got a NaN origin on %s\n", pr_strings + ent->v.classname);
            ent->v.origin[i] = 0;
        }
        if (ent->v.velocity[i] > sv_maxvelocity.value) ent->v.velocity[i] = sv_maxvelocity.value;
        else if (ent->v.velocity[i] < -sv_maxvelocity.value) ent->v.velocity[i] = -sv_maxvelocity.value;
    }
}

/* 0A3BB0: SV_RunThink (eax = ent): runs a think if the time is right; false when the entity was removed */
int SV_RunThink(edict_t *ent)
{
    if (!(ent->v.flags & FL_KILLME)) {
        xreal thinktime = ent->v.nextthink;
        if (thinktime <= 0.0f || thinktime > (xreal)host_frametime + sv_time) return 1;
        if (thinktime < sv_time) thinktime = sv_time;   /* don't let things stay in the past */
        ent->v.nextthink = 0;
        gGlobalVariables.time = (float)thinktime;
        gEntityInterface.pfnThink(ent);
        if (!(ent->v.flags & FL_KILLME)) return !ent->free;
    }
    ED_Free(ent);
    return !ent->free;
}
