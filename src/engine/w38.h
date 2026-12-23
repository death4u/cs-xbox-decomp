/* w38.h - agent w38: the rest of hashpak.c, host.c leftovers, 0x012000-0x024000 / 0x03B000-0x047000 leftovers.
 * Builds on w34's header (w8 / w14 / w20 / w26 / w32 / w34 types). */
#ifndef W38_H
#define W38_H
#include "w34.h"
#include "w38_test_redirect.h"   /* last: undoes earlier redirects of the functions w38 defines */

/* Q_strcasecmp as the compiler inlines it (Q_strncasecmp(s1, s2, 99999)) */
static inline int Q_stricmp_w38(const char *s1, const char *s2)
{
    int n = 99999, c1, c2;
    do {
        c1 = *s1++;
        c2 = *s2++;
        n--;
        if (c1 != c2) {
            if (c1 >= 'a' && c1 <= 'z')
                c1 -= 'a' - 'A';
            if (c2 >= 'a' && c2 <= 'z')
                c2 -= 'a' - 'A';
            if (c1 != c2)
                return -1;
        }
        if (!c1)
            return 0;
    } while (n);
    return 0;
}

void *Mem_ZeroMalloc(int size);                            /* 0C9170 (eax = size) */
/* COM_FixSlashes, inlined: '/' -> '\\' */
static inline void COM_FixSlashes_hpk_w38(char *pname)
{
    for (; *pname; pname++)
        if (*pname == '/')
            *pname = '\\';
}
/* Cmd_Argv as the compiler inlines it */
static inline char *Cmd_Argv_w38(unsigned int arg)
{
    g_pfnCmdArgvHook(&arg);
    return arg < cmd_argc ? cmd_argv[arg] : cmd_null_string;
}
void COM_FileBase(const char *in, char *out);              /* 03EED0 (edi = in, ebx = out) */
int Q_atoi(const char *str);                               /* 03DC80 (edx = str) */
int Q_strncasecmp(const char *s1, const char *s2, int n);  /* 03DC30 (ecx, edx, eax = n) */
void COM_FixSlashes(char *pname);                          /* 03F430 (eax = pname) */
void COM_CreatePath(char *path);                           /* 03F450 (edi = path) */
static inline unsigned int Cmd_Argc_w38(void) { g_pfnCmdArgcHook(); return cmd_argc; }   /* Cmd_Argc, inlined */
/* originals declared by earlier headers, again under w38's test redirect */
void HPAK_FlushHostQueue(void);                            /* 0596E0 */
char *Cmd_Argv(unsigned int arg);                          /* 03C5E0 */
int HPAK_FindResource(w34_hpakdir_t *pDir, const byte *hash, w34_resource_t *pResourceEntry);   /* 059490 (eax = pDir, edx = hash) */

/* host.c: Host_Shutdown */
GLOBAL(int, host_shutdown_isdown);                         /* 551D94 (Host_Shutdown's static isdown) */
GLOBAL(int, draw_menu_inited);                             /* 551938 (Draw_Shutdown: the menu wad is loaded) */
GLOBAL(w20_cachewad_t *, menu_wad);                        /* 551934 */
typedef struct { int loaded; byte pad[0x2C]; } w38_wadlist_t;   /* wadlist_t (0x30) */
GLOBAL(w38_wadlist_t, wads_w38[2]);                        /* 525610 (W_Shutdown's wads) */
typedef void (*w38_authclearfn_t)(void *state);
GLOBAL(w38_authclearfn_t, g_pfnAuthStateClear);            /* 5EF138 (the hook Auth_ClearState calls) */
GLOBAL(byte, g_authState[0x38]);                           /* 5E13A0 */
#define g_5E13E0 auth_clients
extern int auth_clients[];                              /* 5E13E0: 128 more 0x38-byte auth states */
typedef void (*w38_voidfn_t)(void);
GLOBAL(w38_voidfn_t, g_pfnShutdown5EF12C);                 /* 5EF12C (called on a dedicated server's shutdown) */
GLOBAL(char *, wadpath);                                   /* 551980 */
GLOBAL(char *, keybindings[256]);                          /* 6CABE0 */
GLOBAL(double, cl_time);                                   /* 74A290 */
GLOBAL(int, cls_state);                                    /* 7812E0 */
GLOBAL(void *, g_moved_edict);                             /* 5EF7A8 */
GLOBAL(void *, g_moved_from);                              /* 5EF7AC */
int printf(const char *fmt, ...);
void Host_WriteConfiguration(void);                        /* 05BFF0 */
void Log_Printf(const char *fmt, ...);                     /* 094090 */
void Voice_Deinit(void);                                   /* 101EB0 */
void ClientDLL_Shutdown(void);                             /* 01CA40 */
void Cmd_RemoveMallocedCommands(int flag);                 /* 03C990 (ebx = flag) */
void SV_ClearFrames(void *frames);                         /* 0956E0 */
void SV_Shutdown(void);                                    /* 0A2780 */
void NET_Shutdown(void);                                   /* 06D710 */
void S_Shutdown(void);                                     /* 0B5340 */
void ReleaseEntityDlls(void);                              /* 0ACD30 */
void CL_ShutDownClientStatic(void);                        /* 0290F0 */
void Draw_FreeWad(w20_cachewad_t *wad);                    /* 043050 (esi = wad) */
void CL_Shutdown(void);                                    /* 02B7D0 */
void DELTA_ClearEncoders(void);                            /* 044F60 */
void DELTA_ClearDefinitions(void);                         /* 045770 */
void DELTA_ClearRegistrations(void);                       /* 046000 */
void Host_Shutdown(void);                                  /* 05DDA0 */

/* 065130: the crosshair after the view (VGui_ViewportPaintBackground) */
GLOBAL(int, crosshair_enable_37811C);                      /* 37811C (1) */
GLOBAL(int, crosshair_drawn_6CE290);                       /* 6CE290 */
typedef struct { int x, y, width, height; } w38_vrect_t;
GLOBAL(w38_vrect_t, scr_vrect_w38);                        /* 6CE260 scr_vrect */
GLOBAL(float, g_ggRestart);                                /* 6CE408 */
GLOBAL(unsigned int, vid_height);                          /* 6CE2C0 */
GLOBAL(float, cl_crosshairangle[3]);                       /* 74A138 */
GLOBAL(vec3_t, r_refdef_viewangles);                       /* 6E7A9C */
GLOBAL(vec3_t, r_origin);                                  /* 6E7FD0 */
void AngleVectors(const float *angles, float *forward, float *right, float *up);   /* 067330 */
void ScreenTransform(const float *point, float *screen);   /* 087D20 (eax = point, ecx = screen) */
void DrawCrosshair(int x, int y);                          /* 022AB0 (ecx = x, eax = y) */
void V_DrawCrosshair(void);                                /* 065130 */

/* cmodel.c: CM_CalcPAS (the Xbox build first looks for a precomputed D:\cstrike\<map>.pas in the language archive) */
#include "../xfile/sxwad_w9.h"
GLOBAL(sxwad_t **, g_pLangFile);                           /* 552744 */
GLOBAL(int, gPVSRowBytes);                                 /* 4257F0 */
typedef struct { byte pad[0x24]; byte *compressed_vis; byte pad2[0x14]; } w38_mleaf_t;   /* mleaf_t (0x3C) */
typedef struct { char name[64]; byte pad[0x48]; int numleafs; w38_mleaf_t *leafs; } w38_model_t;   /* model_t: +88, +8C */
void CM_DecompressPVS(const byte *in, byte *decompressed, int byteCount);   /* 03CFA0 (ecx = in, edx = byteCount) */
void CM_CalcPAS(w38_model_t *pModel);                      /* 03D040 */

/* delta.c: the lists freed at shutdown (own minimal views of delta_w29.h's types) */
typedef struct w38_delta_encoder_s { struct w38_delta_encoder_s *next; char *name; void *conditionalencode; } w38_delta_encoder_t;
typedef struct { int fieldType; char fieldName[32]; byte pad[0x14]; short flags; short pad2; int sendcount, receivedcount; } w38_delta_desc_t;   /* 0x44 */
typedef struct { int dynamic, fieldCount; char conditionalencodename[32]; void *conditionalencode; w38_delta_desc_t *pdd; } w38_delta_t;
#define W38_FDT_MARK 1
w38_delta_desc_t *DELTA_FindField(w38_delta_t *pFields, const char *pszField);   /* 043DA0 (eax = pFields) */
void DELTA_SetField(w38_delta_t *pFields, const char *fieldname);      /* 043F00 */
void DELTA_UnsetField(w38_delta_t *pFields, const char *fieldname);    /* 043F20 */
void DELTA_SetFieldByIndex(w38_delta_t *pFields, int fieldNumber);     /* 043F40 */
void DELTA_UnsetFieldByIndex(w38_delta_t *pFields, int fieldNumber);   /* 043F60 */
typedef struct w38_delta_registry_s { struct w38_delta_registry_s *next; char *name; w38_delta_t *pdesc; } w38_delta_registry_t;
GLOBAL(w38_delta_encoder_t *, g_encoders);                 /* 551940 */
GLOBAL(w38_delta_registry_t *, g_deltaregistry);           /* 551944 */

/* crc.c */
GLOBAL(const unsigned int, crc32table[256]);               /* 328BD8 */
void CRC32_Init(unsigned int *pulCRC);                     /* 040EE0 */
unsigned int CRC32_Final(unsigned int pulCRC);             /* 040EF0 */
void CRC32_ProcessByte(unsigned int *pulCRC, unsigned char ch);   /* 040F00 */

/* cl_events / event_api_t: the client DLL's event callbacks */
GLOBAL(int, cl_nummodels);                                 /* 772A28 */
GLOBAL(int, cl_usehull);                                   /* 74A26C */
GLOBAL(float, cl_viewheight[3]);                           /* 74A238 */
GLOBAL(int, cl_playernum);                                 /* 771224 */
GLOBAL(float, cl_weaponstarttime);                         /* 7791E0 */
GLOBAL(int, cl_weaponsequence);                            /* 7791E4 */
GLOBAL(byte, cl_viewent_body[4]);                          /* 778CAE cl.viewent.curstate.body (unaligned) */
#define W38_PM_NUMPHYSENT(pm) (*(int *)((byte *)(pm) + 0x240))
#define W38_PM_PHYSENT(pm, i) ((byte *)(pm) + 0x244 + 0xD4 * (i))   /* physent_t (0xD4), info at +50 */
#define W38_PM_USEHULL(pm) (*(int *)((byte *)(pm) + 0xBC))
void EV_PlaySound(int ent, float *origin, int channel, const char *sample, float volume, float attenuation, int fFlags, int pitch);   /* 046290 */
void CL_SetUpPlayerPrediction(int bIncludeLocalClient);    /* 025EC0 */
void EV_StopSound(int ent, int channel, const char *sample);   /* 046360 */
int EV_FindModelIndex(const char *pmodel);                 /* 046390 */
int EV_LocalPlayerDucking(void);                           /* 0463E0 */
void EV_LocalPlayerViewheight(float *viewheight);          /* 0463F0 */
void EV_LocalPlayerBounds(int hull, float *mins, float *maxs);   /* 046410 */
int EV_IndexFromTrace(void *pTrace);                       /* 046470 */
void *EV_GetPhysent(int idx);                              /* 046490 */
void EV_SetUpPlayerPrediction(int dopred, int bIncludeLocalClient);   /* 0464C0 */
void EV_SetTraceHull(int hull);                            /* 0464D0 */
int EV_IsLocalEngine(int playernum);                             /* 046550 */
void EV_WeaponAnimation(int sequence, int body);           /* 046570 */

/* hashpak.c */
#define W38_HPAK_MAX_ENTRIES 0x8000
GLOBAL(w34_hpakdir_t, hash_pack_dir);                      /* 551D74 */
void MD5Init(w34_md5ctx_t *ctx);                           /* 0411F0 (eax = ctx) */
void MD5Update(w34_md5ctx_t *ctx, const byte *data, unsigned int len);   /* 041220 (eax = data) */
void MD5Final(byte digest[16], w34_md5ctx_t *ctx);         /* 041320 (eax = digest, ebx = ctx) */
char *MD5_Print(const byte *hash);                         /* 041E30 (ebx = hash) */
void Q_memset(void *dest, int fill, int count);            /* 03DA50 (edx, eax, ecx) */
void COM_CopyFileChunk(w20_FileHandle_t dst, w20_FileHandle_t src, int nSize);   /* 03F6F0 (ebx = dst, edi = src) */
void HPAK_CreatePak(const char *pakname, w34_resource_t *pResource, void *pData, w20_FileHandle_t fpSource);   /* 05ABA0 */
int HPAK_GetDataPointer(const char *pakname, w34_resource_t *pResource, byte **pbuffer, int *bufsize);
void HPAK_RemoveLump(const char *pakname, w34_resource_t *pResource);
int HPAK_ResourceForIndex(int index, const char *pakname, w34_resource_t *pResource);   /* 05A380 (ecx = index) */
void HPAK_Extract_f(void);                                 /* 05B580 */
void HPAK_Validate_f(void);                                /* 05B0F0 */
void HPAK_Remove_f(void);                                  /* 05AFB0 */
void HPAK_List_f(void);                                    /* 05A880 */
int HPAK_ResourceForHash(const char *pakname, const byte *hash, w34_resource_t *pResourceEntry);
#endif
