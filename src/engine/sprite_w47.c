/* sprite_w47.c - agent w47: the client sprite / effect helpers at 03B3A0-03B8E7 (r_sprite.c, r_efx.c) */
#include "w47.h"

/* 03B3A0: R_GetSpriteFrame (esi = psprite, eax = frame): a single frame (groups give NULL) */
void *R_GetSpriteFrame(w47_msprite_t *psprite, int frame)
{
    void *pspriteframe = 0;
    if (!psprite) {
        Con_Printf("Sprite:  no pSprite!!!\n");
        return 0;
    }
    if (frame >= psprite->numframes || frame < 0) {
        Con_Printf("Sprite: no such frame %d\n", frame);
        frame = 0;
    }
    if (psprite->frames[frame].type == 0)   /* SPR_SINGLE */
        pspriteframe = psprite->frames[frame].frameptr;
    return pspriteframe;
}

/* 03B670: R_SpriteColor (esi = color, ecx = e): the render colour (white if none) scaled by alpha for glow /
 * additive sprites, else by 256 */
void R_SpriteColor(w47_colorVec *color, byte *e, int alpha)
{
    int a, rendermode;
    const byte *rc = e + W47_ENT_RENDERCOLOR;
    memcpy(&rendermode, e + W47_ENT_RENDERMODE, sizeof(int));
    if (rendermode == 5 || rendermode == 3)   /* kRenderTransAdd, kRenderGlow */
        a = alpha;
    else
        a = 256;
    if (rc[0] || rc[1] || rc[2]) {
        color->r = rc[0] * a >> 8;
        color->g = rc[1] * a >> 8;
        color->b = rc[2] * a >> 8;
    } else
        color->r = color->g = color->b = a * 255 >> 8;
}

/* 03B6F0: R_GetAttachmentPoint (eax = entity, ecx = attachment): attachment n - 1 of an entity, 0: its origin */
float *R_GetAttachmentPoint(int entity, int attachment)
{
    byte *pEnt = cl_entities + W47_ENT_SIZE * entity;
    if (attachment)
        return (float *)(pEnt + W47_ENT_ATTACHMENT) + 3 * (attachment - 1);
    return (float *)(pEnt + W47_ENT_ORIGIN);
}

/* 03B720: R_Explosion (efx_api_t): the explosion sprite, sparks, two lights and a random explosion sound, each
 * unless flags say otherwise */
void R_Explosion(float *pos, int model, float scale, float framerate, int flags)
{
    byte *dl;
    if (scale != 0.0) {
        efx_R_Sprite_Explode(R_DefaultSprite(pos, model, framerate), scale, flags);
        if (!(flags & 8))   /* TE_EXPLFLAG_NOPARTICLES */
            efx_R_FlickerParticles(pos);
        if (!(flags & 2)) {   /* TE_EXPLFLAG_NODLIGHTS */
            dl = efx_CL_AllocDlight(0);
            memcpy(dl, pos, 12);
            *(float *)(dl + 0x0C) = 200;
            dl[0x10] = dl[0x11] = 250;
            dl[0x12] = 150;
            *(float *)(dl + 0x14) = cl_time + 0.01;
            *(float *)(dl + 0x18) = 800;
            dl = efx_CL_AllocDlight(0);
            memcpy(dl, pos, 12);
            *(float *)(dl + 0x0C) = 150;
            dl[0x10] = 255;
            dl[0x11] = 190;
            dl[0x12] = 40;
            *(float *)(dl + 0x14) = cl_time + 1.0;
            *(float *)(dl + 0x18) = 200;
        }
    }
    if (!(flags & 4)) {   /* TE_EXPLFLAG_NOSOUND */
        switch (RandomLong(0, 2)) {
        case 0:
            S_StartDynamicSound(-1, 0, cl_sfx_r_exp1, pos, 1.0f, 0.3f, 100, 1);
            break;
        case 1:
            S_StartDynamicSound(-1, 0, cl_sfx_r_exp2, pos, 1.0f, 0.3f, 100, 1);
            break;
        case 2:
            S_StartDynamicSound(-1, 0, cl_sfx_r_exp3, pos, 1.0f, 0.3f, 100, 1);
            break;
        }
    }
}

/* 03B8A0: CL_TentEntAllocCustom (efx_api_t): a temp entity with a client callback (FTENT_CLIENTCUSTOM), dying now */
byte *CL_TentEntAllocCustom(float *origin, void *model, int high, void *callback)
{
    byte *pTemp = high ? efx_CL_TempEntAllocHigh(origin, model) : efx_CL_TempEntAlloc(origin, model);
    if (pTemp) {
        *(int *)pTemp |= 0x80000;
        *(void **)(pTemp + 0x28) = callback;
        *(float *)(pTemp + 4) = cl_time;
    }
    return pTemp;
}
