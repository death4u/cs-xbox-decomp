/* cl_w27.h - client engine continued (cl_parse.c 0x02E780.., cl_main.c, cl_ents.c, events), agent w27.
 * Builds on cl_w24.h (and through it cl_w21/w19/w15/w11, cl_ents_w5). */
#ifndef CL_W27_H
#define CL_W27_H
#include "cl_w24.h"
#include "w27_test_redirect.h"   /* after the others: its #undefs win */

/* redeclared after the redirect (the test build renames them) */
void CL_ClearState(void);                 /* 028E60 */
void CL_FreeEntities(void);               /* 02E2A0 */
void CL_ReallocateDynamicData(int nMaxClients); /* 02E2E0 (eax) */
void COM_ClearCustomizationList(customization_t *pHead, int bCleanDecals); /* 03D500 */
void CL_CheckGameDirectory(const char *gamedir); /* 02E3A0 (esi) */
int CL_BuildMapPreloadList(char **ppList, char *mapcycle, const char *curmap); /* 02E440 */
int CL_CheckCRCs(void);                   /* 02CE20 */
int NET_StringToAdr(const char *s, netadr_t *a); /* 06B7F0 (ecx = s) */
void CL_SignonReply(void);                /* 029F20 */
void Draw_DecalSetName(int decal, const char *name); /* 0430C0 (eax = decal, ecx = name) */
void CL_ParseBaseline(void);              /* 02EF00 */
void CL_ParseNewUserMsg(void);            /* 02C2D0 */
void CL_UpdateUserinfo(void);             /* 02CA00 */
void CL_ParseResourceList(void);          /* 02DC00 */
void CL_SendResourceListBlock(void);      /* 02B5E0 */
void CL_ParseCustomization(void);         /* 02DFE0 */
void CL_ProcessFile(int successful_download, const char *filename); /* 0285F0 */
char *X_StrDup(const char *s);            /* 0C91D0 (eax = s) */
int DispatchDirectUserMsg(const char *name, int size, void *buf); /* 02C5E0 */
/* CL_ParseServerInfo */
void HPAK_CheckSize(const char *pakname);  /* 05BAB0 (ecx = pakname) */
void ClientDLL_HudVidInit(void);          /* 01CAC0: calls the client dll's HUD_VidInit (cdll_int.c) */
void Cvar_SetValue(const char *name, float value); /* 0421F0 */
void COM_UnMunge3(byte *data, int len, int seq); /* 040520 (eax = len) */
void SXWad_Load(const char *wadname);     /* 110280 (ebx = wadname): the map's D:\<map>.sxwad (startup_w8.h's Xbox_Startup110280) */
void Unk_0C3E90(const char *mapname);     /* 0C3E90 (eax = mapname): map loading screen setup */
void Q_memcpy(void *dest, const void *src, int count); /* 03DAA0 (eax, ecx, edx) */
int MSG_ReadByte(void);                   /* 03E920 */
GLOBAL(cvar_t, r_decals);                 /* 3772F8 */
GLOBAL(cvar_t, mp_decals);                /* 37730C */
GLOBAL(int, gl_servercount);              /* 551D98: the last server count (model_w10.h) */
GLOBAL(int, cl_mapCRC);                   /* 7791CC: cl.checksum, munged */
GLOBAL(byte, cl_clientdllhash[16]);       /* 7791D0 */
GLOBAL(int, cl_gametype);                 /* 778A60 */
GLOBAL(int, cl_liveReceipt);              /* 785798: the server asks for a Live receipt */
GLOBAL(byte, cl_moduleHash[16]);          /* 7493E0: sent by the server after the receipt request */
GLOBAL(int, g_43EB9C[5]);                 /* 43EB9C: the hash the module must have ([4]: nonzero when known; startup_w8.h) */
typedef int (*receiptfn_t)(const byte *in, int len, byte *out, int outsize);
GLOBAL(receiptfn_t, g_pfnMakeReceipt);    /* 5EF184 */
typedef void (FS_THISCALL *xobj_strfn_t)(xobject_t *o, const char *s);
typedef void (FS_THISCALL *fs_str2fn_t)(IFileSystem *fs, const char *s, int n);
typedef void (FS_THISCALL *fs_ptrfn_t)(IFileSystem *fs, void *p);
void CL_ParseServerInfo(void);
/* static sounds (svc_spawnstaticsound): queued until the level's sounds are loaded */
#define SND_SENTENCE 0x10
typedef struct {
    vec3_t origin;                        /* 00 */
    int sound_num;                        /* 0C */
    float vol, atten;                     /* 10 */
    int ent, pitch, flags;                /* 18 */
} queuedstatic_t;                         /* 0x24 */
GLOBAL(queuedstatic_t, cl_queuedStatic[50]); /* 749400 */
GLOBAL(int, cl_numQueuedStatic);          /* 5518B0 */
GLOBAL(int, g_bLevelSoundsLoaded5518A4);  /* 5518A4 */
static inline float MSG_ReadCoordInline(void) { return (float)((xreal)MSG_ReadShortInline() * 0.125); }
void CL_ParseStaticSound(void);
void CL_StartQueuedStaticSounds(void);
/* svc_newmovevars: movevars_t (pm_defs_w2.h's layout) */
typedef struct {
    float gravity, stopspeed, maxspeed, spectatormaxspeed, accelerate, airaccelerate, wateraccelerate, friction;
    float edgefriction, waterfriction, entgravity, bounce, stepsize, maxvelocity, zmax, waveHeight;
    int footsteps;                        /* 40 */
    char skyName[32];                     /* 44 */
    float rollangle, rollspeed;           /* 64 */
    float skycolor_r, skycolor_g, skycolor_b;
    float skyvec_x, skyvec_y, skyvec_z;
} w27_movevars_t;
GLOBAL(w27_movevars_t, movevars);         /* 6A9500 */
GLOBAL(cvar_t, gl_zmax);                  /* 377528 */
GLOBAL(cvar_t, gl_wateramp);              /* 3774C4 */
/* MSG_ReadFloat's copy, byte by byte (unaligned, little-endian) */
static inline void MSG_GetFloatInline(float *f, const byte *src) { byte *d = (byte *)f; d[0] = src[0]; d[1] = src[1]; d[2] = src[2]; d[3] = src[3]; }
void CL_ParseMovevars(void);
void CL_ParseSoundFade(void);
/* svc_deltadescription */
typedef struct { int dynamic, fieldCount; byte _pad[0x24]; void *pdd; } w27_delta_t; /* 0x30: delta_t (fields at +2C, 0x44 each) */
#define DELTA_DESCRIPTION_SIZE 0x44
void DELTA_FreeDescription(delta_t **ppdesc); /* 045670 (esi = ppdesc) */
GLOBAL(byte, g_MetaDelta[]);              /* 37244C: the delta description of delta_description_t */
void CL_ParseDeltaDescription(void);
/* CL_Restore: the decals of a saved game */
int Draw_DecalIndexFromName(const char *name); /* 043310 */
int Draw_DecalIndex(int id);              /* 043110 */
void *Draw_DecalTexture(int index);       /* 0431C0 (ecx = index) */
void R_DecalShoot_(void *texture, int textureIndex, int entity, int modelIndex, float *position, int flags); /* 053A70 (ebx = entity, eax = modelIndex): its C in gl_decalshoot_w31.c */
typedef int (FS_THISCALL *w27_fs_setvbuffn_t)(IFileSystem *fs, FileHandle_t f, char *buf, int mode, int size);
#define FS_SetVBufW27(f, b, m, n) ((w27_fs_setvbuffn_t)((void *const *)g_pFileSystem->vtbl)[0xC4 / 4])(g_pFileSystem, f, b, m, n)
/* message statistics and history (cl_parse.c) */
typedef struct { int opcode; char *pszname; void (*pfnParse)(void); } svc_func_t;
GLOBAL(svc_func_t, cl_parsefuncs[]);      /* 371CF8: svc_bad .. svc_timescale (55), then "End of List" */
#define SVC_LASTMSG 55
GLOBAL(int, msg_buckets[64]);             /* 7492E0 (cl_w15.h's cl_7492E0): messages of each type ([63]: user messages) */
GLOBAL(int, total_data[64]);              /* 749B20 (cl_w15.h's cl_749B20): their bytes */
GLOBAL(int, frame_data[64]);              /* 749C20: this frame's bytes */
typedef struct { int command, starting_offset, frame_number; } oldcmd_t;
#define MSG_COUNT 32
GLOBAL(oldcmd_t, oldcmd[MSG_COUNT]);      /* 3AEBA0 */
GLOBAL(int, currentcmd);                  /* 5518B4 */
GLOBAL(char, cl_msgname[256]);            /* 3AED20 */
GLOBAL(cvar_t, developer);                /* 377DC0 */
void COM_CreatePath(char *path);          /* 03F450 (edi = path) */
typedef FileHandle_t (FS_THISCALL *w27_fs_openfn_t)(IFileSystem *fs, const char *name, const char *mode, const char *pathID);
typedef int (FS_THISCALL *w27_fs_rwfn_t)(IFileSystem *fs, void *buf, int size, FileHandle_t f);
typedef void (FS_THISCALL *w27_fs_closefn_t)(IFileSystem *fs, FileHandle_t f);
#define FS_OpenW27(n, m) ((w27_fs_openfn_t)((void *const *)g_pFileSystem->vtbl)[0x2C / 4])(g_pFileSystem, n, m, 0)
#define FS_ReadW27(b, n, f) ((w27_fs_rwfn_t)((void *const *)g_pFileSystem->vtbl)[0x54 / 4])(g_pFileSystem, b, n, f)
#define FS_WriteW27(b, n, f) ((w27_fs_rwfn_t)((void *const *)g_pFileSystem->vtbl)[0x58 / 4])(g_pFileSystem, b, n, f)
#define FS_CloseW27(f) ((w27_fs_closefn_t)((void *const *)g_pFileSystem->vtbl)[0x30 / 4])(g_pFileSystem, f)
void CL_DumpMessageLoad_f(void);
void CL_AddFrameMessageData(void);
void CL_ResetFrame(byte *frame);
char *CL_MsgName(int cmd);
void CL_WriteErrorMessage(sizebuf_t *msg, int starting_count, int current_count);
void CL_WriteMessageHistory(int starting_count, int cmd);
/* CL_ParseServerMessage */
void CL_WriteDemoStartup(int start, sizebuf_t *msg);  /* 020B80 (ebx = msg) */
void CL_WriteDemoMessage(int start, sizebuf_t *msg);  /* 020D20 (ebx = msg) */
void DispatchUserMsg(int iMsg);           /* 02C510 (eax = iMsg) */
extern int host_framecount;               /* 6CE048 */
extern int cls_demorecording;             /* 785454 */
/* frame_t's message byte counts (hlsdk frame_t.msgbytes) */
#define FRAME_MSGBYTES_CLIENTDATA   0x1B48
#define FRAME_MSGBYTES_PLAYERINFO   0x1B4A
#define FRAME_MSGBYTES_PACKETENTITIES 0x1B4C
#define FRAME_MSGBYTES_TENTITY      0x1B4E
#define FRAME_MSGBYTES_SOUND        0x1B50
#define FRAME_MSGBYTES_EVENT        0x1B52
#define FRAME_MSGBYTES_USR          0x1B54
#define FRAME_MSGBYTES_TOTAL        0x1B58
#define FRAME_MSGBYTES(f, k) (*(short *)((f) + (k)))
GLOBAL(cvar_t, cl_shownet);               /* 371A50 */
void CL_ParseServerMessage(int normal_message);
/* the small svc_ handlers (continued) */
GLOBAL(double, cl_tdelta);                /* 5518B8: the server clock's drift from cl.time */
GLOBAL(cvar_t, cl_fixtimerate);           /* 371960 */
GLOBAL(cvar_t, cl_clockreset);            /* 371A00 */
GLOBAL(double, cl_mtime1);                /* 74A288 */
GLOBAL(int, g_638198);                    /* 638198: zeroed by svc_sendextrainfo */
GLOBAL(cvar_t, sv_cheats);                /* 379790 */
void Cvar_DirectSet(cvar_t *var, const char *value); /* 041F90 */
int FileSystem_SetGameDirectory(const char *basedir, const char *game);  /* 046770 (edi = basedir, esi = game): the search paths (COM_AddDefaultDir, inlined) */
typedef void (*w27_getanglesfn_t)(int *out);
GLOBAL(w27_getanglesfn_t, g_pfnClient543170); /* 543170: fills two values (the view's aim) */
GLOBAL(int, g_flAimYaw);                  /* 552C10 (c21's name; written as raw dwords) */
GLOBAL(int, g_flAimPitch);                /* 552C14 */
GLOBAL(float, cl_crosshairangle[2]);      /* 74A138 */
typedef struct { int length; char map[64]; } w27_lightstyle_t;
#define MAX_LIGHTSTYLES 64
GLOBAL(w27_lightstyle_t, cl_lightstyle[MAX_LIGHTSTYLES]); /* 7863E0 */
GLOBAL(int, cl_cdtrack);                  /* 7791C4 */
GLOBAL(int, cl_looptrack);                /* 7791C8 */
GLOBAL(int, cl_weaponstarttime);          /* 7791E0 */
GLOBAL(int, cl_weaponsequence);           /* 7791E4 */
GLOBAL(byte, cl_viewent_body[4]);         /* 778CAE: cl.viewent.curstate.body (unaligned) */
GLOBAL(netadr_t, cls_hltvAddr);           /* 785760 */
int MSG_ReadWord(void);                   /* 03E9B0 */
void CL_AdjustClock(void);
void CL_ParseTime(void);
void CL_ParseSendExtraInfo(void);
void CL_ParseSetAngle(void);
void CL_ParseCrosshairAngle(void);
void CL_ParseLightStyle(void);
void CL_ParseSignonNum(void);
void CL_ParseCDTrack(void);
void CL_ParseWeaponAnim(void);
void CL_ParseDecalName(void);
void CL_ParseRoomType(void);
void CL_ParseHLTV(void);
void CL_Parse_ClientData(void);
void CL_Parse_Particle(void);
void CL_Parse_SpawnBaseline(void);
void CL_Parse_TempEntity(void);
void CL_Parse_SpawnStaticSound(void);
void CL_Parse_NewUserMsg(void);
void CL_Parse_UpdateUserinfo(void);
void CL_Parse_ResourceList(void);
void CL_Parse_NewMovevars(void);
void CL_Parse_ResourceRequest(void);
void CL_Parse_Customization(void);
void CL_Parse_SoundFade(void);
void CL_Parse_HLTV(void);
void CL_Parse_VoiceInit(void);
void CL_ParseClientdata(void);            /* 023D10 */
void R_ParseParticleEffect(void);         /* 083750 */
void CL_ParseTEnt(void);                  /* 0386A0 */
/* TE_TEXTMESSAGE: hlsdk client_textmessage_t, one per channel */
typedef struct {
    int effect;                           /* 00 */
    byte r1, g1, b1, a1, r2, g2, b2, a2;  /* 04 */
    float x, y, fadein, fadeout, holdtime, fxtime; /* 0C */
    const char *pName;                    /* 24 */
    const char *pMessage;                 /* 28 */
} client_textmessage_t;                   /* 0x2C */
GLOBAL(client_textmessage_t, tent_textmessage[4]); /* 37A050 */
GLOBAL(const char *, tent_textmessageNames[4]);   /* 37A03C: "__NETMESSAGE__1".. */
GLOBAL(char, tent_textmessageText[4][512]);       /* 5E6460 */
static inline int MSG_ReadWordInline(void)
{
    int c;
    if (msg_readcount + 2 > net_message.cursize) {
        msg_badread = 1;
        return -1;
    }
    c = net_message.data[msg_readcount] + (net_message.data[msg_readcount + 1] << 8);
    msg_readcount += 2;
    return c;
}
void CL_ParseTextMessage(void);
/* events (cl_events.c): event_info_t (hlsdk, Xbox 0x58), cl.events[64] at 77F7C4 */
typedef struct {
    int flags, entindex;                  /* 00 */
    float origin[3], angles[3], velocity[3]; /* 08 */
    int ducking;                          /* 2C */
    float fparam1, fparam2;               /* 30 */
    int iparam1, iparam2, bparam1, bparam2; /* 38 */
} event_args_t;                           /* 0x48 */
typedef struct {
    unsigned short index;                 /* 00 */
    short packet_index;                   /* 02 */
    short entindex;                       /* 04 */
    float fire_time;                      /* 08 */
    event_args_t args;                    /* 0C */
    int flags;                            /* 54 */
} event_info_t;                           /* 0x58 */
#define MAX_EVENT_QUEUE 64
#define FEV_RELIABLE 2
#define FEV_SERVER 0x20
GLOBAL(event_info_t, cl_events[MAX_EVENT_QUEUE]); /* 77F7C4 */
typedef struct event_hook_s { struct event_hook_s *next; char *name; void (*pfnEvent)(event_args_t *args); } event_hook_t;
GLOBAL(event_hook_t *, g_pEventHooks);    /* 5518C0 (startup_w8.h: g_5518C0) */
typedef void (*w27_hookeventhook_t)(const char **name, void (**pfn)(event_args_t *));
GLOBAL(w27_hookeventhook_t, g_pfnHookEventHook); /* 3785D4 */
void *Mem_ZeroMalloc(int size);           /* 0C9170 (eax = size) */
void CL_QueueEvent(int flags, int index, float delay, event_args_t *pargs);
event_hook_t *CL_FindEventHook(const char *name);
void CL_HookEvent(const char *name, void (*pfnEvent)(event_args_t *args));
void CL_FreeEventHooks(void);
typedef void (*w27_directorfn_t)(int size, void *buf);
GLOBAL(w27_directorfn_t, g_pfnDirectorMessage); /* 7D6D38: the client dll's HUD_DirectorMessage */
void CL_ParsePings(void);
void CL_ParseDirector(void);
void CL_ParseTimeScale(void);
void CL_ParseFileTxferFailed(void);
void CL_PlaybackEvent(int flags, const void *pInvoker, unsigned short eventindex, float delay, float *origin, float *angles,
    float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2);
#endif
