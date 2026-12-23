/* cl_ents_w11.c - client entities: delta headers, packet entities (0x023400-0x026740), agent w11 */
#include "cl_w11.h"
GLOBAL(sizebuf_t, net_message);           /* 6BA580 */

/* 023400: CL_ParseDeltaHeader (eax = numbase, ebx = remove) - the header of one entity in a packet: its number
 * (+1, +6 bits or absolute 11 bits), the remove, custom and instanced-baseline flags, and in a full update the
 * offset of the entity to copy from. Returns the number (also stored into *numbase). */
int CL_ParseDeltaHeader(int *numbase, qboolean *remove, qboolean *custom, qboolean *newbl, int *newblindex, qboolean full, int *offset)
{
    int num;
    *custom = 0;
    *newbl = 0;
    if (full) {
        *remove = 0;
        if (MSG_ReadBits(1)) {
            num = *numbase + 1;
            goto done;
        }
    } else
        *remove = MSG_ReadBits(1) != 0;
    if (!MSG_ReadBits(1))
        num = *numbase + MSG_ReadBits(6);
    else
        num = MSG_ReadBits(11);
done:
    *numbase = num;
    if (!*remove) {
        *custom = MSG_ReadBits(1) != 0;
        if (cl_instanced_baseline_number) {
            *newbl = MSG_ReadBits(1) != 0;
            if (*newbl)
                *newblindex = MSG_ReadBits(6);
        } else
            *newbl = 0;
        if (full && !*newbl) {
            *offset = MSG_ReadBits(1);
            if (*offset)
                *offset = MSG_ReadBits(6);
        } else
            *offset = 0;
    }
    return num;
}

/* 023510: CL_FlushEntityPacket - skips the entities of a packet that cannot be decoded (its delta frame is gone):
 * the frame is marked invalid and each entity is parsed into a scratch state. */
void CL_FlushEntityPacket(qboolean needbitreading)
{
    byte olde[ES_SIZE], newe[ES_SIZE];
    con_nprint_t np;
    qboolean remove = 0, custom = 0;
    int num, numbase = 0;
    delta_t **ppplayer = DELTA_LookupRegistration("entity_state_player_t");
    delta_t **ppentity = DELTA_LookupRegistration("entity_state_t");
    delta_t **ppcustom = DELTA_LookupRegistration("custom_entity_state_t");
    np.index = 0;
    np.time_to_live = 1.0f;
    np.color[0] = 1.0f;
    np.color[1] = 0.2f;
    np.color[2] = 0.0f;
    Con_NXPrintf(&np, "WARNING:  CL_FlushEntityPacket");
    Q_memset(olde, 0, sizeof(olde));
    cl_validsequence = 0;
    *(int *)(FRAME(cl_parsecountmod) + FRAME_INVALID) = 1;
    if (needbitreading)
        MSG_StartBitReading(&net_message);
    for (;;) {
        if (!MSG_PeekBits(16))
            num = MSG_ReadBits(16);
        else {
            custom = 0;
            remove = MSG_ReadBits(1) != 0;
            if (!MSG_ReadBits(1))
                num = numbase + MSG_ReadBits(6);
            else
                num = MSG_ReadBits(11);
            numbase = num;
            if (!remove) {
                custom = MSG_ReadBits(1) != 0;
                if (cl_instanced_baseline_number && MSG_ReadBits(1))
                    MSG_ReadBits(6);
            }
        }
        if (msg_badread) {
            Host_EndGame("msg_badread in packetentities\n");
            break;
        }
        if (!num)
            break;
        if (remove)
            continue;
        if (custom)
            DELTA_ParseDelta(olde, newe, *ppcustom);
        else
            DELTA_ParseDelta(olde, newe, num >= 1 && num <= cl_maxclients ? *ppplayer : *ppentity);
    }
    if (needbitreading) {   /* MSG_EndBitReading */
        if (bfread.nMsgReadCount > net_message.cursize)
            msg_badread = 1;
        msg_readcount = bfread.nMsgReadCount;
        bfread.nBitFieldReadStartByte = 0;
        bfread.nCurInputBit = 0;
        bfread.nBytesRead = 0;
        bfread.pInByte = 0;
        bfread.pbuf = 0;
    }
}
