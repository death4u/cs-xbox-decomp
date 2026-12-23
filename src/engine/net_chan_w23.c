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

/* 069390: Netchan_UnlinkFragment (edx = buf, ecx = list) - takes buf out of the list and frees it */
void Netchan_UnlinkFragment(w18_fragbuf_t *buf, w18_fragbuf_t **list)
{
    w18_fragbuf_t *search;
    if (!list) {
        Con_Printf("Netchan_UnlinkFragment:  Asked to unlink fragment from empty list, ignored\n");
        return;
    }
    if (*list == buf) {
        *list = buf->next;
        free(buf);
        return;
    }
    for (search = *list; search->next; search = search->next) {
        if (search->next == buf) {
            search->next = buf->next;
            free(buf);
            return;
        }
    }
    Con_Printf("Netchan_UnlinkFragment:  Couldn't find fragment\n");
}

/* 0693F0: Netchan_OutOfBand (ebx = sock, esi = length) - a connectionless packet: -1, then the data */
void Netchan_OutOfBand(int sock, netadr_t adr, int length, byte *data)
{
    sizebuf_t send;
    byte send_buf[MAX_MSGLEN + 47];
    byte *p;
    send.buffername = "Netchan_OutOfBand";
    send.data = send_buf;
    send.maxsize = sizeof(send_buf);
    send.cursize = 0;
    send.flags = FSB_ALLOWOVERFLOW;
    p = SZ_GetSpace(&send, 4);
    p[0] = p[1] = p[2] = p[3] = 0xFF;
    Q_memcpy(SZ_GetSpace(&send, length), data, length);
    if (!cls_demoplayback)
        NET_SendPacket(sock, send.cursize, send.data, adr);
}

/* 0694C0: Netchan_OutOfBandPrint - a connectionless text packet (with its NUL) */
void Netchan_OutOfBandPrint(int sock, netadr_t adr, const char *format, ...)
{
    __builtin_va_list argptr;
    __builtin_va_start(argptr, format);
    vsnprintf(oob_string, sizeof(oob_string), format, argptr);
    __builtin_va_end(argptr);
    Netchan_OutOfBand(sock, adr, Q_strlenInline(oob_string) + 1, (byte *)oob_string);
}

/* frees a list of fragment buffers (inlined Netchan_ClearFragbufs) */
static inline void Netchan_ClearFragbufsInline(w18_fragbuf_t **ppbuf)
{
    w18_fragbuf_t *buf, *n;
    if (!ppbuf)
        return;
    for (buf = *ppbuf; buf; buf = n) {
        n = buf->next;
        free(buf);
    }
    *ppbuf = 0;
}

/* 069540: Netchan_ClearFragments (ecx = chan) - drops every queued, outgoing and incoming fragment */
void Netchan_ClearFragments(void *vchan)
{
    w23_netchan_t *chan = vchan;
    w18_fragbufwaiting_t *wait, *next;
    int i;
    for (i = 0; i < MAX_STREAMS; i++) {
        for (wait = chan->waitlist[i]; wait; wait = next) {
            next = wait->next;
            Netchan_ClearFragbufsInline(&wait->fragbufs);
            free(wait);
        }
        chan->waitlist[i] = 0;
        Netchan_ClearFragbufsInline(&chan->fragbufs[i]);
        /* Netchan_FlushIncoming(chan, i) */
        net_message.flags &= ~FSB_OVERFLOWED;
        net_message.cursize = 0;
        msg_readcount = 0;
        Netchan_ClearFragbufsInline(&chan->incomingbufs[i]);
        chan->incomingbufs[i] = 0;
        chan->incomingready[i] = 0;
    }
}

/* 069630: Netchan_Clear (esi = chan) */
void Netchan_Clear(void *vchan)
{
    w23_netchan_t *chan = vchan;
    int i;
    Netchan_ClearFragments(chan);
    chan->cleartime = 0.0;
    chan->reliable_length = 0;
    for (i = 0; i < MAX_STREAMS; i++) {
        chan->reliable_fragid[i] = 0;
        chan->reliable_fragment[i] = 0;
        chan->fragbufcount[i] = 0;
        chan->frag_startpos[i] = 0;
        chan->frag_length[i] = 0;
        chan->incomingready[i] = 0;
    }
    if (chan->tempbuffer) {
        free(chan->tempbuffer);
        chan->tempbuffer = 0;
    }
    chan->tempbuffersize = 0;
}

static inline void MSG_WriteLongInline(sizebuf_t *sb, int c)
{
    byte *buf = SZ_GetSpace(sb, 4);
    buf[0] = c;
    buf[1] = c >> 8;
    buf[2] = c >> 16;
    buf[3] = c >> 24;
}
static inline void MSG_WriteShortInline(sizebuf_t *sb, int c)
{
    byte *buf = SZ_GetSpace(sb, 2);
    buf[0] = c;
    buf[1] = c >> 8;
}

/* 0698D0: Netchan_Transmit - sends the reliable message (resent, or built from chan->message and the next
 * fragments) and the unreliable data, with the sequence header; updates the outgoing flow and the clear time.
 * The Xbox build sends nothing when there is neither reliable nor unreliable data (unless netchan_forcesend). */
void Netchan_Transmit(void *vchan, int length, byte *data)
{
    w23_netchan_t *chan = vchan;
    sizebuf_t send;
    byte send_buf[MAX_MSGLEN + 47];
    int send_reliable = 0, send_resending = 0, send_reliable_fragment, send_from_regular;
    int send_from_frag[MAX_STREAMS];
    int i, j, fragment_size = 0, maxsize;
    unsigned w1, w2;
    w18_fragbuf_t *pbuf;
    FileHandle_t hfile;
    xreal fRate;
    char name[8];

    send.buffername = "Netchan_Transmit";
    send.data = send_buf;
    send.maxsize = sizeof(send_buf);
    send.cursize = 0;
    send.flags = 0;
    if (chan->message.flags & FSB_OVERFLOWED) {
        Con_Printf("%s:Outgoing message overflow\n", NET_AdrToString(chan->remote_address));
        return;
    }
    /* the remote side dropped the last reliable message: resend it */
    if (chan->incoming_acknowledged > chan->last_reliable_sequence
        && chan->incoming_reliable_acknowledged != chan->reliable_sequence) {
        send_reliable = 1;
        send_resending = 1;
    }

    /* nothing in flight: a new reliable message from chan->message and / or the next fragments */
    if (!chan->reliable_length) {
        send_reliable_fragment = 0;
        send_from_frag[0] = send_from_frag[1] = 0;
        Netchan_FragSend(chan);
        send_from_regular = chan->message.cursize != 0;
        if (chan->fragbufs[0])
            send_from_frag[0] = 1;
        if (chan->fragbufs[1])
            send_from_frag[1] = 1;
        /* fragments stall the regular reliable data; when that grows too big, it becomes fragments too */
        if (send_from_regular && send_from_frag[0]) {
            send_from_regular = 0;
            if (chan->message.cursize > MAX_RELIABLE_PAYLOAD) {
                /* Netchan_CreateFragments (inlined) */
                if (chan->message.cursize > 0) {
                    Netchan_CreateFragments_(chan, &chan->message);
                    chan->message.cursize = 0;
                }
                Netchan_CreateFragments_(chan, &chan->message);
                chan->message.cursize = 0;
            }
        }
        for (i = 0; i < MAX_STREAMS; i++) {
            chan->frag_startpos[i] = 0;
            chan->reliable_fragment[i] = 0;
            chan->reliable_fragid[i] = 0;
            chan->frag_length[i] = 0;
            if (send_from_frag[i])
                send_reliable_fragment = 1;
        }
        if (send_from_regular || send_reliable_fragment) {
            chan->reliable_sequence ^= 1;
            send_reliable = 1;
            if (send_from_regular) {
                Q_memcpyInline(chan->reliable_buf, chan->message_buf, chan->message.cursize);
                chan->reliable_length = chan->message.cursize;
                chan->message.cursize = 0;
                /* the fragments start after the regular data */
                chan->frag_startpos[0] = chan->reliable_length;
                chan->frag_startpos[1] = chan->reliable_length;
            }
        }
        for (i = 0; i < MAX_STREAMS; i++) {
            pbuf = chan->fragbufs[i];
            if (pbuf) {
                fragment_size = pbuf->frag_message_cursize;
                if (FRAGBUF_ISFILE(pbuf) && !FRAGBUF_ISBUFFER(pbuf))
                    fragment_size = FRAGBUF_SIZE(pbuf);
            }
            if (send_from_frag[i] && pbuf && chan->reliable_length + fragment_size < MAX_RELIABLE_PAYLOAD) {
                chan->reliable_fragid[i] = (pbuf->bufferid << 16) | (chan->fragbufcount[i] & 0xFFFF);
                /* a file fragment: read its part of the file now */
                if (FRAGBUF_ISFILE(pbuf) && !FRAGBUF_ISBUFFER(pbuf)) {
                    hfile = FS_Open(FRAGBUF_FILENAME(pbuf), "rb");
                    FS_Seek(hfile, FRAGBUF_FOFFSET(pbuf), 0);
                    FS_Read(pbuf->frag_message_data + pbuf->frag_message_cursize, FRAGBUF_SIZE(pbuf), hfile);
                    pbuf->frag_message_cursize += FRAGBUF_SIZE(pbuf);
                    FS_Close(hfile);
                }
                Q_memcpyInline(chan->reliable_buf + chan->reliable_length, pbuf->frag_message_data,
                               pbuf->frag_message_cursize);
                chan->reliable_length += pbuf->frag_message_cursize;
                chan->frag_length[i] = pbuf->frag_message_cursize;
                Netchan_UnlinkFragment(pbuf, &chan->fragbufs[i]);
                chan->reliable_fragment[i] = 1;
                for (j = i + 1; j < MAX_STREAMS; j++)
                    chan->frag_startpos[j] += chan->frag_length[i];
            }
        }
    }

    if (!netchan_forcesend && !send_reliable && !length)
        return;

    /* the header: sequence | reliable << 31 | fragmented << 30, acknowledgement | reliable sequence << 31 */
    w1 = chan->outgoing_sequence | (send_reliable << 31);
    w2 = chan->incoming_sequence | (chan->incoming_reliable_sequence << 31);
    send_reliable_fragment = 0;
    for (i = 0; i < MAX_STREAMS; i++) {
        if (chan->reliable_fragment[i]) {
            send_reliable_fragment = 1;
            break;
        }
    }
    if (send_reliable && send_reliable_fragment)
        w1 |= 0x40000000;
    chan->outgoing_sequence++;
    MSG_WriteLongInline(&send, w1);
    MSG_WriteLongInline(&send, w2);
    if (send_reliable) {
        if (send_reliable_fragment) {
            for (i = 0; i < MAX_STREAMS; i++) {
                if (chan->reliable_fragment[i]) {
                    *(byte *)SZ_GetSpace(&send, 1) = 1;
                    MSG_WriteLongInline(&send, chan->reliable_fragid[i]);
                    MSG_WriteShortInline(&send, chan->frag_startpos[i]);
                    MSG_WriteShortInline(&send, chan->frag_length[i]);
                } else {
                    *(byte *)SZ_GetSpace(&send, 1) = 0;
                }
            }
        }
        Q_memcpyInline(SZ_GetSpace(&send, chan->reliable_length), chan->reliable_buf, chan->reliable_length);
        chan->last_reliable_sequence = chan->outgoing_sequence - 1;
    }
    /* the unreliable part, if it fits (a resent packet is kept small) */
    maxsize = send_resending ? MAX_ROUTEABLE_PACKET : send.maxsize;
    if (maxsize - send.cursize >= length)
        Q_memcpyInline(SZ_GetSpace(&send, length), data, length);
    /* pad short packets */
    for (i = send.cursize; i < 16; i++)
        *(byte *)SZ_GetSpace(&send, 1) = 1;

    chan->flow[FLOW_OUTGOING].stats[chan->flow[FLOW_OUTGOING].current & (MAX_LATENT - 1)].size = send.cursize + 46;
    chan->flow[FLOW_OUTGOING].stats[chan->flow[FLOW_OUTGOING].current & (MAX_LATENT - 1)].time = realtime;
    chan->flow[FLOW_OUTGOING].current++;
    Netchan_UpdateFlow(chan);

    if (!cls_demoplayback) {
        COM_Munge2(send.data + 8, send.cursize - 8, (chan->outgoing_sequence - 1) & 0xFF);
        if (g_modfuncs_m_pfnProcessOutgoingNet)
            g_modfuncs_m_pfnProcessOutgoingNet(chan, &send);
        NET_SendPacket(chan->sock, send.cursize, send.data, chan->remote_address);
    }

    if (sv_active && sv_lan.value != 0.0f && sv_lan_rate.value > 1000.0f)
        fRate = (xreal)1.0f / sv_lan_rate.value;
    else
        fRate = (xreal)1.0 / chan->rate;
    if (chan->cleartime < realtime)
        chan->cleartime = realtime;
    chan->cleartime = (xreal)(send.cursize + 46) * fRate + chan->cleartime;

    if (net_showpackets.value != 0.0f && net_showpackets.value != 2.0) {
        if ((byte *)chan == cls_netchan) {
            sprintf(name, "c  ");
        } else {
            for (i = 0; i < svs_maxclients; i++)
                if ((byte *)chan == svs_clients + CLIENT_NETCHAN + i * CLIENT_T_SIZE)
                    break;
            sprintf(name, "s%2d", i);
        }
        Con_Printf(" %s --> sz=%i seq=%i ack=%i rel=%i tm=%f\n", name, send.cursize, chan->outgoing_sequence - 1,
                   chan->incoming_sequence, send_reliable ? 1 : 0, (byte *)chan == cls_netchan ? cl_time : sv_time);
    }
}

/* a new, empty fragment buffer (inlined Netchan_AllocFragbuf) */
static inline w18_fragbuf_t *Netchan_AllocFragbufInline(void)
{
    w18_fragbuf_t *buf = malloc(sizeof(w18_fragbuf_t));
    int i;
    for (i = 0; i < (int)(sizeof(w18_fragbuf_t) / 4); i++)
        ((int *)buf)[i] = 0;
    return buf;
}
/* appends buf to the waiting set (inlined Netchan_AddFragbufToTail) */
static inline void Netchan_AddFragbufToTailInline(w18_fragbufwaiting_t *wait, w18_fragbuf_t *buf)
{
    w18_fragbuf_t *p;
    buf->next = 0;
    wait->fragbufcount++;
    p = wait->fragbufs;
    if (!p) {
        wait->fragbufs = buf;
        return;
    }
    while (p->next)
        p = p->next;
    p->next = buf;
}
static inline void Netchan_AddWaitToTailInline(w18_fragbufwaiting_t **list, w18_fragbufwaiting_t *wait)
{
    w18_fragbufwaiting_t *p = *list;
    if (!p) {
        *list = wait;
        return;
    }
    while (p->next)
        p = p->next;
    p->next = wait;
}
static inline void Netchan_InitFragbufInline(w18_fragbuf_t *buf, int bufferid)
{
    buf->frag_message_data = buf->frag_message_buf;
    buf->frag_message_cursize = 0;
    buf->next = 0;
    buf->bufferid = bufferid;
    buf->frag_message_maxsize = sizeof(buf->frag_message_buf);
    buf->frag_message_buffername = sz_frag_buffer_allocd;   /* "Frag Buffer Alloc'd" */
    buf->frag_message_flags &= ~FSB_OVERFLOWED;
}

/* 06A910: Netchan_CreateFragments_ - cuts msg into fragment buffers of the channel's block size and queues them
 * as one waiting set on the normal stream */
void Netchan_CreateFragments_(void *vchan, sizebuf_t *msg)
{
    w23_netchan_t *chan = vchan;
    w18_fragbufwaiting_t *wait;
    w18_fragbuf_t *buf;
    int chunksize, remaining, bytes, pos = 0, bufferid = 1;
    if (!msg->cursize)
        return;
    chunksize = chan->pfnNetchan_Blocksize(chan->connection_status);
    wait = malloc(sizeof(w18_fragbufwaiting_t));
    wait->next = 0;
    wait->fragbufcount = 0;
    wait->fragbufs = 0;
    remaining = msg->cursize;
    while (remaining > 0) {
        bytes = remaining < chunksize ? remaining : chunksize;
        remaining -= bytes;
        buf = Netchan_AllocFragbufInline();
        Netchan_InitFragbufInline(buf, bufferid++);
        Q_memcpyInline(SZ_GetSpace((sizebuf_t *)&buf->frag_message_buffername, bytes), msg->data + pos, bytes);
        pos += bytes;
        Netchan_AddFragbufToTailInline(wait, buf);
    }
    Netchan_AddWaitToTailInline(&chan->waitlist[0], wait);
}

/* 06AA90: Netchan_CreateFragments (esi = chan) - the pending reliable data first, then msg */
void Netchan_CreateFragments(int server, void *vchan, sizebuf_t *msg)
{
    w23_netchan_t *chan = vchan;
    (void)server;
    if (chan->message.cursize > 0) {
        Netchan_CreateFragments_(chan, &chan->message);
        chan->message.cursize = 0;
    }
    Netchan_CreateFragments_(chan, msg);
}

/* 06AAC0: Netchan_CreateFileFragmentsFromBuffer (eax = size) - queues a file held in memory on the file stream;
 * the first fragment starts with the file name */
void Netchan_CreateFileFragmentsFromBuffer(void *vchan, const char *filename, byte *pbuf, int size)
{
    w23_netchan_t *chan = vchan;
    w18_fragbufwaiting_t *wait;
    w18_fragbuf_t *buf;
    int chunksize, remaining, send, pos = 0, bufferid = 1, firstfragment = 1, len;
    byte *src;
    if (!size)
        return;
    chunksize = chan->pfnNetchan_Blocksize(chan->connection_status);
    wait = malloc(sizeof(w18_fragbufwaiting_t));
    wait->next = 0;
    wait->fragbufcount = 0;
    wait->fragbufs = 0;
    remaining = size;
    while (remaining > 0) {
        send = remaining < chunksize ? remaining : chunksize;
        buf = Netchan_AllocFragbufInline();
        Netchan_InitFragbufInline(buf, bufferid++);
        if (firstfragment) {
            firstfragment = 0;
            /* MSG_WriteString */
            if (!filename) {
                *(byte *)SZ_GetSpace((sizebuf_t *)&buf->frag_message_buffername, 1) = 0;
            } else {
                len = Q_strlenInline(filename) + 1;
                Q_memcpyInline(SZ_GetSpace((sizebuf_t *)&buf->frag_message_buffername, len), filename, len);
            }
            send -= buf->frag_message_cursize;
        }
        FRAGBUF_ISBUFFER(buf) = 1;
        FRAGBUF_ISFILE(buf) = 1;
        FRAGBUF_FOFFSET(buf) = pos;
        FRAGBUF_SIZE(buf) = send;
        src = pbuf + pos;
        if (src)
            Q_memcpyInline(SZ_GetSpace((sizebuf_t *)&buf->frag_message_buffername, send), src, send);
        pos += send;
        remaining -= send;
        Netchan_AddFragbufToTailInline(wait, buf);
    }
    Netchan_AddWaitToTailInline(&chan->waitlist[FRAG_FILE_STREAM], wait);
}

/* 06AE40: Netchan_CopyFileFragments - joins the completed file stream: a "!"-name stays in memory as
 * chan->tempbuffer (custom data), any other file is written to disk unless it exists */
int Netchan_CopyFileFragments(void *vchan)
{
    w23_netchan_t *chan = vchan;
    w18_fragbuf_t *p, *n;
    char filename[260];
    int nsize, pos;
    byte *buffer, *src;
    FileHandle_t hfile;

    if (!chan->incomingready[FRAG_FILE_STREAM])
        return 0;
    p = chan->incomingbufs[FRAG_FILE_STREAM];
    if (!p) {
        Con_Printf("Netchan_CopyFileFragments:  Called with no fragments readied\n");
        chan->incomingready[FRAG_FILE_STREAM] = 0;
        return 0;
    }
    net_message.flags &= ~FSB_OVERFLOWED;
    net_message.cursize = 0;
    msg_readcount = 0;
    msg_badread = 0;
    Q_memcpy(SZ_GetSpace(&net_message, p->frag_message_cursize), p->frag_message_data, p->frag_message_cursize);

    Q_strncpyInline(filename, MSG_ReadString(), sizeof(filename) - 1);
    filename[sizeof(filename) - 1] = 0;
    if (Q_strlenInline(filename) <= 0) {
        Con_Printf("File fragment received with no filename\nFlushing input queue\n");
        Netchan_FlushIncoming(chan, FRAG_FILE_STREAM);
        return 0;
    }
    if (strstr(filename, "..")) {
        Con_Printf("File fragment received with relative path, ignoring\n");
        Netchan_FlushIncoming(chan, FRAG_FILE_STREAM);
        return 0;
    }
    Q_strncpyInline(chan->incomingfilename, filename, sizeof(chan->incomingfilename) - 1);
    chan->incomingfilename[sizeof(chan->incomingfilename) - 1] = 0;

    if (filename[0] != '!') {
        hfile = FS_Open(filename, "rb");
        if (hfile) {
            Con_Printf("Can't download %s, already exists\n", filename);
            Netchan_FlushIncoming(chan, FRAG_FILE_STREAM);
            FS_Close(hfile);
            return 1;
        }
        COM_CreatePath(filename);
    }

    /* the size of the file: all fragments, less the name in the first one */
    nsize = 0;
    for (p = chan->incomingbufs[FRAG_FILE_STREAM]; p; p = p->next) {
        nsize += p->frag_message_cursize;
        if (p == chan->incomingbufs[FRAG_FILE_STREAM])
            nsize -= msg_readcount;
    }
    buffer = Mem_ZeroMalloc(nsize + 1);
    if (!buffer) {
        Con_Printf("Buffer allocation failed on %i bytes\n", nsize + 1);
        Netchan_FlushIncoming(chan, FRAG_FILE_STREAM);
        return 0;
    }
    pos = 0;
    for (p = chan->incomingbufs[FRAG_FILE_STREAM]; p; p = n) {
        n = p->next;
        if (p == chan->incomingbufs[FRAG_FILE_STREAM]) {
            p->frag_message_cursize -= msg_readcount;
            src = p->frag_message_data + msg_readcount;
        } else {
            src = p->frag_message_data;
        }
        Q_memcpy(buffer + pos, src, p->frag_message_cursize);
        pos += p->frag_message_cursize;
        free(p);
    }

    if (filename[0] != '!') {
        COM_WriteFile(filename, buffer, pos);
        free(buffer);
    } else {
        if (chan->tempbuffer)
            free(chan->tempbuffer);
        chan->tempbuffer = buffer;
        chan->tempbuffersize = pos;
    }
    net_message.flags &= ~FSB_OVERFLOWED;
    net_message.cursize = 0;
    msg_readcount = 0;
    chan->incomingbufs[FRAG_FILE_STREAM] = 0;
    chan->incomingready[FRAG_FILE_STREAM] = 0;
    return 1;
}
