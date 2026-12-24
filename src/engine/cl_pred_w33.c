/* cl_pred_w33.c - client prediction (cl_pred.c 0x0321C0..0x033DE0), agent w33 */
#include <stddef.h>
#include "cl_w33.h"
#include "plat_svt.h"

/* 032E80: InterpolateVector (eax = src, edx = dest, ecx = output) - output = src + frac * (dest - src) */
void InterpolateVector(float frac, const float *src, const float *dest, float *output)
{
    int i;

    for (i = 0; i < 3; i++)
        output[i] = (float)(((xreal)dest[i] - src[i]) * frac + src[i]);
}

/* 033550: CL_PushPMStates - saves pmove's entity counts (the prediction may add to them) */
void CL_PushPMStates(void)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    if (g_pmstates_pushed) {
        Con_Printf("CL_PushPMStates called with pushed stack\n");
        return;
    }
    g_saved_numphysent = EF((byte *)pmove, PM_NUMPHYSENT, int);
    g_saved_nummoveent = EF((byte *)pmove, PM_NUMMOVEENT, int);
    g_pmstates_pushed = 1;
}

/* 033590: CL_PopPMStates */
void CL_PopPMStates(void)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    if (!g_pmstates_pushed) {
        Con_Printf("CL_PopPMStates called without stack\n");
        return;
    }
    EF((byte *)pmove, PM_NUMPHYSENT, int) = g_saved_numphysent;
    EF((byte *)pmove, PM_NUMMOVEENT, int) = g_saved_nummoveent;
    g_pmstates_pushed--;
}

/* 0335D0: CL_IsSpectateOnly (engine function for the client dll) */
int CL_IsSpectateOnly(void)
{
    g_pfnHook378620();
    return cls_spectator != 0;
}

/* 0335F0: CL_IsDevOverviewMode - dev_overview, for a spectator or with the cheat flag */
int CL_IsDevOverviewMode(void)
{
    if (dev_overview.value != 0.0f && (g_638198 || cls_spectator))
        return 1;
    return 0;
}

/* 0323B0: CL_CheckPredictionError - how far the server's origin is from what we predicted for that command: up to
 * 64 units it becomes the prediction error to smooth out (shown with cl_showerror), beyond it is dropped */
void CL_CheckPredictionError(void)
{
    int frame = cls_incoming_acknowledged % cl_update_backup;
    byte *ps = FRAME(cl_parsecountmod) + FRAME_PLAYERSTATE + cl_playernum * ES_SIZE;
    float delta[3], len;
    xreal l;

    delta[0] = (float)((xreal)EV(ps, ES_ORIGIN)[0] - cl_predicted_origins[frame][0]);
    delta[1] = (float)((xreal)EV(ps, ES_ORIGIN)[1] - cl_predicted_origins[frame][1]);
    delta[2] = (float)((xreal)EV(ps, ES_ORIGIN)[2] - cl_predicted_origins[frame][2]);
    l = w33_sqrt((xreal)delta[0] * delta[0] + (xreal)delta[1] * delta[1] + (xreal)delta[2] * delta[2]);
    len = (float)l;
    if (l > 64.0f) {
        /* a teleport or a big correction: no smoothing */
        memcpy(cl_prediction_error, vec3_origin, 12);
        len = 0.0f;
    } else {
        if (cv_cl_showerror.value != 0.0f && len > 0.5) {
            g_prederror_pos++;
            Con_NPrintf(10 + (g_prederror_pos & 3), "pred. error %.3f units", (double)len);
        }
        /* the Xbox build indexes by cl.parsecountmod here, not by the command's frame */
        memcpy(cl_predicted_origins[cl_parsecountmod], ps + ES_ORIGIN, 12);
        memcpy(cl_prediction_error, delta, 12);
    }
    if (len > 0.25 && cl_maxclients != 1)
        cl_predsmoothtime = cv_cl_smoothtime.value;
}

/* 032CA0: CL_SetIdealPitch - on the ground, traces down at 3..8 steps of 12 units ahead of the player: a steady slope
 * (at least two steps of the same height change) gives the pitch to look along it */
void CL_SetIdealPitch(void)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    float sinval, cosval, top[3], bottom[3], z[MAX_FORWARD + 1];
    w33_pmtrace_t tr;
    xreal angleval, v;
    int i, j, step, dir, steps;

    if (cl_onground == -1)
        return;
    angleval = (xreal)cl_simangles[1] * (double)(M_PI * 2 / 360);
    sinval = (float)R_sin_w33(angleval);
    cosval = (float)R_cos_w33(angleval);
    j = 0;
    for (i = 3; i < 3 + MAX_FORWARD; i++) {
        top[0] = (float)((xreal)cosval * i * 12.0f + cl_simorg[0]);
        top[1] = (float)((xreal)i * sinval * 12.0f + cl_simorg[1]);
        top[2] = (float)((xreal)cl_viewheight[2] + cl_simorg[2]);
        bottom[0] = top[0];
        bottom[1] = top[1];
        bottom[2] = (float)((xreal)top[2] - 160.0f);
        tr = PM_PlayerTraceExt(top, bottom, PM_STUDIO_BOX_W33, EF((byte *)pmove, PM_NUMPHYSENT, int),
                               (byte *)pmove + PM_PHYSENTS, -1, NULL);
        if (tr.allsolid)
            return;   /* looking at a wall, leave ideal the way it was */
        if (tr.fraction == 1.0f)
            return;   /* near a dropoff */
        j++;
        z[j] = (float)(((xreal)bottom[2] - top[2]) * tr.fraction + top[2]);
    }
    dir = 0;
    steps = 0;
    for (i = 1; i < j; i++) {
        step = Q_ftol((xreal)z[i + 1] - z[i]);
        if (step > -0.1 && step < 0.1)
            continue;
        if (dir) {
            v = step - dir;
            if (v > 0.1 || v < -0.1)
                return;   /* mixed changes */
        }
        steps++;
        dir = step;
    }
    if (!dir) {
        cl_idealpitch = 0.0f;
        return;
    }
    if (steps < 2)
        return;
    cl_idealpitch = (float)((xreal)-dir * cv_cl_idealpitchscale.value);
}
