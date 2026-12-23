/* auth_c2.c - the authentication of players by WON (GoldSrc): the messages '3' - '6' between client and server.  The library that checks
 * them is loaded through pointers that the Xbox build never sets, so all of this does nothing there. */
#include "cl_w15.h"
#undef Auth_IsAuthPacket
#undef Auth_HandlePacket
#undef Auth_Begin
#undef Auth_ClearState
#define NS_SERVER 1
#define AUTH_RETRIES 3
#define AUTH_SECONDS 5.0f                  /* between two tries, more each time */
#define AUTH_MIN_PACKET 32
#define MAX_AUTH_CLIENTS 128
void Auth_ClearState(void *p);              /* as in cl_w15.h */
#define AUTH_HEADER 5                      /* -1 and the letter in front of the data */
enum { AUTH_INVALID = 1, AUTH_OK };        /* results of the library */
/* states are the letters of the messages */
enum { AUTH_C2S_REQUEST1 = '3', AUTH_S2C_CHALLENGE1, AUTH_C2S_CHALLENGE2, AUTH_S2C_COMPLETE, AUTH_DONE };
typedef struct {
    int active;
    netadr_t adr;                          /* +04 */
    double timeout;                        /* +18: when to try again */
    int retries;                           /* +20 */
    int state;                             /* +24 */
    int length; byte *data;                /* +28: the message to repeat */
    void *context;                         /* +30: of the library */
    int userid;                            /* +34 */
} authstate_t;
_Static_assert(sizeof(authstate_t) == 0x38 && __builtin_offsetof(authstate_t, timeout) == 0x18, "authstate_t");
GLOBAL(authstate_t, auth_client);                                /* 5E13A0: our own */
GLOBAL(authstate_t, auth_clients[MAX_AUTH_CLIENTS]);             /* 5E13E0: of the server's clients */
/* the library */
GLOBAL(int, (*g_pfnAuthDecodeTicket)(void *context, byte *out, int *length));                 /* 5EF134 */
GLOBAL(void, (*g_pfnAuthFree)(authstate_t *auth));                                            /* 5EF138 */
GLOBAL(int, (*g_pfnAuthClientStart)(const byte *data, int length, authstate_t *auth));        /* 5EF140 */
GLOBAL(int, (*g_pfnAuthServerRequest1)(const byte *data, int length, authstate_t *auth));     /* 5EF144 */
GLOBAL(int, (*g_pfnAuthClientChallenge1)(const byte *data, int length, authstate_t *auth));   /* 5EF148 */
GLOBAL(int, (*g_pfnAuthServerChallenge2)(const byte *data, int length, authstate_t *auth));   /* 5EF14C */
GLOBAL(int, (*g_pfnAuthClientComplete)(const byte *data, int length, authstate_t *auth));     /* 5EF150 */
GLOBAL(int, sv_active);
void COM_HexConvert(const char *input, int length, byte *output);             /* 03DE60 */
int Q_memcmp(const void *a, const void *b, int count);                        /* 03DAF0 */
int Auth_FindClient(int create, const netadr_t *adr);
static inline void Auth_NextTry(authstate_t *auth) { auth->timeout = (AUTH_RETRIES - auth->retries) * (xreal)AUTH_SECONDS + realtime; }
static inline void Auth_NextState(authstate_t *auth, int state)
{
    auth->retries = AUTH_RETRIES;
    auth->timeout = realtime;
    auth->state = state;
}

/* 0B68C0: Auth_IsAuthPacket */
int Auth_IsAuthPacket(int c) { return (byte)c >= '3' && (byte)c <= '6'; }

/* 0B68E0: Auth_CheckTicket - whether the ticket (in hex digits) that a client connects with is the one it has proved; the client is
 * forgotten in any case */
int Auth_CheckTicket(const char *ticket, const netadr_t *adr, int *userid)
{
    byte decoded[1024], expected[1024];
    int index, length = 0, result = 0;
    authstate_t *auth;
    *userid = -1;
    index = Auth_FindClient(0, adr);
    if (index == -1) return 0;
    auth = &auth_clients[index];
    if (auth->context) {
        int size = Q_strlenInline(ticket) / 2;
        COM_HexConvert(ticket, Q_strlenInline(ticket), decoded);          /* sic: no check of the length */
        if (g_pfnAuthDecodeTicket(auth->context, expected, &length) && length == size && Q_memcmp(decoded, expected, size) == 0) {
            result = 1;
            *userid = auth->userid;
        }
    }
    Auth_ClearState(auth);
    return result;
}

/* 0B69F0: Auth_FindClient - index in auth_clients, -1 if there is none */
int Auth_FindClient(int create, const netadr_t *adr)
{
    authstate_t *auth;
    int i;
    for (i = 0; i < MAX_AUTH_CLIENTS; i++)
        if (auth_clients[i].active && NET_CompareAdr(auth_clients[i].adr, *adr)) return i;
    if (!create) return -1;
    for (i = 0; i < MAX_AUTH_CLIENTS; i++)
        if (!auth_clients[i].active) break;
    if (i == MAX_AUTH_CLIENTS) {
        Con_Printf("No more authentication slots available\n");
        return -1;
    }
    auth = &auth_clients[i];
    Auth_ClearState(auth);
    Auth_NextTry(auth);
    auth->state = AUTH_C2S_REQUEST1;
    auth->retries = AUTH_RETRIES;
    auth->adr = *adr;
    auth->active = 1;
    auth->userid = -1;
    return i;
}

static void Auth_Failed(void) { Con_Printf("Authentication failure on %s\n", NET_AdrToString(net_from)); }

/* 0B6B90: Auth_HandleClientPacket - on the server */
void Auth_HandleClientPacket(int c)
{
    authstate_t *auth;
    int index, result;
    if (!g_pfnAuthServerRequest1 || !g_pfnAuthServerChallenge2) return;
    switch ((byte)c) {
    case AUTH_C2S_REQUEST1:
        index = Auth_FindClient(1, &net_from);
        if (index == -1) return;
        auth = &auth_clients[index];
        if (auth->state != AUTH_C2S_REQUEST1) auth->state = AUTH_C2S_REQUEST1;
        result = g_pfnAuthServerRequest1(net_message.data + AUTH_HEADER, net_message.cursize - AUTH_HEADER, auth);
        if (result == AUTH_OK) {
            Auth_NextState(auth, AUTH_C2S_CHALLENGE2);
            return;
        }
        if (result == AUTH_INVALID) Con_Printf("C2S_AUTHREQUEST1:  Client request invalid\n");
        Auth_ClearState(auth);
        break;
    case AUTH_C2S_CHALLENGE2:
        index = Auth_FindClient(0, &net_from);
        if (index == -1) return;
        auth = &auth_clients[index];
        if (auth->state != AUTH_C2S_CHALLENGE2) return;
        result = g_pfnAuthServerChallenge2(net_message.data + AUTH_HEADER, net_message.cursize - AUTH_HEADER, auth);
        if (result == AUTH_OK) {
            Auth_NextState(auth, AUTH_DONE);
            return;
        }
        if (result == AUTH_INVALID) Con_Printf("Client Challenge 2 invalid\n");
        Auth_ClearState(auth);
        break;
    }
    Auth_Failed();
}

/* 0B6D00: Auth_HandlePacket - on the client */
void Auth_HandlePacket(int c)
{
    int result;
    if (!g_pfnAuthClientChallenge1 || !g_pfnAuthClientComplete) return;
    switch ((byte)c) {
    case AUTH_S2C_CHALLENGE1:
        if (auth_client.state != AUTH_S2C_CHALLENGE1) auth_client.state = AUTH_S2C_CHALLENGE1;
        result = g_pfnAuthClientChallenge1(net_message.data + AUTH_HEADER, net_message.cursize - AUTH_HEADER, &auth_client);
        if (result == AUTH_OK) {
            Auth_NextState(&auth_client, AUTH_S2C_COMPLETE);
            return;
        }
        if (result == AUTH_INVALID) Con_Printf("Server challenge 1 invalid\n");
        break;
    case AUTH_S2C_COMPLETE:
        if (auth_client.state != AUTH_S2C_COMPLETE) return;
        result = g_pfnAuthClientComplete(net_message.data + AUTH_HEADER, net_message.cursize - AUTH_HEADER, &auth_client);
        if (result == AUTH_OK) {
            Auth_NextState(&auth_client, AUTH_DONE);
            return;
        }
        if (result == AUTH_INVALID) Con_Printf("Server auth complete invalid\n");
        break;
    }
    Auth_Failed();
}

/* 0B6ED0: Auth_ClearState - sic: only if the library is there */
void Auth_ClearState(void *p)
{
    authstate_t *auth = p;
    if (!g_pfnAuthFree) return;
    g_pfnAuthFree(auth);
    memset(auth, 0, sizeof(authstate_t));
}

/* 0B6F20: Auth_ServerFrame - repeats the messages that were not answered */
void Auth_ServerFrame(void)
{
    byte packet[AUTH_MIN_PACKET];
    for (authstate_t *auth = auth_clients; auth < auth_clients + MAX_AUTH_CLIENTS; auth++) {
        if (!auth->active) continue;
        if (auth->timeout < realtime && auth->data && auth->retries >= 0) {
            auth->retries--;
            Auth_NextTry(auth);
            if (auth->length < AUTH_MIN_PACKET) {
                Q_memset(packet, 1, sizeof(packet));
                Q_memcpy(packet, auth->data, auth->length);
                NET_SendPacket(NS_SERVER, sizeof(packet), packet, auth->adr);
            } else
                NET_SendPacket(NS_SERVER, auth->length, auth->data, auth->adr);
        } else if (!auth->data || auth->retries < 0) {
            Auth_ClearState(auth);
            return;                        /* sic: the others wait until the next frame */
        }
    }
}

/* 0B70D0: Auth_ClientFrame */
void Auth_ClientFrame(void)
{
    int timeout;
    if (!auth_client.active) return;
    timeout = auth_client.timeout < realtime;
    if (auth_client.state == AUTH_DONE) {
        if (auth_client.retries < 0) {
            Auth_ClearState(&auth_client);
            Con_Printf("Connection failed after auth response\n");
        } else if (timeout) {
            auth_client.retries--;
            Auth_NextTry(&auth_client);
            CL_SendConnectPacket();
        }
        return;
    }
    if (auth_client.data) {
        if (auth_client.retries >= 0) {
            if (timeout) {
                auth_client.retries--;
                Auth_NextTry(&auth_client);
                NET_SendPacket(NS_CLIENT, auth_client.length, auth_client.data, auth_client.adr);
            }
            return;
        }
        Con_Printf("Server validation failed after %i retries", AUTH_RETRIES);
    }
    Auth_ClearState(&auth_client);
    CL_Disconnect();
    if (sv_active) Host_ShutdownServer(0);
}

/* 0B7220: Auth_Begin - the client asks the server at adr */
void Auth_Begin(netadr_t *adr)
{
    int result;
    Auth_ClearState(&auth_client);
    auth_client.timeout = realtime;
    auth_client.data = 0;
    auth_client.length = 0;
    auth_client.state = AUTH_S2C_CHALLENGE1;
    auth_client.retries = AUTH_RETRIES;
    auth_client.adr = *adr;
    auth_client.active = 1;
    if (!g_pfnAuthClientStart) return;
    result = g_pfnAuthClientStart(0, 0, &auth_client);
    if (result != AUTH_OK && result != 0) Con_Printf("Error constructing authentication request\n");
}
