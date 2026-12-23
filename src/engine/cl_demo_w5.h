/* cl_demo_w5.h - demo types shared by cl_demo_w4.c / cl_demo_w5.c (same layout as the w4 file's own typedefs) */
#ifndef CL_DEMO_W5_H
#define CL_DEMO_W5_H
#include "engine_w4.h"
#include "filesystem_w4.h"
/* IFileSystem methods filesystem_w4.h does not name (vtable slots) */
typedef FileHandle_t (FS_THISCALL *fs_open_t)(IFileSystem *fs, const char *name, const char *mode, const char *pathID);
typedef void (FS_THISCALL *fs_seek_t)(IFileSystem *fs, FileHandle_t file, int pos, int whence);
#define FS_Open(name, mode) ((fs_open_t)((void *const *)g_pFileSystem->vtbl)[0x2C / 4])(g_pFileSystem, (name), (mode), 0)
#define FS_Seek(f, pos, whence) ((fs_seek_t)((void *const *)g_pFileSystem->vtbl)[0x34 / 4])(g_pFileSystem, (f), (pos), (whence))
#define FS_Close(f) g_pFileSystem->vtbl->Close(g_pFileSystem, (f))
typedef void (FS_THISCALL *fs_flush_t)(IFileSystem *fs, FileHandle_t file);
#define FS_Flush(f) ((fs_flush_t)((void *const *)g_pFileSystem->vtbl)[0x4C / 4])(g_pFileSystem, (f))
#define FS_Tell(f) g_pFileSystem->vtbl->Tell(g_pFileSystem, (f))
/* a float variable the original keeps in memory: gcc (x87, excess precision) would otherwise keep it unrounded */
#ifdef XREAL_X87
static inline float F32(xreal x) { volatile float f = x; return f; }
#else
#define F32(x) ((float)(x))
#endif
typedef struct cvar_s { const char *name; char *string; int flags; float value; struct cvar_s *next; } cvar_t;
/* hlsdk ref_params.h (0xE8) */
typedef struct {
    float vieworg[3];                     /* 00 */
    float viewangles[3];                  /* 0C */
    float forward[3], right[3], up[3];    /* 18 */
    float frametime, time;                /* 3C */
    int intermission, paused, spectator, onground, waterlevel; /* 44 */
    float simvel[3];                      /* 58 */
    float simorg[3];                      /* 64 */
    float viewheight[3];                  /* 70 */
    float idealpitch;                     /* 7C */
    float cl_viewangles[3];               /* 80 */
    int health;                           /* 8C */
    float crosshairangle[3];              /* 90 */
    float viewsize;                       /* 9C */
    float punchangle[3];                  /* A0 */
    int maxclients, viewentity, playernum, max_entities, demoplayback, hardware, smoothing; /* AC */
    void *cmd;                            /* C8 */
    void *movevars;                       /* CC */
    int viewport[4];                      /* D0 */
    int nextView, onlyClientDraw;         /* E0 */
} ref_params_t;
typedef struct {
    float time;
    ref_params_t rp;                      /* +04 */
    unsigned char cmd[0x34];              /* +EC: usercmd_t */
    unsigned char movevars[0x84];         /* +120: movevars_t (Xbox layout) */
    float view[3];                        /* +1A4 */
    int viewmodel;                        /* +1B0 */
} demo_info_t;
typedef struct sizebuf_s { const char *buffername; int flags; unsigned char *data; int maxsize; int cursize; } sizebuf_t;
enum { dem_norewind = 1, dem_read = 2, dem_cmd = 3, dem_clientdata = 4, dem_nextsection = 5, dem_event = 6,
       dem_weaponanim = 7, dem_sound = 8, dem_demobuffer = 9 };
/* GoldSrc demo file: header, then the segments, then the directory (count + entries) */
typedef struct {
    char szFileStamp[8];                  /* "HLDEMO" */
    int nDemoProtocol;                    /* 08: 5 */
    int nNetProtocolVersion;              /* 0C: 46 */
    char szMapName[260];                  /* 10 */
    char szDllDir[260];                   /* 114 */
    unsigned int mapCRC;                  /* 218 */
    int nDirectoryOffset;                 /* 21C */
} demoheader_t;
typedef struct {
    int nEntryType;                       /* 0 = the startup segment, 1 = normal */
    char szDescription[64];               /* 04 */
    int nFlags;                           /* 44: FDEMO_* */
    int nCDTrack;                         /* 48 */
    float fTrackTime;                     /* 4C: playback time */
    int nFrames;                          /* 50 */
    int nOffset;                          /* 54 */
    int nFileLength;                      /* 58 */
} demoentry_t;
#define FDEMO_TITLE 1
#define FDEMO_PLAY 4
#define FDEMO_FADE_IN_SLOW 8
#define FDEMO_FADE_IN_FAST 0x10
#define FDEMO_FADE_OUT_SLOW 0x20
#define FDEMO_FADE_OUT_FAST 0x40
typedef struct { unsigned short duration, holdTime; short fadeFlags; unsigned char r, g, b, a; } screenfade_t;

/* globals of cl_demo_w4.c */
extern FileHandle_t cls_demofile;         /* 78546C */
extern float cls_demostarttime;           /* 785460 */
extern int cls_demostartframe;            /* 785464 */
extern double realtime;                   /* 6CE040 */
extern int host_framecount;               /* 6CE048 */
extern demo_info_t g_demoInfoHistory[32]; /* 3AAD48 */
extern int cls_demorecording;             /* 785454 */
extern int cls_demomessages;              /* 785580 */
extern int cls_demoplayback;              /* 785458 */
extern int cls_timedemo;                  /* 78545C */
extern int cls_state;                     /* 7812E0 */
extern FileHandle_t cls_demoheader;       /* 785470: the startup segment, recorded while connecting */
extern void *g_demoBuffer;                /* 551864: the demo's directory (demoentry_t[g_demoBufferSize]) */
extern int g_demoBufferSize;              /* 551860: number of directory entries */
#define g_demoEntries ((demoentry_t *)g_demoBuffer)

/* original functions the demo code calls (W5O: in the test image, through a register-argument shim) */
#ifdef DECOMP_TEST
#define W5O(n) __asm__("w5o_" #n)
#else
#define W5O(n)
#endif
void Con_Printf(const char *fmt, ...);    /* 040790 */
void Con_DPrintf(const char *fmt, ...);
char *Cmd_Argv(int i) W5O(Cmd_Argv);      /* 03C5E0 */
int Q_snprintf(char *buf, int size, const char *fmt, ...); /* 22CB64 */
void COM_DefaultExtension(char *path, const char *ext) W5O(COM_DefaultExtension); /* 03EF20 (edx = path) */
void COM_StripExtension(const char *in, char *out) W5O(COM_StripExtension);       /* 03EE10 (esi = in) */
void Cbuf_AddText(const char *text) W5O(Cbuf_AddText);  /* 03B970 (edi = text) */
int Q_strcmp(const char *a, const char *b) W5O(Q_strcmp); /* 03DBD0 (ecx, edx) */
int Q_atoi(const char *s) W5O(Q_atoi);  /* 03DC80 (edx = s) */
void Q_memset(void *dest, int fill, int count) W5O(Q_memset); /* 03DA50 (edx, eax, ecx) */
void COM_FileBase(const char *in, char *out) W5O(COM_FileBase); /* 03EED0 (edi = in, ebx = out) */
void COM_CopyFileChunk(FileHandle_t dst, FileHandle_t src, int len) W5O(COM_CopyFileChunk); /* 03F6F0 (ebx, edi) */
double Q_atof(const char *s) W5O(Q_atof);  /* 03DD30 (ecx = s), returns in st0 */
typedef struct { int type; unsigned char ip[4]; unsigned char ipx[10]; unsigned short port; } netadr_t; /* 0x14 */
void Netchan_Setup(void *chan, int sock, netadr_t adr, int player_slot, void *connection_status,
    int (*pfnGetFragmentSize)(void *)) W5O(Netchan_Setup); /* 0696A0 (ebx = chan) */
void NET_ClearLagData(void *list) W5O(NET_ClearLagData); /* 06BC20 (ebx = list) */
void CL_Disconnect(void);                 /* 028F20 */
int CL_GetFragmentSize(void *state);      /* 027280 */
void Q_strcat(char *dest, const char *src) W5O(Q_strcat); /* 03DB90 (ecx, edx) */
/* the demo player interface (viewdemo; 438A24) */
typedef struct IDemoPlayer_s IDemoPlayer;
typedef struct {
    void *pad0[15];
    void (FS_THISCALL *SetTimeScale)(IDemoPlayer *p, float scale);     /* +3C */
    void (FS_THISCALL *SetPaused)(IDemoPlayer *p, int paused);         /* +40 */
    void *pad1[17];
    int (FS_THISCALL *LoadGame)(IDemoPlayer *p, const char *name, int unk); /* +88: returns a bool */
} IDemoPlayerVtbl;
struct IDemoPlayer_s { const IDemoPlayerVtbl *vtbl; };
int COM_CheckParm(const char *parm) W5O(COM_CheckParm); /* 03F160 (edi = parm) */
cvar_t *Cvar_FindVar(const char *name) W5O(Cvar_FindVar);   /* 041F20 (w8 decompiled it: w5 tests keep the original) */
void Cvar_DirectSet(cvar_t *var, const char *value) W5O(Cvar_DirectSet); /* 041F90 */
void FS_FPrintf(FileHandle_t f, const char *fmt, ...); /* 0468A0 */
void Host_ShutdownServer(int crash) W5O(Host_ShutdownServer);      /* 05C9D0 */
void Q_memcpy(void *dest, const void *src, int count) W5O(Q_memcpy); /* 03DAA0 (eax, ecx, edx) */
void TextMessage_SetDemoMessage(const char *text, float fadein, float fadeout, float holdtime) W5O(TextMessage_SetDemoMessage); /* 0B0E00 (edx = text) */
#ifdef W19_DEFINES_CL_HudMessage   /* cl_main_w19.c defines it (its own symbol in the test image) */
void CL_HudMessage(const char *name);
#else
void CL_HudMessage(const char *name) W5O(CL_HudMessage); /* 02B710 (ecx = name) */
#endif
int Q_strncasecmp(const char *s1, const char *s2, int n) W5O(Q_strncasecmp); /* 03DC30 (ecx, edx, eax) */
typedef struct model_s model_t;
model_t *Mod_FindName(const char *name, int trackCRC) W5O(Mod_FindName); /* 048E40 (eax = name) */
model_t *Mod_LoadModel(model_t *mod, int crash, int trackCRC) W5O(Mod_LoadModel); /* 048F30 (eax = mod) */
int ModelFrameCount(model_t *mod) W5O(ModelFrameCount); /* 08BF20 (ecx = mod) */
void Sys_Error(const char *fmt, ...) W5O(Sys_Error); /* 0AC090 */
typedef struct mspriteframe_s { int width, height; } mspriteframe_t;  /* (first fields) */
typedef struct msprite_s msprite_t;
mspriteframe_t *R_GetSpriteFrame(msprite_t *psprite, int frame) W5O(R_GetSpriteFrame); /* 03B3A0 (esi, eax) */
void Draw_SpriteFrame(mspriteframe_t *f, const void *prc, int x, int y) W5O(Draw_SpriteFrame); /* 047470 (ecx, eax) */
void Draw_SpriteFrameHoles(mspriteframe_t *f, int x, int y, const void *prc); /* 047600 */
void Draw_SpriteFrameGeneric(mspriteframe_t *f, int width, int height, int x, int y, const void *prc, int src, int dst)
    W5O(Draw_SpriteFrameGeneric);         /* 047670 (esi, eax, ecx): width/height are stored into the frame first */
void Draw_EnableScissor(int x, int y, int w, int h) W5O(Draw_EnableScissor); /* 0472B0 (eax, esi, edi, ebx) */
void Mod_UnloadSpriteTextures(model_t *mod) W5O(Mod_UnloadSpriteTextures); /* 04B140 (ebx) */
char *strstr(const char *s, const char *sub);
void Host_EndGame(const char *fmt, ...) W5O(Host_EndGame);  /* 05BC40 */
int V_ScreenFade(const char *name, int size, void *buf); /* 0B6500: the ScreenFade user message */
#endif
