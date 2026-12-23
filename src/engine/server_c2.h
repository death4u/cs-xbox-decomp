/* server_c2.h - the server's structures (GoldSrc server.h): server_t sv, server_static_t svs, client_t, netchan_t, client_frame_t,
 * entity_state_t, and the shared globals and helpers of sv_*.c.  Builds on sv_game_w6.h (edict_t, entvars_t, model_t, sizebuf_t,
 * resource_t, usercmd_t ...), whose partly padded client_t is replaced by the complete one here.
 * sv.x and the older names sv_x (sv_active, sv_edicts ...) are the same memory: new code uses sv.x and svs.x. */
#ifndef SERVER_C2_H
#define SERVER_C2_H
/* sv_game_w6.h's own client_t and what is declared with it, out of the way */
#define client_s client_w6_s
#define client_t client_w6_t
#define svs_clients svs_clients_w6
#define host_client host_client_w6
#define SV_ExtractFromUserinfo SV_ExtractFromUserinfo_w6
#define SV_GetClientIDString SV_GetClientIDString_w6
#define Info_ValueForKey Info_ValueForKey_w6
#define SV_BuildSoundMsg SV_BuildSoundMsg_w6
#define SV_ClearFrames SV_ClearFrames_w6
/* its test redirections (w6_test_redirect.h) are not wanted: c2_redirect.h does that here */
#pragma push_macro("DECOMP_TEST")
#undef DECOMP_TEST
#include "sv_game_w6.h"
#pragma pop_macro("DECOMP_TEST")
#undef client_s
#undef client_t
#undef svs_clients
#undef host_client
#undef SV_ExtractFromUserinfo
#undef SV_GetClientIDString
#undef Info_ValueForKey
#undef SV_BuildSoundMsg
#undef SV_ClearFrames
void *memset(void *dest, int c, size_t n);
void *memcpy(void *dest, const void *src, size_t n);
/* a member of model_t that sv_game_w6.h leaves out (+78) */
typedef struct { char _x00[0x78]; int numsubmodels; } model_submodels_t;
static inline int Mod_NumSubmodels(const model_t *mod) { return ((const model_submodels_t *)mod)->numsubmodels; }
#include "netchan_c2.h"
#include "delta_c2.h"
#include "engine_c2.h"

/* USERID_t */
typedef unsigned long long __attribute__((aligned(8))) uint64_a8;
typedef struct {
    int idtype, _pad4;              /* AUTH_IDTYPE_ */
    union { unsigned int m_SteamID; unsigned short m_SteamInstanceID; };    /* 08: the WON id, or the first part of a Steam id */
    int _padC;
    uint64_a8 m_SteamLocalUserID;   /* 10 */
    unsigned int clientip, _pad1C;
} USERID_t;
#define AUTH_IDTYPE_WON 0
#define AUTH_IDTYPE_STEAM 1
#define AUTH_IDTYPE_LOCAL 2

/* customization_t (hlsdk custom.h) */
typedef struct customization_s {
    qboolean bInUse;
    resource_t resource;            /* 04 */
    qboolean bTranslated;           /* 8C */
    int nUserData1, nUserData2;
    void *pInfo, *pBuffer;
    struct customization_s *pNext;  /* A0 */
} customization_t;
CHECKOFF(customization_t, pNext, 0xA0);

/* entity_state_t: the Xbox layout, packed (names from the delta table at 3726E8) */
typedef struct __attribute__((packed)) entity_state_s {
    int eflags;                     /* 00 */
    byte entityType;                /* 04: ENTITY_NORMAL, ENTITY_BEAM */
    byte sequence, solid, renderamt, movetype, owner;
    short number;                   /* 0A */
    int modelindex;                 /* 0C */
    short colormap, skin, effects, aiment;  /* 10 */
    float msg_time;                 /* 18 */
    int messagenum;                 /* 1C */
    float frame, scale;             /* 20 */
    int rendermode, renderfx;       /* 28 */
    float animtime, framerate;      /* 30 */
    int body;                       /* 38 */
    float friction, gravity;        /* 3C */
    float origin[3], angles[3];     /* 44, 50 */
    byte rendercolor[3], controller[4], blending[2];    /* 5C */
    short m_x65;
    float velocity[3], mins[3], maxs[3];    /* 67 */
    int spectator, usehull, iStepLeft;      /* 8B */
    byte team, playerclass, gaitsequence, weaponanim;   /* 97 */
    int health;                     /* 9B */
    short oldbuttons, onground;     /* 9F */
    float flFallVelocity;           /* A3 */
    int m_xA7;
    float basevelocity[3];          /* AB */
    int iuser1, iuser2, iuser3;     /* B7 */
    float fuser1, fuser2;           /* C3 */
    float vuser1[3], vuser2[3], vuser3[3], vuser4[3];
} entity_state_t;
_Static_assert(sizeof(entity_state_t) == 0xFB, "entity_state_t");
CHECKOFF(entity_state_t, number, 0x0A); CHECKOFF(entity_state_t, spectator, 0x8B); CHECKOFF(entity_state_t, vuser1, 0xCB);
#define ENTITY_NORMAL 1
#define ENTITY_BEAM 2

/* an entity state shared by the frames of all clients (packet entities) */
typedef struct { entity_state_t state; byte _xFB; unsigned int refcount; } shared_entity_t;
_Static_assert(sizeof(shared_entity_t) == 0x100, "shared_entity_t");

#define MAX_PACKET_ENTITIES 256
typedef struct packet_entities_s {
    int num_entities;
    byte flags[MAX_PACKET_ENTITIES / 8];
    shared_entity_t *entities[MAX_PACKET_ENTITIES];     /* 24 */
} packet_entities_t;

typedef struct clientdata_s {       /* names from the delta table at 372540 */
    vec3_t origin, velocity;
    int viewmodel;
    vec3_t punchangle;
    int flags, waterlevel, watertype;
    vec3_t view_ofs;
    float health;
    int bInDuck, weapons, flTimeStepSound, flDuckTime, flSwimTime, waterjumptime;
    float maxspeed, fov;
    int weaponanim, m_iId, ammo_shells, ammo_nails, ammo_cells, ammo_rockets;
    float m_flNextAttack;
    int tfstate, pushmsec, deadflag;
    char physinfo[256];             /* 8C */
    int iuser1, iuser2, iuser3;
    float fuser1, fuser2;
    vec3_t vuser1, vuser2, vuser3, vuser4;
} clientdata_t;
_Static_assert(sizeof(clientdata_t) == 0x1D0, "clientdata_t");

typedef struct weapon_data_s {      /* delta table at 372178 */
    int m_iId, m_iClip;
    float m_flNextPrimaryAttack, m_flNextSecondaryAttack, m_flTimeWeaponIdle;
    int m_fInReload, m_fInSpecialReload;
    float m_flNextReload, m_flPumpTime, m_fReloadTime, m_fAimedDamage, m_fNextAimBonus;
    int m_fInZoom, m_iWeaponState, iuser1;
    float fuser2, fuser3;
} weapon_data_t;
_Static_assert(sizeof(weapon_data_t) == 0x44, "weapon_data_t");
#define MAX_FRAME_WEAPONS 8         /* the PC game keeps all 32 */

typedef struct client_frame_s {
    double_a8 senttime;
    float ping_time;                /* 08: -1 until acknowledged */
    clientdata_t clientdata;        /* 0C */
    weapon_data_t weapondata[MAX_FRAME_WEAPONS];    /* 1DC */
    packet_entities_t entities;     /* 3FC */
    int _x820[2];
} client_frame_t;
_Static_assert(sizeof(client_frame_t) == 0x828, "client_frame_t"); CHECKOFF(client_frame_t, entities, 0x3FC);

/* events queued for a client (hlsdk event_args.h) */
typedef struct {
    int flags, entindex;
    float origin[3], angles[3], velocity[3];
    int ducking;
    float fparam1, fparam2;
    int iparam1, iparam2, bparam1, bparam2;
} event_args_t;
_Static_assert(sizeof(event_args_t) == 0x48, "event_args_t");
#define FEVENT_ORIGIN 1
#define FEVENT_ANGLES 2
typedef struct {
    unsigned short index;           /* 0: not used */
    short packet_index, entity_index;
    short _x6;
    float fire_time;                /* 08 */
    event_args_t args;              /* 0C */
    int flags;                      /* 54 */
} event_info_t;
_Static_assert(sizeof(event_info_t) == 0x58, "event_info_t");
#define MAX_EVENT_QUEUE 64
typedef struct { event_info_t ei[MAX_EVENT_QUEUE]; } event_state_t;

#define MAX_DATAGRAM 4000
typedef struct client_s {
    qboolean active, spawned, fully_connected, connected, uploading, hasusrmsgs;
    qboolean has_force_unmodified;  /* 0018 */
    netchan_t netchan;              /* 0020 */
    int chokecount;                 /* 2540 */
    int delta_sequence;             /* 2544: -1: no delta */
    qboolean fakeclient, proxy;     /* 2548, 254C */
    usercmd_t lastcmd;              /* 2550 */
    double_a8 connecttime, cmdtime, ignorecmdtime;     /* 2588 */
    float latency, packet_loss;     /* 25A0 */
    double_a8 localtime, nextping, svtimebase;         /* 25A8 */
    sizebuf_t datagram;             /* 25C0 */
    byte datagram_buf[MAX_DATAGRAM];
    double_a8 connection_started;      /* 3578 */
    double_a8 next_messagetime, next_messageinterval;  /* 3580 */
    qboolean send_message, skip_message;            /* 3590 */
    client_frame_t *frames;         /* 3598 */
    event_state_t events;           /* 359C */
    edict_t *edict;                 /* 4B9C */
    const edict_t *pViewEntity;     /* 4BA0 */
    int userid;                     /* 4BA4 */
    USERID_t network_userid;        /* 4BA8 */
    char userinfo[256];             /* 4BC8 */
    qboolean sendinfo;              /* 4CC8 */
    float sendinfo_time;
    char hashedcdkey[64];           /* 4CD0 */
    char name[32];                  /* 4D10 */
    int topcolor, bottomcolor;      /* 4D30 */
    int entityId;
    resource_t resourcesonhand;     /* 4D3C */
    resource_t resourcesneeded;     /* 4DC4 */
    void *upload;                   /* 4E4C */
    qboolean uploaddoneregistering;
    customization_t customdata;     /* 4E54 */
    int crcValue;                   /* 4EF8 */
    int lw, lc;                     /* 4EFC */
    char physinfo[256];             /* 4F04 */
    qboolean m_bLoopback;
    unsigned int m_VoiceStreams[2];
} client_t;
CHECKOFF(client_t, netchan, 0x20); CHECKOFF(client_t, fakeclient, 0x2548); CHECKOFF(client_t, lastcmd, 0x2550); CHECKOFF(client_t, latency, 0x25A0);
CHECKOFF(client_t, datagram, 0x25C0); CHECKOFF(client_t, next_messagetime, 0x3580); CHECKOFF(client_t, events, 0x359C);
CHECKOFF(client_t, edict, 0x4B9C); CHECKOFF(client_t, userinfo, 0x4BC8); CHECKOFF(client_t, name, 0x4D10); CHECKOFF(client_t, resourcesneeded, 0x4DC4);
CHECKOFF(client_t, customdata, 0x4E54); CHECKOFF(client_t, lw, 0x4EFC);
_Static_assert(sizeof(client_t) == 0x5010, "client_t");
#define CLIENT_IN_USE(cl) ((cl)->active || (cl)->spawned || (cl)->connected)

#define SV_IS_SINGLE_PLAYER() ((sv.active ? svs.maxclients : cl_maxclients) == 1)

/* server_t */
#define MAX_RESOURCES 1280
#define MAX_PRECACHE 512
#define SOUND_HASH_SIZE 1023
typedef struct {
    int number;
    string_t classname[64];
    entity_state_t baseline[64];    /* 104 */
} extra_baselines_t;
CHECKOFF(extra_baselines_t, baseline, 0x104);
enum { SS_DEAD, SS_LOADING, SS_ACTIVE };    /* server_state_t */
typedef struct server_s {
    qboolean active, paused, loadgame;
    double_a8 time, oldtime;           /* 0010 */
    int lastcheck;                  /* 0020 */
    double_a8 lastchecktime;
    char name[64], oldname[64], startspot[64], modelname[64];   /* 0030 */
    struct model_s *worldmodel;     /* 0130 */
    unsigned int worldmapCRC;
    byte clientdllmd5[16];
    resource_t resourcelist[MAX_RESOURCES];     /* 0148 */
    int num_resources;              /* 2A948 */
    consistency_t consistency_list[512];
    int num_consistency;            /* 3014C */
    const char *model_precache[MAX_PRECACHE];   /* 30150 */
    struct model_s *models[MAX_PRECACHE];       /* 30950 */
    byte model_precache_flags[MAX_PRECACHE];    /* 31150 */
    event_t event_precache[256];                /* 31350 */
    const char *sound_precache[MAX_PRECACHE];   /* 32350 */
    short sound_precache_hashedlookup[SOUND_HASH_SIZE];     /* 32B50 */
    qboolean sound_precache_hashedlookup_built; /* 33350 */
    const char *generic_precache[MAX_PRECACHE];
    char generic_precache_names[MAX_PRECACHE][64];
    int num_generic_names;          /* 3BB54 */
    const char *lightstyles[64];    /* 3BB58 */
    int num_edicts, max_edicts;     /* 3BC58 */
    edict_t *edicts;
    entity_state_t *baselines;
    extra_baselines_t *instance_baselines;      /* 3BC68 */
    int state;                      /* 3BC6C: SS_ */
    sizebuf_t datagram;             /* 3BC70 */
    byte datagram_buf[4000];
    sizebuf_t reliable_datagram;    /* 3CC24 */
    byte reliable_datagram_buf[4000];
    sizebuf_t multicast;            /* 3DBD8 */
    byte multicast_buf[1024];
    sizebuf_t spectator;            /* 3DFEC */
    byte spectator_buf[1024];
    sizebuf_t signon;               /* 3E400 */
    byte signon_buf[32768];
} server_t;
CHECKOFF(server_t, name, 0x30); CHECKOFF(server_t, num_resources, 0x2A948); CHECKOFF(server_t, model_precache, 0x30150);
CHECKOFF(server_t, sound_precache_hashedlookup_built, 0x33350); CHECKOFF(server_t, num_edicts, 0x3BC58); CHECKOFF(server_t, signon, 0x3E400);
_Static_assert(sizeof(server_t) == 0x46418, "server_t");
GLOBAL(server_t, sv);               /* 5EF7C0 */

/* server_static_t */
typedef struct { qboolean active, net_log; netadr_t net_address; void *file; } server_log_t;
typedef struct {
    int num_samples, at_capacity, at_empty;
    float capacity_percent, empty_percent;
    int minusers, maxusers;
    float cumulative_occupancy, occupancy;
    int num_sessions;
    float cumulative_sessiontime, average_session_len, cumulative_latency, average_latency;
} server_stats_t;
typedef struct server_static_s {
    qboolean dll_initialized;
    client_t *clients;              /* 04 */
    int maxclients, maxclientslimit;
    int spawncount;                 /* 10 */
    int serverflags;
    server_log_t log;               /* 18 */
    double_a8 next_cleartime, next_sampletime;     /* 38 */
    server_stats_t stats;           /* 48 */
} server_static_t;
CHECKOFF(server_static_t, log, 0x18); CHECKOFF(server_static_t, stats, 0x48);
_Static_assert(sizeof(server_static_t) == 0x80, "server_static_t");
GLOBAL(server_static_t, svs);       /* 636CE0 */
GLOBAL(client_t *, host_client);    /* 6CDFEC */

/* the shared entity states of the packet entities: blocks of 256 */
GLOBAL(int, SV_UPDATE_BACKUP);      /* 379970: frames kept per client (8; 16 with several clients) */
GLOBAL(int, SV_UPDATE_MASK);        /* 379974 */

/* the game DLL (DLL_FUNCTIONS, hlsdk eiface.h); names of the rest: hlsdk */
typedef struct {
    void (*pfnGameInit)(void);
    int (*pfnSpawn)(edict_t *ent);
    void (*pfnThink)(edict_t *ent);
    void (*pfnUse)(edict_t *used, edict_t *other);
    void (*pfnTouch)(edict_t *touched, edict_t *other);
    void (*pfnBlocked)(edict_t *blocked, edict_t *other);
    void (*pfnKeyValue)(edict_t *ent, void *kvd);
    void (*pfnSave)(edict_t *ent, void *saveData);
    int (*pfnRestore)(edict_t *ent, void *saveData, int globalEntity);
    void (*pfnSetAbsBox)(edict_t *ent);
    void (*pfnSaveWriteFields)(void *saveData, const char *name, void *base, void *fields, int count);
    void (*pfnSaveReadFields)(void *saveData, const char *name, void *base, void *fields, int count);
    void (*pfnSaveGlobalState)(void *saveData);
    void (*pfnRestoreGlobalState)(void *saveData);
    void (*pfnResetGlobalState)(void);
    qboolean (*pfnClientConnect)(edict_t *ent, const char *name, const char *address, char *rejectReason);  /* 3C */
    void (*pfnClientDisconnect)(edict_t *ent);
    void (*pfnClientKill)(edict_t *ent);
    void (*pfnClientPutInServer)(edict_t *ent);     /* 48 */
    void (*pfnClientCommand)(edict_t *ent);
    void (*pfnClientUserInfoChanged)(edict_t *ent, char *infobuffer);   /* 50 */
    void (*pfnServerActivate)(edict_t *edicts, int edictCount, int clientMax);
    void (*pfnServerDeactivate)(void);              /* 58 */
    void (*pfnPlayerPreThink)(edict_t *ent);
    void (*pfnPlayerPostThink)(edict_t *ent);
    void (*pfnStartFrame)(void);
    void (*pfnParmsNewLevel)(void);
    void (*pfnParmsChangeLevel)(void);              /* 6C */
    const char *(*pfnGetGameDescription)(void);     /* 70 */
    void (*pfnPlayerCustomization)(edict_t *ent, customization_t *custom);
    void (*pfnSpectatorConnect)(edict_t *ent);
    void (*pfnSpectatorDisconnect)(edict_t *ent);
    void (*pfnSpectatorThink)(edict_t *ent);
    void (*pfnSys_Error)(const char *text);
    void (*pfnPM_Move)(void *ppmove, qboolean server);
    void (*pfnPM_Init)(void *ppmove);
    char (*pfnPM_FindTextureType)(char *name);
    void (*pfnSetupVisibility)(const edict_t *viewEntity, edict_t *client, byte **pvs, byte **pas);     /* 94 */
    void (*pfnUpdateClientData)(const edict_t *ent, int sendweapons, clientdata_t *cd);
    int (*pfnAddToFullPack)(entity_state_t *state, int e, edict_t *ent, edict_t *host, int hostflags, int player, byte *set);   /* 9C */
    void (*pfnCreateBaseline)(int player, int eindex, entity_state_t *baseline, edict_t *entity, int playermodelindex, const float *mins, const float *maxs);
    void (*pfnRegisterEncoders)(void);
    int (*pfnGetWeaponData)(edict_t *player, weapon_data_t *info);  /* A8 */
    void (*pfnCmdStart)(const edict_t *player, const usercmd_t *cmd, unsigned int random_seed);
    void (*pfnCmdEnd)(const edict_t *player);
    int (*pfnConnectionlessPacket)(const netadr_t *net_from, const char *args, char *response, int *response_size);  /* B4 */
    int (*pfnGetHullBounds)(int hullnumber, float *mins, float *maxs);
    void (*pfnCreateInstancedBaselines)(void);      /* BC */
    int (*pfnInconsistentFile)(const edict_t *player, const char *filename, char *disconnect_message);
    int (*pfnAllowLagCompensation)(void);
} DLL_FUNCTIONS;
CHECKOFF(DLL_FUNCTIONS, pfnGetWeaponData, 0xA8); CHECKOFF(DLL_FUNCTIONS, pfnCreateInstancedBaselines, 0xBC);
GLOBAL(DLL_FUNCTIONS, gEntityInterface);    /* 5EF1A0 */

/* the messages to the client (names: the PC game's); sv_game_w6.h has some of them as macros */
enum {
    svc_disconnect = 2, svc_event = 3, svc_sound = 6, svc_time = 7, svc_stufftext = 9, svc_setangle = 10, svc_serverinfo = 11,
    svc_updateuserinfo = 13, svc_deltadescription = 14, svc_clientdata = 15, svc_pings = 17, svc_particle = 18, svc_event_reliable = 21,
    svc_spawnbaseline = 22, svc_setpause = 24, svc_signonnum = 25, svc_cdtrack = 32, svc_restore = 33, svc_addangle = 38, svc_newusermsg = 39,
    svc_packetentities = 40, svc_deltapacketentities = 41, svc_choke = 42, svc_resourcelist = 43, svc_newmovevars = 44, svc_resourcerequest = 45,
    svc_customization = 46, svc_voiceinit = 52, svc_sendextrainfo = 54
};
/* "to" of SV_Multicast; MSG_FL_ONE: not to the client that caused it */
#define MSG_FL_BROADCAST 1
#define MSG_FL_ONE 0x80
#define RES_WASMISSING 2
#define RES_CUSTOM 4
#define IN_SCORE (1 << 15)
/* svc_sound's bits; SND_STOP comes from the game */
#define SND_VOLUME 1
#define SND_ATTENUATION 2
#define SND_LARGE_INDEX 4
#define SND_PITCH 8
#define SND_STOP 32
#define CHAN_STATIC 6

/* sv_log_c2.c */
void Log_Printf(const char *fmt, ...);
void Log_PrintServerVars(void);
void Log_Close(void);
void Log_Open(void);
/* sv_main_c2.c */
delta_t *SV_LookupDelta(const char *name);
void SV_GatherStatistics(void);
void SV_ReallocateDynamicData(void);
void SV_AllocClientFrames(void);
void SV_ClearFrames(client_frame_t **frames);
void SV_ClearPacketEntities(client_frame_t *frame);
void SV_AllocPacketEntities(client_frame_t *frame, int numents, const entity_state_t *states);
void SV_CountPlayers(int *clients);
void SV_CountProxies(int *proxies);
void SV_FindModelNumbers(void);
int SV_HashString(const char *string, int iBounds);
int SV_LookupSoundIndex(const char *sample);
void SV_AddSampleToHashedLookupTable(const char *pszSample, int iSampleIndex);
int SV_BuildSoundMsg(edict_t *entity, int channel, const char *sample, int volume, float attenuation, int fFlags, int pitch, const float *origin, sizebuf_t *buffer);
void SV_BuildHashedSoundLookupTable(void);
int SV_PointLeafnum(const float *p);
void SV_DropClient(client_t *cl, qboolean crash, const char *fmt, ...);     /* 05C600 */
void SV_BroadcastPrintf(const char *fmt, ...);                              /* 05C460 */
char *SV_GetClientIDString(client_t *cl);                                   /* 0A2B90 (ebx = cl) */
void SV_BroadcastCommand(const char *fmt, ...);
byte *CM_LeafPVS(int leafnum);                                              /* 03D000 */
byte *CM_LeafPAS(int leafnum);                                              /* 03D020 */
GLOBAL(double, realtime);           /* 6CE040 */
GLOBAL(int, cl_maxclients);         /* 778A5C */

/* sv_send_c2.c */
void SV_WriteMovevarsToClient(sizebuf_t *message);
void SV_WriteDeltaDescriptionsToClient(sizebuf_t *msg);
void SV_SetMoveVars(void);
void SV_QueryMovevarsChanged(void);
void SV_SendServerinfo(sizebuf_t *msg, client_t *client);
void SV_SendResources(sizebuf_t *msg);
void SV_WriteClientdataToMessage(client_t *client, sizebuf_t *msg);
void SV_WriteSpawn(sizebuf_t *msg);
void SV_SendUserReg(sizebuf_t *sb);
int SV_CalcPing(client_t *cl);
void SV_FullClientUpdate(client_t *cl, sizebuf_t *sb);
void SV_EmitEvents(client_t *cl, packet_entities_t *pack, sizebuf_t *msg);
void SV_WriteDeltaHeader(int num, qboolean remove, qboolean custom, int *numbase, qboolean newbl, int newblindex, qboolean full, int offset);
void SV_InvokeCallback(void);
int SV_FindBestBaseline(int index, entity_state_t **baseline, shared_entity_t **to, int num, qboolean custom);
int SV_CreatePacketEntities(int type, client_t *client, packet_entities_t *to, sizebuf_t *msg);
int SV_ShouldUpdatePing(client_t *cl);
void SV_GetNetInfo(client_t *client, int *ping, int *packet_loss);
void SV_EmitPings(sizebuf_t *msg);
void SV_WriteEntitiesToClient(client_t *client, sizebuf_t *msg);
qboolean SV_SendClientDatagram(client_t *client);
void SV_UpdateToReliableMessages(void);
void SV_ExtractFromUserinfo(client_t *cl);
GLOBAL(int, sv_lastnum);            /* 551F00: the last entity that has a baseline */
GLOBAL(unsigned int, g_frameEntityCount);  /* 551F30: entity states made in this server frame */
GLOBAL(UserMsg *, sv_gpNewUserMsgs);    /* 551F28: registered since the last message */
void SV_SendConsistencyList(void);  /* 0A8900 */

/* sv_init_c2.c */
int SV_ModelIndex(const char *name);
void SV_AddResource(int type, const char *name, int size, byte flags, int index);
void SV_CreateGenericResources(void);
void SV_CreateResourceList(void);
void SV_PropagateCustomizations(void);
void SV_CreateBaseline(void);
void SV_ReconnectClients(void);
void SV_ActivateServer(int runPhysics);
void SV_ServerDeactivate(void);
qboolean SV_SpawnServer(char *server, char *startspot);
int SV_TransferConsistencyInfo(void);       /* 0A8710 */
void SV_InstallSecurityModules(void);         /* 0A73E0 */
void SV_Physics(void);                      /* 0A6470 */
void SV_InitBoxHull(void);                  /* 0B72C0 */
void *SV_CreateAreaNode(int depth, const float *mins, const float *maxs);   /* 0B7590 */
void CM_CalcPAS(struct model_s *pModel);    /* 03D040 */
void PF_precache_generic_I(const char *s);  /* 078FC0 */
void Sequence_PurgeEntries(qboolean purgeGlobals);                          /* 01BAC0 */
void Sequence_ParseFile(const char *fileName, qboolean isGlobal);           /* 01B8A0 */
void XPR_LoadMapTextures(const char *mapname);                              /* 0C3E90 */
void HPAK_FlushHostQueue(void);             /* 0596E0 */
void HPAK_CheckSize(const char *pakname);   /* 05BAB0 */
void Host_ClearMemory(void);                /* 05CC60 */
/* sv_connect_c2.c */
void SV_CheckUpdateRate(double_a8 *rate);
void SV_CheckRate(client_t *cl);
GLOBAL(cvar_t, developer);                  /* 377DC0 */
GLOBAL(cvar_t, deathmatch);                 /* 377DFC */
GLOBAL(cvar_t, coop);                       /* 377E10 */
GLOBAL(int, allow_cheats);                  /* 638198 */
typedef void (*memhook_t)(void **p);
GLOBAL(memhook_t, g_pfnFreeFileHook);       /* 378604: an empty function */
GLOBAL(double, host_frametime);             /* 6CE0E0 */

/* NUM_FOR_EDICT / EDICT_NUM as the compiler inlines them */
static inline int NUM_FOR_EDICT_inl(const edict_t *e)
{
    int b = (unsigned int)((const byte *)e - (const byte *)sv.edicts) / sizeof(edict_t);
    if (b >= sv.num_edicts) Sys_Error("NUM_FOR_EDICT: bad pointer");
    return b;
}
#endif
