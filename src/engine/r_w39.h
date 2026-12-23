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
int Draw_String(int x, int y, const char *str);

/* ---- the GL start-up (gl_vidnt.c) ---- */
typedef struct { int left, top, right, bottom; } w39_rect_t;
GLOBAL(w39_rect_t, window_rect);            /* 6CE210 */
GLOBAL(int, vid_width);                     /* 6CE2BC: vid.width */
GLOBAL(int, vid_height);                    /* 6CE2C0: vid.height */
GLOBAL(int, vid_conwidth);                  /* 6CE2D8: vid.conwidth */
GLOBAL(int, vid_conheight);                 /* 6CE2DC: vid.conheight */
GLOBAL(void *, glw_log_fp);                 /* 6A8E20: the gl_log file (QGL) */
void FS_FPrintf(void *f, const char *fmt, ...);     /* 0468A0 */

/* ---- this module ---- */
void GLimp_LogNewFrame(void);
void SCR_UpdateScreen(int drawUI);
void Draw_FillBox(vrect_t *rect, const byte *color);
void SCR_DrawConnectMsg(void);
void GL_BeginRendering(int *x, int *y, int *width, int *height);
#endif
