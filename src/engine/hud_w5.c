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
