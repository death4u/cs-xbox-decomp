/* net_w14.c - NET_Init of the engine's net_ws.c (agent w14).  Nothing here touches the Xbox network stack: the
 * sockets are opened later by NET_Config (0x6Dxxx, calls into the WinSock/XNet library at 0x263xxx).  The loopback
 * buffers and queues set up here are all an offline (bots-only) game needs. */
#include "w14.h"

/* 06D900: NetGraph_InitColors (the net graph's colour ramp: 8 steps blue -> green, 16 steps -> red) */
void NetGraph_InitColors(void)
{
    static const byte mincolor[2][3] = { { 0x3F, 0x00, 0x64 }, { 0xFF, 0x7F, 0x00 } };
    static const float dc[2][3] = { { -63.0f, 63.0f, 155.0f }, { -5.0f, -127.0f, 0.0f } };
    byte *dst = &netcolors[0][0];
    int i, j;
    for (i = 0; dst < &netcolors[24][0]; i++, dst += 3) {
        xreal f;
        if (dst < &netcolors[8][0]) {
            f = (xreal)i * 0.125f;
            for (j = 0; j < 3; j++) dst[j] = (byte)Q_ftol(f * dc[0][j] + mincolor[0][j]);
        } else {
            f = (xreal)(i - 8) * 0.0625f;
            for (j = 0; j < 3; j++) dst[j] = (byte)Q_ftol(f * dc[1][j] + mincolor[1][j]);
        }
    }
}

/* 06C950: NET_AllocateQueues (40 preallocated message buffers; with -netthread the network thread starts here) */
void NET_AllocateQueues(void)
{
    int n = 40;
    do {
        net_messages_t *p = malloc(sizeof(net_messages_t));
        int *b, i;
        memset(p, 0, sizeof *p);
        b = malloc(0x600);
        for (i = 0; i < 0x180; i++) b[i] = 0;
        p->buffer = (byte *)b;
        p->preallocated = 1;
        p->next = normalqueue;
        normalqueue = p;
    } while (--n);
    if (g_netThreaded && !net_thread_initialized) {
        net_thread_initialized = 1;
        InitializeCriticalSection(&g_netCritSec);
        hNetThread = CreateThread(0, 0, NET_ThreadMain, 0, 0, &dwNetThreadId);
        if (!hNetThread) {
            net_thread_initialized = 0;
            g_netThreaded = 0;
            Sys_Error("Couldn't initialize network thread, run without -net_thread\n");
        }
    }
}

/* 06D530: NET_Init */
void NET_Init(void)
{
    int p, i;
    NetGraph_InitColors();
    Cmd_AddCommand("maxplayers", MaxPlayers_f);
    Cvar_RegisterVariable(&maxhumanplayers);
    Cvar_RegisterVariable(&net_address);
    Cvar_RegisterVariable(&ipname);
    Cvar_RegisterVariable(&ip_hostport);
    Cvar_RegisterVariable(&hostport);
    Cvar_RegisterVariable(&defport);
    Cvar_RegisterVariable(&ip_clientport);
    Cvar_RegisterVariable(&clientport);
    Cvar_RegisterVariable(&clockwindow);
    Cvar_RegisterVariable(&fakelag);
    Cvar_RegisterVariable(&fakebw);
    Cvar_RegisterVariable(&fakeloss);
    Cvar_RegisterVariable(&net_graph);
    Cvar_RegisterVariable(&net_graphwidth);
    Cvar_RegisterVariable(&net_scale);
    Cvar_RegisterVariable(&net_graphpos);
    if (COM_CheckParm("-netthread")) g_netThreaded = 1;
    if (COM_CheckParm("-netsleep")) net_sleepforever = 0;
    if (COM_CheckParm("-noip")) noip = 1;
    p = COM_CheckParm("-port");
    if (p) Cvar_SetValue("hostport", (float)atof(com_argv[p + 1]));
    p = COM_CheckParm("-clockwindow");
    if (p) Cvar_SetValue("clockwindow", (float)atof(com_argv[p + 1]));
    net_message.maxsize = 0x10000;
    in_message.maxsize = 0x10000;
    for (i = 0; i < 3; i++) g_netLagData[i].pPrev = g_netLagData[i].pNext = &g_netLagData[i];
    net_message.data = net_message_buffer;
    net_message.flags = 0;
    net_message.buffername = "net_message";
    in_message.data = in_message_buffer;
    in_message.flags = 0;
    in_message.buffername = "in_message";
    NET_AllocateQueues();
}
