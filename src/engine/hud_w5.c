/* hud_w5.c - client engine functions for the HUD: filters, crosshair, sprites (GoldSrc cl_game.c; decompiled from
 * default.xbe).  Each cl_enginefunc_t entry first calls its "engine destination" hook (g_engdstAddrs, empty by
 * default) with pointers to its arguments. */
#include "cl_demo_w5.h"

typedef void (*hook1_t)(void *a);
typedef void (*hook3_t)(void *a, void *b, void *c);
typedef void (*hook5_t)(void *a, void *b, void *c, void *d, void *e);
GLOBAL(hook1_t, engdst_pfnSetFilterMode);       /* 378654 */
GLOBAL(hook3_t, engdst_pfnSetFilterColor);      /* 378658 */
GLOBAL(hook1_t, engdst_pfnSetFilterBrightness); /* 37865C */
GLOBAL(hook5_t, engdst_pfnSetCrosshair);        /* 3784F4 */
GLOBAL(int, filterMode);                  /* 551994 */
GLOBAL(float, filterColor[3]);            /* 3775E0 */
GLOBAL(float, filterBrightness);          /* 3775EC */

/* 0229C0: pfnSetFilterMode */
void pfnSetFilterMode(int mode)
{
    engdst_pfnSetFilterMode(&mode);
    filterMode = mode;
}

/* 0229E0: pfnSetFilterColor */
void pfnSetFilterColor(float r, float g, float b)
{
    engdst_pfnSetFilterColor(&r, &g, &b);
    filterColor[0] = r;
    filterColor[1] = g;
    filterColor[2] = b;
}

/* 022A20: pfnSetFilterBrightness */
void pfnSetFilterBrightness(float brightness)
{
    engdst_pfnSetFilterBrightness(&brightness);
    filterBrightness = brightness;
}

typedef struct { int left, right, top, bottom; } wrect_t;
GLOBAL(int, gCrosshair);                  /* 7D6170: HSPRITE */
GLOBAL(wrect_t, gCrosshairRc);            /* 7D6180 */
GLOBAL(int, gCrosshairR);                 /* 7D616C */
GLOBAL(int, gCrosshairG);                 /* 7D6168 */
GLOBAL(int, gCrosshairB);                 /* 7D6164 */

/* 022A40: pfnSetCrosshair */
void pfnSetCrosshair(int hspr, wrect_t rc, int r, int g, int b)
{
    engdst_pfnSetCrosshair(&hspr, &rc, &r, &g, &b);
    gCrosshair = hspr;
    gCrosshairRc = rc;
    gCrosshairR = r;
    gCrosshairG = g;
    gCrosshairB = b;
}

void SPR_Set(int hspr, int r, int g, int b);                       /* 022E40 */
void SPR_DrawHoles(int frame, int x, int y, const wrect_t *prc);   /* 022FF0 */

/* 022AB0: DrawCrosshair (ecx = x, eax = y) - centred on (x, y); sprite handle 7 is never drawn */
void DrawCrosshair(int x, int y)
{
    if (!gCrosshair || gCrosshair == 7) return;
    SPR_Set(gCrosshair, gCrosshairR, gCrosshairG, gCrosshairB);
    SPR_DrawHoles(0, x - (gCrosshairRc.right - gCrosshairRc.left) / 2, y - (gCrosshairRc.bottom - gCrosshairRc.top) / 2,
        &gCrosshairRc);
}

typedef struct { model_t *pSprite; char *name; int frames; } hudsprite_t;
typedef void (*hookp_t)(void *a);
GLOBAL(hookp_t, engdst_pfnSPR_Load);      /* 3784C0 */
GLOBAL(hudsprite_t *, gpSprites);         /* 551870 */
GLOBAL(int, nSprites);                    /* 551874: slots in gpSprites */
GLOBAL(int, gSpriteMipMap);               /* 371930: cleared while a HUD sprite loads */

/* 022B20: SPR_Load - the handle (slot + 1) of a HUD sprite, loading it into the first free slot */
int SPR_Load(const char *name)
{
    engdst_pfnSPR_Load(&name);
    if (!name) return 0;
    if (gpSprites && nSprites > 0) {
        for (int i = 0; i < nSprites; i++) {
            hudsprite_t *sp = &gpSprites[i];
            if (!sp->pSprite) {
                int n = 0;
                while (name[n]) n++;
                char *d = malloc(n + 1);
                gpSprites[i].name = d;
                const char *s = name;
                while (*s) *d++ = *s++;
                *d = 0;
            }
            if (!Q_strncasecmp(gpSprites[i].name, name, 99999)) {
                gSpriteMipMap = 0;
                model_t *m = Mod_LoadModel(Mod_FindName(name, 1), 0, 1);
                gpSprites[i].pSprite = m;
                gSpriteMipMap = 1;
                if (!m) return 0;
                gpSprites[i].frames = ModelFrameCount(m);
                return i + 1;
            }
        }
        Sys_Error("cannot allocate more than %d HUD sprites\n", 128);
    }
    return 0;
}

GLOBAL(int, cl_inited);                   /* 551D7C */
GLOBAL(msprite_t *, gpSprite);            /* 551878: the sprite SPR_Set chose */
typedef void (__attribute__((stdcall)) *color4f_t)(float r, float g, float b, float a);
GLOBAL(color4f_t, qglColor4f);            /* 6A8DE0 */
GLOBAL(int, vid_width);                   /* 6CE2BC: vid.width */
GLOBAL(int, vid_height);                  /* 6CE2C0 */
GLOBAL(hook1_t, engdst_pfnSPR_Frames);    /* 3784C4 */
typedef void (*hook2_t)(void *a, void *b);
typedef void (*hook4_t)(void *a, void *b, void *c, void *d);
typedef void (*hook8_t)(void *a, void *b, void *c, void *d, void *e, void *f, void *g, void *h);
typedef void (*hook0_t)(void);
GLOBAL(hook2_t, engdst_pfnSPR_Height);    /* 3784C8 */
GLOBAL(hook2_t, engdst_pfnSPR_Width);     /* 3784CC */
GLOBAL(hook4_t, engdst_pfnSPR_Set);       /* 3784D0 */
GLOBAL(hook4_t, engdst_pfnSPR_Draw);      /* 3784D4 */
GLOBAL(hook4_t, engdst_pfnSPR_DrawHoles); /* 3784D8 */
GLOBAL(hook4_t, engdst_pfnSPR_EnableScissor); /* 3784E0 */
GLOBAL(hook0_t, engdst_pfnSPR_DisableScissor); /* 3784E4 */
GLOBAL(hook8_t, engdst_pfnSPR_DrawGeneric); /* 378664 */
GLOBAL(int, g_scissor[5]);                /* 551964: x, y, w, h, enabled (cleared by SPR_DisableScissor) */

static hudsprite_t *SPR_Get(int hspr)
{
    int i = hspr - 1;
    if (i < 0 || i >= nSprites) return 0;
    return &gpSprites[i];
}
/* the sprite data of a loaded model (mod->cache.data) */
static msprite_t *SPR_Data(hudsprite_t *sp)
{
    return sp->pSprite ? *(msprite_t **)((unsigned char *)sp->pSprite + 0x184) : 0;
}
/* R_GetSpriteFrame inlined: only single frames have a size here */
typedef struct { int type; mspriteframe_t *frameptr; } mspriteframedesc_t;
static mspriteframe_t *SPR_FrameOf(msprite_t *psprite, int frame)
{
    if (!psprite) {
        Con_Printf("Sprite:  no pSprite!!!\n");
        return 0;
    }
    if (frame >= *(int *)((unsigned char *)psprite + 0xC) || frame < 0) {
        Con_Printf("Sprite: no such frame %d\n", frame);
        frame = 0;
    }
    mspriteframedesc_t *d = (mspriteframedesc_t *)((unsigned char *)psprite + 0x1C) + frame;
    if (d->type != 0) return 0;
    return d->frameptr;
}

/* 022C50: SPR_Shutdown */
void SPR_Shutdown(void)
{
    if (!cl_inited) return;
    if (gpSprites) {
        for (int i = 0; i < nSprites; i++) {
            if (gpSprites[i].pSprite) Mod_UnloadSpriteTextures(gpSprites[i].pSprite);
            if (gpSprites[i].name) free(gpSprites[i].name);
        }
        free(gpSprites);
    }
    gpSprites = 0;
    nSprites = 0;
    gpSprite = 0;
}

/* 022CE0: SPR_Frames */
int SPR_Frames(int hspr)
{
    engdst_pfnSPR_Frames(&hspr);
    hudsprite_t *sp = SPR_Get(hspr);
    return sp ? sp->frames : 0;
}

/* 022D20: SPR_Width */
int SPR_Width(int hspr, int frame)
{
    engdst_pfnSPR_Width(&hspr, &frame);
    hudsprite_t *sp = SPR_Get(hspr);
    if (!sp) return 0;
    mspriteframe_t *f = SPR_FrameOf(SPR_Data(sp), frame);
    return f ? f->width : 0;
}

/* 022DB0: SPR_Height */
int SPR_Height(int hspr, int frame)
{
    engdst_pfnSPR_Height(&hspr, &frame);
    hudsprite_t *sp = SPR_Get(hspr);
    if (!sp) return 0;
    mspriteframe_t *f = SPR_FrameOf(SPR_Data(sp), frame);
    return f ? f->height : 0;
}

/* 022E40: SPR_Set - the sprite and colour for the SPR_Draw calls that follow */
void SPR_Set(int hspr, int r, int g, int b)
{
    engdst_pfnSPR_Set(&hspr, &r, &g, &b);
    hudsprite_t *sp = SPR_Get(hspr);
    if (!sp) return;
    gpSprite = SPR_Data(sp);
    if (gpSprite) qglColor4f(r * (1.0 / 255), g * (1.0 / 255), b * (1.0 / 255), 1.0f);
}

/* 022ED0: SPR_SetRGBA - SPR_Set with an alpha (no export of its own) */
void SPR_SetRGBA(int hspr, int r, int g, int b, int a)
{
    engdst_pfnSPR_Set(&hspr, &r, &g, &b);
    hudsprite_t *sp = SPR_Get(hspr);
    if (!sp) return;
    gpSprite = SPR_Data(sp);
    if (gpSprite) qglColor4f(r * (1.0 / 255), g * (1.0 / 255), b * (1.0 / 255), a * (1.0 / 255));
}

/* 022F70: SPR_Draw */
void SPR_Draw(int frame, int x, int y, const wrect_t *prc)
{
    engdst_pfnSPR_Draw(&frame, &x, &y, &prc);
    if (!gpSprite || x >= vid_width || y >= vid_height) return;
    mspriteframe_t *f = R_GetSpriteFrame(gpSprite, frame);
    if (!f) {
        Con_Printf("Client.dll SPR_Draw error:  invalid frame\n");
        return;
    }
    Draw_SpriteFrame(f, prc, x, y);
}

/* 022FF0: SPR_DrawHoles */
void SPR_DrawHoles(int frame, int x, int y, const wrect_t *prc)
{
    engdst_pfnSPR_DrawHoles(&frame, &x, &y, &prc);
    if (!gpSprite || x >= vid_width || y >= vid_height) return;
    mspriteframe_t *f = R_GetSpriteFrame(gpSprite, frame);
    if (!f) {
        Con_Printf("Client.dll SPR_DrawHoles error:  invalid frame\n");
        return;
    }
    Draw_SpriteFrameHoles(f, x, y, prc);
}

/* 023090: SPR_DrawGenericBlend (ebx = x, edi = y) - blended with GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA */
void SPR_DrawGenericBlend(int frame, int x, int y, const wrect_t *prc)
{
    if (!gpSprite || x >= vid_width || y >= vid_height) return;
    mspriteframe_t *f = R_GetSpriteFrame(gpSprite, frame);
    if (!f) {
        Con_Printf("Client.dll SPR_DrawGeneric error: invalid frame\n");
        return;
    }
    Draw_SpriteFrameGeneric(f, f->width, f->height, x, y, prc, 0x302, 0x303);
}

/* 023070: SPR_DrawAdditive (no engine-destination hook in this build) */
void SPR_DrawAdditive(int frame, int x, int y, const wrect_t *prc)
{
    SPR_DrawGenericBlend(frame, x, y, prc);
}

/* 0230F0: pfnSPR_DrawGeneric - any blend, at a given size */
void pfnSPR_DrawGeneric(int frame, int x, int y, const wrect_t *prc, int src, int dst, int width, int height)
{
    engdst_pfnSPR_DrawGeneric(&frame, &x, &y, &prc, &src, &dst, &width, &height);
    if (!gpSprite || x >= vid_width || y >= vid_height) return;
    mspriteframe_t *f = R_GetSpriteFrame(gpSprite, frame);
    if (!f) {
        Con_Printf("Client.dll SPR_DrawGeneric error: invalid frame\n");
        return;
    }
    Draw_SpriteFrameGeneric(f, width, height, x, y, prc, src, dst);
}

/* 023190: SPR_EnableScissor */
void SPR_EnableScissor(int x, int y, int width, int height)
{
    engdst_pfnSPR_EnableScissor(&x, &y, &width, &height);
    Draw_EnableScissor(x, y, width, height);
}

/* 0231D0: SPR_DisableScissor */
void SPR_DisableScissor(void)
{
    engdst_pfnSPR_DisableScissor();
    for (int i = 0; i < 5; i++) g_scissor[i] = 0;
}
