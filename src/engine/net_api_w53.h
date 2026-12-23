/* net_api_w53.h - net_api.c continued (agent w53): sending NetAPI requests and parsing the server browser's
 * responses.  Builds on w18's cl_w18.h and w23's net_w23.h. */
#ifndef NET_API_W53_H
#define NET_API_W53_H
#include "net_w23.h"
#include "w53_test_redirect.h"
void NET_SendPacket(int sock, int length, void *data, netadr_t to);   /* 06CC70 (ebx = sock, ecx = data); redeclared after the redirect */
void Con_Printf(const char *fmt, ...);      /* 040790 (redeclared after the redirect) */

enum { NETAPI_REQUEST_SERVERLIST, NETAPI_REQUEST_PING, NETAPI_REQUEST_RULES, NETAPI_REQUEST_PLAYERS, NETAPI_REQUEST_DETAILS };
enum { W53_NA_UNUSED, W53_NA_LOOPBACK, W53_NA_BROADCAST, W53_NA_IP, W53_NA_IPX, W53_NA_BROADCAST_IPX };
extern double realtime;                     /* 6CE040 */
void MSG_WriteLong(sizebuf_t *sb, int c);   /* 03E000 (eax = sb, ecx = c) */
void MSG_WriteString(sizebuf_t *sb, const char *s);   /* 03E030 (ecx = sb, esi = s) */
void NetAPI_ClearResponses(void);           /* 067C70 */
void NetAPI_CancelAllRequests(void);        /* 067C40 */

w18_net_request_t *NetAPI_FindRequest(int request, const netadr_t *from);
void NetAPI_WriteGetServersBatch(int start, sizebuf_t *msg);
void NetAPI_SendRequest(int context, int request, int flags, double timeout, netadr_t *remote_address,
                        void (*response)(w18_net_response_t *r));
void NetAPI_CancelAllRequests_api(void);
void Info_SetValueForKey(char *s, const char *key, const char *value, int maxsize);   /* 0659B0 (eax = key) */
int Q_snprintf(char *buf, int size, const char *fmt, ...);   /* 22CB64 (redeclared after the redirects) */
#define NETAPI_INFO_SIZE 2048
void NetAPI_ParsePlayers(char *info);
void NetAPI_ParseRules(char *info);
void NetAPI_ParseDetails(char *info);
typedef struct w53_server_s { struct w53_server_s *next; netadr_t adr; } w53_server_t;   /* 0x18: the server list (g_netapi_responses) */
void Q_memset(void *dest, int fill, int count);   /* 03DA50 (edx, eax, ecx) */
int NetAPI_ParseServerList(void);
int Net_APIProcess(void);
#endif
