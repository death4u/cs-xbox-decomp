/* cl_main_w19.c - client main (cl_main.c of the Xbox engine), continued by agent w19 */
#define W19_DEFINES_CL_HudMessage
#include "engine_w4.h"
#include "cl_w19.h"

/* 02A510: CL_AllocDlight - the light with this key (if nonzero), else the first one that died, else the first; cleared,
 * keyed and flagged changed and lit for the renderer */
dlight_t *CL_AllocDlight(int key)
{
    dlight_t *dl;
    int i;
    if (key) {
        for (i = 0, dl = CL_DLIGHTS; i < MAX_DLIGHTS; i++, dl++) {
            if (dl->key == key) {
                memset(dl, 0, sizeof(*dl));
                dl->key = key;
                g_dlightChanged |= 1u << i;
                g_dlightActive |= 1u << i;
                return dl;
            }
        }
    }
    for (i = 0, dl = CL_DLIGHTS; i < MAX_DLIGHTS; i++, dl++) {
        if (dl->die < cl_time) {
            memset(dl, 0, sizeof(*dl));
            dl->key = key;
            g_dlightChanged |= 1u << i;
            g_dlightActive |= 1u << i;
            return dl;
        }
    }
    dl = CL_DLIGHTS;
    memset(dl, 0, sizeof(*dl));
    dl->key = key;
    g_dlightChanged |= 1;
    g_dlightActive |= 1;
    return dl;
}

/* 02A6B0: CL_AllocElight - the same for the entity lights (no renderer masks) */
dlight_t *CL_AllocElight(int key)
{
    dlight_t *dl;
    int i;
    if (key) {
        for (i = 0, dl = CL_ELIGHTS; i < MAX_ELIGHTS; i++, dl++) {
            if (dl->key == key) {
                memset(dl, 0, sizeof(*dl));
                dl->key = key;
                return dl;
            }
        }
    }
    for (i = 0, dl = CL_ELIGHTS; i < MAX_ELIGHTS; i++, dl++) {
        if (dl->die < cl_time) {
            memset(dl, 0, sizeof(*dl));
            dl->key = key;
            return dl;
        }
    }
    dl = CL_ELIGHTS;
    memset(dl, 0, sizeof(*dl));
    dl->key = key;
    return dl;
}

/* 02A7F0: CL_DecayLights - (once active) dead lights go out, the others shrink by their decay; the renderer's masks
 * are rebuilt: changed (went out or decayed) and lit */
void CL_DecayLights(void)
{
    dlight_t *dl;
    int i;
    if (cls_signon != 2)
        return;
    xreal time = cl_time - cl_oldtime;
    unsigned int changed = 0, active = 0;
    g_dlightChanged = 0;
    g_dlightActive = 0;
    for (i = 0, dl = CL_DLIGHTS; i < MAX_DLIGHTS; i++, dl++) {
        if (dl->radius == 0.0f)
            continue;
        if (dl->die < cl_time) {
            dl->radius = 0;
            changed |= 1u << i;
            continue;
        }
        if (dl->decay != 0.0f) {
            xreal r = dl->radius - time * dl->decay;
            changed |= 1u << i;
            dl->radius = (float)r;
            if (r < 0.0f) {
                dl->radius = 0;
                continue;
            }
        }
        if (dl->radius != 0.0f)
            active |= 1u << i;
    }
    g_dlightActive = active;
    g_dlightChanged = changed;
    for (i = 0, dl = CL_ELIGHTS; i < MAX_ELIGHTS; i++, dl++) {
        if (dl->radius == 0.0f)
            continue;
        if (dl->die < cl_time) {
            dl->radius = 0;
            continue;
        }
        xreal r = dl->radius - time * dl->decay;
        dl->radius = (float)r;
        if (r < 0.0f)
            dl->radius = 0;
    }
}

/* 02A920: CL_ComputePacketLoss - once a second: the share of the last CL_UPDATE_BACKUP frames never received */
void CL_ComputePacketLoss(void)
{
    int i, lost = 0, count = 0;
    if (realtime < cl_nextpacketlosscheck)
        return;
    cl_nextpacketlosscheck = realtime + 1.0;
    for (i = cls_incoming_sequence - cl_update_backup + 1; i <= cls_incoming_sequence; i++) {
        count++;
        if (*(double *)FRAME(i % cl_update_backup) == -1.0)
            lost++;
    }
    if (count <= 0) {
        cl_packet_loss = 0;
        return;
    }
    cl_packet_loss = (float)((xreal)lost * 100.0 / (xreal)count);
}

/* 02AAB0: CL_DriftInterpAmount - moves the interpolation time toward goal (ms), at most host_frametime / 20 a frame;
 * returns it in ms (0..100) */
int CL_DriftInterpAmount(int goal)
{
    xreal fgoal = (xreal)goal * 0.001f;
    if (fgoal != cl_interp_amount) {
        float maxmove = (float)(host_frametime * 0.05000000074505806);
        xreal diff = fgoal - cl_interp_amount;
        if (!(diff > 0.0f)) {
            diff = -diff;
            if (maxmove < diff)
                diff = maxmove;
            diff = -diff;
        } else if (maxmove < diff)
            diff = maxmove;
        cl_interp_amount = (float)(cl_interp_amount + diff);
    }
    int msec = Q_ftol((xreal)cl_interp_amount * 1000.0f);
    if (msec < 0)
        msec = 0;
    if (msec > 100)
        msec = 100;
    return msec;
}

/* 02AB50: CL_ComputeClientInterpAmount - the lerp time of the next usercmd: ex_interp (forced into 1000/cl_updaterate
 * .. 100 ms, which also resets the cvar), drifted to */
void CL_ComputeClientInterpAmount(short *lerp_msec)
{
    int min_interp = 50, interp;
    cvar_t *v;
    if (cl_updaterate.value < 10.0f) {
        v = Cvar_FindVar("cl_updaterate");
        if (v)
            Cvar_DirectSet(v, "20");
        Con_Printf("cl_updaterate minimum is %f, resetting to default (20)\n", 10.0);
    }
    if (cl_updaterate.value > 0.0f) {
        min_interp = Q_ftol(1000.0f / (xreal)cl_updaterate.value);
        if (min_interp < 1)
            min_interp = 1;
    }
    interp = Q_ftol((xreal)ex_interp.value * 1000.0f);
    if (interp + 1 < min_interp || interp - 1 > 100) {
        if (interp + 1 < min_interp) {
            interp = min_interp;
            Con_Printf("ex_interp forced up to %i msec\n", interp);
        } else {
            interp = 100;
            Con_Printf("ex_interp forced down to %i msec\n", interp);
        }
        char *s = va("%f", (double)((xreal)interp * 0.001f));
        v = Cvar_FindVar("ex_interp");
        if (v)
            Cvar_DirectSet(v, s);
    }
    if (interp < min_interp)
        interp = min_interp;
    if (interp > 100)
        interp = 100;
    *lerp_msec = CL_DriftInterpAmount(interp);
}

/* 02B710: CL_HudMessage (ecx = msg) - a text for the HUD, as a "HudText" user message */
void CL_HudMessage(const char *msg)
{
    DispatchDirectUserMsg("HudText", Q_strlenInline(msg), (void *)msg);
}

/* 02B7D0: CL_Shutdown - frees the event hooks and network lists, closes the demo header and removes its file */
void CL_Shutdown(void)
{
    CL_FreeEventHooks();
    if (cl_551FF8) {
        free(cl_551FF8);
        cl_551FF8 = 0;
    }
    NET_FreeList551E0C();
    NET_FreeList551E10();
    if (cls_demoheader) {
        FS_Close(cls_demoheader);
        cls_demoheader = 0;
    }
    if ((unsigned char)FS_FileExists("demoheader.dmf"))
        FS_RemoveFile("demoheader.dmf", 0);
}

/* 02B910: CL_InitPlayerHulls - the player hull sizes from the client dll, until it has no more */
void CL_InitPlayerHulls(void)
{
    for (int i = 0; i < 4; i++) {
        if (!cl_funcs_pGetHullBounds)
            return;
        if (!cl_funcs_pGetHullBounds(i, player_mins[i], player_maxs[i]))
            return;
    }
}

/* 0297D0: CL_CheckServerVerification - (Xbox Live) once the server's verification ends: verified closes the
 * pending session state, anything but "still verifying" is a failure that disconnects */
void CL_CheckServerVerification(void)
{
    char msg[36] = "Error! Server verification failed.\n";
    if (!cl_liveVerifyPending)
        return;
    if (g_liveState == 7) {
        CL_LiveSessionEnd(0);
        return;
    }
    if (g_liveState == 8)
        return;
    Con_Printf(msg);
    cl_liveVerifyPending = 0;
    CL_Disconnect();
}
