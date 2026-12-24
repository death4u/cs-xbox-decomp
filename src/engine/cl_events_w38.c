/* cl_events_w38.c - the event API the client DLL calls (event_api_t, agent w38) */
#include "w38.h"
#include "plat_svt.h"

/* 046360: EV_StopSound */
void EV_StopSound(int ent, int channel, const char *sample)
{
    EV_PlaySound(ent, vec3_origin, channel, sample, 0.0f, 0.0f, 0x20 /* SND_STOP */, 100 /* PITCH_NORM */);
}

/* 046390: EV_FindModelIndex - the model's index in cl.model_precache, 0 if it is not there */
int EV_FindModelIndex(const char *pmodel)
{
    int i;

    for (i = 1; i < cl_nummodels; i++)
        if (cl_model_precache[i] && !Q_strncasecmp((const char *)cl_model_precache[i], pmodel, 99999))
            return i;
    return 0;
}

/* 0463E0: EV_LocalPlayerDucking */
int EV_LocalPlayerDucking(void)
{
    return cl_usehull == 1;
}

/* 0463F0: EV_LocalPlayerViewheight */
void EV_LocalPlayerViewheight(float *viewheight)
{
    viewheight[0] = cl_viewheight[0];
    viewheight[1] = cl_viewheight[1];
    viewheight[2] = cl_viewheight[2];
}

/* 046410: EV_LocalPlayerBounds */
void EV_LocalPlayerBounds(int hull, float *mins, float *maxs)
{
    if (mins) {
        mins[0] = player_mins[hull][0];
        mins[1] = player_mins[hull][1];
        mins[2] = player_mins[hull][2];
    }
    if (maxs) {
        maxs[0] = player_maxs[hull][0];
        maxs[1] = player_maxs[hull][1];
        maxs[2] = player_maxs[hull][2];
    }
}

/* 046470: EV_IndexFromTrace - the entity index of the physent the trace hit */
int EV_IndexFromTrace(void *pTrace)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    if (!pTrace)
        return 0;
    return *(int *)(W38_PM_PHYSENT(pmove, *(int *)((byte *)pTrace + 0x30)) + 0x50);
}

/* 046490: EV_GetPhysent */
void *EV_GetPhysent(int idx)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    if (idx >= 0 && idx < W38_PM_NUMPHYSENT(pmove))
        return W38_PM_PHYSENT(pmove, idx);
    return NULL;
}

/* 0464C0: EV_SetUpPlayerPrediction */
void EV_SetUpPlayerPrediction(int dopred, int bIncludeLocalClient)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    CL_SetUpPlayerPrediction(bIncludeLocalClient);
}

/* 0464D0: EV_SetTraceHull */
void EV_SetTraceHull(int hull)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    W38_PM_USEHULL(pmove) = hull;
}

/* 046550: EV_IsLocalEngine (event_api_t EV_IsLocal; renamed: the client dll has its own EV_IsLocal) */
int EV_IsLocalEngine(int playernum)
{
    return playernum == cl_playernum;
}

/* 046570: EV_WeaponAnimation */
void EV_WeaponAnimation(int sequence, int body)
{
    cl_weaponsequence = sequence;
    cl_weaponstarttime = 0.0f;
    memcpy(cl_viewent_body, &body, 4);
}
