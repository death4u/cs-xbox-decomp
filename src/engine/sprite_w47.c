/* sprite_w47.c - agent w47: the client sprite / effect helpers at 03B3A0-03B8E7 (r_sprite.c, r_efx.c) */
#include "w47.h"
#ifdef XREAL_X87
static inline xreal w47_fsin(xreal x) { xreal r; __asm__("fsin" : "=t"(r) : "0"(x)); return r; }
static inline xreal w47_fcos(xreal x) { xreal r; __asm__("fcos" : "=t"(r) : "0"(x)); return r; }
#else
double sin(double), cos(double);
#define w47_fsin(x) sin(x)
#define w47_fcos(x) cos(x)
#endif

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

/* 03B3F0: R_GetSpriteAxes (ecx = e, edi = forward, edx = right, esi = up): the quad axes of a sprite of this type
 * (a rolled SPR_VP_PARALLEL becomes SPR_VP_PARALLEL_ORIENTED; the near-vertical upright cases leave the axes alone) */
void R_GetSpriteAxes(byte *e, int type, float *forward, float *right, float *up)
{
    vec3_t tvec;
    xreal angle, sr, cr;
    int i;
    if (*(float *)(e + W47_ENT_ANGLES + 8) != 0.0f && type == 2)
        type = 4;
    else if ((unsigned)type > 4) {
        Sys_Error("R_DrawSprite: Bad sprite type %d", type);
        return;
    }
    switch (type) {
    case 0:   /* SPR_VP_PARALLEL_UPRIGHT */
        if (vpn[2] > 0.999848 || vpn[2] < -0.999848)
            return;
        up[0] = 0;
        up[1] = 0;
        up[2] = 1;
        right[0] = vpn[1];
        right[1] = -vpn[0];
        right[2] = 0;
        VectorNormalize(right);
        forward[0] = -right[1];
        forward[1] = right[0];
        forward[2] = 0;
        break;
    case 1:   /* SPR_FACING_UPRIGHT */
        tvec[0] = -modelorg[0];
        tvec[1] = -modelorg[1];
        tvec[2] = -modelorg[2];
        VectorNormalize(tvec);
        if (tvec[2] > 0.999848 || tvec[2] < -0.999848)
            return;
        up[0] = 0;
        up[1] = 0;
        up[2] = 1;
        right[0] = tvec[1];
        right[1] = -tvec[0];
        right[2] = 0;
        VectorNormalize(right);
        forward[0] = -right[1];
        forward[1] = right[0];
        forward[2] = 0;
        break;
    case 2:   /* SPR_VP_PARALLEL */
        for (i = 0; i < 3; i++) {
            up[i] = vup[i];
            right[i] = vright[i];
            forward[i] = vpn[i];
        }
        break;
    case 3:   /* SPR_ORIENTED */
        AngleVectors((float *)(e + W47_ENT_ANGLES), forward, right, up);
        break;
    case 4:   /* SPR_VP_PARALLEL_ORIENTED: rolled by the current entity's roll (sic: r_currententity, not e) */
        angle = *(float *)(r_currententity + W47_ENT_ANGLES + 8) * (double)(M_PI / 180);
        sr = w47_fsin(angle);
        cr = w47_fcos(angle);
        for (i = 0; i < 3; i++) {
            forward[i] = vpn[i];
            right[i] = vright[i] * cr + vup[i] * sr;
            up[i] = vup[i] * cr - vright[i] * sr;
        }
        break;
    }
}
