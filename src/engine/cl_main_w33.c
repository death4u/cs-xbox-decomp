/* cl_main_w33.c - client main: CL_Move (cl_main.c 0x02AC80..), agent w33 */
#include <stddef.h>
#include "cl_w33.h"
#ifdef DECOMP_TEST   /* CL_Move's test stubs the originals of these */
#define CL_SetSolidEntities w33o_CL_SetSolidEntities
#define CL_SetSolidPlayers w33o_CL_SetSolidPlayers
void CL_SetSolidEntities(void);
void CL_SetSolidPlayers(int playernum);
#define CL_PushPMStates w33o_CL_PushPMStates
#define CL_PopPMStates w33o_CL_PopPMStates
void CL_PushPMStates(void);
void CL_PopPMStates(void);
#endif

/* 02AC80: CL_Move - builds this frame's usercmd (the client dll's CL_CreateMove, with the other entities solid for
 * its prediction), predicts, and sends clc_move (the new commands plus cl_cmdbackup old ones, delta-coded, checksummed
 * and munged) with clc_delta and the queued datagram, at most cl_cmdrate times a second */
void CL_Move(void)
{
    sizebuf_t buf;
    byte data[2048];
    byte nullcmd[UCMD_SIZE];
    con_nprint_t info;
    byte *cmd, *from, *to;
    int backup, active, key, newcmds, i, len, loss, msec;
    byte *p;

    if (!g_bLauncherUI && (cls_state == 0 || cls_state == 1 || cls_state == 2))
        return;
    if (cls_state == 3) {   /* ca_connected: keep the connection alive */
        if (!cls_multicastConnect)
            Netchan_Transmit(cls_netchan, 0, NULL);
        return;
    }
    CL_ComputePacketLoss();
    backup = Q_ftol(cv_cl_cmdbackup.value);
    if (backup < 0)
        backup = 0;
    else if (backup > MAX_BACKUP_COMMANDS)
        backup = MAX_BACKUP_COMMANDS;

    buf.data = data;
    buf.buffername = "Client Move";
    buf.maxsize = sizeof(data);
    buf.cursize = 0;
    buf.flags = 0;
    cmd = CL_CMD(cls_outgoing_sequence % cl_update_backup);
    EF(cmd, CMDT_SENTTIME, float) = cls_demoplayback ? (float)0.0 : (float)realtime;
    EF(cmd, CMDT_RECEIVEDTIME, float) = -1.0f;
    EF(cmd, CMDT_PROCESSEDFUNCS, int) = 0;
    EF(cmd, CMDT_HELDBACK, int) = 0;
    EF(cmd, CMDT_SENDSIZE, int) = 0;
    Q_memset(cmd, 0, UCMD_SIZE);
    active = cls_signon == 2;

    /* the client dll builds the command; its prediction collides with the other entities */
    CL_SetSolidEntities();
    CL_PushPMStates();
    CL_SetSolidPlayers(cl_playernum);
    g_fClientSide = 1;
    if (cl_funcs_pCL_CreateMove)
        cl_funcs_pCL_CreateMove((float)host_frametime, cmd, active);
    g_fClientSide = 0;
    CL_PopPMStates();
    if (g_bLauncherUI && (cls_state == 0 || cls_state == 1 || cls_state == 2))
        return;

    CL_ComputeClientInterpAmount((short *)cmd);
    cmd[UCMD_LIGHTLEVEL] = (byte)cl_light_level;
    p = SZ_GetSpace(&buf, 1);
    *p = clc_move;
    key = buf.cursize + 1;   /* the checksum byte; the length byte before it */
    p = SZ_GetSpace(&buf, 1);
    *p = 0;
    p = SZ_GetSpace(&buf, 1);
    *p = 0;
    loss = Q_ftol(cl_packet_loss);
    if (loss < 0)
        loss = 0;
    if (loss > 100)
        loss = 100;
    if (voice_loopback.value != 0.0f)
        loss |= 0x80;
    p = SZ_GetSpace(&buf, 1);
    *p = (byte)loss;
    msec = Q_ftol(host_frametime * 1000.0);
    if (msec > 255)
        msec = 255;
    cmd[UCMD_MSEC] = (byte)msec;
    memcpy(cl_cmd, cmd, UCMD_SIZE);
    if (cls_multicastConnect || cls_demoplayback)
        return;

    CL_PredictMove(0);
    if (cv_cl_cmdrate.value < 10.0)
        Cvar_Set("cl_cmdrate", "10");
    if (cl_maxclients != 1 && (*(int *)&cls_netchan_remote_address != NA_LOOPBACK_W33 || host_limitlocal.value != 0.0f)
        && (!(cls_nextcmdtime <= realtime) || !Netchan_CanPacket(cls_netchan))) {
        /* not this frame: the command goes with the next packet */
        i = cls_outgoing_sequence % cl_update_backup;
        EF(CL_CMD(i), CMDT_HELDBACK, int) = 1;
        cls_outgoing_sequence++;
        Netchan_UpdateProgress(cls_netchan);
        return;
    }
    if (!(cv_cl_cmdrate.value > 0.0))
        cls_nextcmdtime = (float)realtime;
    else
        cls_nextcmdtime = (float)(1.0f / (xreal)cv_cl_cmdrate.value + realtime);
    if (cls_lastoutgoingcommand == -1)
        cls_lastoutgoingcommand = cls_outgoing_sequence;

    if (cls_spectator) {
        buf.flags &= ~2;   /* a spectator sends no commands */
        buf.cursize = 0;
    } else {
        p = SZ_GetSpace(&buf, 1);
        *p = (byte)backup;
        newcmds = cls_outgoing_sequence - cls_lastoutgoingcommand;
        if (newcmds > MAX_TOTAL_CMDS)
            newcmds = MAX_TOTAL_CMDS;
        p = SZ_GetSpace(&buf, 1);
        *p = (byte)newcmds;
        Q_memset(nullcmd, 0, UCMD_SIZE);
        from = nullcmd;
        for (i = newcmds + backup - 1; i >= 0; i--) {
            to = CL_CMD((cl_update_backup * 64 - i + cls_outgoing_sequence) % cl_update_backup);
            MSG_WriteUsercmd(&buf, to, from);
            from = to;
        }
        len = buf.cursize - key - 1;
        if (len >= 255)
            len = 255;
        buf.data[key - 1] = (byte)len;
        buf.data[key] = COM_BlockSequenceCRCByte(buf.data + key + 1, buf.cursize - key - 1, cls_outgoing_sequence);
        len = buf.cursize - key - 1;
        if (len >= 255)
            len = 255;
        COM_Munge(buf.data + key + 1, len, cls_outgoing_sequence);   /* 040050 */
    }

    if (cls_state == ca_active && cls_signon == 2 && cls_outgoing_sequence - cls_incoming_acknowledged >= cl_update_mask
        && realtime - cls_netchan_last_received > 15.0) {
        info.index = 0;
        info.time_to_live = 1.0f;
        info.color[0] = 1.0f;
        info.color[1] = 0.2f;
        info.color[2] = 0.0f;
        Con_NXPrintf(&info, "WARNING:  Connection Problem");
        cl_validsequence = 0;
        cl_delta_sequence = -1;
    } else if (cl_validsequence && cl_nodelta.value == 0.0f && cls_state == ca_active
               && !(cls_demorecording && cls_demowaiting)) {
        /* ask for a delta from the last valid packet */
        cl_delta_sequence = cl_validsequence;
        p = SZ_GetSpace(&buf, 1);
        *p = clc_delta;
        p = SZ_GetSpace(&buf, 1);
        *p = (byte)cl_validsequence;
    } else
        cl_delta_sequence = -1;

    cls_lastoutgoingcommand = cls_outgoing_sequence;
    EF(CL_CMD(cls_outgoing_sequence % cl_update_backup), CMDT_SENDSIZE, int) = buf.cursize;
    CL_AddVoiceToDatagram(0);
    if (cls_datagram.cursize <= buf.maxsize - buf.cursize) {
        Q_memcpy(buf.data + buf.cursize, cls_datagram.data, cls_datagram.cursize);
        buf.cursize += cls_datagram.cursize;
    }
    cls_datagram.cursize = 0;
    Netchan_Transmit(cls_netchan, buf.cursize, buf.data);
    Netchan_UpdateProgress(cls_netchan);
}
