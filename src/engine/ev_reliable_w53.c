/* ev_reliable_w53.c - EV_PlayReliableEvent (agent w53; its own file so that EV_Playback's test can stub it) */
#define W46_DEFINES_EV_PlayReliableEvent
#include "ev_w53.h"

/* 0787B0: EV_PlayReliableEvent (ecx = cl) - svc_event_reliable: the event index, the args as a delta against
 * empty ones and the delay (1/100 s), into the client's reliable message (fragmented when it does not fit) */
void EV_PlayReliableEvent(unsigned char *cl, int entindex, unsigned short eventindex, float delay, w53_event_args_t *pargs)
{
    unsigned char data[1024];
    w53_sizebuf_t msg;
    w53_event_args_t nullargs, eargs;

    if (CL_FAKECLIENT(cl))
        return;
    Q_memset(&msg, 0, sizeof(msg));
    msg.buffername = "Reliable Event";
    msg.data = data;
    msg.cursize = 0;
    msg.maxsize = sizeof(data);
    Q_memset(&nullargs, 0, sizeof(nullargs));
    eargs = *pargs;
    eargs.entindex = entindex;

    *(unsigned char *)SZ_GetSpace(&msg, 1) = 21;   /* svc_event_reliable */
    bfwrite.pOutByte = msg.data + msg.cursize;
    bfwrite.pbuf = &msg;
    bfwrite.nCurOutputBit = 0;
    MSG_WriteBits(eventindex, 10);
    DELTA_WriteDelta(&nullargs, &eargs, 1, g_peventdelta, 0);
    if (delay == 0.0)
        MSG_WriteBits(0, 1);
    else {
        MSG_WriteBits(1, 1);
        MSG_WriteBits(Q_ftol(delay * 100.0), 16);
    }
    MSG_EndBitWriting(&msg);

    if (msg.cursize + CL_MESSAGE(cl)->cursize > CL_MESSAGE(cl)->maxsize) {
        if (CL_MESSAGE(cl)->cursize > 0) {
            Netchan_CreateFragments_(CL_NETCHAN(cl), CL_MESSAGE(cl));
            CL_MESSAGE(cl)->cursize = 0;
        }
        Netchan_CreateFragments_(CL_NETCHAN(cl), &msg);
    } else
        Q_memcpy(SZ_GetSpace(CL_MESSAGE(cl), msg.cursize), msg.data, msg.cursize);
}
