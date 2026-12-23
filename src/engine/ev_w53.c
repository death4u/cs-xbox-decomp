/* ev_w53.c - EV_Playback and EV_SV_Playback (sv_main.c), agent w53 */
#include "ev_w53.h"

/* 0789D0: EV_Playback - queues an event for every client that should see it (PAS unless FEV_GLOBAL, group
 * masks, FEV_NOTHOST / FEV_HOSTONLY), reliably with FEV_RELIABLE; FEV_UPDATE replaces this invoker's queued
 * event of the same index.  While the client DLL is being called, the client plays it back itself */
void EV_Playback(int flags, unsigned char *pInvoker, unsigned short eventindex, float delay, float *origin, float *angles,
                 float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2)
{
    w53_event_args_t eargs;
    float event_origin[3];
    int invoker = -1, leafnum, slot, j;
    unsigned char *cl;
    w53_event_info_t *ei;

    if (g_bClientDllCall) {
        CLIENT_PlaybackEvent(flags, pInvoker, eventindex, delay, origin, angles, fparam1, fparam2, iparam1, iparam2,
                             bparam1, bparam2);
        return;
    }
    if (flags & FEV_CLIENT)
        return;

    Q_memset(&eargs, 0, sizeof(eargs));
    if (!VectorCompare(origin, vec3_origin)) {
        eargs.origin[0] = origin[0];
        eargs.origin[1] = origin[1];
        eargs.origin[2] = origin[2];
        eargs.flags |= 1;   /* FEVENT_ORIGIN */
    }
    if (!VectorCompare(angles, vec3_origin)) {
        eargs.angles[0] = angles[0];
        eargs.angles[1] = angles[1];
        eargs.angles[2] = angles[2];
        eargs.flags |= 2;   /* FEVENT_ANGLES */
    }
    eargs.fparam1 = fparam1;
    eargs.fparam2 = fparam2;
    eargs.iparam1 = iparam1;
    eargs.iparam2 = iparam2;
    eargs.bparam1 = bparam1;
    eargs.bparam2 = bparam2;

    if (eventindex < 1 || eventindex >= MAX_EVENTS)
        return;
    if (!*(void **)(sv_event_precache[eventindex] + 0xC))   /* pszScript */
        return;

    if (pInvoker) {
        event_origin[0] = ED_ORIGIN(pInvoker)[0];
        event_origin[1] = ED_ORIGIN(pInvoker)[1];
        event_origin[2] = ED_ORIGIN(pInvoker)[2];
        invoker = NUM_FOR_EDICT(pInvoker);
        if (invoker >= 1 && invoker <= svs_maxclients && (ED_FLAGS(pInvoker) & FL_DUCKING))
            eargs.ducking = 1;
        if (!(eargs.flags & 1)) {
            eargs.origin[0] = ED_ORIGIN(pInvoker)[0];
            eargs.origin[1] = ED_ORIGIN(pInvoker)[1];
            eargs.origin[2] = ED_ORIGIN(pInvoker)[2];
        }
        if (!(eargs.flags & 2)) {
            eargs.angles[0] = ED_ANGLES(pInvoker)[0];
            eargs.angles[1] = ED_ANGLES(pInvoker)[1];
            eargs.angles[2] = ED_ANGLES(pInvoker)[2];
        }
    } else {
        event_origin[0] = eargs.origin[0];
        event_origin[1] = eargs.origin[1];
        event_origin[2] = eargs.origin[2];
    }

    leafnum = SV_PointLeafnum(event_origin);
    for (slot = 0; slot < svs_maxclients; slot++) {
        cl = svs_clients + 0x5010 * slot;
        if (!*(int *)cl || !*(int *)(cl + 4) || !*(int *)(cl + 0xC) || !*(int *)(cl + 8) || CL_FAKECLIENT(cl))
            continue;
        if (pInvoker && ED_GROUPINFO(pInvoker) && ED_GROUPINFO(CL_EDICT(cl))) {
            int a = ED_GROUPINFO(pInvoker), b = ED_GROUPINFO(CL_EDICT(cl));
            if (sv_groupop == 0) {
                if (!(a & b))
                    continue;
            } else if (sv_groupop == 1) {
                if (a & b)
                    continue;
            }
        }
        if (!(flags & FEV_GLOBAL) && pInvoker && !SV_ValidClientMulticast(cl, leafnum, 4))
            continue;
        if (cl == host_client && (flags & FEV_NOTHOST) && CL_LW(cl))
            continue;
        if ((flags & FEV_HOSTONLY) && CL_EDICT(cl) != pInvoker)
            continue;
        if (flags & FEV_RELIABLE) {
            EV_PlayReliableEvent(cl, pInvoker ? NUM_FOR_EDICT(pInvoker) : 0, eventindex, delay, &eargs);
            continue;
        }

        ei = 0;
        if (flags & FEV_UPDATE) {
            for (j = 0; j < MAX_EVENT_QUEUE; j++) {
                w53_event_info_t *e = &CL_EVENTS(cl)[j];
                if (e->index == eventindex && invoker != -1 && e->entity_index == invoker) {
                    ei = e;
                    break;
                }
            }
        }
        if (!ei) {
            for (j = 0; j < MAX_EVENT_QUEUE; j++) {
                if (CL_EVENTS(cl)[j].index == 0) {
                    ei = &CL_EVENTS(cl)[j];
                    break;
                }
            }
            if (!ei)
                continue;
        }
        ei->index = eventindex;
        ei->packet_index = -1;
        ei->entity_index = pInvoker ? invoker : -1;
        ei->args = eargs;
        ei->fire_time = delay;
    }
}

/* 078E00: EV_SV_Playback (ecx = flags, eax = clientindex) - EV_Playback with the client's edict as the invoker */
void EV_SV_Playback(int flags, int clientindex, unsigned short eventindex, float delay, float *origin, float *angles,
                    float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2)
{
    if (flags & FEV_CLIENT)
        return;
    if (clientindex < 0 || clientindex >= svs_maxclients) {
        Host_Error("EV_SV_Playback:  Client index %i out of range\n", clientindex);
        return;
    }
    EV_Playback(flags, CL_EDICT(svs_clients + 0x5010 * clientindex), eventindex, delay, origin, angles, fparam1,
                fparam2, iparam1, iparam2, bparam1, bparam2);
}
