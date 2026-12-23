/* cl_main_w21.c - client main (cl_main.c of the Xbox engine) leftovers, agent w21 */
#include "engine_w4.h"
#include "cl_w21.h"

/* 02B5E0: CL_SendResourceListBlock - the server's request for the client's custom resources: the Xbox has none, so
 * a request for the current level at index 0 gets an empty clc_resourcelist (as fragments) */
void CL_SendResourceListBlock(void)
{
    byte data[0x10000];
    sizebuf_t msg = { 0 };
    int servercount;
    msg.data = data;
    msg.buffername = "Client to Server Resource Block";
    msg.cursize = 0;
    msg.maxsize = sizeof(data);
    if (cls_state == 0 || cls_state == 1) {
        Con_Printf("custom resource list not valid -- not connected\n");
        return;
    }
    servercount = MSG_ReadLong();
    if (!cls_demoplayback && servercount != cl_servercount) {
        Con_Printf("CL_SendResourceListBlock_f from different level\n");
        return;
    }
    if (MSG_ReadLong() != 0) {
        Con_Printf("custom resource list request out of range\n");
        return;
    }
    MSG_WriteByteInline(&msg, clc_resourcelist);
    {
        byte *b = SZ_GetSpace(&msg, 2);   /* MSG_WriteShort(&msg, 0) */
        b[0] = 0;
        b[1] = 0;
    }
    if (msg.cursize > 0) {
        Netchan_CreateFragments(0, cls_netchan, &msg);
        Netchan_FragSend(cls_netchan);
    }
}
