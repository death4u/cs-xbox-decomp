/* cl_main_w18.c - cl_main.c's frame functions (agent w18) */
#include "cl_w18.h"

/* 028A40: CL_ReadPackets - every packet (or demo message) that arrived: connectionless ones, then the server's
 * messages; at most 250 a frame from the network (the rest are read and dropped).  Then the fragment buffers and
 * the connection time-out. */
void CL_ReadPackets(void)
{
    int count = 0, got;
    if (!cls_state)
        return;
    cl_oldtime = cl_time;
    cl_time = host_frametime + cl_time;
    for (;;) {
        got = cls_demoplayback ? CL_GetDemoMessage() : NET_GetPacket(NS_CLIENT);
        while (got && ++count > 250 && !cls_demoplayback)
            got = NET_GetPacket(NS_CLIENT);
        if (!got)
            break;
        if (*(int *)net_message.data == -1) {
            CL_ConnectionlessPacket();
            continue;
        }
        if (cls_td_unk[0]) {
            if (cls_state == 2) {
                cls_state = 3;
                goto process;
            }
        } else if (!cls_demoplayback && !NET_CompareAdr(net_from, cls_netchan_remote_address)) {
            continue;
        }
        if (cls_state == 1 || cls_state == 2)
            continue;
    process:
        if (cls_demoplayback) {
            msg_readcount = 0;
            msg_badread = 0;
            CL_ParseServerMessage(1);
        } else if (net_message.cursize < 8) {
            Con_Printf("CL_ReadPackets:  undersized packet %i bytes from %s\n", net_message.cursize, NET_AdrToString(net_from));
        } else if (Netchan_Process(cls_netchan)) {
            CL_ParseServerMessage(1);
        }
    }
    CL_25BF0();
    if (cls_state != 0 && cls_state != 1 && Netchan_IncomingReady(cls_netchan)) {
        if (Netchan_CopyNormalFragments(cls_netchan)) {
            msg_readcount = 0;
            msg_badread = 0;
            CL_ParseServerMessage(0);
        }
        if (Netchan_CopyFileFragments(cls_netchan))
            CL_ProcessFile(1, cls_netchan_incomingfilename);
    }
    if (cls_state >= 3 && !cls_demoplayback && cl_timeout.value < (xreal)realtime - cls_netchan_last_received) {
        Con_Printf("Connection to server timed out.\n");
        CL_Disconnect();
        return;
    }
    if (cl_shownet.value != 0.0f)
        Con_Printf("\n");
    Netchan_UpdateProgress(cls_netchan);
    NetAPI_CheckTimeouts();
}
