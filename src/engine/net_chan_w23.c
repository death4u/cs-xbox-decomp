/* net_chan_w23.c - net_chan.c continued (agent w23): Netchan_Process, Netchan_TransmitBits, the flow statistics,
 * the fragment buffers.  Offsets of netchan_t: w23_netchan_t in net_w23.h. */
#include "net_w23.h"

/* 069770: Netchan_UpdateFlow - every FLOW_INTERVAL the rate of each flow over its last 16 packets.  The Xbox build
 * does not reset the byte and time sums between the two flows. */
void Netchan_UpdateFlow(void *vchan)
{
    w23_netchan_t *chan = vchan;
    w23_flow_t *pflow;
    w23_flowstats_t *pprev, *pstat;
    xreal faccumulatedtime = 0.0f;
    int bytes = 0, i, j, start;
    if (!chan)
        return;
    for (i = 0; i < 2; i++) {
        pflow = &chan->flow[i];
        if ((xreal)realtime - pflow->nextcompute < FLOW_INTERVAL)
            continue;
        pflow->nextcompute = (xreal)realtime + FLOW_INTERVAL;
        start = pflow->current - 1;
        pprev = &pflow->stats[start & (MAX_LATENT - 1)];
        for (j = 1; j < MAX_LATENT / 2; j++) {
            pstat = &pflow->stats[(start - j) & (MAX_LATENT - 1)];
            bytes += pstat->size;
            faccumulatedtime += (xreal)pprev->time - pstat->time;
            pprev = pstat;
        }
        if (faccumulatedtime == 0.0f)
            pflow->kbytespersec = 0.0f;
        else
            pflow->kbytespersec = (xreal)bytes / faccumulatedtime * (1.0 / 1024.0);
        /* FLOW_AVG = 2/3 */
        pflow->avgkbytespersec = (xreal)pflow->avgkbytespersec * 0.6666666666666666
                               + (xreal)pflow->kbytespersec * 0.33333333333333337;
    }
}

/* 06A2C0: Netchan_Process - checks the sequence header of the packet in net_message, updates the channel's
 * acknowledgements and moves the fragments it carries into the fragment buffers.  1: a message to parse. */
int Netchan_Process(void *vchan)
{
    w23_netchan_t *chan = vchan;
    unsigned sequence, sequence_ack;
    int reliable_message, reliable_ack, fragmented, i, j, n;
    int frag_message[MAX_STREAMS] = { 0, 0 };
    unsigned fragid[MAX_STREAMS] = { 0, 0 };
    int frag_offset[MAX_STREAMS] = { 0, 0 };
    int frag_length[MAX_STREAMS] = { 0, 0 };
    char name[8];
    byte *src, *dst;
    w18_fragbuf_t *pbuf;

    if (!cls_demoplayback && !cls_td_unk[0] && !NET_CompareAdr(net_from, chan->remote_address))
        return 0;
    msg_readcount = 0;
    chan->last_received = realtime;
    msg_badread = 0;
    sequence = MSG_ReadLong();
    sequence_ack = MSG_ReadLong();
    if (sequence_ack & 0x40000000) {
        if (!g_modfuncs_m_pfnProcessIncomingNet)
            return 0;
    }
    if (g_modfuncs_m_pfnProcessIncomingNet && !g_modfuncs_m_pfnProcessIncomingNet(chan, &net_message))
        return 0;
    COM_UnMunge2(net_message.data + 8, net_message.cursize - 8, sequence & 0xFF);
    reliable_message = sequence >> 31;
    reliable_ack = sequence_ack >> 31;
    fragmented = (sequence >> 30) & 1;
    if (fragmented) {
        for (i = 0; i < MAX_STREAMS; i++) {
            if (MSG_ReadByteInline()) {
                frag_message[i] = 1;
                fragid[i] = MSG_ReadLong();
                frag_offset[i] = MSG_ReadShort();
                frag_length[i] = MSG_ReadShort();
            }
        }
        if (!Netchan_Validate(frag_message, fragid, frag_offset, frag_length))
            return 0;
    }
    sequence_ack &= 0x3FFFFFFF;
    sequence &= 0x3FFFFFFF;

    if (net_showpackets.value != 0.0f && net_showpackets.value != 3.0) {
        if ((byte *)chan == cls_netchan) {
            sprintf(name, "c  ");
        } else {
            for (i = 0; i < svs_maxclients; i++)
                if ((byte *)chan == svs_clients + CLIENT_NETCHAN + i * CLIENT_T_SIZE)
                    break;
            sprintf(name, "s%2d", i);
        }
        Con_Printf(" %s <-- sz=%i seq=%i ack=%i rel=%i tm=%f\n", name, net_message.cursize, sequence, sequence_ack,
                   reliable_message, (byte *)chan == cls_netchan ? cl_time : sv_time);
    }

    if (sequence <= (unsigned)chan->incoming_sequence) {
        if (net_showdrop.value != 0.0f) {
            if (sequence == (unsigned)chan->incoming_sequence)
                Con_Printf("%s:duplicate packet %i at %i\n", NET_AdrToString(chan->remote_address), sequence,
                           chan->incoming_sequence);
            else
                Con_Printf("%s:out of order packet %i at %i\n", NET_AdrToString(chan->remote_address), sequence,
                           chan->incoming_sequence);
        }
        return 0;
    }
    net_drop = sequence - chan->incoming_sequence - 1;
    if (net_drop > 0 && net_showdrop.value != 0.0f)
        Con_Printf("%s:Dropped %i packets at %i\n", NET_AdrToString(chan->remote_address), net_drop, sequence);

    /* the other side got the reliable message we sent last */
    if (reliable_ack == chan->reliable_sequence && chan->incoming_acknowledged + 1 >= chan->last_reliable_sequence)
        chan->reliable_length = 0;
    chan->incoming_sequence = sequence;
    chan->incoming_acknowledged = sequence_ack;
    chan->incoming_reliable_acknowledged = reliable_ack;
    if (reliable_message)
        chan->incoming_reliable_sequence ^= 1;

    chan->flow[FLOW_INCOMING].stats[chan->flow[FLOW_INCOMING].current & (MAX_LATENT - 1)].size = net_message.cursize + 46;
    chan->flow[FLOW_INCOMING].stats[chan->flow[FLOW_INCOMING].current & (MAX_LATENT - 1)].time = realtime;
    chan->flow[FLOW_INCOMING].current++;
    Netchan_UpdateFlow(chan);

    if (fragmented) {
        for (i = 0; i < MAX_STREAMS; i++) {
            if (!frag_message[i])
                continue;
            if (fragid[i]) {
                pbuf = Netchan_FindBufferById(&chan->incomingbufs[i], fragid[i], 1);
                if (pbuf) {
                    pbuf->frag_message_flags &= ~FSB_OVERFLOWED;
                    pbuf->frag_message_cursize = 0;
                    src = net_message.data + msg_readcount + frag_offset[i];
                    Q_memcpy(SZ_GetSpace((sizebuf_t *)&pbuf->frag_message_buffername, frag_length[i]), src, frag_length[i]);
                    if (pbuf->frag_message_flags & FSB_OVERFLOWED) {
                        if ((byte *)chan != cls_netchan)
                            chan->message.flags |= FSB_OVERFLOWED;
                        return 0;
                    }
                } else {
                    Con_Printf("Netchan_Process:  Couldn't allocate or find buffer %i\n", FRAG_GETID(fragid[i]));
                }
                Netchan_CheckForCompletion(chan, i, fragid[i] & 0xFFFF);
            }
            /* take the fragment out of net_message */
            src = net_message.data + msg_readcount + frag_offset[i] + frag_length[i];
            dst = net_message.data + msg_readcount + frag_offset[i];
            n = net_message.cursize - frag_offset[i] - frag_length[i] - msg_readcount;
            for (; n > 0; n--)
                *dst++ = *src++;
            net_message.cursize -= frag_length[i];
            for (j = i + 1; j < MAX_STREAMS; j++)
                frag_offset[j] -= frag_length[i];
        }
        if (net_message.cursize <= 16)
            return 0;
    }
    return 1;
}
