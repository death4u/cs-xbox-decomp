/* w26.h - host_cmd.c (agent w26): Host_InitCommands and the console commands it registers, the hash pak / save game /
 * info-string code of 0x058000-0x066000, the rest of cmd.c / cvar.c / common.c (MSG_* coord / usercmd helpers,
 * COM_ path helpers) and draw.c's wad cache.  Builds on w20's header (w8 / w14 / w20 types). */
#ifndef W26_H
#define W26_H
#include "w20.h"
#include "w26_test_redirect.h"   /* after w8/w14/w20: undoes their redirects of the functions w26 defines */

/* callees, declared again after the test redirect (which may have renamed them) */
void Cmd_AddCommand(const char *name, void (*fn)(void));   /* 03C760 */
void Cvar_RegisterVariable(w8_cvar_t *var);                /* 0422A0 */
void Con_Printf(const char *fmt, ...);                     /* 040790 */
int MSG_ReadOneBit(void);                                  /* 03E4D0 */
unsigned int MSG_ReadBits(int numbits);                    /* 03E560 (eax = numbits) */
void MSG_WriteOneBit(int nValue);                          /* 03E160 */
void MSG_WriteBits(unsigned int data, int numbits);        /* 03E220 (eax = data, ecx = numbits) */
void MSG_EndBitWriting(w8_sizebuf_t *msg);                 /* 03E1D0 */
void Con_DPrintf(const char *fmt, ...);                    /* 1141E0 */
void Sys_Error(const char *fmt, ...);                      /* 0AC090 */

/* ---- server-side types (w6's sv_game_w6.h / w18's sv_w18.h conflict with the w8/w14/w20 headers: these are the same
 * layouts under w26_ names; they belong in one shared engine header) */
#define W26_PADTO(cur, to) char _x##cur[(to) - (cur)]
typedef struct w26_edict_s w26_edict_t;
typedef struct w26_entvars_s {
    int classname, globalname;
    vec3_t origin, oldorigin, velocity, basevelocity, clbasevelocity, movedir;   /* +08 origin, +14 oldorigin */
    vec3_t angles, avelocity, punchangle, v_angle;                              /* +50 angles, +74 v_angle */
    vec3_t endpos, startpos;
    float impacttime, starttime;
    int fixangle;                   /* +A0 */
    float idealpitch, pitch_speed, ideal_yaw, yaw_speed;
    int modelindex;                 /* +B4 */
    int model;                      /* +B8 */
    int viewmodel, weaponmodel;
    vec3_t absmin, absmax;          /* +C4, +D0 */
    vec3_t mins, maxs, size;        /* +DC, +E8, +F4 */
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
    float health, frags;            /* +160, +164 */
    int weapons;
    float takedamage;
    int deadflag;
    vec3_t view_ofs;
    int button, impulse;
    w26_edict_t *chain, *dmg_inflictor, *enemy, *aiment, *owner, *groundentity;
    int spawnflags, flags;          /* +1A0, +1A4 */
    int colormap, team;
    float max_health, teleport_time, armortype, armorvalue;
    int waterlevel, watertype;
    int target, targetname, netname, message;
    float dmg_take, dmg_save, dmg, dmgtime;
    int noise, noise1, noise2, noise3;
    float speed, air_finished, pain_finished, radsuit_finished;
    w26_edict_t *pContainingEntity;
    int playerclass;
    float maxspeed, fov;
    int weaponanim, pushmsec;
    int bInDuck, flTimeStepSound, flSwimTime, flDuckTime, iStepLeft;
    float flFallVelocity;
    int gamestate, oldbuttons, groupinfo;
    int iuser1, iuser2, iuser3, iuser4;
    float fuser1, fuser2, fuser3, fuser4;
    vec3_t vuser1, vuser2, vuser3;  /* the Xbox entvars_t is 12 bytes shorter than the SDK's */
    w26_edict_t *euser1, *euser2, *euser3, *euser4;
} w26_entvars_t;
struct w26_edict_s {
    qboolean free;
    int serialnumber;
    void *area_prev, *area_next;
    int headnode;
    int num_leafs;
    short leafnums[48];
    float freetime;
    void *pvPrivateData;
    w26_entvars_t v;                /* +080 */
};
_Static_assert(__builtin_offsetof(w26_edict_t, v) == 0x80 && sizeof(w26_edict_t) == 0x318, "w26 edict");
_Static_assert(__builtin_offsetof(w26_entvars_t, flags) == 0x1A4 && __builtin_offsetof(w26_entvars_t, movetype) == 0x108
               && __builtin_offsetof(w26_entvars_t, groupinfo) == 0x240, "w26 entvars");
#define FL_GODMODE 0x40
#define FL_NOTARGET 0x80
#define MOVETYPE_WALK 3
#define MOVETYPE_FLY 5
#define MOVETYPE_NOCLIP 8
typedef struct w26_client_s {      /* client_t (0x5010 bytes; w18_client_t) */
    qboolean active;                /* +000 */
    qboolean spawned;               /* +004 */
    qboolean fully_connected;       /* +008 */
    qboolean connected;             /* +00C */
    qboolean uploading;             /* +010 */
    qboolean hasusrmsgs;            /* +014 */
    W26_PADTO(0x018, 0x07C);
    w8_sizebuf_t netchan_message;   /* +07C netchan.message */
    W26_PADTO(0x090, 0x2548);
    qboolean fakeclient;            /* +2548 */
    W26_PADTO(0x254C, 0x4B9C);
    w26_edict_t *edict;             /* +4B9C */
    w26_edict_t *pViewEntity;       /* +4BA0 */
    int userid;                     /* +4BA4 */
    W26_PADTO(0x4BA8, 0x4BC8);
    char userinfo[256];             /* +4BC8 */
    qboolean sendinfo;              /* +4CC8 */
    float sendinfo_time;            /* +4CCC */
    W26_PADTO(0x4CD0, 0x4D10);
    char name[32];                  /* +4D10 */
    W26_PADTO(0x4D30, 0x5010);
} w26_client_t;
_Static_assert(sizeof(w26_client_t) == 0x5010 && __builtin_offsetof(w26_client_t, edict) == 0x4B9C, "w26 client");
#define SVS_CL(i) ((w26_client_t *)svs_clients + (i))
GLOBAL(w26_client_t *, host_client);                       /* 6CDFEC */
GLOBAL(w26_edict_t *, sv_player);                          /* 5EF7A4 */
typedef struct {                   /* globalvars_t (the start) */
    float time, frametime, force_retouch;
    int mapname, startspot;
    float deathmatch, coop, teamplay, serverflags, found_secrets;   /* +14 deathmatch */
} w26_globalvars_t;
GLOBAL(w26_globalvars_t, gGlobalVariables);                /* 63B000 */
typedef struct {                   /* DLL_FUNCTIONS: the game DLL's exports */
    void (*pfnGameInit)(void);
    int (*pfnSpawn)(w26_edict_t *);
    void (*pfnThink)(w26_edict_t *);
    void (*pfnUse)(w26_edict_t *, w26_edict_t *);
    void (*pfnTouch)(w26_edict_t *, w26_edict_t *);
    void (*pfnBlocked)(w26_edict_t *, w26_edict_t *);
    void (*pfnKeyValue)(w26_edict_t *, void *);
    void (*pfnSave)(w26_edict_t *, void *);
    int (*pfnRestore)(w26_edict_t *, void *, int);
    void (*pfnSetAbsBox)(w26_edict_t *);
    void *pfnSaveWriteFields, *pfnSaveReadFields, *pfnSaveGlobalState, *pfnRestoreGlobalState, *pfnResetGlobalState;
    void *pfnClientConnect, *pfnClientDisconnect;
    void (*pfnClientKill)(w26_edict_t *);                  /* +44 */
    void *pfnClientPutInServer;
    void (*pfnClientCommand)(w26_edict_t *);               /* +4C */
    void (*pfnClientUserInfoChanged)(w26_edict_t *, char *);   /* +50 */
    void *pfnServerActivate, *pfnServerDeactivate, *pfnPlayerPreThink, *pfnPlayerPostThink;
    void (*pfnStartFrame)(void);   /* +64 */
} w26_DLL_FUNCTIONS;
GLOBAL(w26_DLL_FUNCTIONS, gEntityInterface);               /* 5EF1A0 */
/* server_t sv (5EF7C0) */
GLOBAL(int, sv_active);                                    /* 5EF7C0 */
#define sv_paused g_bEngineBusy                            /* 5EF7C4 sv.paused (named g_bEngineBusy by c23) */
GLOBAL(int, g_bEngineBusy);
GLOBAL(double, sv_time);                                   /* 5EF7D0 */
GLOBAL(w8_sizebuf_t, sv_reliable_datagram);                /* 62C3E4 */
GLOBAL(char *, pr_strings);                                /* 3791EC */
GLOBAL(char, cl_levelname[40]);                            /* 778A34 */
GLOBAL(w8_cvar_t, pausable);                               /* 377E24 */
GLOBAL(int, sv_num_edicts);                                /* 62B418 */
GLOBAL(w26_edict_t *, sv_edicts);                          /* 62B420 */
typedef struct w26_model_s {       /* model_t (model_w10.h) */
    char name[64];
    qboolean needload;
    int type;
    int numframes;                  /* +48 */
    W26_PADTO(0x4C, 0x184);
    void *cache_data;               /* +184 cache.data */
} w26_model_t;
_Static_assert(__builtin_offsetof(w26_model_t, cache_data) == 0x184, "w26 model");
GLOBAL(w26_model_t *, cl_model_precache[512]);             /* 772228 cl.model_precache */
GLOBAL(int, r_dointerp);                                   /* 378AC4 */
/* client_static_t cls: the demo loop */
#define MAX_DEMOS 32
GLOBAL(int, cls_demonum);                                  /* 785250 */
GLOBAL(char, cls_demos[MAX_DEMOS][16]);                    /* 785254 */
GLOBAL(int, cls_demoplayback);                             /* 785458 */
GLOBAL(int, host_6CE278);                                  /* 6CE278 scr_disabled_for_loading */
GLOBAL(int, g_bVoiceRecording);                            /* 5526F0 */
GLOBAL(byte, g_bInTweakMode);                              /* 5526B8 */
typedef struct {                   /* soundfade_t cls.soundfade */
    int nStartPercent;              /* 785630 */
    int nClientSoundFadePercent;
    double soundFadeStartTime;      /* 785638 */
    int soundFadeOutTime;           /* 785640 */
    int soundFadeHoldTime;          /* 785644 */
    int soundFadeInTime;            /* 785648 */
} w26_soundfade_t;
GLOBAL(int, cl_fade_maxalpha);                             /* 785630 (w11's name) */
#define cls_soundfade (*(w26_soundfade_t *)&cl_fade_maxalpha)
GLOBAL(double, realtime);                                  /* 6CE040 */
GLOBAL(w8_cvar_t, motdfile);                               /* 379808 */
typedef int (*w26_intfn_t)(void);
/* the engine's IFileSystem (thiscall), the slots w26's code calls */
typedef struct w26_IFileSystem w26_IFileSystem;
typedef struct {
    void *pad0[11];
    w20_FileHandle_t (W8_THISCALL *Open)(w26_IFileSystem *fs, const char *name, const char *mode, const char *pathID); /* +2C */
    void (W8_THISCALL *Close)(w26_IFileSystem *fs, w20_FileHandle_t f);                          /* +30 */
    void (W8_THISCALL *Seek)(w26_IFileSystem *fs, w20_FileHandle_t f, int pos, int type);        /* +34 */
    unsigned int (W8_THISCALL *Tell)(w26_IFileSystem *fs, w20_FileHandle_t f);                   /* +38 */
    unsigned int (W8_THISCALL *Size)(w26_IFileSystem *fs, w20_FileHandle_t f);                   /* +3C */
    void *pad1[5];
    int (W8_THISCALL *Read)(w26_IFileSystem *fs, void *out, int size, w20_FileHandle_t f);       /* +54 */
    int (W8_THISCALL *Write)(w26_IFileSystem *fs, const void *in, int size, w20_FileHandle_t f); /* +58 */
} w26_IFileSystemVtbl;
struct w26_IFileSystem { const w26_IFileSystemVtbl *vtbl; };
_Static_assert(__builtin_offsetof(w26_IFileSystemVtbl, Write) == 0x58, "w26 fs vtable");
#define W26_FS ((w26_IFileSystem *)g_pFileSystem)
#define FS26(m, ...) W26_FS->vtbl->m(W26_FS, __VA_ARGS__)
GLOBAL(w26_intfn_t, g_pfn5EF15C);                      /* 5EF15C (WON authentication) */
GLOBAL(int, r_allow_drawentities_cheat);                   /* 638198: cheats allowed (also lets r_drawentities change) */
GLOBAL(int, noclip_anglehack);                             /* 551D9C */
GLOBAL(int, giStateInfo);                                  /* 551F98 */

static inline int Q_strcmp_w26(const char *s1, const char *s2)   /* strcmp as the compiler inlines it: 0 when equal */
{
    while (*s1 == *s2) {
        if (!*s1)
            return 0;
        s1++, s2++;
    }
    return 1;
}

/* ---- host_cmd.c: the console commands Host_InitCommands registers (Mod_Print is model.c's) */
void Host_GetCertificate_f(void);                   /* 064B90 (getcertificate) */
void Host_BGetMod_f(void);                          /* 064A50 (bgetmod) */
void Host_ShutdownServer_f(void);                   /* 064980 (shutdownserver) */
void Host_SoundFade_f(void);                        /* 0647F0 (soundfade) */
void Host_Status_f(void);                           /* 05E880 (status) */
void Host_Status_Formatted_f(void);                 /* 05ED30 (stat) */
void Host_Quit_f(void);                             /* 05E740 (quit) */
void Host_Quit_Restart_f(void);                     /* 05E7A0 (_restart) */
void Host_SetRenderer_f(void);                      /* 064BD0 (_setrenderer) */
void Host_SetVideoMode_f(void);                     /* 064D00 (_setvideomode) */
void Host_Map_f(void);                              /* 05FD50 (map) */
void Host_Maps_f(void);                             /* 060200 (maps) */
void Host_Restart_f(void);                          /* 0604E0 (restart) */
void Host_Reload_f(void);                           /* 0605D0 (reload) */
void Host_Changelevel_f(void);                      /* 060270 (changelevel) */
void Host_Changelevel2_f(void);                     /* 063290 (changelevel2) */
void Host_Reconnect_f(void);                        /* 060680 (reconnect) */
void Host_Version_f(void);                          /* 063500 (version) */
void Host_Say_f(void);                              /* 063990 (say) */
void Host_Tell_f(void);                             /* 0639A0 (tell) */
void Host_Kill_f(void);                             /* 063B20 (kill) */
void Host_TogglePause_f(void);                      /* 063B80 (pause) */
void Host_Pause_f(void);                            /* 063C30 (setpause) */
void Host_Unpause_f(void);                          /* 063CA0 (unpause) */
void Host_Kick_f(void);                             /* 063D10 (kick) */
void Host_BotKick_f(void);                          /* 063F70 (botkick) */
void Host_Ping_f(void);                             /* 05F4B0 (ping) */
void Host_Motd_f(void);                             /* 05E1E0 (motd) */
void Host_Motd_Write_f(void);                       /* 05E2D0 (motd_write) */
void Host_Stats_f(void);                            /* 05E530 (stats) */
void Host_Loadgame_f(void);                         /* 0613E0 (load) */
void Host_Savegame_f(void);                         /* 061140 (save) */
void Host_AutoSave_f(void);                         /* 0611E0 (autosave) */
void Host_WriteCustomConfig(void);                  /* 05C1D0 (writecfg) */
void Host_VoiceRecordStart_f(void);                 /* 0649D0 (+voicerecord) */
void Host_VoiceRecordStop_f(void);                  /* 064A20 (-voicerecord) */
void Host_Startdemos_f(void);                       /* 0645A0 (startdemos) */
void Host_Demos_f(void);                            /* 0646C0 (demos) */
void Host_Stopdemo_f(void);                         /* 064700 (stopdemo) */
void Host_SetInfo_f(void);                          /* 063700 (setinfo) */
void Host_FullInfo_f(void);                         /* 063530 (fullinfo) */
void Host_God_f(void);                              /* 05F120 (god) */
void Host_Notarget_f(void);                         /* 05F190 (notarget) */
void Host_Fly_f(void);                              /* 05F440 (fly) */
void Host_Noclip_f(void);                           /* 05F280 (noclip) */
void Host_Viewmodel_f(void);                        /* 064230 (viewmodel) */
void Host_Viewframe_f(void);                        /* 064300 (viewframe) */
void Host_Viewnext_f(void);                         /* 0643E0 (viewnext) */
void Host_Viewprev_f(void);                         /* 064450 (viewprev) */
void Mod_Print(void);                               /* 04B480 (mcache) */
void Host_Interp_f(void);                           /* 0644B0 (interp) */
GLOBAL(w8_cvar_t, host_map);                               /* 378028 ("HostMap") */
GLOBAL(w8_cvar_t, voice_recordtofile);                     /* 377E50 */
GLOBAL(w8_cvar_t, voice_inputfromfile);                    /* 377E64 */
void Host_InitCommands(void);                              /* 064D80 */
int vsnprintf(char *buf, w8_size_t n, const char *fmt, __builtin_va_list ap);
void Host_ShutdownServer(int crash);                       /* 05C9D0 */
void CL_Disconnect(void);                                  /* 028F20 */
void SV_ClientPrintf(const char *fmt, ...);                /* 05C3E0 */
void SV_BroadcastPrintf(const char *fmt, ...);             /* 05C460 */
void Host_ClientCommands(const char *fmt, ...);            /* 05C540 */
void SV_KickUserID(int userId);                            /* 05C5C0 (ebx = userId) */
void SV_DropClient(w26_client_t *cl, qboolean crash, const char *fmt, ...);   /* 05C600 */
void Q_memcpy(void *dest, const void *src, int count);     /* 03DAA0 (eax = dest, ecx = src, edx = count) */
qboolean Cmd_ForwardToServerInternal(w8_sizebuf_t *pBuf);  /* 03CB30 (ebx = pBuf) */
void MSG_WriteString(w8_sizebuf_t *sb, const char *s);     /* 03E030 (ecx = sb, esi = s) */
void *SZ_GetSpace(w8_sizebuf_t *buf, int length);          /* 03ECE0 */
int Cmd_Argc(void);                                        /* 03C5D0 */
char *Cmd_Argv(unsigned int arg);                          /* 03C5E0 */
char *Cmd_Args(void);                                      /* 03C610 */
void AngleVectors(const float *angles, float *forward, float *right, float *up);   /* 067330 */
int SV_TestEntityPosition(w26_edict_t *ent);               /* 0B7E10 (eax = ent) */
w26_edict_t *FindViewthing(void);                          /* 0641C0 */
void PrintFrameName(w26_model_t *m, int frame);            /* 064380 (edi = m, ebx = frame) */
w26_model_t *Mod_FindName(const char *name, int trackCRC); /* 048E40 (eax = name) */
w26_model_t *Mod_LoadModel(w26_model_t *mod, int crash, int trackCRC);   /* 048F30 (eax = mod) */
w26_model_t *CL_GetModelByIndex(int index);                /* 02C200 (edi = index) */
void *Cache_Check(void *c);                                /* 0C9080 */
int Q_atoi(const char *str);                               /* 03DC80 (edx = str) */
void SCR_BeginLoadingPlaque(void);                         /* 055CB0 */
void Cbuf_InsertText(const char *text);                    /* 03B9D0 (eax = text) */
void CL_StopPlayback(void);                                /* 020C70 */
void CL_AddVoiceToDatagram(int bFinal);                    /* 05D120 */
int Voice_RecordStart(const char *pUncompressedFile, const char *pDecompressedFile, const char *pMicInputFile);   /* 102250 (eax = pMicInputFile) */
int Voice_RecordStop(void);                                /* 102350 */
int stricmp(const char *a, const char *b);
int Q_snprintf(char *buf, w8_size_t n, const char *fmt, ...);
void Host_NextDemo(void);                                  /* 0644E0 */
void NET_Config(int multiplayer);                          /* 06D380 (edi = multiplayer) */
char *strchr(const char *s, int c);
int build_number(void);                                    /* 01BDE0 */
int SV_CalcPing(w26_client_t *cl);                         /* 09C900 */
char *strstr(const char *s, const char *sub);
int strcmp(const char *a, const char *b);
w8_size_t strlen(const char *s);
char *strcpy(char *dst, const char *src);
int tolower(int c);
void *memset(void *d, int c, w8_size_t n);
int Q_strlen(const char *str);                             /* 03DB70 (ecx = str) */
void Q_strcat(char *dest, const char *src);                /* 03DB90 (ecx = dest, edx = src) */
int Q_strcmp(const char *s1, const char *s2);              /* 03DBD0 (ecx, edx) */
int Q_strncasecmp(const char *s1, const char *s2, int n);  /* 03DC30 (ecx, edx, eax = n) */
int FindPassableSpace(w26_edict_t *pEdict, const float *direction, float step);   /* 05F200 (esi = pEdict, edi = direction) */

/* ---- info.c: the \\key\\value info strings (0x065290-0x065B10) */
#define MAX_KV_LEN 512
GLOBAL(char, info_value[4][MAX_KV_LEN]);                   /* 43E218 (Info_ValueForKey's rotating buffers) */
GLOBAL(int, info_valueindex);                              /* 43EA18 */
GLOBAL(char, info_largest_key[256]);                       /* 43EA20 */
const char *Info_ValueForKey(const char *s, const char *key);   /* 065290 */
void Info_RemoveKey(char *s, const char *key);             /* 065390 */
void Info_RemovePrefixedKeys(char *start, char prefix);    /* 0654B0 (esi = start, bl = prefix) */
qboolean Info_IsKeyImportant(const char *key);             /* 065540 (edi = key) */
char *Info_FindLargestKey(char *s);                        /* 065630 (ecx = s) */
void Info_SetValueForStarKey(char *s, const char *key, const char *value, int maxsize);   /* 065760 */
void Info_SetValueForKey(char *s, const char *key, const char *value, int maxsize);       /* 0659B0 (eax = key) */
void Info_Print(const char *s);                            /* 0659E0 (ecx = s) */

/* ---- keys.c (0x065B90-0x065D20) and the interface registry */
GLOBAL(int, key_dest_menu);                                /* 551DF0 key_dest (w18's name) */
#define key_dest key_dest_menu
GLOBAL(int, chat_bufferlen);                               /* 551DF4 */
GLOBAL(char, chat_buffer[128]);                            /* 6CA740 */
GLOBAL(char, message_type[32]);                            /* 378498 ("say" / "say_team") */
typedef struct { const char *name; int keynum; } w26_keyname_t;
GLOBAL(w26_keyname_t, keynames[]);                         /* 378138 */
GLOBAL(char, key_tinystr[2]);                              /* 43EB20 */
void Cbuf_AddText(const char *text);                       /* 03B970 (edi = text) */
void Key_Message(int key);                                 /* 065B90 (eax = key) */
int Key_StringToKeynum(const char *str);                   /* 065C70 (edi = str) */
const char *Key_KeynumToString(int keynum);                /* 065CD0 (ecx = keynum) */
typedef void *(*w26_InstantiateInterfaceFn)(void);
typedef struct w26_InterfaceReg_s {
    w26_InstantiateInterfaceFn m_CreateFn;
    const char *m_pName;
    struct w26_InterfaceReg_s *m_pNext;
} w26_InterfaceReg;
GLOBAL(w26_InterfaceReg *, s_pInterfaceRegs);              /* 551DE0 */
void *CreateInterface(const char *pName, int *pReturnCode);   /* 065B10 */

/* ---- cmd.c / common.c leftovers */
GLOBAL(int, g_nZoneAllocs);                                /* 552318 */
void Mem_DPrintf(int level, const char *fmt, ...);         /* 0C8690 (ecx = level) */
void free(void *p);
static inline void *Z_Malloc_w26(int size)   /* Z_Malloc, inlined: zeroed and counted */
{
    byte *p;
    int i;
    g_nZoneAllocs++;
    Mem_DPrintf(2, "%s(%d): ZONE alloc (%d bytes) - now %d zone allocation(s)\n", size, g_nZoneAllocs);
    p = malloc(size);
    for (i = 0; i < (size >> 2); i++) ((int *)p)[i] = 0;
    for (i = 0; i < (size & 3); i++) p[(size & ~3) + i] = 0;
    return p;
}
static inline void Z_Free_w26(void *p)
{
    g_nZoneAllocs--;
    Mem_DPrintf(2, "%s(%d): ZONE free (unknown block size) - now %d zone allocation(s) \n", g_nZoneAllocs);
    free(p);
}
GLOBAL(int, com_argc);                                     /* 748528 */
GLOBAL(char **, com_argv);                                 /* 7482E4 */
GLOBAL(w8_sizebuf_t, cmd_text);                            /* 748660 */
char *strncat(char *d, const char *s, w8_size_t n);
char *strrchr(const char *s, int c);
void Cbuf_Execute(void);                                   /* 03BB50 */
void Cbuf_InsertTextLines(const char *text);               /* 03BA80 */
char *COM_ParseLine(char *data);                           /* 03F0A0 (eax = data) */
byte *COM_LoadFileForMe(const char *filename, int *pLength);   /* 03FD30 */
void Cmd_StuffCmds_f(void);                                /* 03BCD0 */
void Cvar_PrintCvar(w8_cvar_t *var, void *f);              /* 042700 (esi = var, edi = f) */
void Cmd_Alias_f(void);                                    /* 03C260 */
void Cmd_CmdList_f(void);                                  /* 03CCD0 */
char *CopyString(const char *in);                          /* 03C1E0 */
void FS_FPrintf(void *f, const char *fmt, ...);            /* 0468A0 */
void Cmd_Exec_f(void);                                     /* 03BF60 */
GLOBAL(char, com_exten[8]);                                /* 4339D0 (COM_FileExtension's result) */
char *COM_SkipPath(char *pathname);                        /* 03EDF0 (edx = pathname) */
void COM_StripExtension(const char *in, char *out);        /* 03EE10 (esi = in) */
const char *COM_FileExtension(const char *in);             /* 03EE80 (eax = in) */
void COM_DefaultExtension(char *path, const char *extension);   /* 03EF20 (edx = path) */
/* hex / disconnect helpers of common.c, build_number */
void COM_HexConvert(const char *pszInput, int nInputLength, byte *pOutput);   /* 03DE60 (ebx = pszInput, edi = nInputLength, eax = pOutput) */
char *COM_BinPrintf(const byte *buf, int nLen);            /* 03DEE0 (ebx = nLen) */
void COM_ExplainDisconnection(qboolean bPrint, const char *fmt, ...);   /* 03DF70 */
GLOBAL(char, com_binprintf_szReturn[4096]);                /* 430810 */
GLOBAL(char, com_explain_string[1024]);                    /* 42FBF8 */
GLOBAL(char, gszDisconnectReason[256]);                    /* 5EF6A0 */
GLOBAL(int, g_551F9C);                                     /* 551F9C gfExtendedError (w15's name) */
#define gfExtendedError g_551F9C
/* the bit coords and usercmds of common.c */
typedef struct delta_s w26_delta_t;
w26_delta_t **DELTA_LookupRegistration(const char *name);  /* 046070 (ecx = name) */
w26_delta_t *SV_LookupDelta(const char *name);             /* 094D50 */
int DELTA_WriteDelta(byte *from, byte *to, int force, w26_delta_t *pFields, void (*callback)(void));   /* 044840 (esi = pFields, eax = callback) */
int DELTA_ParseDelta(byte *from, byte *to, w26_delta_t *pFields);   /* 0448F0 */
void NormalizeAngles(float *angles);                       /* 067600 (ecx = angles) */
float MSG_ReadBitCoord(void);                              /* 03E6E0 (st0) */
void MSG_WriteBitCoord(float f);                           /* 03E760 */
void MSG_WriteBitVec3Coord(const float *fa);               /* 03E7F0 */
void MSG_WriteUsercmd(w8_sizebuf_t *buf, void *to, void *from);   /* 03E080 (eax = buf) */
void MSG_ReadUsercmd(void *to, void *from);                /* 03EC30 (edi = to) */

/* ---- draw.c: the wad caches (w20_cachewad_t: its numpaths (+20) is tempWad) */
typedef struct { char name[64]; void *cache; } w26_cachepic_t;   /* 0x44 */
void Draw_AllocateCacheSpace(w20_cachewad_t *wad, int cacheMax, int tempWad);   /* 042BF0 (ebx = wad, eax = cacheMax) */
void W_CleanupName(const char *in, char *out);             /* 0B6860 (in on the stack, eax = out) */
void Cache_Free(void *c);                                  /* 0C9020 (eax = c) */
#endif
