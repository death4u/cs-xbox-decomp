/* cl_main_w37.c - client commands (cl_main.c), agent w37 */
#include <stddef.h>
#include "cl_w37.h"

/* Q_strncpy as the original inlines it: at most n - 1 characters, terminated only when it fits */
static void w37_strncpy(char *dst, const char *src, int n)
{
    int k;

    if (*src) {
        do {
            k = n--;
            if (!k)
                break;
            *dst++ = *src++;
        } while (*src);
        if (n <= 0)
            return;
    }
    *dst = 0;
}

/* the original's inlined memcmp (repe cmpsb) */
static int w37_memcmp(const char *a, const char *b, int n)
{
    for (; n > 0; n--, a++, b++)
        if (*a != *b)
            return (byte)*a - (byte)*b;
    return 0;
}

/* 029CD0: CL_Connect_f - "connect <server>": disconnects and connects to the system link server found
 * (cl_connect_address), or to the local server for "connect local" */
void CL_Connect_f(void)
{
    char name[0x104];
    const char *server;

    g_pfnCmdArgcHook();
    if (cmd_argc < 2) {
        Con_Printf("usage: connect <server>\n");
        return;
    }
    server = cmd_args_w30;
    if (!server)
        return;
    if (!w37_memcmp(server, "local", 6))
        w37_strncpy(name, server, sizeof(name));
    else
        w37_strncpy(name, cl_connect_address, sizeof(name));
    name[sizeof(name) - 1] = 0;
    if (cls_demoplayback)
        CL_StopPlayback();
    CL_Disconnect();
    Q_memset(cl_7492E0, 0, 0x100);
    Q_memset(cl_749B20, 0, 0x100);
    w37_strncpy(cls_servername, name, 0x103);
    cls_servername[0x103] = 0;
    cls_connect_time = -99999;
    cls_state = 2;                        /* ca_connecting */
    cls_7847C8 = 0;
    cls_td_unk[0] = 0;
    cls_spectator = 0;
    cls_challenge = 0;
    g_551F9C = 0;
    if (Q_strncasecmp("local", cls_servername, 5) && net_old_config != 1) {
        /* NET_Config(true), inlined */
        net_old_config = 1;
        if (!noip)
            NET_OpenIP();
        if (net_first_config) {
            net_first_config = 0;
            NET_GetLocalAddress();
        }
        net_configured = 1;
    }
}
