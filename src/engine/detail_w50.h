/* detail_w50.h - DetailTexture.cpp of the Xbox build (agent w50): the detail textures of the world textures (a second
 * texture modulated over the base texture, stage 2, coordinates scaled by the stage's texture matrix) and the game-mode
 * helpers next to it.  The texture stage writes are the XDK's inline SetTextureStageState / SetTransform; the GXM layer
 * replaces DT_EnableTextureStage, DT_ClearRenderState and XGL_PushTexCoord2. */
#ifndef DETAIL_W50_H
#define DETAIL_W50_H
#include "w50_test_redirect.h"
#include "xgl_w46.h"
#include "mstring_w12.h"

typedef struct { const char *name; const char *string; int flags; float value; void *next; } w50_cvar_t;

/* one detail texture entry (DetailTexture_LoadMap): which world texture, which detail texture and its repeat rate */
typedef struct {
    msvc_string texture;        /* 00: world texture name */
    msvc_string detail;         /* 1C: detail texture name */
    float scaleS, scaleT;       /* 38 */
    int texnum;                 /* 40: GL texture of the world texture */
    int detailTexnum;           /* 44: xgl texture slot of the detail texture */
} detailtex_t;

/* map<int, detailtex_t *> (key: the world texture's GL texture number), node 0x18 */
typedef struct dtmap_node_s {
    struct dtmap_node_s *left, *parent, *right;   /* 00 */
    int key;                                      /* 0C */
    detailtex_t *val;                             /* 10 */
    char color, isnil;                            /* 14 */
} dtmap_node;
typedef struct { void *alval; dtmap_node *head; unsigned size; } dtmap;

GLOBAL(dtmap, g_detailTextureMap);            /* 552F50 */
GLOBAL(void *, g_defaultDetailTexture);       /* 3A97D0: the grey detail texture (DetailTexture_CreateDefault) */
GLOBAL(w50_cvar_t, r_detailtextures);         /* 377410 */
GLOBAL(unsigned char, g_detailTextureBound);  /* 551810: stage 2 set up for a detail texture */
GLOBAL(int, g_detailTextureLast);             /* 371174: texture the detail texture was bound for, -1 none */
GLOBAL(int, g_fOnlineGame);                   /* 552084 */
GLOBAL(int, g_fLinkGame);                     /* 552080 */
GLOBAL(int, g_iGameMode);                     /* 5259E0: 2 training, 3 single player */

#define D3DTSS_MAXMIPLEVEL 7
#define D3DTSS_TEXTURETRANSFORMFLAGS 0x15
#define D3DTTFF_COUNT2 2
#define D3DTOP_DISABLE 1
#define D3DTOP_SELECTARG1 2
#define D3DTOP_MODULATE2X 5
#define D3DTA_CURRENT 1
#define D3DTA_TEXTURE 2
#define D3DTADDRESS_WRAP 1
#define D3DTEXF_LINEAR 2
#define D3DTEXF_ANISOTROPIC 3
#define D3DTS_TEXTURE2 4
#define D3DDEVICE_TEXTURE(dev, stage) (*(DWORD **)((char *)(dev) + 0xF88 + 4 * (stage)))   /* SetTexture's texture per stage */
#define NV097_SET_TEXCOORD2_2F 0x818D8          /* SET_VERTEX_DATA2F_M(11): stage 2's coordinate of the next vertex */
#ifdef DECOMP_TEST
#define D3DResource_AddRef c2o_D3DResource_AddRef   /* tools/gen_c2.py's entry point (library code has no weak alias) */
#endif
int D3DResource_AddRef(void *resource);       /* 307F90 (stdcall) */

void XGL_PushTexCoord2(float s, float t);
void DT_SetTextureCoordinates(float s, float t);                                   /* 014340 */
void DT_EnableTextureStage(void);                                                  /* 014380 */
void DT_ClearRenderState(void);                                                    /* 014430 */
void DT_ResetTextureStage(void);                                                   /* 014430 (chat2's name) */
int DT_BindDetailTexture(int texnum);                                              /* 014530 */
void *DetailTexture_Find(int texture, float *scaleS, float *scaleT);               /* 0146C0 */
int DT_SetRenderState(int texnum);                                                 /* 014750 */
void *DT_GetDetailTexture(int texnum, float *scaleS, float *scaleT);               /* 014780 */
dtmap_node **DTMap_Find(dtmap *m, dtmap_node **result, const int *key);            /* 0147F0 */
int Xbox_IsSinglePlayer(void);                                                     /* 014EA0 */
int Xbox_IsTraining(void);                                                         /* 014ED0 */
#endif
