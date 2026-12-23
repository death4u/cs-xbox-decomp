/* net_w29.h - net_ws.c continued (agent w29): fake lag, split packets, the sockets, address strings.
 * Builds on w23's net_w23.h. */
#ifndef NET_W29_H
#define NET_W29_H
#include "net_w23.h"
#include "w29_test_redirect.h"   /* last: undoes earlier redirects of the functions w29 defines */

/* fake lag: a packet held back (0x28 bytes) */
typedef struct w29_packetlag_s {
    byte *pPacketData;                      /* +00 */
    int nSize;                              /* +04 */
    netadr_t net_from_;                     /* +08 */
    float receivedTime;                     /* +1C */
    struct w29_packetlag_s *pNext;          /* +20 */
    struct w29_packetlag_s *pPrev;          /* +24 */
} w29_packetlag_t;
_Static_assert(sizeof(w29_packetlag_t) == 0x28, "w29_packetlag_t");
#define LAGDATA ((w29_packetlag_t *)g_netLagData)   /* 448AC8: one list head per socket */

/* split packets: header (netID -2, sequence, packetID = number << 4 | count), then the payload */
#define NET_HEADER_FLAG_SPLITPACKET (-2)
#define SPLIT_SIZE 0x50F                    /* payload bytes per split part */
#define MAX_SPLIT 5
#define MAX_UDP_PACKET 0xFAA
#define MAX_ROUTABLE_PACKET 0x518
typedef struct {
    int currentSequence;                    /* +00 */
    int splitCount;                         /* +04 */
    unsigned int totalSize;                 /* +08 */
    byte buffer[MAX_UDP_PACKET];            /* +0C */
} w29_longpacket_t;
GLOBAL(w29_longpacket_t, gNetSplit);        /* 6A95C0 */
GLOBAL(int, gNetSplitFlags[MAX_SPLIT]);     /* 378838 (initially -1) */
GLOBAL(int, gSequenceNumber);               /* 37884C NET_SendLong's split sequence */

GLOBAL(double, gFakeLag);                   /* 551E30 */
GLOBAL(double, gLastLagTime[3]);            /* 551E38 per socket: the last fake-lag delivery time */
GLOBAL(double, net_adjustlag_lasttime);     /* 551E50 NET_AdjustLag's lasttime */
GLOBAL(double, gFakeBW);                    /* 378830 (100000: off) */
GLOBAL(int, gLossCount[3]);                 /* 452780 */
#define allow_cheats r_allow_drawentities_cheat   /* 638198 (named by w22) */
extern int r_allow_drawentities_cheat;
GLOBAL(int, net_sleepforever);              /* 378828 */
GLOBAL(int, net_first_openip);              /* 378850 NET_OpenIP's bFirst (prints the ports once) */
GLOBAL(char, net_adrstring[64]);            /* 452740 NET_AdrToString's buffer */
GLOBAL(char, net_baseadrstring[64]);        /* 448A78 NET_BaseAdrToString's buffer */
GLOBAL(cvar_t, fakelag);                    /* 37879C */
GLOBAL(cvar_t, fakebw);                     /* 3787B0 */
GLOBAL(cvar_t, fakeloss);                   /* 3787C4 */
GLOBAL(cvar_t, ipname);                     /* 378710 "ip" */
GLOBAL(cvar_t, ip_hostport);                /* 378724 */
GLOBAL(cvar_t, hostport);                   /* 378738 */
GLOBAL(cvar_t, defport);                    /* 37874C "port" */
GLOBAL(cvar_t, ip_clientport);              /* 378760 */
GLOBAL(cvar_t, clientport);                 /* 378774 */
#define NET_LOCKED() (g_netThreaded[0] && g_netThreaded[1])

/* originals / natives called (declared again after the redirects) */
void Con_Printf(const char *fmt, ...);      /* 040790 */
void Sys_Error(const char *fmt, ...);       /* 0AC090 */
void Cvar_SetValue(const char *name, float value);   /* 0421F0 */
int RandomLong(int lLow, int lHigh);        /* 07AB40 */
void *malloc(unsigned int n);               /* 22D86A */
void free(void *p);                         /* 22C609 */
int atoi(const char *s);                    /* 22C9B6 */
char *strstr(const char *s, const char *find);   /* 22BE70 */
int Q_snprintf(char *buf, int size, const char *fmt, ...);   /* 22CB64 */
char *va(const char *fmt, ...);             /* 03F300 */
int Q_strncasecmp(const char *s1, const char *s2, int n);   /* 03DC30 (ecx, edx, eax = n) */
#define xfabs(x) __builtin_fabsl(x)
void NET_ClearLagData(void *list);          /* 06BC20 (ebx = list) */
void NET_AddToLagged(int sock, w29_packetlag_t *pList, w29_packetlag_t *pPacket, netadr_t *net_from_,
                     sizebuf_t messagedata, float timestamp);   /* 06BC80 (ecx = list, eax = packet, edi = from) */
int NET_GetLong(byte *pData, int size, int *outSize);   /* 06C1A0 */
int NET_StringToSockaddr(const char *s, w18_sockaddr_in *sadr);   /* 06B6F0 (ecx = s, ebx = sadr) */
char *NET_BaseAdrToString(netadr_t a);      /* 06B610 */
int NET_IPSocket(const char *net_interface, int port, int multicast);   /* 06CDE0 */
int NET_Sleep(void);                        /* 06C530 */
w23_net_messages_t *NET_AllocMsg(int size); /* 06C740 (ebx = size) */
void NET_FlushQueues(void);                 /* 06CA20 */
void NET_Config(int multiplayer);           /* 06D380 (edi = multiplayer) */
void NET_Shutdown(void);                    /* 06D710 */
#endif
