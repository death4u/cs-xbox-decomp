/* cl_events_w27.c - client events (cl_events.c), agent w27 */
#include "cl_w27.h"

/* 031390: CL_QueueEvent (ebx = flags) - takes a free event slot (a reliable event may replace an unreliable one) */
void CL_QueueEvent(int flags, int index, float delay, event_args_t *pargs)
{
    event_info_t *ev;

    for (ev = cl_events; ev < cl_events + MAX_EVENT_QUEUE; ev++)
        if (!ev->index)
            goto found;
    if (!(flags & FEV_RELIABLE))
        return;
    for (ev = cl_events; ev < cl_events + MAX_EVENT_QUEUE; ev++)
        if (!ev->index || !(ev->flags & FEV_RELIABLE))
            goto found;
    return;
found:
    ev->index = (unsigned short)index;
    ev->packet_index = 0;
    ev->args = *pargs;
    if (delay == 0.0f) {
        *(int *)&ev->fire_time = 0;
        ev->flags = flags;
    } else {
        ev->flags = flags;
        ev->fire_time = (float)((xreal)delay + cl_time);
    }
}

/* 031CC0: CL_FindEventHook (ecx = name) - case-insensitive */
event_hook_t *CL_FindEventHook(const char *name)
{
    event_hook_t *h;

    if (!name)
        return 0;
    for (h = g_pEventHooks; h; h = h->next)
        if (!Q_stricmpInline(name, h->name))
            return h;
    return 0;
}

/* 031D40: CL_HookEvent - the client dll's callback for an event (a hook may change the arguments first) */
void CL_HookEvent(const char *name, void (*pfnEvent)(event_args_t *args))
{
    event_hook_t *h;

    g_pfnHookEventHook(&name, &pfnEvent);
    if (!name || !*name) {
        Con_Printf("CL_HookEvent:  Must provide a valid event name\n");
        return;
    }
    if (!pfnEvent) {
        Con_Printf("CL_HookEvent:  Must provide an event hook callback\n");
        return;
    }
    h = CL_FindEventHook(name);
    if (h) {
        h->pfnEvent = pfnEvent;
        return;
    }
    h = Mem_ZeroMalloc(sizeof(event_hook_t));
    h->name = X_StrDup(name);
    h->pfnEvent = pfnEvent;
    h->next = g_pEventHooks;
    g_pEventHooks = h;
}

/* 031DD0: CL_FreeEventHooks */
void CL_FreeEventHooks(void)
{
    event_hook_t *h, *next;

    for (h = g_pEventHooks; h; h = next) {
        next = h->next;
        free(h->name);
        free(h);
    }
    g_pEventHooks = 0;
}

/* 031E10: CL_ParseFileTxferFailed - svc_filetxferfailed */
void CL_ParseFileTxferFailed(void)
{
    char *name = MSG_ReadString();

    if (!name || !*name) {
        Host_Error("CL_ParseFileTxferFailed:  empty filename\n");
        return;
    }
    CL_ProcessFile(0, name);
}

/* 031E40: CL_PlaybackEvent - an event played by the client itself (not for server-only events) */
void CL_PlaybackEvent(int flags, const void *pInvoker, unsigned short eventindex, float delay, float *origin, float *angles,
    float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2)
{
    event_args_t args;

    if (flags & FEV_SERVER)
        return;
    memset(&args, 0, sizeof(args));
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
    CL_QueueEvent(flags, eventindex, delay, &args);
}

/* 0319A0: CL_ParsePings - svc_pings: (slot, ping, loss) while a 1 bit leads */
void CL_ParsePings(void)
{
    int slot, ping, loss;

    MSG_StartBitReadingInline(&net_message);
    while (MSG_ReadBits(1)) {
        slot = MSG_ReadBits(5);
        ping = MSG_ReadBits(12);
        loss = MSG_ReadBits(7);
        cl_playerinfo[slot].packet_loss = loss;
        cl_playerinfo[slot].ping = ping;
    }
    MSG_EndBitReadingInline(&net_message);
}

/* 031AA0: CL_ParseDirector - svc_director: passed to the client dll */
void CL_ParseDirector(void)
{
    int len = MSG_ReadByteInline();

    if (g_pfnDirectorMessage)
        g_pfnDirectorMessage(len, net_message.data + msg_readcount);
    msg_readcount += len;
}

/* 031B00: CL_ParseTimeScale - svc_timescale: only for spectators and demos (and not below 0.1) */
void CL_ParseTimeScale(void)
{
    float f;

    MSG_GetFloatInline(&f, net_message.data + msg_readcount);
    msg_readcount += 4;
    g_377D00 = f;
    if ((!cls_spectator && !cls_demoplayback) || f <= 0.1)
        g_377D00 = 1.0f;
}
