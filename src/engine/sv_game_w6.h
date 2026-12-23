/* sv_game_w6.h - engine side of the game DLL interface (pr_cmds.c / pr_edict.c / sv_main.c of the Xbox engine,
 * 0x076690-0x0A0000), agent w6.  Layouts follow GoldSrc where the code agrees with it; fields the code reaches but
 * that are not named yet are padding (_xNNN = offset).  edict_t/entvars_t/model_t/globalvars_t are the same as in
 * w1's sv_world_w1.h: candidates for a shared engine header. */
#ifndef SV_GAME_W6_H
#define SV_GAME_W6_H
#ifdef XREAL_X87
#pragma GCC optimize("excess-precision=standard")
#endif
#include "w6_test_redirect.h"
#include "bspfile.h"
#include "engine_w4.h"

#define PADTO(cur, to) char _x##cur[(to) - (cur)]
#define CHECKOFF(T, f, o) _Static_assert(__builtin_offsetof(T, f) == (o), #T "." #f)

typedef int string_t;
typedef int qboolean;
typedef unsigned char byte;
typedef struct edict_s edict_t;
typedef struct link_s { struct link_s *prev, *next; } link_t;

typedef struct entvars_s {
    string_t classname, globalname;
    vec3_t origin, oldorigin, velocity, basevelocity, clbasevelocity, movedir;
    vec3_t angles, avelocity, punchangle, v_angle;
    vec3_t endpos, startpos;
    float impacttime, starttime;
    int fixangle;
    float idealpitch, pitch_speed, ideal_yaw, yaw_speed;
    int modelindex;                 /* +0B4 */
    string_t model;                 /* +0B8 */
    int viewmodel, weaponmodel;
    vec3_t absmin, absmax;          /* +0C4, +0D0 */
    vec3_t mins, maxs, size;        /* +0DC, +0E8, +0F4 */
    float ltime, nextthink;
    int movetype, solid;            /* +108, +10C */
    int skin, body, effects;
    float gravity, friction;
    int light_level;
    int sequence, gaitsequence;
    float frame, animtime, framerate;
    unsigned char controller[4], blending[2];
    float scale;
    int rendermode;
    float renderamt;
    vec3_t rendercolor;
    int renderfx;
    float health, frags;
    int weapons;
    float takedamage;
    int deadflag;
    vec3_t view_ofs;
    int button, impulse;
    edict_t *chain, *dmg_inflictor, *enemy, *aiment, *owner, *groundentity;
    int spawnflags, flags;
    int colormap, team;
    float max_health, teleport_time, armortype, armorvalue;
    int waterlevel, watertype;
    string_t target, targetname, netname, message;
    float dmg_take, dmg_save, dmg, dmgtime;
    string_t noise, noise1, noise2, noise3;
    float speed, air_finished, pain_finished, radsuit_finished;
    edict_t *pContainingEntity;
    int playerclass;
    float maxspeed, fov;
    int weaponanim, pushmsec;
    int bInDuck, flTimeStepSound, flSwimTime, flDuckTime, iStepLeft;
    float flFallVelocity;
    int gamestate, oldbuttons, groupinfo;
    int iuser1, iuser2, iuser3, iuser4;
    float fuser1, fuser2, fuser3, fuser4;
    vec3_t vuser1, vuser2, vuser3;  /* the Xbox entvars_t is 12 bytes shorter than the SDK's */
    edict_t *euser1, *euser2, *euser3, *euser4;
} entvars_t;

#define MAX_ENT_LEAFS 48
struct edict_s {
    qboolean free;
    int serialnumber;
    link_t area;
    int headnode;
    int num_leafs;
    short leafnums[MAX_ENT_LEAFS];
    float freetime;
    void *pvPrivateData;
    entvars_t v;                    /* +080 */
};
_Static_assert(__builtin_offsetof(edict_t, v) == 0x80 && sizeof(edict_t) == 0x318, "edict");
CHECKOFF(entvars_t, modelindex, 0xB4); CHECKOFF(entvars_t, solid, 0x10C); CHECKOFF(entvars_t, groupinfo, 0x240);

typedef enum { mod_brush, mod_sprite, mod_alias, mod_studio } modtype_t;
typedef struct model_s {
    char name[64];
    qboolean needload;
    modtype_t type;                 /* +44 */
    int numframes, synctype, flags;
    vec3_t mins, maxs;              /* +54, +60 */
    PADTO(0x6C, 0x88);
    int numleafs;                   /* +88 */
    struct mleaf_s *leafs;          /* +8C */
    PADTO(0x90, 0xA4);
    struct mnode_s *nodes;          /* +A4 */
    PADTO(0xA8, 0xB4);
    struct msurface_s *surfaces;    /* +B4 */
    PADTO(0xB8, 0x180);
    char *entities;                 /* +180 */
    void *cache_data;               /* +184 cache.data (msprite_t for sprites) */
} model_t;
CHECKOFF(model_t, cache_data, 0x184);

typedef struct texture_s { char name[16]; } texture_t;
typedef struct mtexinfo_s { float vecs[2][4]; float mipadjust; texture_t *texture; int flags; } mtexinfo_t;
typedef struct msurface_s {
    PADTO(0x00, 0x14);
    short texturemins[2];           /* +14 */
    short extents[2];               /* +18 */
    PADTO(0x1C, 0x2C);
    mtexinfo_t *texinfo;            /* +2C */
    PADTO(0x30, 0x5C);
} msurface_t;
_Static_assert(sizeof(msurface_t) == 0x5C, "msurface_t");
typedef struct mleaf_s { int contents, visframe; float minmaxs[6]; struct mnode_s *parent; PADTO(0x24, 0x3C); } mleaf_t;
typedef struct mnode_s {
    int contents, visframe;
    float minmaxs[6];
    struct mnode_s *parent;
    mplane_t *plane;                /* +24 */
    struct mnode_s *children[2];    /* +28 */
    unsigned short firstsurface, numsurfaces;
} mnode_t;
_Static_assert(sizeof(mnode_t) == 0x34, "mnode_t");

typedef struct globalvars_s {
    float time, frametime, force_retouch;
    string_t mapname, startspot;
    float deathmatch, coop, teamplay, serverflags, found_secrets;
    vec3_t v_forward, v_up, v_right;
    float trace_allsolid, trace_startsolid, trace_fraction;     /* +4C */
    vec3_t trace_endpos, trace_plane_normal;
    float trace_plane_dist;
    edict_t *trace_ent;                                         /* +74 */
    float trace_inopen, trace_inwater;
    int trace_hitgroup, trace_flags;
    int msg_entity, cdAudioTrack, maxClients, maxEntities;
    const char *pStringBase;
    void *pSaveData;
    vec3_t vecLandmarkOffset;
} globalvars_t;
CHECKOFF(globalvars_t, trace_ent, 0x74);

/* the game DLL's TraceResult */
typedef struct {
    int fAllSolid, fStartSolid, fInOpen, fInWater;
    float flFraction;
    vec3_t vecEndPos;
    float flPlaneDist;
    vec3_t vecPlaneNormal;
    edict_t *pHit;
    int iHitgroup;
} TraceResult;

typedef struct sizebuf_s { const char *buffername; unsigned short flags; byte *data; int maxsize; int cursize; } sizebuf_t;
#define FSB_ALLOWOVERFLOW 1
#define FSB_OVERFLOWED 2

typedef struct resource_s {
    char szFileName[64];
    int type, nIndex, nDownloadSize;
    unsigned char ucFlags, rgucMD5_hash[16], playernum, rguc_reserved[32];
    struct resource_s *pNext, *pPrev;
} resource_t;
_Static_assert(sizeof(resource_t) == 0x88, "resource_t");

typedef struct usercmd_s {
    short lerp_msec;
    byte msec;
    vec3_t viewangles;              /* +04 */
    float forwardmove, sidemove, upmove;
    byte lightlevel;                /* +1C */
    unsigned short buttons;         /* +1E */
    byte impulse, weaponselect;     /* +20 */
    int impact_index;
    vec3_t impact_position;
} usercmd_t;
_Static_assert(sizeof(usercmd_t) == 0x34, "usercmd_t");

/* client_t (0x5010 bytes) */
typedef struct client_s {
    qboolean active;                /* +000 */
    qboolean spawned;               /* +004 */
    qboolean fully_connected;       /* +008 */
    qboolean connected;             /* +00C */
    qboolean uploading;             /* +010 */
    qboolean hasusrmsgs;            /* +014 */
    PADTO(0x018, 0x07C);
    sizebuf_t netchan_message;      /* +07C netchan.message */
    PADTO(0x090, 0x2548);
    qboolean fakeclient;            /* +2548 */
    PADTO(0x254C, 0x2550);
    usercmd_t lastcmd;              /* +2550 */
    PADTO(0x2584, 0x25A0);
    float latency;                  /* +25A0 */
    float packet_loss;              /* +25A4 */
    PADTO(0x25A8, 0x25B8);
    double svtimebase;              /* +25B8 */
    sizebuf_t datagram;             /* +25C0 */
    PADTO(0x25D4, 0x3598);
    void *frames;                   /* +3598 */
    PADTO(0x359C, 0x4B9C);
    edict_t *edict;                 /* +4B9C */
    edict_t *pViewEntity;           /* +4BA0 */
    int userid;                     /* +4BA4 */
    int network_userid_idtype;      /* +4BA8 network_userid.idtype */
    int _x4BAC;
    unsigned int network_userid_id; /* +4BB0 the WON id */
    PADTO(0x4BB4, 0x4BC8);
    char userinfo[256];             /* +4BC8 */
    qboolean sendinfo;              /* +4CC8 */
    float sendinfo_time;            /* +4CCC */
    PADTO(0x4CD0, 0x4D10);
    char name[32];                  /* +4D10 */
    PADTO(0x4D30, 0x4D3C);
    resource_t resourcesonhand;     /* +4D3C */
    resource_t resourcesneeded;     /* +4DC4 */
    PADTO(0x4E4C, 0x4EFC);
    int lw;                         /* +4EFC */
    PADTO(0x4F00, 0x4F04);
    char physinfo[256];             /* +4F04 */
    PADTO(0x5004, 0x5010);
} client_t;
CHECKOFF(client_t, fakeclient, 0x2548); CHECKOFF(client_t, resourcesneeded, 0x4DC4); CHECKOFF(client_t, svtimebase, 0x25B8);
_Static_assert(sizeof(client_t) == 0x5010, "client_t");

typedef struct event_s { unsigned short index; const char *filename; int filesize; const char *pszScript; } event_t;
#define ss_loading 1
#define RES_FATALIFMISSING 1

typedef struct UserMsg_s { int iMsg, iSize; char szName[16]; struct UserMsg_s *next; } UserMsg;
#define MSG_BROADCAST 0
#define MSG_ONE 1
#define MSG_ALL 2
#define MSG_INIT 3
#define MSG_PVS 4
#define MSG_PAS 5
#define MSG_PVS_R 6
#define MSG_PAS_R 7
#define MSG_ONE_UNRELIABLE 8
#define MSG_SPEC 9
#define MSG_FL_PVS 2
#define MSG_FL_PAS 4
#define svc_startofusermessages 55
#define MAX_USER_MSG_DATA 192

typedef struct consistency_s { const char *filename; int issound, orig_index, value, check_type; vec3_t mins, maxs; } consistency_t;
_Static_assert(sizeof(consistency_t) == 0x2C, "consistency_t");

typedef struct cvar_s { const char *name; const char *string; int flags; float value; struct cvar_s *next; } cvar_t;
#define FCVAR_EXTDLL 8

/* server state (sv, svs) */
GLOBAL(globalvars_t, gGlobalVariables);     /* 63B000 */
GLOBAL(edict_t *, sv_edicts);               /* 62B420 sv.edicts */
GLOBAL(int, sv_num_edicts);                 /* 62B418 sv.num_edicts */
GLOBAL(int, sv_max_edicts);                 /* 62B41C sv.max_edicts */
GLOBAL(model_t *, sv_models[512]);          /* 620110 sv.models */
GLOBAL(const char *, sv_model_precache[512]); /* 61F910 sv.model_precache */
GLOBAL(const char *, sv_sound_precache[512]); /* 621B10 sv.sound_precache */
GLOBAL(sizebuf_t, sv_datagram);             /* 62B430 sv.datagram */
GLOBAL(sizebuf_t, sv_signon);               /* 62DBC0 sv.signon */
GLOBAL(client_t *, svs_clients);            /* 636CE4 svs.clients */
GLOBAL(int, svs_maxclients);                /* 636CE8 svs.maxclients */
GLOBAL(char *, pr_strings);                 /* 3791EC */
GLOBAL(vec3_t, vec3_origin);                /* 551DFC */
GLOBAL(model_t *, sv_worldmodel);           /* 5EF8F0 sv.worldmodel */
GLOBAL(double, sv_time);                    /* 5EF7D0 sv.time */
GLOBAL(int, sv_lastcheck);                  /* 5EF7E0 sv.lastcheck */
GLOBAL(double, sv_lastchecktime);           /* 5EF7E8 sv.lastchecktime */
GLOBAL(byte, checkpvs[1024]);               /* 6A8FE0 */
GLOBAL(int, c_invis);                       /* 6A93E0 */
GLOBAL(int, c_notvis);                      /* 6A8FC4 */
GLOBAL(int, r_visframecount);               /* 6E7AEC */
GLOBAL(model_t *, cl_worldmodel);           /* 778A68 cl.worldmodel */
GLOBAL(mleaf_t *, r_oldviewleaf);           /* 6E7FF0 */
GLOBAL(client_t *, host_client);            /* 6CDFEC */
GLOBAL(int, sv_state);                      /* 62B42C sv.state (1 = ss_loading) */
GLOBAL(int, sv_sound_precache_hashedlookup_built);  /* 622B10 */
GLOBAL(const char *, sv_generic_precache[512]); /* 622B14 */
GLOBAL(byte, sv_model_precache_flags[512]); /* 620910 */
GLOBAL(event_t, sv_event_precache[256]);    /* 620B10 */
GLOBAL(char, localinfo[]);                  /* 6399E0 */
GLOBAL(char, serverinfo[]);                 /* 748420 */
GLOBAL(int, cls_state);                     /* 7812E0 cls.state */
GLOBAL(byte *, cl_entities);                /* 551890 cl_entity_t[], 0x74C each (cvFloorColor at +720) */
GLOBAL(const char, g_szEmpty[]);            /* 329F2B "" */
GLOBAL(int, g_iextdllMac);
GLOBAL(const char *, g_pszCvarNull);        /* 372174: "" for an unknown cvar's string */
typedef void (*pfnOnFreeEntPrivateData_t)(edict_t *);
GLOBAL(pfnOnFreeEntPrivateData_t, gNewDLLFunctions);   /* 5EF4C0 gNewDLLFunctions (first member: pfnOnFreeEntPrivateData) */
GLOBAL(consistency_t, sv_consistency_list[512]);   /* 61A10C */
GLOBAL(qboolean, sv_active);                /* 5EF7C0 sv.active */
GLOBAL(int, isDedicated);                   /* 5EF670 */
GLOBAL(char, szAuthID[5][64]);              /* 49EF38 GetPlayerAuthId's rotating buffers */
GLOBAL(int, szAuthID_count);                /* 3789C4 */
GLOBAL(int, sv_groupmask);                   /* 551EC8 */
GLOBAL(int, sv_groupop);                     /* 551ECC */
GLOBAL(byte *, sv_instance_baselines);      /* 62B428: int number; string_t classname[64]; entity_state_t (251 bytes) baseline[] at +104 */
GLOBAL(int, idum);                          /* 551EC0 ran1 state */
GLOBAL(int, ran1_iy);                       /* 551EC4 */
GLOBAL(int, ran1_iv[32]);                   /* 49EEB8 */
typedef void (*pfnRandomFloatHook_t)(float *, float *);
typedef void (*pfnRandomLongHook_t)(int *, int *);
GLOBAL(pfnRandomFloatHook_t, g_pfnRandomFloatHook);  /* 3785CC (an empty function) */
GLOBAL(pfnRandomLongHook_t, g_pfnRandomLongHook);       /* 3785D0 */
GLOBAL(int, svs_spawncount);                /* 636CF0 svs.spawncount */
GLOBAL(sizebuf_t, sv_reliable_datagram);    /* 62C3E4 sv.reliable_datagram */
GLOBAL(sizebuf_t, sv_multicast);            /* 62D398 sv.multicast */
GLOBAL(sizebuf_t, sv_spectator);            /* 62D7AC sv.spectator */
GLOBAL(UserMsg *, sv_gpUserMsgs);           /* 551F2C */
GLOBAL(sizebuf_t, gMsgBuffer);              /* 3789B0 the message the game DLL is writing */
GLOBAL(qboolean, gMsgStarted);              /* 551EBC */
GLOBAL(int, gMsgType);                      /* 551EB8 */
GLOBAL(edict_t *, gMsgEntity);              /* 551EB0 */
GLOBAL(int, gMsgDest);                      /* 551EB4 */
GLOBAL(vec3_t, gMsgOrigin);                 /* 49EEA8 */
GLOBAL(int, g_userid);                      /* 3791E8 */
GLOBAL(edict_t *, sv_player);               /* 5EF7A4 */
GLOBAL(double, host_frametime);             /* 6CE0E0 */
GLOBAL(void *, pmove);                      /* 552C34 */
GLOBAL(byte, g_svmove[]);                   /* 6524E0 the server's playermove_t */
GLOBAL(const char *, sv_lightstyles[64]);   /* 62B318 sv.lightstyles */
GLOBAL(int, sv_decalnamecount);             /* 551F24 */
GLOBAL(char, sv_decalnames[][17]);          /* 635BE0 */                  /* 551FD0 number of game DLLs */
GLOBAL(vec3_t, gHullMins[4]);               /* 378950 */
GLOBAL(vec3_t, gHullMaxs[4]);               /* 378980 */

/* svc_ messages */
#define svc_setview 5
#define svc_print 8
#define svc_soundfade 48
#define svc_spawnstatic 20
#define svc_temp_entity 23
#define TE_BSPDECAL 13
#define svc_lightstyle 12
#define svc_crosshairangle 47
#define svc_centerprint 26
#define svc_spawnstaticsound 29
#define SND_SENTENCE (1 << 4)
#define SND_SPAWNING (1 << 8)
#define CVOXFILESENTENCEMAX 1536
#define FL_FLY (1 << 0)
#define FL_SWIM (1 << 1)
#define FL_ONGROUND (1 << 9)
#define FL_NOTARGET (1 << 7)
#define FL_CLIENT (1 << 3)
#define FL_FAKECLIENT (1 << 13)
#define FL_MONSTERCLIP (1 << 23)
#define MOVETYPE_PUSH 7
#define MOVETYPE_FOLLOW 12
#define SOLID_BSP 4

/* original functions this code calls (test build: src/test/*.ld or tests/w6_thunks.py) */
void Con_Printf(const char *fmt, ...);                      /* 040790 */
void Host_Error(const char *fmt, ...);                      /* 05BD30 */
void Sys_Error(const char *fmt, ...);                       /* 0AC090 */
void *SZ_GetSpace(sizebuf_t *buf, int length);              /* 03ECE0 */
void MSG_WriteString(sizebuf_t *sb, const char *s);         /* 03E030 (ecx = sb, esi = s) */
int Q_strncasecmp(const char *s1, const char *s2, int n);   /* 03DC30 (ecx, edx, eax = n) */
int Q_atoi(const char *str);                                /* 03DC80 (edx = str) */
void AngleVectors(const float *angles, float *forward, float *right, float *up);   /* 067330 */
void VectorAngles(const float *forward, float *angles);     /* 067910 (ecx, edx) */
void SV_LinkEdict(edict_t *ent, int touch_triggers);        /* 0B79C0 (esi = ent) */
trace_t SV_Move(const float *start, float *mins, float *maxs, const float *end, int type, edict_t *passedict,
                int monsterClipBrush);                      /* 0B8EF0 */
void SV_SingleClipMoveToEntity(edict_t *ent, const float *start, const float *mins, const float *maxs,
                               const float *end, trace_t *trace);   /* 0B8240 */
void SV_StartSound(int recipients, edict_t *entity, int channel, const char *sample, int volume, float attenuation,
                   int fFlags, int pitch);                  /* 095CF0 */
void SV_StartParticle(const float *org, const float *dir, int color, int count);   /* 095BE0 (eax = org, edi = dir) */
int SV_ModelIndex(const char *name);                        /* 09EB30 (edi = name) */
int R_StudioBodyVariations(model_t *mod);                   /* 08B9E0 (eax = mod) */
trace_t SV_Trace_Toss(edict_t *ent, edict_t *ignore);      /* 0A6700 (ecx = ent, ebx = ignore) */
mleaf_t *Mod_PointInLeaf(const float *p, model_t *model);  /* 048DB0 (esi = p, edi = model) */
byte *Mod_LeafPVS(mleaf_t *leaf, model_t *model);          /* 03CF30 (eax = leaf, edx = model) */
void Q_memcpy(void *dest, const void *src, int count);     /* 03DAA0 (eax, ecx, edx) */
void Q_memset(void *dest, int fill, int count);            /* 03DA50 (edx, eax, ecx) */
void Cbuf_AddText(const char *text);                        /* 03B970 (edi = text) */
void Cbuf_Execute(void);                                    /* 03BB50 */
int Q_strcmp(const char *s1, const char *s2);               /* 03DBD0 (ecx, edx) */
void Host_ClientCommands(const char *fmt, ...);             /* 05C540 */
void R_MarkLeaves(void);                                    /* 052380 */
void *GetDispatch(const char *pname);                       /* 0C2690 */
char *ED_NewString(const char *string);                      /* 07B5C0 (ebx = string) */
edict_t *ED_Alloc(void);                                    /* 07B3B0 */
void ED_Free(edict_t *ed);                                  /* 07B4D0 (esi = ed) */
int tolower(int c);
int vsnprintf(char *buf, size_t n, const char *fmt, __builtin_va_list ap);
void Log_Printf(const char *fmt, ...);                      /* 094090 */
model_t *Mod_FindName(const char *name, int trackCRC);      /* 048E40 (eax = name) */
model_t *Mod_LoadModel(model_t *mod, int crash, int trackCRC);   /* 048F30 (eax = mod) */
const char *Info_ValueForKey(const char *s, const char *key);   /* 065290 */
void Info_RemoveKey(char *s, const char *key);              /* 065390 */
void Info_SetValueForStarKey(char *s, const char *key, const char *value, int maxsize);  /* 065760 */
void Info_SetValueForKey(char *s, const char *key, const char *value, int maxsize);      /* 0659B0 (eax = key) */
int snprintf(char *buf, size_t n, const char *fmt, ...);
int SV_movetest(edict_t *ent, const float *move, int relink);   /* 0A2FF0 (ebx = ent) */
int SV_movestep(edict_t *ent, const float *move, int relink);   /* 0A3240 (ebx = ent) */
int SV_CheckBottom(edict_t *ent);                           /* 0A2CD0 */
int SV_PointContents(const float *p);                       /* 0B7DC0 (eax = p) */
void SV_ClearFrames(void *frames);                          /* 0956E0 */
void SV_ExtractFromUserinfo(client_t *cl);                  /* 09E6C0 */
void SV_RunCmd(usercmd_t *ucmd, int random_seed);          /* 0A9550 */
void SV_Multicast(edict_t *ent, const float *origin, int to, int reliable);   /* 096330 (ecx = origin) */
void ResolveRandomMapName(char *map);                       /* 0E7040: replaces a "random..." map name (Xbox) */
void SV_SkipUpdates(void);                                  /* 09E390 */
char *va(const char *fmt, ...);                             /* 03F300 */
const char *SV_GetClientIDString(client_t *cl);            /* 0A2B90 (ebx = cl) */
void SV_BuildSoundMsg(edict_t *entity, int channel, const char *sample, int volume, float attenuation, int fFlags,
                      int pitch, const float *origin, sizebuf_t *buffer);   /* 095E10 (ecx = sample, eax = fFlags) */
void Cvar_DirectSet(cvar_t *var, const char *value);         /* 041F90 */
void *Hunk_Alloc(int size);                                 /* 0C8EE0 (eax = size) */
void *Mod_Extradata(model_t *mod);                          /* 048D60 */
cvar_t *Cvar_FindVar(const char *name);                     /* 041F20 */
void Cvar_SetValue(const char *name, float value);          /* 0421F0 */
void Cvar_RegisterVariable(cvar_t *var);                    /* 0422A0 */
double Q_atof(const char *str);                             /* 03DD30 (ecx = str), returns in st0 */
hull_t *SV_HullForBsp(edict_t *ent, const float *mins, const float *maxs, float *offset);   /* 0B7380 (ebx = ent, esi = offset) */

#define Q_strcasecmp(a, b) Q_strncasecmp(a, b, 99999)

edict_t *EDICT_NUM(int n);                                  /* 07BA30 (esi = n); inlined in most callers */
int NUM_FOR_EDICT(const edict_t *e);                        /* 07BA60 (ecx = e); inlined in most callers */

/* the MSG_Write functions, inlined in the original */
static inline void MSG_WriteByte(sizebuf_t *sb, int c) { byte *buf = SZ_GetSpace(sb, 1); buf[0] = c; }
static inline void MSG_WriteShort(sizebuf_t *sb, int c) { byte *buf = SZ_GetSpace(sb, 2); buf[0] = c & 0xFF; buf[1] = c >> 8; }
/* Q_strncpy, inlined by the original */
static inline void Q_strncpy_inl(char *dest, const char *src, int count)
{
    if (*src) {
        while (count--) {
            *dest++ = *src++;
            if (!*src) break;
        }
        if (count <= 0) return;
    }
    *dest = 0;
}

#define MSG_WriteChar MSG_WriteByte
static inline void SZ_Write(sizebuf_t *buf, const void *data, int length) { Q_memcpy(SZ_GetSpace(buf, length), data, length); }
static inline void MSG_WriteAngle(sizebuf_t *sb, float f) { MSG_WriteByte(sb, Q_ftol(f * (256.0f / 360.0f))); }
static inline void MSG_WriteCoord(sizebuf_t *sb, float f) { MSG_WriteShort(sb, Q_ftol(f * 8.0f)); }

#ifdef XREAL_X87
static inline xreal Q_atan2(xreal y, xreal x) { xreal r; __asm__("fpatan" : "=t"(r) : "0"(x), "u"(y) : "st(1)"); return r; }
static inline xreal Q_fsin(xreal x) { xreal r; __asm__("fsin" : "=t"(r) : "0"(x)); return r; }
static inline xreal Q_fcos(xreal x) { xreal r; __asm__("fcos" : "=t"(r) : "0"(x)); return r; }
#else
double atan2(double, double);
double sin(double), cos(double);
#define Q_atan2(y, x) atan2(y, x)
#define Q_fsin(x) sin(x)
#define Q_fcos(x) cos(x)
#endif
#endif
