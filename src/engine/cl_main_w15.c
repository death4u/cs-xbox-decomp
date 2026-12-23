/* cl_main_w15.c - client main (cl_main.c 0x026AB0-0x02BA10), agent w15 (after w11) */
#include "cl_w15.h"

/* 026AB0: CL_ParseMOTD - a master server's message of the day (only from a known master): printed line by line, a
 * lone '\r' after the second character becoming "\n\r" */
void CL_ParseMOTD(void)
{
    master_t *m;
    char buf[4096];
    char *s, *p, *o;

    if (!g_masterServers)
        return;
    for (m = g_masterServers; !NET_CompareBaseAdrInline(&net_from, &m->adr); m = m->next)
        if (!m->next)
            return;
    Con_Printf("---- MOTD -----\n");
    for (;;) {
        s = MSG_ReadString();
        o = buf;
        for (p = s; *p; p++) {
            if (*p == '\r' && p - 1 > s && p[-1] != '\n') {
                *o++ = '\n';
                *o = '\r';
            } else
                *o = *p;
            o++;
        }
        *o = 0;
        if (!buf[0])
            break;
        Con_Printf("%s", buf);
    }
    Con_Printf("\n---------------\n");
}
