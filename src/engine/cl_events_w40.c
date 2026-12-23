/* cl_events_w40.c - the rest of the event API the client DLL calls (event_api_t, agent w40) */
#include "ev_w40.h"

/* 046290: EV_PlaySound - "!<n>" sentences become "!<name>"; CHAN_STATIC goes to S_StartStaticSound */
void EV_PlaySound(int ent, float *origin, int channel, const char *sample, float volume, float attenuation, int fFlags, int pitch)
{
    char name[64];
    int pad[2];   /* zeroed by the strcpy path (unused) */
    char *d;

    if (fFlags & W40_SND_SENTENCE) {
        Q_snprintf(name, sizeof(name), "!%s", rgpszrawsentence[Q_atoi(sample + 1)]);
    } else {
        pad[0] = 0;
        pad[1] = 0;
        (void)pad;
        d = name;
        while ((*d++ = *sample++) != 0)
            ;
    }
    if (channel == W40_CHAN_STATIC)
        S_StartStaticSound(ent, W40_CHAN_STATIC, name, origin, volume, attenuation, fFlags, pitch);
    else
        S_StartDynamicSound(ent, channel, name, origin, volume, attenuation, pitch, 1);
}

/* 0465E0: EV_PlaybackEvent - queues a client-side event (FEV_SERVER events are the server's) */
void EV_PlaybackEvent(int flags, const void *pInvoker, unsigned short eventindex, float delay, float *origin, float *angles,
                      float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2)
{
    event_args_t args;
    int i;

    if (flags & FEV_SERVER)
        return;
    for (i = 0; i < (int)(sizeof(args) / 4); i++)
        ((int *)&args)[i] = 0;
    args.origin[0] = origin[0];
    args.origin[1] = origin[1];
    args.origin[2] = origin[2];
    args.angles[0] = angles[0];
    args.angles[1] = angles[1];
    args.angles[2] = angles[2];
    args.fparam1 = fparam1;
    args.fparam2 = fparam2;
    args.iparam1 = iparam1;
    args.iparam2 = iparam2;
    args.bparam1 = bparam1;
    args.bparam2 = bparam2;
    args.entindex = flags;   /* sic: the Xbox build stores the flags in entindex; args.flags stays 0 */
    CL_QueueEvent(flags, eventindex, delay, &args);
}

/* 0466E0: EV_KillEvents - drops the queued events of one entity with this event name */
void EV_KillEvents(int entnum, const char *eventname)
{
    event_info_t *ei;

    for (ei = cl_events; ei < cl_events + MAX_EVENT_QUEUE; ei++) {
        if (ei->index && ei->args.entindex == entnum &&
            !Q_strncasecmp(cl_event_precache[ei->index].filename, eventname, 99999))
            CL_ResetEvent(ei);
    }
}
