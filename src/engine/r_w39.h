/* r_w39.h - the engine renderer, continued (agent w39): SCR_UpdateScreen and the GL start-up (gl_vidnt.c / gl_screen.c),
 * TGA / sky loading, gl_rmain and gl_draw leftovers, particles, client studio rendering.
 * Builds on r_w22.h, r_w25.h, r_w28.h, r_w31.h, r_w36.h. */
#ifndef R_W39_H
#define R_W39_H
#include "w39_test_redirect.h"
#include "r_w36.h"

/* ---- SCR_UpdateScreen and its callees ---- */
#define ca_active 5
GLOBAL(int, g_551FC8);                      /* 551FC8: (w13's name) drawing blocked (a modal UI / video) */
GLOBAL(int, scr_skipupdate);                /* 6CE234 */
GLOBAL(int, scr_skiponeupdate);             /* 551D58: skip exactly one update */
GLOBAL(int, scr_copytop);                   /* 6CE290 */
GLOBAL(int, con_initialized);               /* 551904 */
typedef void (*w39_voidfunc_t)(void);
GLOBAL(w39_voidfunc_t, scr_preUpdateHook);  /* 43EB54 */
GLOBAL(w39_voidfunc_t, scr_postUpdateHook); /* 43EB58 */
GLOBAL(void *, g_pfnLauncher5EF674);        /* 5EF674: (w8's name) presents the frame (the launcher's swap buffers) */
GLOBAL(float, scr_lastUpdateTime);          /* 551CC0: Sys_FloatTime() after the last update */
GLOBAL(int, g_bUIPausesGame);               /* 551CBC */
GLOBAL(byte, g_GameSession[]);              /* 554208 (second chat: GameSession) */
GLOBAL(byte, g_XOnline5616D0[]);            /* 5616D0 (second chat: XOnline) */
int V_CheckGamma(void);                             /* 0B5960: 1 when v_gamma / v_texgamma / v_lightgamma / v_brightness changed */
void V_UpdatePalette(void);                         /* 0B5A00: the gamma ramps, when V_CheckGamma says so */
void DynamicGamma_BeginFrame(void);                 /* 0C21D0: cl_dynamicgamma: draw into the gamma render target (second chat) */
void DynamicGamma_EndFrame(void);                   /* 0C2210 */
void GL_Set2D(void);                                /* 058F70 */
void GL_Finish2D(void);                             /* 059060 */
void VGui_Paint(int full);                          /* 0B55E0 */
void Con_DrawConsole(void);                         /* 040B20: the console lines and its input line */
void UI_Frame(void);                                /* 0CD7D0: the Xbox UI's frame (second chat) */
void SCR_NetGraph(void);                            /* 06E4B0: net_graph ("in_graph", "%i/s") */
void SCR_DrawFPS(void);                             /* 06EB60: cl_showfps */
void GameSession_PollAddress(void *self);           /* 0F1270 (eax = self; second chat) */
int Live_Render(void *online);                      /* 0F4400 (ecx = online; second chat) */
int HUD_IsDrawn(void);                              /* 1A7480 (second chat) */
void Movie_Idle(void);                              /* 0C5E70 */
void GL_Bind(int texnum);                           /* 046900 (ecx = texnum) */
double Sys_FloatTime(void);                         /* 0AC240 */

/* ---- the connect message (scr_connectmsg, scr_connectmsg1, scr_connectmsg2) ---- */
GLOBAL(int, draw_font);                     /* 551960: the font Draw_String / Draw_StringLen use */
GLOBAL(float, draw_color[3]);               /* 372A08: Draw_String's colour (0..255) */
GLOBAL(float, draw_defaultColor[3]);        /* 372A14 */
int Draw_StringLen(const char *s);                  /* 0469C0 (edx = s) */
void Draw_UpdateConColor(void);                     /* 046F40: draw_defaultColor from the con_color cvar ("r g b"), once a second */

/* ---- the GL start-up (gl_vidnt.c) ---- */
typedef struct { int left, top, right, bottom; } w39_rect_t;
GLOBAL(w39_rect_t, window_rect);            /* 6CE210 */
GLOBAL(int, vid_width);                     /* 6CE2BC: vid.width */
GLOBAL(int, vid_height);                    /* 6CE2C0: vid.height */
GLOBAL(int, vid_conwidth);                  /* 6CE2D8: vid.conwidth */
GLOBAL(int, vid_conheight);                 /* 6CE2DC: vid.conheight */
GLOBAL(void *, glw_log_fp);                 /* 6A8E20: the gl_log file (QGL) */
void FS_FPrintf(void *f, const char *fmt, ...);     /* 0468A0 */
GLOBAL(const char *, gl_vendor);            /* 6CE22C */
GLOBAL(const char *, gl_renderer);          /* 6CE224 */
GLOBAL(const char *, gl_version);           /* 6CE238 */
GLOBAL(const char *, gl_extensions);        /* 6CE228 */
typedef void *(QGLAPI *qwglGetProcAddress_t)(const char *name);
GLOBAL(qwglGetProcAddress_t, qwglGetProcAddress);   /* 6CE208 */
typedef int (QGLAPI *qwglMakeCurrent_t)(int dc, int rc);
GLOBAL(qwglMakeCurrent_t, qwglMakeCurrent);         /* 6CE23C */
typedef int (QGLAPI *qwglDeleteContext_t)(int rc);
GLOBAL(qwglDeleteContext_t, qwglDeleteContext);     /* 6CE230 */
GLOBAL(int, gl_texture1);                   /* 377794: TEXTURE1_SGIS (TEXTURE0_SGIS is r_w22.h's gl_texture0) */
GLOBAL(int, g_bATINPatch);                  /* 551990 */
GLOBAL(void *, qglPNTrianglesiATI);         /* 551D68 */
GLOBAL(int, gl_hwtype);                     /* 551D5C: the card GL_Config recognised (1 3Dfx, 2 riva128, 3..6, 10 TNT, 11 GeForce) */
GLOBAL(float, vid_d3d_value);               /* 37777C: 1 = the Direct3D path (always on the Xbox) */
GLOBAL(int, g_bVideoMode);                  /* 551D60: (w8's name) the Direct3D mode is on */
GLOBAL(int, gfMiniDriver);                  /* 6CE1FC */
char *strstr(const char *s, const char *find);
char *strlwr(char *s);                              /* 22D3D0 (CRT _strlwr) */
void Cbuf_InsertText(const char *text);             /* 03B9D0 (eax = text) */
void GL_SelectTexture(int target);                  /* 046970 (esi = target) */
void D3D_InitDevice(void);                          /* 093F70 (second chat range) */
int XGL_CreateContext(int dc);                      /* 0720E0 (eax = dc): the Xbox GL layer's context */
int QGL_Init(const char *dllname, const char *cmdline);    /* 07ED30 */
void Sys_Error(const char *fmt, ...);               /* 0AC090 */
/* the IFileSystem slots VID_WriteBuffer and the TGA / sky loaders use (thiscall in the test build) */
#ifdef DECOMP_TEST
#define W39_THISCALL __attribute__((thiscall))
#else
#define W39_THISCALL
#endif
typedef struct w39_IFileSystem w39_IFileSystem;
typedef struct {
    void *pad0[11];
    void *(W39_THISCALL *Open)(w39_IFileSystem *fs, const char *name, const char *mode, const char *pathID);  /* +2C */
    void (W39_THISCALL *Close)(w39_IFileSystem *fs, void *file);                                            /* +30 */
    void *pad1[2];
    unsigned (W39_THISCALL *Size)(w39_IFileSystem *fs, void *file);                                         /* +3C */
    void *pad2[5];
    int (W39_THISCALL *Read)(w39_IFileSystem *fs, void *out, int size, void *file);                         /* +54 */
    int (W39_THISCALL *Write)(w39_IFileSystem *fs, const void *in, int size, void *file);                   /* +58 */
} w39_IFileSystemVtbl;
struct w39_IFileSystem { const w39_IFileSystemVtbl *vtbl; };
#define W39_FS ((w39_IFileSystem *)g_pFileSystem)   /* 438C28 (model_w10.h's IFileSystem has no Write slot) */
void *malloc(unsigned n);
void *memset(void *d, int c, unsigned n);
char *strcpy(char *to, const char *from);
int strcmp(const char *a, const char *b);
int Q_snprintf(char *buf, int size, const char *fmt, ...);  /* 22CB64 (CRT _snprintf) */
void COM_CreatePath(const char *path);              /* 03F450 (edi = path) */
void COM_WriteFile(const char *filename, void *data, int len);   /* 03F340 */
GLOBAL(char *, pr_strings);                 /* 3791EC */
typedef struct { float time, frametime, force_retouch; int mapname; } w39_globalvars_t;   /* (the head of globalvars_t) */
GLOBAL(w39_globalvars_t, gGlobalVariables); /* 63B000 */
void free(void *p);

/* ---- TGA loading (the sky boxes) ---- */
typedef struct {
    byte id_length, colormap_type, image_type;
    unsigned short colormap_index, colormap_length;
    byte colormap_size;
    unsigned short x_origin, y_origin, width, height;
    byte pixel_size, attributes;
} TargaHeader;                              /* (C layout: 0x14) */
GLOBAL(TargaHeader, targa_header);          /* 6CE1A0 */

/* ---- sky boxes ---- */
#define SKY_TEX 2500                        /* the GL texture numbers of the TGA sky sides (0x9C4 + side) */
GLOBAL(char, skyname[64]);                  /* 6A9544: the sky the map asks for (cl.levelname's sky) */
GLOBAL(const char *, skysuf[6]);            /* 377BC0: "rt" "bk" "lf" "ft" "up" "dn" */
GLOBAL(int, skytexnums[6]);                 /* 6CE1E0: the six sides' textures, -1 = not loaded */
GLOBAL(float, gl_palette_tex_value);        /* 3729A4: gl_palette_tex.value */
void GL_ResetReservedPaletteSlots(void);            /* 0487E0 (w10) */

/* ---- this module ---- */
int Draw_String(int x, int y, const char *str);
void R_LoadSkys(void);
int LoadTGA(const char *name, byte *targa_rgba, int bufferSize, int *width, int *height);
void GLimp_LogNewFrame(void);
void CheckMultiTextureExtensions(void);
void CheckATINPatchExtensions(void);
void GL_Config(void);
void GL_Init(void);
int GL_SetMode(int mainwindow, int *pmaindc, int *pbaseRC, const char *pszDriver, const char *pszCmdLine);
void VID_WriteBuffer(const char *filename);
void SCR_UpdateScreen(int drawUI);
void Draw_FillBox(vrect_t *rect, const byte *color);
void SCR_DrawConnectMsg(void);
void GL_BeginRendering(int *x, int *y, int *width, int *height);
#endif
