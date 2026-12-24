/* cl_events_w40.c - the rest of the event API the client DLL calls (event_api_t, agent w40) */
#include "ev_w40.h"
#include "plat_svt.h"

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

/* ---- p4 (round 5, docs/cpu_p4.md): world-only player traces prefetched on the job workers (evpf_p4.c).
 * A world-only trace (PM_WORLD_ONLY) reads, of pmove: usehull and physent 0's origin, model, angles, solid, skin and
 * rendermode; then the flags and ignore_pe, the static player hull sizes (set once by PM_Init) and the map's hulls.
 * Those pmove words, the flags, ignore_pe and the world generation (GL_BuildLightmaps) are the table's context, so a
 * lookup hits only when everything the trace reads is what the prefetch read. The world physent must have a model
 * (else the trace would use the shared box hull). */
#include "evpf_p4.h"
#ifdef DECOMP_TEST
int g_evPrefetch = 0;
#else
int g_evPrefetch = 1;
#endif
extern unsigned g_lightCacheGen;
static int s_evpfFlags, s_evpfIgnore;
#define EVPF_PE 0, 0
static int EVPF_Context(unsigned *ctx, int traceFlags, int ignore_pe)
{
    const byte *pe = (const byte *)pmove + 0x244;
    if (!(traceFlags & 8) || *(int *)((byte *)pmove + 0x240) < 1 || !*(const void **)(pe + 0x30)) return 0;
    ctx[0] = traceFlags; ctx[1] = ignore_pe; ctx[2] = *(const unsigned *)((byte *)pmove + 0xBC); ctx[3] = g_lightCacheGen;
    /* the world physent's fields PM_PlayerTraceExt reads when the physent has a model: origin (24), model (30),
     * angles (54), solid (60), skin (64), rendermode (68); the rest of the physent is not read on this path */
    const unsigned *w = (const unsigned *)pe;
    ctx[4] = w[0x24 / 4]; ctx[5] = w[0x28 / 4]; ctx[6] = w[0x2C / 4]; ctx[7] = w[0x30 / 4];
    ctx[8] = w[0x54 / 4]; ctx[9] = w[0x58 / 4]; ctx[10] = w[0x5C / 4]; ctx[11] = w[0x60 / 4]; ctx[12] = w[0x64 / 4]; ctx[13] = w[0x68 / 4];
    return 14;
}
static void EVPF_Trace(const float *start, const float *end, void *out)
{
    /* (numents 1: with PM_WORLD_ONLY the original's loop stops after physent 0 anyway) */
    w33_pmtrace_t t = PM_PlayerTraceExt((float *)start, (float *)end, s_evpfFlags, 1, (byte *)pmove + 0x244, s_evpfIgnore, 0);
    *(w33_pmtrace_t *)out = t;
}
/* the results of n world-only traces from the current pmove state, computed ahead (main thread only) */
void EV_TracePrefetchWorld(int n, const float (*starts)[3], const float (*ends)[3], int traceFlags, int ignore_pe)
{
    unsigned ctx[EVPF_CTX];
    int nctx;
    if (!g_evPrefetch || n <= 0 || !(nctx = EVPF_Context(ctx, traceFlags, ignore_pe))) return;
    s_evpfFlags = traceFlags; s_evpfIgnore = ignore_pe;
    EVPF_Fill(n, starts, ends, ctx, nctx, EVPF_PE, EVPF_Trace);
}

/* the same with pmove->usehull set to hull for the prefetch (as EV_SetTraceHull before each of the traces), then
 * put back: the caller's code runs on with the value it had */
void EV_TracePrefetchWorldHull(int n, const float (*starts)[3], const float (*ends)[3], int traceFlags, int ignore_pe, int hull)
{
    int *usehull = (int *)((byte *)pmove + 0xBC), old = *usehull;
    *usehull = hull;
    EV_TracePrefetchWorld(n, starts, ends, traceFlags, ignore_pe);
    *usehull = old;
}

/* 0464F0: EV_PlayerTrace - a player hull trace through pmove's physents */
void EV_PlayerTrace(float *start, float *end, int traceFlags, int ignore_pe, w33_pmtrace_t *tr)
{
    if (g_evPrefetch && EVPF_Ready() && (traceFlags & 8)) {   /* p4: a prefetched result, when every input is the same */
        unsigned ctx[EVPF_CTX];
        int nctx = EVPF_Context(ctx, traceFlags, ignore_pe);
        if (nctx && EVPF_Lookup(start, end, ctx, nctx, EVPF_PE, tr)) return;
    }
    *tr = PM_PlayerTraceExt(start, end, traceFlags, *(int *)((byte *)pmove + 0x240), (byte *)pmove + 0x244, ignore_pe, 0);
}

/* 046590: EV_PrecacheEvent - the index of the event script in cl.event_precache (from 1), 0 if it is not there */
unsigned short EV_PrecacheEvent(int type, const char *psz)
{
    int i;

    for (i = 1; cl_event_precache[i].filename; i++)
        if (!Q_strncasecmp(psz, cl_event_precache[i].filename, 99999))
            return (unsigned short)i;
    return 0;
}
