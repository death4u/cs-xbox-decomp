/* r_w36.h - the engine renderer, continued (agent w36): decal clipping and drawing, lightmap building, gl_warp.c,
 * screen, view, particles, client studio rendering.  Builds on r_w22.h, r_w25.h, r_w28.h, r_w31.h. */
#ifndef R_W36_H
#define R_W36_H
#include "w36_test_redirect.h"
#include "r_w31.h"

/* ---- decals: clipping to the decal square and drawing ---- */
#define FDECAL_CLIPTEST 0x20        /* (r_w31.h's FDECAL_NOCLIP): clip test still to do */
#define FDECAL_UNCLIPPED 0x40       /* the clipped polygon is the whole decal square (HL's FDECAL_NOCLIP): cached */
#define MAX_DECALCLIPVERT 32
GLOBAL(float, g_DecalClipVerts[MAX_DECALCLIPVERT][VERTEXSIZE]);    /* 43A910 */
GLOBAL(float, g_DecalClipVerts2[MAX_DECALCLIPVERT][VERTEXSIZE]);   /* 43D3C0 */

#define D3DRS_POLYGONOFFSETZOFFSET 77
#define D3DRS_POLYGONOFFSETZSLOPESCALE 78
#define D3DRS_SOLIDOFFSETENABLE 81
/* ---- lightmaps (gl_rsurf.c) ---- */
#define MAXLIGHTMAPS 4
#define BLOCKLIGHTS_SIZE (18 * 18)
GLOBAL(int, blocklights[BLOCKLIGHTS_SIZE][4]);  /* 6E63A0: r g b sums per luxel (the 4th unused) */
GLOBAL(unsigned, g_dlightActive);           /* 6E88C0: mask of the dynamic lights that are lit (cl_w19.h) */
GLOBAL(int, lightgammatable[1024]);         /* 5E4340 (globals_w20.ld; w52: was named lineargammatable, which is 5E5340) */
GLOBAL(cvar_t, v_lightgamma);               /* 37A1AC (lightgamma) */
GLOBAL(float, filterColor[3]);              /* 3775E0 */
GLOBAL(float, filterBrightness);            /* 3775EC */
/* pow with the arguments as the original passes them to _CIpow (22EC8C): unrounded x87 values (as w20.h) */
double pow(double x, double y);
#if defined(DECOMP_TEST) && defined(XREAL_X87)
static __attribute__((noinline, unused)) xreal pow_x87_w36(xreal x, xreal y)
{
    xreal r;
    __asm__ volatile("call *%3" : "=t"(r) : "0"(y), "u"(x), "r"(0x22EC8C) : "st(1)", "ecx", "edx", "cc", "memory");
    return r;
}
#else
#define pow_x87_w36(x, y) pow((x), (y))
#endif

/* ---- gl_warp.c ---- */
#define SUBDIVIDE_SIZE 64.0f
GLOBAL(msurface_t *, warpface);             /* 6CE180 */
glpoly_t *AllocGLPoly(int numverts);                /* 0B34E0: a glpoly_t (0x14) and its vertices on the hunk */
double floor(double x);

/* ---- screen (gl_screen.c; Xbox: the texts are wide strings localised by the UI) ---- */
typedef unsigned short wchar16;
GLOBAL(char, scr_centerstring[128]);        /* 551CD8 */
GLOBAL(float, scr_centertime_start);        /* 6CE28C */
GLOBAL(float, scr_centertime_off);          /* 6CE280 */
GLOBAL(float, scr_centertime_value);        /* 37768C: scr_centertime.value */
GLOBAL(const wchar16 *, scr_centerstringW); /* 551CC4: the localised centre text */
GLOBAL(const wchar16 *, scr_centerstringW_prev);   /* 551CC8: the one before it, kept while they differ */
GLOBAL(wchar16, ui_radioName[32]);          /* 6CE3E0 */
GLOBAL(wchar16, ui_radioText[64]);          /* 6CE460 */
GLOBAL(float, ui_radioTime);                /* 551CCC */
GLOBAL(wchar16, ui_chatName[32]);           /* 6CE420 */
GLOBAL(wchar16, ui_chatText[112]);          /* 6CE300 */
GLOBAL(float, ui_chatTime);                 /* 551CD0 */
const wchar16 *UI_Localize(const char *text);       /* 0BB6A0 (ebx = text; second chat) */
const wchar16 *UI_LocalizeText(const char *text);   /* 0BA690 (second chat) */
wchar16 *wcscpy(wchar16 *to, const wchar16 *from);  /* 22D3B4 (CRT, 16-bit) */
int wcscmp(const wchar16 *a, const wchar16 *b);     /* 22D382 (CRT, 16-bit) */
char *strncpy(char *d, const char *s, unsigned n);
int swprintf(wchar16 *buf, const wchar16 *fmt, ...);   /* 22D313 (CRT, 16-bit) */
GLOBAL(float, scr_printspeed_value);        /* 3776B4: scr_printspeed.value */
GLOBAL(int, cl_intermission);               /* 74A27C */
GLOBAL(wchar16, scr_centerline[81]);        /* 43DF20: the line being drawn */
GLOBAL(unsigned char, g_bFontsLoaded);      /* 552049 */
GLOBAL(byte, g_FontMap[]);                  /* 553920: font number -> font (second chat) */
float XFont_DrawText(const wchar16 *text, int flags, float x, float y, int r, int g, int b, int a, int width, int bShadow);
                                                    /* 0BCBC0 (edi = text, ebx = flags) */
void LoadFonts(void);                               /* 0BC900 */
void **FontMap_Index(void *map, const int *key);    /* 0BCD60 (ecx = map, eax = key) */
int Font_GetTextExtent(void *font, const wchar16 *text, float *width, float *height, int firstLineOnly);
                                                    /* 0B96A0 (eax = text; callee pops) */
float XFont_TextWidth(int font, const wchar16 *text);   /* 0BCB40 (eax = font) */
void XFont_SetScale(int font, float scale);         /* 0BCD00 (eax = font) */
GLOBAL(double, host_frametime);             /* 6CE0E0 */
GLOBAL(int, scr_fullupdate);               /* 6CE240 */
GLOBAL(int, vid_recalc_refdef);             /* 6CE2CC */
GLOBAL(float, scr_viewsize_value);          /* 377660: scr_viewsize.value */
GLOBAL(int, sb_lines);                      /* 6CE284 */
GLOBAL(void *, r_refdef_vrect_pnext);       /* 6E7A30: r_refdef.vrect.pnext */
typedef struct { int x, y, width, height; void *pnext; } vrect5_t;   /* vrect_t with its pnext (r_w25.h's has 4 fields) */
GLOBAL(vrect5_t, scr_vrect);                /* 6CE260 */
void Cvar_SetValue(const char *name, float value);  /* 0421F0 */
GLOBAL(cvar_t, scr_viewsize);              /* 377654 */
GLOBAL(cvar_t, scr_showpause);              /* 377694 */
GLOBAL(cvar_t, scr_conspeed);               /* 37766C */
GLOBAL(cvar_t, scr_centertime);             /* 377680 */
GLOBAL(cvar_t, scr_printspeed);             /* 3776A8 */
GLOBAL(cvar_t, scr_graphheight);            /* 3776BC: graphheight */
GLOBAL(cvar_t, scr_connectmsg);             /* 3776E4 */
GLOBAL(cvar_t, scr_connectmsg1);            /* 3776F8 */
GLOBAL(cvar_t, scr_connectmsg2);            /* 37770C */
GLOBAL(int, scr_initialized);               /* 6CE40C */
void Cvar_RegisterVariable(cvar_t *var);            /* 0422A0 */
void Cmd_AddCommand(const char *name, void (*fn)(void));   /* 03C760 */
GLOBAL(int, cls_state);                    /* 7812E0 */
GLOBAL(int, cls_signon);                   /* 784800 */
GLOBAL(float, g_ggRestart);                /* 6CE408: (w5's name) scr_con_current */
GLOBAL(int, host_6CE288);                  /* 6CE288: (w15's name) scr_drawloading */
GLOBAL(int, host_6CE278);                  /* 6CE278: (w15's name) scr_disabled_for_loading */
GLOBAL(float, scr_disabled_time);          /* 6CE2F0 */
GLOBAL(byte, g_553ED8[]);                  /* 553ED8: the sound system object (w15) */
void S_StopAllSounds(void *p);                      /* 106380 (ebx = p) */
void SCR_UpdateScreen(int x);                       /* 055E10 */
void Draw_FillRGBA(int x, int y, int w, int h, int r, int g, int b, int a);   /* 0476C0 */
GLOBAL(int, key_dest_menu);                 /* 551DF0: the menu has the keys (w18) */

unsigned long GetTickCount(void);                   /* 200487 (XAPI) */
void *memcpy(void *d, const void *s, unsigned n);

/* ---- this module ---- */
void R_AddDynamicLights(msurface_t *surf);
void BoundPoly(int numverts, float *verts, vec3_t mins, vec3_t maxs);
void SubdividePolygon(int numverts, float *verts);
void GL_SubdivideSurface(msurface_t *fa);
void SCR_CenterPrint(const char *str);
void UI_SetRadioText(const char *name, const char *text);
void UI_SetChatText(const char *name, const char *text);
void SCR_DrawCenterLines(const wchar16 *str, int x, int y, int r, int g, int b, int a);
void SCR_DrawCenterString(void);
void SCR_DrawRadioText(void);
void SCR_DrawChatText(void);
void SCR_CheckDrawCenterString(void);
void SCR_CalcRefdef(void);
void SCR_SizeUp_f(void);
void SCR_SizeDown_f(void);
void SCR_ScreenShot_f(void);                        /* 055A90 */
void SCR_Init(void);
void SCR_BeginLoadingPlaque(void);
void SCR_TileClear(void);
int R_DecalClipInside(float *vert, int edge);
void R_DecalClipIntersect(float *one, float *two, int edge, float *out);
int R_DecalClipEdge(int edge, float *vert, int vertCount, float *out);
void R_DecalVertsLight(float *v, msurface_t *psurf, int vertCount);
float *R_DecalVertsClip(float *pOutVerts, decal_t *pdecal, msurface_t *psurf, texture_t *ptexture, int *pvertCount);
float *R_DecalVertsNoclip(decal_t *pdecal, msurface_t *psurf, texture_t *ptexture, int multitexture);
void R_DecalPoly(float *v, texture_t *ptexture, int vertCount);
void R_DecalMPoly(float *v, texture_t *ptexture, msurface_t *psurf, int vertCount);
#endif
