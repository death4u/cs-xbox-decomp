/* cl_w15.h - client engine continued (cl_main.c 0x026AB0-0x02BA10, cl_ents.c 0x024A90-0x0264E0), agent w15.
 * Builds on w11's cl_w11.h (frame_t, cl/cls fields) and w5's layouts. */
#ifndef CL_W15_H
#define CL_W15_H
#include "cl_w11.h"
#include "w15_test_redirect.h"
void free(void *p);                       /* 22C609 (redeclared: the test build redirects it) */

GLOBAL(netadr_t, net_from);               /* 6BA5E0 */
/* the master server list (551D80): the address the MOTD / server lists must come from */
typedef struct master_s {
    byte pad[0x18];
    netadr_t adr;                         /* +18 */
    struct master_s *next;                /* +2C */
} master_t;
GLOBAL(master_t *, g_masterServers);      /* 551D80 */
char *MSG_ReadString(void);               /* 03EA90 */
/* NET_CompareBaseAdr as the compiler inlines it here (loopback, or IP by its 4 bytes) */
static inline int NET_CompareBaseAdrInline(const netadr_t *a, const netadr_t *b)
{
    if (a->type != b->type)
        return 0;
    if (a->type == 1)
        return 1;
    if (a->type == 3 && a->ip[0] == b->ip[0] && a->ip[1] == b->ip[1] && a->ip[2] == b->ip[2] && a->ip[3] == b->ip[3])
        return 1;
    return 0;
}
void CL_ParseMOTD(void);
void CL_ParseServerList(void);
char *NET_AdrToString(netadr_t a);        /* 06B520 */
void NET_SendPacket(int sock, int length, void *data, netadr_t to); /* 06CC70 (ebx = sock, ecx = data) */
static inline void Q_strcpyInline(char *d, const char *s) { while ((*d++ = *s++)) ; }
static inline int Q_strlenInline(const char *s) { int n = 0; while (s[n]) n++; return n; }
#define NS_CLIENT 0
void *memset(void *d, int c, size_t n);
int MSG_ReadLong(void);                   /* 03E9F0 */
GLOBAL(int, g_userCount);                 /* 371CE4: users printed so far by CL_ParseUserList */
void CL_ParseUserList(void);
/* globals named by w5 (cl_demo_w5.c) */
typedef void (*voidfn_t)(void);
GLOBAL(voidfn_t, g_pfnCmdArgcHook);       /* 378558 */
GLOBAL(int, cmd_argc);                    /* 4253E8 */
GLOBAL(char *, cmd_argv[80]);             /* 4251A8 */
GLOBAL(int, cls_demonum);                 /* 785250 */
GLOBAL(float, cls_demoplaystart);         /* 785248 */
GLOBAL(int, cls_demoplayframe);           /* 78524C */
GLOBAL(unsigned char, cls_netchan[1]);    /* 7812E8 */
GLOBAL(unsigned char, g_netLagData[1]);   /* 448AC8 */
GLOBAL(int, g_netThreaded[2]);            /* 551E14 */
GLOBAL(unsigned char, g_netCritSec[1]);   /* 6BA5C0 */
typedef void (__attribute__((stdcall)) *critsecfn_w15_t)(void *cs);
GLOBAL(critsecfn_w15_t, pRtlEnterCriticalSection); /* 3210C0 */
GLOBAL(critsecfn_w15_t, pRtlLeaveCriticalSection); /* 3210C4 */
/* Cmd_Argc / Cmd_Argv as the compiler inlines them (each calls an empty hook first) */
typedef void (*argvhook_t)(int *i);
GLOBAL(argvhook_t, g_pfnCmdArgvHook);     /* 37855C */
GLOBAL(char *, g_pszEmptyString);         /* 3720A8: "" */
static inline int Cmd_ArgcInline(void) { g_pfnCmdArgcHook(); return cmd_argc; }
static inline char *Cmd_ArgvInline(int i) { g_pfnCmdArgvHook(&i); return (unsigned)i < (unsigned)cmd_argc ? cmd_argv[i] : g_pszEmptyString; }
/* what the connection-accepted packet sets (cls fields) */
GLOBAL(int, cls_wonid);                  /* 7847D4 */
GLOBAL(int, cls_userid);                 /* 7847D8 */
GLOBAL(char, cls_trueaddress[32]);        /* 7847DC */
GLOBAL(double, cls_connect_time);         /* 7847C0 */
GLOBAL(int, cl_771220);                   /* 771220: -1 on connect */
GLOBAL(int, g_37A5B8);                    /* 37A5B8: clamped to >= 0 on connect */
GLOBAL(byte, g_authState[0x38]);          /* 5E13A0: the (WON-like) authentication handshake state, packets 3..6 */
void Auth_ClearState(void *p);           /* 0B6ED0 (ebx = p): calls the hook at 5EF138 (if set), then zeros the 0x38-byte auth state */
void Netchan_Setup(void *chan, int sock, netadr_t adr, int player_slot, void *connection_status, int (*pfnGetFragmentSize)(void *));
void NET_ClearLagData(void *list);
void CL_ParseConnectionAccepted(void);
extern int sv_active;                     /* 5EF7C0 */
extern int svs_maxclients;                /* 636CE8 */
typedef int (*pfnConnectionlessPacket_t)(const netadr_t *net_from, const char *args, char *response_buffer, int *response_buffer_size);
GLOBAL(pfnConnectionlessPacket_t, cl_funcs_pConnectionlessPacket); /* 7D6D1C */
int CL_ClientDllConnectionless(const char *args);
int NET_CompareAdr(netadr_t a, netadr_t b);   /* 06B3C0 */
void Netchan_OutOfBandPrint(int sock, netadr_t adr, const char *fmt, ...); /* 0694C0 */
GLOBAL(char, rcon_message[1024]);         /* 3AE680: the command "rcon" waits to send with the challenge */
GLOBAL(netadr_t, rcon_address);           /* 3AEB88 */
GLOBAL(cvar_t, rcon_password);            /* 379600 */
void CL_SendRcon(netadr_t *to, unsigned int challenge);
void CL_ParseRconChallenge(void);
char *va(const char *fmt, ...);           /* 03F300 */
GLOBAL(netadr_t, cls_netchan_remote_address); /* 7812EC */
void CL_SendCvarValue(netadr_t *to, const char *name, const char *value);
void CL_ParseCvarQuery(void);
int NET_StringToAdr(const char *s, netadr_t *a);  /* 06B7F0 (ecx = s; returns qboolean) */
void CL_StopPlayback(void);               /* 020C70 */
void CL_Disconnect(void);                 /* 028F20 */
void Q_memset(void *dest, int fill, int count);
extern int cls_demoplayback;              /* 785458 */
GLOBAL(netadr_t, cls_multicast_adr);      /* 785774 */
GLOBAL(byte, cl_7492E0[256]);             /* 7492E0: cleared on a multicast connect */
GLOBAL(byte, cl_749B20[256]);             /* 749B20: cleared on a multicast connect */
GLOBAL(int, cls_7847C8);                  /* 7847C8 */
GLOBAL(int, g_551F9C);                    /* 551F9C */
GLOBAL(char *, g_listenAddress);          /* 5518E0: the multicast address / commentator argument these commands use */
GLOBAL(char, cls_userinfo[256]);          /* 785148 */
const char *Info_ValueForKey(const char *s, const char *key); /* 065290 */
void Info_SetValueForStarKey(char *s, const char *key, const char *value, int maxsize); /* 065760 */
void CL_ConnectMulticast(const char *address);
void CL_Listen_f(void);
void CL_Commentator_f(void);
char *MSG_ReadStringLine(void);           /* 03EB10 */
int MSG_ReadByte(void);                   /* 03E920 */
void Cmd_TokenizeString(char *text);      /* 03C620 (eax = text) */
char *Cmd_Argv(int i);                    /* 03C5E0 */
void Cbuf_AddText(const char *text);
int COM_CheckParm(const char *parm);
void COM_ExplainDisconnection(int print, const char *fmt, ...); /* 03DF70 */
int Auth_IsAuthPacket(int c);             /* 0B68C0 (al = c): '3'..'6' */
void Auth_HandlePacket(int c);            /* 0B6D00 (al = c) */
void Auth_Begin(netadr_t *adr);           /* 0B7220 (esi = adr) */
void Auth_Init(void);                     /* 03FF60 */
GLOBAL(int, g_authFailed);                /* 551FCC: set when Auth_Init could not get the authentication data */
GLOBAL(int, cls_challenge);               /* 7847CC */
GLOBAL(byte, cls_authprotocol);           /* 7847D0 */
GLOBAL(int, cls_785B9C);                  /* 785B9C: -1 on a challenge */
void NET_ServerBrowserPacket(void);       /* 068D60: 'j', 'D', 'E', 'f' (server browser replies) */
void CL_Packet_N(void);                   /* 0B2890: 'N' */
void CL_SendConnectPacket(void);          /* 029310 */
void Host_ShutdownServer(int crash);
void CL_Disconnect_f(void);
void CL_ConnectionlessPacket(void);
/* resource_t (hlsdk) */
typedef struct resource_s {
    char szFileName[64];                  /* 00 */
    int type;                             /* 40: t_sound 0, t_skin, t_model, t_decal, t_generic, t_eventscript */
    int nIndex;                           /* 44 */
    int nDownloadSize;                    /* 48 */
    byte ucFlags;                         /* 4C: RES_* */
    byte rgucMD5_hash[16];                /* 4D */
    byte playernum;                       /* 5D */
    byte rguc_reserved[32];               /* 5E */
    struct resource_s *pNext;             /* 80 */
    struct resource_s *pPrev;             /* 84 */
} resource_t;
#define RES_FATALIFMISSING 1
#define RES_WASMISSING 2
#define RES_CUSTOM 4
#define RES_PRECACHED 0x10
typedef struct { unsigned short index; const char *filename; int filesize; const char *pszScript; } event_t;
GLOBAL(resource_t, cl_resourcesonhand);   /* 749D44 */
GLOBAL(void *, cl_sound_precache[512]);   /* 772A2C */
GLOBAL(int, cl_nummodels);                /* 772A28 */
GLOBAL(model_t *, cl_model_precache[512]);/* 772228 */
GLOBAL(int, cl_playermodel);              /* 785BA8: model index of models/player.mdl */
GLOBAL(event_t, cl_event_precache[256]);  /* 771228 */
GLOBAL(char, g_progressText[256]);        /* 526AE8 */
GLOBAL(cvar_t, fs_lazy_precache);         /* 371C94 */
int sprintf(char *buf, const char *fmt, ...);
void *S_PrecacheSound(const char *name);  /* 100EE0 (ecx = name) */
void Draw_DecalSetName(int decal, const char *name); /* 0430C0 (eax = decal, ecx = name) */
char *CopyString(const char *s);          /* 0C91D0 (eax = s) */
model_t *Mod_FindName(const char *name, int trackCRC);
model_t *Mod_LoadModel(model_t *mod, int crash, int trackCRC);
int CL_PrecacheResources(void);
void CL_RemoveFromResourceList(resource_t *p); /* 02D500 (esi = p) */
void CL_AddToResourceList(resource_t *p, resource_t *list); /* 02D490 (eax = p, ecx = list) */
void CL_MoveToOnHandList(resource_t *p);
/* customization_t (hlsdk custom.h) */
typedef struct customization_s {
    int bInUse;                           /* 00 */
    resource_t resource;                  /* 04 */
    int bTranslated;                      /* 8C */
    int nUserData1, nUserData2;           /* 90 */
    void *pInfo;                          /* 98 */
    void *pBuffer;                        /* 9C */
    struct customization_s *pNext;        /* A0 */
} customization_t;
#define PLAYERINFO_SIZE 0x24C
#define PI_CUSTOMDATA 0x00                /* customization_t (list head) */
#define CL_MAXPLAYERS 17                  /* the Xbox build's cl.players[] (16 players and one more) */
GLOBAL(byte, cl_players[]);               /* 779384: player_info_t[17] (0x24C each) */
int COM_CreateCustomization(customization_t *pListHead, resource_t *pResource, int playernumber, int flags,
    customization_t **pCustomization, int *nLumps); /* 03D620 */
void CL_AddCustomization(resource_t *p);
GLOBAL(resource_t, cl_resourcesneeded);   /* 749DCC */
GLOBAL(byte, cl_state[0x37088]);          /* 749D40: client_state_t cl (cleared whole) */
void COM_ClearCustomizationList(customization_t *pHead, int bCleanDecals); /* 03D500 */
void Host_ClearMemory(void);              /* 05CC60 */
void CL_TempEntInit(void);                /* 03A8A0: clears the temp entity pool and links its free list */
typedef struct efrag_s { void *leaf; struct efrag_s *leafnext; void *entity; struct efrag_s *entnext; } efrag_t;
GLOBAL(efrag_t, cl_efrags[640]);          /* 787EE0 */
GLOBAL(efrag_t *, cl_free_efrags);        /* 778A6C */
GLOBAL(byte, cl_dlights[0x500]);          /* 780DE0 */
GLOBAL(byte, cl_lightstyles[0xA00]);      /* 7874E0 */
GLOBAL(byte, cl_7863E0[0x1100]);          /* 7863E0 */
GLOBAL(void *, cls_785BA0);               /* 785BA0: a downloaded buffer (freed on clear) */
GLOBAL(int, cls_785BA4);                  /* 785BA4: its size */
void CL_ClearEventPrecache(void);
void CL_ClearClientState(void);
void CL_ClearState(void);
void S_StopAllSounds(void *p);            /* 106380 (ebx = 553ED8) */
GLOBAL(byte, g_553ED8[1]);                /* 553ED8: what CL_Disconnect passes S_StopAllSounds */
void CL_Stop_f(void);                     /* 020E30 */
void Netchan_Transmit(void *chan, int length, byte *data); /* 0698D0 */
void Netchan_Clear(void *chan);           /* 069630 (esi = chan) */
void CL_OnDisconnect(void);               /* 0E9320 */
typedef void (FS_THISCALL *fs_strfn_t)(IFileSystem *fs, const char *s);
#define FS_ExitGame() ((fs_strfn_t)((void *const *)g_pFileSystem->vtbl)[0x98 / 4])(g_pFileSystem, "ExitGame")
GLOBAL(char, cls_servername[260]);       /* 784804 */
void CL_ClearFrames(void);
int sscanf(const char *s, const char *fmt, ...);
/* memcmp as the compiler inlines it (repe cmpsb): equal or not */
static inline int Q_memeqInline(const void *a, const void *b, int n)
{
    const byte *p = a, *q = b;
    while (n--)
        if (*p++ != *q++)
            return 0;
    return 1;
}
GLOBAL(char, cl_levelname[40]);           /* 778A34 */
GLOBAL(int, host_6CE240);                 /* 6CE240: zeroed when the level starts */
GLOBAL(int, host_6CE278);                 /* 6CE278 */
GLOBAL(int, host_6CE288);                 /* 6CE288 */
typedef struct { void **vtbl; } xobject_t;
GLOBAL(xobject_t *, g_pFileSystemXboxObj);/* 438C2C (startup_w8.h: g_pFileSystemXbox) */
typedef void (FS_THISCALL *fs_voidfn_t)(IFileSystem *fs);
typedef void (FS_THISCALL *xobj_voidfn_t)(xobject_t *o);
void S_LoadMapAmbience(const char *mapname); /* 0BEE90: the map's 4-channel ambience ("4ch_amb_%s.wav") */
void CL_SignonReply(void);
typedef struct { unsigned int buf[4]; unsigned int bits[2]; byte in[64]; } MD5Context_t;
void MD5Update(MD5Context_t *ctx, const byte *data, unsigned int len); /* 041220 */
void MD5Final(byte digest[16], MD5Context_t *ctx); /* 041320 (eax = digest, ebx = ctx) */
char *MD5_Print(byte hash[16]);           /* 041E30 (ebx = hash) */
GLOBAL(char, cl_hashedcdkey[256]);        /* 3AEA88 */
char *CL_GetCDKeyHash(void);
void CL_Retry_f(void);
GLOBAL(void *, cl_551EF4);                /* 551EF4: freed on disconnect */
GLOBAL(int, cl_551EF0);                   /* 551EF0 */
GLOBAL(float, g_3776DC);                  /* 3776DC: -1 after a disconnect */
GLOBAL(float, g_377D00);                  /* 377D00: 1 after a disconnect */
static inline void MSG_WriteByteInline(sizebuf_t *sb, int c) { byte *buf = SZ_GetSpace(sb, 1); buf[0] = c; }
#ifndef Q_strcasecmp
#define Q_strcasecmp(a, b) Q_strncasecmp(a, b, 99999)
#endif
/* Q_strncpy as the compiler inlines it */
static inline void Q_strncpyInline(char *dst, const char *src, int count)
{
    if (!*src) {
        *dst = 0;
        return;
    }
    for (;;) {
        if (count-- == 0)
            break;
        *dst++ = *src;
        if (!*++src)
            break;
    }
    if (count > 0)
        *dst = 0;
}
#endif
