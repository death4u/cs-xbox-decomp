/* gl_sprbuild_w52.c - a sprite model made from a sheet of 128 x 128 RGBA frames (agent w52) */
#define W52_DEFINES_Mod_BuildSpriteFromFrames
#include "r_w52.h"

GLOBAL(byte, g_HunkList552324[8]);         /* 552324 (w32.h, globals_w32.ld): g_xblocks[1], the hunk block list (a memlist_t) */
void *Hunk_Alloc(int size);                 /* 0C8EE0 (eax = size) */
void X_AddBlockToListTail(memblock_t *block, memlist_t *list);   /* 0C86F0 (esi = block, edi = list) */
void *malloc(unsigned int size);
int sprintf(char *buf, const char *fmt, ...);
typedef struct { int type; mspriteframe_t *frameptr; } w52_mspriteframedesc_t;
typedef struct {                            /* msprite_t (Xbox) */
    short type, texFormat;
    int maxwidth, maxheight, numframes;     /* 04 */
    float beamlength;                       /* 10 */
    void *cachespot;                        /* 14 */
    int _x18;
    w52_mspriteframedesc_t frames[1];       /* 1C */
} w52_msprite_t;
#ifndef GL_TEXTURE_WRAP_S
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#endif

/* 04E5D0: Mod_BuildSpriteFromFrames: mod becomes a sprite (type 4, texture format 3) of nx * ny single frames, each a
 * 128 x 128 RGBA texture "<model name>_<i>" (GL_CLAMP) from data, one after another; the frames on the hunk block list */
void Mod_BuildSpriteFromFrames(model_t *mod, byte *data, int nx, int ny)
{
    w52_msprite_t *psprite;
    mspriteframe_t *pspriteframe;
    memblock_t *blk;
    char name[256];
    int numframes = nx * ny, i, j;

    psprite = Hunk_Alloc(numframes * 8 + 0x1C);
    mod->cache.data = psprite;
    psprite->type = 4;
    psprite->texFormat = 3;
    psprite->cachespot = 0;
    psprite->maxwidth = 128;
    psprite->maxheight = 128;
    mod->flags = 0;
    psprite->numframes = numframes;
    mod->mins[0] = mod->mins[1] = -(psprite->maxwidth / 2);
    mod->maxs[0] = mod->maxs[1] = psprite->maxwidth / 2;
    mod->mins[2] = -(psprite->maxheight / 2);
    mod->numframes = numframes;
    mod->synctype = 0;
    mod->maxs[2] = psprite->maxheight / 2;
    for (i = 0; i < numframes; i++) {
        psprite->frames[i].type = 0;        /* SPR_SINGLE */
        blk = malloc(sizeof(memblock_t) + sizeof(mspriteframe_t));
        if (blk) {
            blk->prev = 0;
            blk->next = 0;
            blk->size = sizeof(mspriteframe_t);
            blk->user = 0;
        }
        pspriteframe = (mspriteframe_t *)(blk + 1);
        for (j = 0; j < 7; j++)
            ((int *)pspriteframe)[j] = 0;
        X_AddBlockToListTail(blk, (memlist_t *)g_HunkList552324);
        for (j = 0; j < 7; j++)
            ((int *)pspriteframe)[j] = 0;
        psprite->frames[i].frameptr = pspriteframe;
        pspriteframe->width = 128;
        pspriteframe->height = 128;
        pspriteframe->up = 0;
        pspriteframe->down = -128.0f;
        pspriteframe->left = 0;
        pspriteframe->right = 128.0f;
        sprintf(name, "%s_%i", mod->name, i);
        pspriteframe->gl_texturenum = GL_LoadTexture(name, 5, 128, 128, data, 0, 4, 0, gl_texture_filter);
        qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, 10496.0f);   /* GL_CLAMP */
        qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, 10496.0f);
        data += 128 * 128 * 4;
    }
    mod->type = 1;                              /* mod_sprite */
}
