/* view_c2.h - the player's view: gamma tables, screen shake and fade, the parameters of the client DLL's view code (GoldSrc view.c) */
#ifndef ENGINE_VIEW_C2_H
#define ENGINE_VIEW_C2_H
#include "cl_w15.h"
#ifndef NULL
#define NULL ((void *)0)
#endif
typedef struct {
    float time, duration, amplitude, frequency;
    float nextShake;
    vec3_t offset;
    float angle;
    vec3_t appliedOffset;
    float appliedAngle;
} screenshake_t;
typedef struct { unsigned short amplitude, duration, frequency; } ScreenShake;         /* the user messages (hlsdk engine/shake.h) */
#define FFADE_OUT 1           /* fade to the colour, not from it */
#define FFADE_STAYOUT 4       /* and stay there */
#define FFADE_LONGFADE 0x10
typedef struct {
    float fadeSpeed, fadeEnd, fadeTotalEnd, fadeReset;
    byte fader, fadeg, fadeb, fadealpha;
    int fadeFlags;
} clientfade_t;
GLOBAL(screenshake_t, gVShake);                  /* 5E32E0 */
GLOBAL(clientfade_t, cl_sf);                     /* 74A244: cl.sf (hlsdk screenfade_t; cl_demo_w5.h calls the message by that name) */
int V_CheckGamma(void);
void V_UpdatePalette(void);
void V_SetRefParams(ref_params_t *pRefParams);
void V_GetRefParams(const ref_params_t *pRefParams);
void V_RenderView(void);
void V_CalcShake(void);
void V_ApplyShake(float *origin, float *angles, float factor);
int V_ScreenShake(const char *pszName, int iSize, void *pbuf);
int V_FadeAlpha(void);
void V_InitLevel(void);
#endif
