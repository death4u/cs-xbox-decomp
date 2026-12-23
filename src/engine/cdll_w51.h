/* cdll_w51.h - the engine's client DLL interface (GoldSrc cdll_int.c / cl_enginefuncs of cl_game.c) (agent w51):
 * the cl_enginefunc_t entries 01BE90-01D340 and the ClientDLL_* callers 01C5D0-01CC10.
 * Each cl_enginefunc_t entry first calls its "engine destination" hook (g_engdstAddrs at 3784C0; every entry points
 * to an empty function 1141E0 by default) with pointers to its arguments. */
#ifndef CDLL_W51_H
#define CDLL_W51_H
#include "cl_demo_w5.h"
#include "w51_test_redirect.h"

typedef void (*w51_hook0_t)(void);
typedef void (*w51_hook1_t)(void *a);
typedef void (*w51_hook2_t)(void *a, void *b);
typedef void (*w51_hook3_t)(void *a, void *b, void *c);
/* g_engdstAddrs (cl_enginefunc_t of hooks, 3784C0); the Xbox table matches the PC one up to COM_FreeFile (+0x144) */
GLOBAL(w51_hook1_t, engdst_pfnGetScreenInfo);          /* 3784F0 */
GLOBAL(w51_hook3_t, engdst_pfnRegisterVariable);       /* 3784F8 */
GLOBAL(w51_hook1_t, engdst_pfnGetCvarFloat);           /* 3784FC */
GLOBAL(w51_hook1_t, engdst_pfnGetCvarString);          /* 378500 */
GLOBAL(w51_hook2_t, engdst_pfnAddCommand);             /* 378504 */
GLOBAL(w51_hook2_t, engdst_pfnHookUserMsg);            /* 378508 */
GLOBAL(w51_hook1_t, engdst_pfnServerCmd);              /* 37850C */
GLOBAL(w51_hook1_t, engdst_pfnClientCmd);              /* 378510 */
GLOBAL(w51_hook2_t, engdst_pfnGetPlayerInfo);          /* 378514 */
GLOBAL(w51_hook2_t, engdst_pfnPlaySoundByName);        /* 378518 */
GLOBAL(w51_hook2_t, engdst_pfnPlaySoundByIndex);       /* 37851C */
GLOBAL(w51_hook3_t, engdst_pfnDrawConsoleStringLen);   /* 378534 */
GLOBAL(w51_hook1_t, engdst_pfnConsolePrint);           /* 378538 (CenterPrint calls it too) */
GLOBAL(w51_hook0_t, engdst_GetWindowCenterX);          /* 378540 */
GLOBAL(w51_hook0_t, engdst_GetWindowCenterY);          /* 378544 */
GLOBAL(w51_hook1_t, engdst_GetViewAngles);             /* 378548 */
GLOBAL(w51_hook1_t, engdst_SetViewAngles);             /* 37854C */
GLOBAL(w51_hook0_t, engdst_GetMaxClients);             /* 378550 */
GLOBAL(w51_hook1_t, engdst_PhysInfo_ValueForKey);      /* 378570 */
GLOBAL(w51_hook1_t, engdst_ServerInfo_ValueForKey);    /* 378574 */
GLOBAL(w51_hook2_t, engdst_GetMousePosition);          /* 378584 */
GLOBAL(w51_hook0_t, engdst_IsNoClipping);              /* 378588 */
GLOBAL(w51_hook0_t, engdst_GetLocalPlayer);            /* 37858C */
GLOBAL(w51_hook0_t, engdst_GetViewModel);              /* 378590 */
GLOBAL(w51_hook1_t, engdst_GetEntityByIndex);          /* 378594 */
GLOBAL(w51_hook0_t, engdst_GetClientTime);             /* 378598 */
GLOBAL(w51_hook3_t, engdst_pfnPlaySoundByNameAtLocation); /* 3785BC */
GLOBAL(w51_hook2_t, engdst_COM_ParseFile);             /* 378600 */
GLOBAL(w51_hook1_t, engdst_pfnServerCmdUnreliable);    /* 378644 */

/* hlsdk SCREENINFO (0x214) */
typedef struct { int iSize, iWidth, iHeight, iFlags, iCharHeight; short charWidths[256]; } w51_screeninfo_t;
/* hlsdk hud_player_info_t */
typedef struct {
    char *name;                 /* 00 */
    short ping;                 /* 04 */
    unsigned char thisplayer;   /* 06 */
    unsigned char spectator;    /* 07 */
    unsigned char packetloss;   /* 08 */
    char *model;                /* 0C */
    short topcolor;             /* 10 */
    short bottomcolor;          /* 12 */
} w51_hud_player_info_t;
/* the client's player_info_t (0x24C, cl.players at 7791F0) as far as used here */
typedef struct {
    int userid;                 /* 000 */
    char userinfo[0x100];       /* 004 */
    char name[0x20];            /* 104 */
    int spectator;              /* 124 */
    int ping;                   /* 128 */
    int packet_loss;            /* 12C */
    char model[0x40];           /* 130 */
    int topcolor;               /* 170 */
    int bottomcolor;            /* 174 */
    unsigned char rest[0x24C - 0x178];
} w51_player_info_t;
/* a client user message hook (malloc'ed list at 5518AC, linked through +0x18) */
typedef struct w51_usermsg_s { int number, size; char name[16]; struct w51_usermsg_s *next; void *pfn; } w51_usermsg_t;

GLOBAL(int, vid_width);                    /* 6CE2BC */
GLOBAL(int, vid_height);                   /* 6CE2C0 */
GLOBAL(int, window_center_x);              /* 6CE220 */
GLOBAL(int, window_center_y);              /* 6CE204 */
GLOBAL(int, g_nZoneAllocs);                /* 552318 */
GLOBAL(int, cl_maxclients);                /* 778A5C */
GLOBAL(int, cl_playernum);                 /* 771224 */
GLOBAL(int, cl_viewentity);                /* 778A64 */
GLOBAL(w51_player_info_t, w51_cl_players[32]); /* 7791F0 */
GLOBAL(void *, cl_sound_precache[0x201]);  /* 772A2C */
GLOBAL(int, sound_started);                /* 5526B4 */
GLOBAL(float, w51_cl_paused_f);            /* 37B100: a float cvar value; sounds are started only while it is 0 */
GLOBAL(float, r_origin[3]);                /* 6E7FD0 */
GLOBAL(float, cl_viewangles[3]);           /* 74A120 */
GLOBAL(char, cls_physinfo[]);              /* 785650 */
GLOBAL(char, cl_serverinfo[]);             /* 749E58 */
GLOBAL(int, cl_parsecountmod);             /* 74A064 */
GLOBAL(unsigned char, w51_cl_frames_pm[]); /* 74A2C0: cl.frames[].playerstate[].movetype, as the original indexes it */
GLOBAL(unsigned char *, cl_entities);      /* 551890 (cl_entity_t, 0x74C each) */
GLOBAL(int, cl_max_edicts);                /* 749D40 */
GLOBAL(unsigned char, cl_viewent[]);       /* 778A78 */
GLOBAL(double, cl_time);                   /* 74A290 */
GLOBAL(double, cl_oldtime);                /* 74A298 */
GLOBAL(float, w51_gravity);                /* 379A04 (sv_gravity's value) */
GLOBAL(char, eng_com_token[]);             /* 747DC0 */
GLOBAL(char, cls_netchan_message[]);       /* 781344 (sizebuf_t) */
GLOBAL(char, cls_datagram[]);              /* 783808 (sizebuf_t) */
GLOBAL(char, g_bFontsLoaded);              /* 552049 */
GLOBAL(char, g_FontMap[]);                 /* 553920 */

/* callees (original addresses; register arguments in the comments) */
void Mem_DPrintf(int level, const char *fmt, ...);                  /* 0C8690 (ecx = level) */
void *malloc(size_t n);
void Cvar_RegisterVariable(cvar_t *var);                            /* 0422A0 */
void Cmd_AddMallocCommand(const char *name, void (*fn)(void), int flags); /* 03C8C0 (edi = name) */
void Cmd_TokenizeString(char *text);                                /* 03C620 (eax = text) */
int Cmd_ForwardToServerInternal(void *pBuf);                        /* 03CB30 (ebx = pBuf) */
int HookServerMsg(const char *name, void *pfn);                     /* 02C690 */
int Draw_GetCharWidths(short *widths);                              /* 046A00 (edx = widths): the console font's widths, returns its height */
void *S_FindName(const char *name, int *pfInCache);                 /* 100CF0 */
void S_StartDynamicSound(int entnum, int entchannel, const char *name, const float *origin, float volume, float attenuation, int pitch, int positional); /* 100F10 (ecx = origin) */
void SCR_CenterPrint(const char *str);                              /* 055180 (esi = str) */
char *Info_ValueForKey(const char *s, const char *key);             /* 065290 */
char *eng_COM_Parse(char *data);                                    /* 03EF80 (eax) */
const unsigned short *UI_Localize(const char *text);                /* 0BB6A0 (ebx = text) */
void LoadFonts(void);                                               /* 0BC900 */
void **FontMap_Index(void *map, const int *key);                    /* 0BCD60 (ecx = map, eax = key) */
int Font_GetTextExtent(void *font, const unsigned short *text, float *width, float *height, int firstLineOnly); /* 0B96A0 (eax = text) */

w51_usermsg_t *w51_FindUserMsg(void);
int pfnGetScreenInfo(w51_screeninfo_t *pscrinfo);                   /* 01BE90 */
cvar_t *pfnRegisterVariable(const char *name, const char *value, int flags); /* 01BEF0 */
float pfnGetCvarFloat(const char *name);                            /* 01BF70 */
char *pfnGetCvarString(const char *name);                           /* 01BFA0 */
int pfnAddCommand(const char *name, void (*fn)(void));              /* 01BFD0 */
int pfnServerCmd(const char *cmd);                                  /* 01C000 */
int pfnServerCmdUnreliable(const char *cmd);                        /* 01C070 */
int pfnClientCmd(const char *cmd);                                  /* 01C0E0 */
int pfnHookUserMsg(const char *name, void *pfn);                    /* 01C120 */
void pfnGetPlayerInfo(int ent_num, w51_hud_player_info_t *pinfo);   /* 01C180 */
void pfnPlaySoundByNameEx(const char *name, float volume, int positional);  /* 01C2A0 */
void pfnPlaySoundByIndexEx(int index, float volume, int positional);       /* 01C350 */
void pfnPlaySoundByName(const char *name, float volume);           /* 01C3E0 */
void pfnPlaySoundByIndex(int index, float volume);                 /* 01C400 */
void pfnPlaySoundByNameAtLocation(const char *name, float volume, float *origin); /* 01C420 */
void pfnDrawConsoleStringLen(const char *string, int *length, int *height); /* 01C4D0 */
void pfnConsolePrint(const char *string);                           /* 01C590 */
void pfnCenterPrint(const char *string);                            /* 01C5B0 */
char *COM_ParseFile(char *data, char *token);                       /* 01CDD0 */
int GetWindowCenterX(void);                                         /* 01D160 */
int GetWindowCenterY(void);                                         /* 01D170 */
void GetViewAngles(float *va);                                      /* 01D180 */
void SetViewAngles(float *va);                                      /* 01D1C0 */
int GetMaxClients(void);                                            /* 01D1F0 */
char *PhysInfo_ValueForKey(const char *key);                        /* 01D200 */
char *ServerInfo_ValueForKey(const char *key);                      /* 01D220 */
void GetMousePosition(int *mx, int *my);                            /* 01D240 */
int IsNoClipping(void);                                             /* 01D270 */
void *GetLocalPlayer(void);                                         /* 01D2B0 */
void *GetViewModel(void);                                           /* 01D2E0 */
void *GetEntityByIndex(int idx);                                    /* 01D2F0 */
double GetClientTime(void);                                         /* 01D320 (returns cl.time unrounded in st0) */
double hudGetClientOldTime(void);                                   /* 01D330 */
float hudGetServerGravityValue(void);                               /* 01D340 */
#endif
