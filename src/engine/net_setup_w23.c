/* net_setup_w23.c - Netchan_Setup (agent w23), in its own file: cl_demo_w5.h binds the name Netchan_Setup to w5's
 * register shim in the test build (an asm label), which is hidden here */
#define Netchan_Setup Netchan_Setup_w5_declared
#include "net_w23.h"
#undef Netchan_Setup
void Netchan_Setup(void *vchan, int socketnumber, netadr_t adr, int player_slot, void *connection_status,
                   int (*pfnNetchan_Blocksize)(void *));

/* 0696A0: Netchan_Setup (ebx = chan) */
void Netchan_Setup(void *vchan, int socketnumber, netadr_t adr, int player_slot, void *connection_status,
                   int (*pfnNetchan_Blocksize)(void *))
{
    w23_netchan_t *chan = vchan;
    int i;
    Netchan_Clear(chan);
    for (i = 0; i < (int)(sizeof(*chan) / 4); i++)
        ((int *)chan)[i] = 0;
    chan->last_received = realtime;
    chan->connect_time = realtime;
    chan->rate = 9999.0;   /* DEFAULT_RATE */
    chan->player_slot = player_slot + 1;
    chan->sock = socketnumber;
    chan->remote_address = adr;
    *(short *)&chan->message.flags = FSB_ALLOWOVERFLOW;
    chan->outgoing_sequence = 1;
    chan->message.data = chan->message_buf;
    chan->message.maxsize = MAX_MSGLEN;
    chan->message.buffername = sz_netchan_message;   /* "netchan->message" */
    chan->connection_status = connection_status;
    chan->pfnNetchan_Blocksize = pfnNetchan_Blocksize;
}
