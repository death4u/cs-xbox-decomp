/* cl_tent_w37.c - client temp entity effects (cl_tent.c 0x034920..0x03B260), agent w37 (continues cl_tent_w35.c) */
#include <stddef.h>
#include "cl_w37.h"
#include "plat_svt.h"

#define I32(p, o) EF(p, o, int)
#define F32(p, o) EF(p, o, float)

/* 034920: R_FizzEffect - bubbles rising inside ent's model box, drifting along its yaw at the speed coded in its
 * rendercolor (r * 256 + g, negative when b) */
void R_FizzEffect(byte *ent, int modelIndex, int density)
{
    model_t *mod;
    byte *m, *t;
    int w, h, frames, i, z;
    float height, sx, sy, org[3];
    xreal speed, a;

    if (!EF(ent, ENT_MODEL_W35, byte *) || !modelIndex)
        return;
    mod = CL_GetModelByIndex(modelIndex);
    if (!mod)
        return;
    m = EF(ent, ENT_MODEL_W35, byte *);
    height = F32(m, MOD_MAXS_W35 + 8) - F32(m, MOD_MINS_W35 + 8);
    w = Q_ftol(F32(m, MOD_MAXS_W35) - F32(m, MOD_MINS_W35));
    h = Q_ftol(F32(m, MOD_MAXS_W35 + 4) - F32(m, MOD_MINS_W35 + 4));
    speed = EF(ent, 0x25A, byte) * (xreal)256.0 + EF(ent, 0x25B, byte);   /* curstate.rendercolor */
    if (EF(ent, 0x25C, byte))
        speed = -speed;
    a = F32(ent, ENT_ANGLES_W35 + 4) * (xreal)(M_PI / 180.0);
    sx = (float)(R_cos_w33(a) * speed);
    sy = (float)(R_sin_w33(a) * speed);
    frames = ModelFrameCount(mod);
    for (i = 0; i < density + 1; i++) {
        org[0] = RandomLong(0, w - 1) + F32(EF(ent, ENT_MODEL_W35, byte *), MOD_MINS_W35);
        m = EF(ent, ENT_MODEL_W35, byte *);
        org[1] = RandomLong(0, h - 1) + F32(m, MOD_MINS_W35 + 4);
        org[2] = F32(m, MOD_MINS_W35 + 8);
        t = efx_CL_TempEntAlloc(org, mod);
        if (!t)
            return;
        I32(t, TE_FLAGS) |= FTENT_SINEWAVE;
        F32(t, TE_X) = org[0];
        F32(t, TE_Y) = org[1];
        F32(t, TE_VEL) = sx;
        F32(t, TE_VEL + 4) = sy;
        z = RandomLong(80, 140);
        F32(t, TE_VEL + 8) = (float)z;
        F32(t, TE_DIE) = (float)(height / (xreal)z + cl_time - 0.1);
        F32(t, TE_FRAME) = (float)RandomLong(0, frames - 1);
        I32(t, TE_RENDERMODE) = kRenderTransAlpha_W37;
        EF(t, TE_RENDERAMT, byte) = 255;
        F32(t, TE_SCALE) = (float)(1.0 / RandomFloat(2.0f, 5.0f));
    }
}

/* RandomFloat as the original inlines it: the result stays on the x87 stack */
static xreal w37_randf(float lo, float hi)
{
    xreal fl;

    g_pfnRandomFloatHook(&lo, &hi);
    fl = ran1() * (xreal)(1.0 / 2147483647.0);
    if (fl > (xreal)0.99999988)
        fl = (float)0.99999988;
    return ((xreal)hi - lo) * fl + lo;
}

/* the inlined RandomFloat's first half: the hook may change lo and hi; ran1 in [0, 1) */
static xreal w37_ranf(float *lo, float *hi)
{
    xreal fl;

    g_pfnRandomFloatHook(lo, hi);
    fl = ran1() * (xreal)(1.0 / 2147483647.0);
    if (fl > (xreal)0.99999988)
        fl = (float)0.99999988;
    return fl;
}

/* ModelFrameCount as the effects inline it: sprite frames or studio body variations, at least 1 */
static int w37_framecount(model_t *mod)
{
    int n = 1;

    if (EF(mod, MOD_TYPE_W37, int) == 1) {
        n = EF(EF(mod, MOD_CACHE_W37, byte *), 0xC, int);
    } else if (EF(mod, MOD_TYPE_W37, int) == 3) {
        n = R_StudioBodyVariations(mod);
    } else {
        return n;
    }
    if (n < 1)
        n = 1;
    return n;
}

/* the bubble's sideways drift, rise, life up to height above base and look (R_Bubbles, R_BubbleTrail) */
static void w37_bubble(byte *t, const float *org, float base, float height, float speed, int frames)
{
    xreal a;
    int z;

    I32(t, TE_FLAGS) |= FTENT_SINEWAVE;
    F32(t, TE_X) = org[0];
    F32(t, TE_Y) = org[1];
    a = RandomLong(-3, 3);
    F32(t, TE_VEL) = (float)(R_cos_w33(a) * speed);
    F32(t, TE_VEL + 4) = (float)(R_sin_w33(a) * speed);
    z = RandomLong(80, 140);
    F32(t, TE_VEL + 8) = (float)z;
    F32(t, TE_DIE) = (float)((height - ((xreal)org[2] - base)) / (xreal)z + cl_time - 0.1);
    F32(t, TE_FRAME) = (float)RandomLong(0, frames - 1);
    I32(t, TE_RENDERMODE) = kRenderTransAlpha_W37;
    EF(t, TE_RENDERAMT, byte) = 255;
    F32(t, TE_SCALE) = (float)(1.0 / w37_randf(2.0f, 5.0f));
}

/* 034B20: R_Bubbles - count bubbles at random points of the box mins..maxs, rising up to height */
void R_Bubbles(const float *mins, const float *maxs, float height, int modelIndex, int count, float speed)
{
    model_t *mod;
    byte *t;
    int frames, i;
    float org[3];

    if (!modelIndex)
        return;
    mod = CL_GetModelByIndex(modelIndex);
    if (!mod)
        return;
    frames = w37_framecount(mod);
    for (i = 0; i < count; i++) {
        org[0] = (float)RandomLong(Q_ftol(mins[0]), Q_ftol(maxs[0]));
        org[1] = (float)RandomLong(Q_ftol(mins[1]), Q_ftol(maxs[1]));
        org[2] = (float)RandomLong(Q_ftol(mins[2]), Q_ftol(maxs[2]));
        t = efx_CL_TempEntAlloc(org, mod);
        if (!t)
            return;
        w37_bubble(t, org, mins[2], height, speed, frames);
    }
}

/* 034D40: R_BubbleTrail - count bubbles at random points of the line start..end */
void R_BubbleTrail(const float *start, const float *end, float height, int modelIndex, int count, float speed)
{
    model_t *mod;
    byte *t;
    int frames, i;
    float org[3];
    xreal dist;

    if (!modelIndex)
        return;
    mod = CL_GetModelByIndex(modelIndex);
    if (!mod)
        return;
    frames = w37_framecount(mod);
    for (i = 0; i < count; i++) {
        dist = w37_randf(0.0f, 1.0f);
        org[0] = (float)(((xreal)end[0] - start[0]) * dist + start[0]);
        org[1] = (float)(((xreal)end[1] - start[1]) * dist + start[1]);
        org[2] = (float)(((xreal)end[2] - start[2]) * dist + start[2]);
        t = efx_CL_TempEntAlloc(org, mod);
        if (!t)
            return;
        w37_bubble(t, org, start[2], height, speed, frames);
    }
}

/* 034F80: R_Projectile - a high priority temp entity flying from origin with velocity until it hits something
 * (a sprite animates, a model faces its flight; velocity is normalized on the way), owned by player owner */
void R_Projectile(float *origin, float *velocity, int modelIndex, int life, int owner, void *hitcallback)
{
    model_t *mod;
    byte *t;
    int frames;
    float angles[3];

    mod = CL_GetModelByIndex(modelIndex);
    if (!mod)
        return;
    t = efx_CL_TempEntAllocHigh(origin, mod);
    if (!t) {
        Con_Printf("Couldn't allocate temp ent in R_Projectile!\n");
        return;
    }
    if (owner < 0 || owner > cl_maxclients) {
        Con_Printf("Bad ent in R_Projectile!\n");
        return;
    }
    I32(t, TE_FLAGS) |= FTENT_COLLIDEALL | FTENT_PERSIST | FTENT_COLLIDEKILL;
    memcpy(t + TE_VEL, velocity, 12);
    EF(t, TE_CLIENTINDEX, short) = (short)owner;
    if (EF(EF(t, TE_ENTMODEL, byte *), MOD_TYPE_W37, int) == 1) {
        frames = ModelFrameCount(mod);
        I32(t, TE_FLAGS) |= FTENT_SPRANIMATE;
        F32(t, TE_FRAMEMAX) = (float)frames;
        if (frames < 10) {
            I32(t, TE_FLAGS) |= FTENT_SPRANIMATELOOP;
            F32(t, TE_FRAMERATE) = 10.0f;
        } else {
            F32(t, TE_FRAMERATE) = (float)(frames / life);
        }
    } else {
        I32(t, TE_FRAMEMAX) = 0;
        VectorNormalize(velocity);
        VectorAngles(velocity, angles);
        memcpy(t + TE_ANGLES, angles, 12);
    }
    I32(t, TE_RENDERMODE) = 0;
    I32(t, TE_RENDERFX) = 0;
    EF(t, TE_RENDERAMT, byte) = 255;
    EF(t, TE_BASERENDERAMT, byte) = 255;
    I32(t, TE_FRAME) = 0;
    I32(t, TE_CURSTATE_27A) = 0;
    F32(t, TE_DIE) = (float)(life + cl_time);
    F32(t, TE_SCALE) = 1.0f;
    EF(t, TE_RENDERCOLOR, byte) = 255;
    EF(t, TE_RENDERCOLOR + 1, byte) = 255;
    EF(t, TE_RENDERCOLOR + 2, byte) = 255;
    EF(t, TE_HITCALLBACK, void *) = hitcallback;
}

/* 035100: R_Sprite_Trail - count glowing sprites spread along start..end, thrown along it at speed with random
 * jitter (amp / 256), living life plus up to 4 seconds */
void R_Sprite_Trail(int type, float *start, float *end, int modelIndex, int count, float life, float size, float amp,
                    int renderamt, float speed)
{
    model_t *mod;
    byte *t;
    int frames, i;
    float delta[3], dir[3], pos[3];
    xreal f;

    mod = CL_GetModelByIndex(modelIndex);
    if (!mod)
        return;
    frames = w37_framecount(mod);
    delta[0] = end[0] - start[0];
    delta[1] = end[1] - start[1];
    delta[2] = end[2] - start[2];
    dir[0] = delta[0];
    dir[1] = delta[1];
    dir[2] = delta[2];
    VectorNormalize(dir);
    amp = (float)(amp * (1.0 / 256));
    for (i = 0; i < count; i++) {
        f = i ? i / ((xreal)count - 1.0) : (xreal)0.0f;
        pos[0] = (float)(delta[0] * f + start[0]);
        pos[1] = (float)(delta[1] * f + start[1]);
        pos[2] = (float)(delta[2] * f + start[2]);
        t = efx_CL_TempEntAlloc(pos, mod);
        if (!t)
            return;
        I32(t, TE_FLAGS) |= FTENT_COLLIDEWORLD | FTENT_SPRCYCLE | FTENT_FADEOUT | FTENT_SLOWGRAVITY;
        F32(t, TE_VEL) = dir[0] * speed;
        F32(t, TE_VEL + 4) = dir[1] * speed;
        F32(t, TE_VEL + 8) = dir[2] * speed;
        F32(t, TE_VEL) = (float)(RandomLong(-127, 128) * (xreal)amp + F32(t, TE_VEL));
        F32(t, TE_VEL + 4) = (float)(RandomLong(-127, 128) * (xreal)amp + F32(t, TE_VEL + 4));
        F32(t, TE_VEL + 8) = (float)(RandomLong(-127, 128) * (xreal)amp + F32(t, TE_VEL + 8));
        F32(t, TE_SCALE) = size;
        I32(t, TE_RENDERMODE) = kRenderGlow_W37;
        I32(t, TE_RENDERFX) = kRenderFxNoDissipation_W37;
        EF(t, TE_RENDERAMT, byte) = (byte)renderamt;
        F32(t, TE_DIE) = (float)(w37_randf(0.0f, 4.0f) + life + cl_time);
        F32(t, TE_FRAME) = (float)RandomLong(0, frames - 1);
        EF(t, TE_BASERENDERAMT, byte) = (byte)renderamt;
        EF(t, TE_RENDERCOLOR, byte) = 255;
        EF(t, TE_RENDERCOLOR + 1, byte) = 255;
        EF(t, TE_RENDERCOLOR + 2, byte) = 255;
        F32(t, TE_FRAMEMAX) = (float)frames;
    }
}

/* 0353D0: R_TempSphereModel - count tumbling, flickering models (random bodies) flung out of pos in all
 * directions at speed */
void R_TempSphereModel(float *pos, float speed, float life, int count, int modelIndex)
{
    model_t *mod;
    byte *t;
    int frames, i;

    if (!modelIndex)
        return;
    mod = CL_GetModelByIndex(modelIndex);
    if (!mod)
        return;
    frames = w37_framecount(mod);
    for (i = 0; i < count; i++) {
        t = efx_CL_TempEntAlloc(pos, mod);
        if (!t)
            return;
        I32(t, TE_BODY) = RandomLong(0, frames - 1);
        if (RandomLong(0, 255) < 10)
            I32(t, TE_FLAGS) |= FTENT_SLOWGRAVITY;
        else
            I32(t, TE_FLAGS) |= FTENT_GRAVITY;
        if (RandomLong(0, 255) < 220) {
            I32(t, TE_FLAGS) |= FTENT_ROTATE;
            F32(t, TE_AVEL) = RandomFloat(-256.0f, -255.0f);
            F32(t, TE_AVEL + 4) = RandomFloat(-256.0f, -255.0f);
            F32(t, TE_AVEL + 8) = RandomFloat(-256.0f, -255.0f);
        }
        if (RandomLong(0, 255) < 100)
            I32(t, TE_FLAGS) |= FTENT_SMOKETRAIL;
        I32(t, TE_FLAGS) |= FTENT_FLICKER | FTENT_COLLIDEWORLD;
        I32(t, TE_RENDERMODE) = 0;
        EF(t, TE_EFFECTS, short) = (byte)i & 31;
        F32(t, TE_VEL) = (float)w37_randf(-1.0f, 1.0f);
        F32(t, TE_VEL + 4) = (float)w37_randf(-1.0f, 1.0f);
        F32(t, TE_VEL + 8) = (float)w37_randf(-1.0f, 1.0f);
        VectorNormalize((float *)(t + TE_VEL));
        F32(t, TE_VEL) = speed * F32(t, TE_VEL);
        F32(t, TE_VEL + 4) = speed * F32(t, TE_VEL + 4);
        F32(t, TE_VEL + 8) = speed * F32(t, TE_VEL + 8);
        F32(t, TE_DIE) = (float)(life + cl_time);
    }
}

/* 035690: R_BreakModel - the pieces of a broken func_breakable: count (or one per 432 units of box surface, at
 * most 100; a tenth for gibs) models of the box pos +- size/2, thrown along dir +- random */
void R_BreakModel(float *pos, float *size, float *dir, float random, float life, int count, int modelIndex, char flags)
{
    model_t *mod;
    byte *t;
    int frames, i;
    char type;
    float org[3], lo;

    if (!modelIndex)
        return;
    type = flags & BREAK_TYPEMASK_W37;
    mod = CL_GetModelByIndex(modelIndex);
    if (!mod)
        return;
    frames = w37_framecount(mod);
    if (!count)
        count = Q_ftol((((xreal)size[0] + size[1]) * size[2] + (xreal)size[0] * size[1]) * (1.0 / 432.0));
    if (count > 100)
        count = 100;
    if (strstr((const char *)mod, "gibs") && strstr((const char *)mod, ".mdl")) {
        if (count > 10)
            count /= 10;
        else
            count = 1;
    }
    for (i = 0; i < count; i++) {
        org[0] = (float)(w37_randf(-0.5f, 0.5f) * size[0] + pos[0]);
        org[1] = (float)(w37_randf(-0.5f, 0.5f) * size[1] + pos[1]);
        org[2] = (float)(w37_randf(-0.5f, 0.5f) * size[2] + pos[2]);
        t = efx_CL_TempEntAlloc(org, mod);
        if (!t)
            return;
        I32(t, TE_HITSOUND) = type;
        if (EF(mod, MOD_TYPE_W37, int) == 1)
            F32(t, TE_FRAME) = (float)RandomLong(0, frames - 1);
        else if (EF(mod, MOD_TYPE_W37, int) == 3)
            I32(t, TE_BODY) = RandomLong(0, frames - 1);
        I32(t, TE_FLAGS) |= FTENT_COLLIDEWORLD | FTENT_FADEOUT | FTENT_SLOWGRAVITY;
        if (RandomLong(0, 255) < 200) {
            I32(t, TE_FLAGS) |= FTENT_ROTATE;
            F32(t, TE_AVEL) = RandomFloat(-256.0f, 255.0f);
            F32(t, TE_AVEL + 4) = RandomFloat(-256.0f, 255.0f);
            F32(t, TE_AVEL + 8) = RandomFloat(-256.0f, 255.0f);
        }
        if (RandomLong(0, 255) < 100 && (flags & BREAK_SMOKE_W37))
            I32(t, TE_FLAGS) |= FTENT_SMOKETRAIL;
        if (type == BREAK_GLASS_W37 || (flags & BREAK_TRANS_W37)) {
            I32(t, TE_RENDERMODE) = kRenderTransTexture_W37;
            EF(t, TE_RENDERAMT, byte) = 128;
            EF(t, TE_BASERENDERAMT, byte) = 128;
        } else {
            I32(t, TE_RENDERMODE) = 0;
            EF(t, TE_BASERENDERAMT, byte) = 255;
        }
        lo = -random;
        F32(t, TE_VEL) = (float)(RandomFloat(lo, random) + (xreal)dir[0]);
        F32(t, TE_VEL + 4) = (float)(RandomFloat(lo, random) + (xreal)dir[1]);
        F32(t, TE_VEL + 8) = (float)(RandomFloat(0.0f, random) + (xreal)dir[2]);
        F32(t, TE_DIE) = (float)(w37_randf(0.0f, 1.0f) + life + cl_time);
    }
}

/* 035AC0: R_TempModel - a model thrown from pos with velocity dir, turned to angles, falling; a bouncing shell
 * (soundtype) tumbles and sounds like one */
byte *R_TempModel(float *pos, float *dir, float *angles, float life, int modelIndex, int soundtype)
{
    model_t *mod;
    byte *t;
    int frames;

    if (!modelIndex)
        return NULL;
    mod = CL_GetModelByIndex(modelIndex);
    if (!mod) {
        Con_Printf("No model %d!\n", modelIndex);
        return NULL;
    }
    frames = w37_framecount(mod);
    t = efx_CL_TempEntAlloc(pos, mod);
    if (!t)
        return NULL;
    memcpy(t + TE_ANGLES, angles, 12);
    F32(t, TE_FRAMEMAX) = (float)frames;
    I32(t, TE_FLAGS) |= FTENT_COLLIDEWORLD | FTENT_GRAVITY;
    switch (soundtype) {
    case 0:
        I32(t, TE_HITSOUND) = 0;
        break;
    case TE_BOUNCE_SHELL_W37:
        I32(t, TE_HITSOUND) = BOUNCE_SHELL_W37;
        F32(t, TE_AVEL) = RandomFloat(-512.0f, 511.0f);
        F32(t, TE_AVEL + 4) = RandomFloat(-256.0f, 255.0f);
        F32(t, TE_AVEL + 8) = RandomFloat(-256.0f, 255.0f);
        I32(t, TE_FLAGS) |= FTENT_ROTATE;
        break;
    case TE_BOUNCE_SHOTSHELL_W37:
        I32(t, TE_HITSOUND) = BOUNCE_SHOTSHELL_W37;
        F32(t, TE_AVEL) = RandomFloat(-512.0f, 511.0f);
        F32(t, TE_AVEL + 4) = RandomFloat(-256.0f, 255.0f);
        F32(t, TE_AVEL + 8) = RandomFloat(-256.0f, 255.0f);
        I32(t, TE_FLAGS) |= FTENT_ROTATE | FTENT_SLOWGRAVITY;
        break;
    }
    memcpy(t + TE_VEL, dir, 12);
    F32(t, TE_DIE) = (float)(life + cl_time);
    if (EF(mod, MOD_TYPE_W37, int) == 1)
        F32(t, TE_FRAME) = (float)RandomLong(0, frames - 1);
    else
        I32(t, TE_BODY) = RandomLong(0, frames - 1);
    return t;
}

/* 035CA0: R_SparkShower - a model-less temp entity that showers sparks for half a second */
void R_SparkShower(float *pos)
{
    byte *t = efx_CL_TempEntAllocNoModel(pos);

    if (!t)
        return;
    F32(t, TE_VEL) = RandomFloat(-300.0f, 300.0f);
    F32(t, TE_VEL + 4) = RandomFloat(-300.0f, 300.0f);
    F32(t, TE_VEL + 8) = RandomFloat(-200.0f, 200.0f);
    F32(t, TE_AVEL) = 0;
    F32(t, TE_AVEL + 4) = 0;
    F32(t, TE_AVEL + 8) = 0;
    I32(t, TE_FLAGS) |= FTENT_SLOWGRAVITY | FTENT_COLLIDEWORLD | FTENT_SPARKSHOWER;
    F32(t, TE_DIE) = (float)(cl_time + 0.5);
    F32(t, TE_FRAMERATE) = RandomFloat(0.5f, 1.5f);
    F32(t, TE_SCALE) = (float)cl_time;     /* the time of the last spark */
}

/* 035D60: R_TempSprite - an animated sprite (10 fps) moving with dir; it lives life seconds, or its frames at
 * 10 fps plus one */
byte *R_TempSprite(float *pos, float *dir, float scale, int modelIndex, int rendermode, int renderfx, float a, float life,
                   int flags)
{
    model_t *mod;
    byte *t;
    int frames, amt;

    if (!modelIndex)
        return NULL;
    mod = CL_GetModelByIndex(modelIndex);
    if (!mod) {
        Con_Printf("No model %d!\n", modelIndex);
        return NULL;
    }
    frames = w37_framecount(mod);
    t = efx_CL_TempEntAlloc(pos, mod);
    if (!t)
        return NULL;
    F32(t, TE_FRAMERATE) = 10.0f;
    F32(t, TE_FRAMEMAX) = (float)frames;
    I32(t, TE_RENDERMODE) = rendermode;
    I32(t, TE_RENDERFX) = renderfx;
    amt = Q_ftol(a * 255.0f);
    EF(t, TE_RENDERAMT, byte) = (byte)amt;
    EF(t, TE_BASERENDERAMT, byte) = (byte)amt;
    EF(t, TE_RENDERCOLOR, byte) = 255;
    EF(t, TE_RENDERCOLOR + 1, byte) = 255;
    EF(t, TE_RENDERCOLOR + 2, byte) = 255;
    I32(t, TE_FLAGS) |= flags;
    F32(t, TE_SCALE) = scale;
    memcpy(t + TE_VEL, dir, 12);
    memcpy(t + TE_ORIGIN, pos, 12);
    if (life == 0.0f) {
        I32(t, TE_FRAME) = 0;
        F32(t, TE_DIE) = (float)(frames * 0.1 + cl_time + 1.0);
    } else {
        I32(t, TE_FRAME) = 0;
        F32(t, TE_DIE) = (float)(life + cl_time);
    }
    return t;
}

/* the spray's velocity: dir plus noise (up to znoise up), times a speed of 0.8..1.2 speed */
static void w37_sprayvel(byte *t, const float *dir, float noise, float znoise, int speed)
{
    float lo, hi;
    xreal fl, s;

    lo = -noise; hi = noise;
    fl = w37_ranf(&lo, &hi);
    F32(t, TE_VEL) = (float)(((xreal)hi - lo) * fl + dir[0] + lo);
    lo = -noise; hi = noise;
    fl = w37_ranf(&lo, &hi);
    F32(t, TE_VEL + 4) = (float)(((xreal)hi - lo) * fl + dir[1] + lo);
    lo = 0; hi = znoise;
    fl = w37_ranf(&lo, &hi);
    F32(t, TE_VEL + 8) = (float)(((xreal)hi - lo) * fl + dir[2] + lo);
    s = (xreal)speed;
    hi = (float)(1.2 * s);
    lo = (float)(s * 0.8);
    fl = w37_ranf(&lo, &hi);
    s = ((xreal)hi - lo) * fl + lo;
    F32(t, TE_VEL) = (float)(s * F32(t, TE_VEL));
    F32(t, TE_VEL + 4) = (float)(s * F32(t, TE_VEL + 4));
    F32(t, TE_VEL + 8) = (float)(s * F32(t, TE_VEL + 8));
}

/* the spray's spread: noise = spread / 100, znoise = 1.5 noise up to 1 */
static float w37_spraynoise(int spread, float *znoise)
{
    xreal n = spread * (xreal)0.01f;

    *znoise = (float)(n * 1.5);
    if (*znoise > 1.0f)
        *znoise = 1.0f;
    return (float)n;
}

/* 035ED0: R_Sprite_Spray - count fading alpha sprites sprayed from pos along dir (spread: the noise in percent) */
void R_Sprite_Spray(float *pos, float *dir, int modelIndex, int count, int speed, int spread)
{
    model_t *mod;
    byte *t;
    int last, i;
    float noise, znoise;

    noise = w37_spraynoise(spread, &znoise);
    mod = CL_GetModelByIndex(modelIndex);
    if (!mod) {
        Con_Printf("No model %d!\n", modelIndex);
        return;
    }
    last = w37_framecount(mod) - 1;
    for (i = 0; i < count; i++) {
        t = efx_CL_TempEntAlloc(pos, mod);
        if (!t)
            return;
        I32(t, TE_FLAGS) |= FTENT_SLOWGRAVITY | FTENT_FADEOUT;
        I32(t, TE_RENDERMODE) = kRenderTransAlpha_W37;
        EF(t, TE_RENDERAMT, byte) = 255;
        EF(t, TE_BASERENDERAMT, byte) = 255;
        I32(t, TE_RENDERFX) = kRenderFxNoDissipation_W37;
        F32(t, TE_FRAMERATE) = 0.5f;
        F32(t, TE_FADESPEED) = 2.0f;
        w37_sprayvel(t, dir, noise, znoise, speed);
        memcpy(t + TE_ORIGIN, pos, 12);
        F32(t, TE_DIE) = (float)(cl_time + 0.35);
        F32(t, TE_FRAME) = (float)RandomLong(0, last);
    }
}

/* 0361F0: R_Spray - count sprites or models (rendermode) sprayed from pos along dir; animated sprites live
 * through their frames */
void R_Spray(float *pos, float *dir, int modelIndex, int count, int speed, int spread, int rendermode)
{
    model_t *mod;
    byte *t;
    int last, i;
    float noise, znoise;

    noise = w37_spraynoise(spread, &znoise);
    mod = CL_GetModelByIndex(modelIndex);
    if (!mod) {
        Con_Printf("No model %d!\n", modelIndex);
        return;
    }
    last = w37_framecount(mod) - 1;
    for (i = 0; i < count; i++) {
        t = efx_CL_TempEntAlloc(pos, mod);
        if (!t)
            return;
        I32(t, TE_RENDERMODE) = rendermode;
        EF(t, TE_RENDERAMT, byte) = 255;
        EF(t, TE_BASERENDERAMT, byte) = 255;
        I32(t, TE_RENDERFX) = kRenderFxNoDissipation_W37;
        F32(t, TE_FRAMERATE) = 1.0f;
        I32(t, TE_FLAGS) |= FTENT_COLLIDEWORLD | FTENT_SLOWGRAVITY;
        if (last > 1) {
            I32(t, TE_FLAGS) |= FTENT_SPRANIMATE;
            F32(t, TE_FRAMERATE) = 10.0f;
            F32(t, TE_DIE) = (float)(last * 0.1 + cl_time);
        } else {
            F32(t, TE_DIE) = (float)(cl_time + 0.35);
        }
        w37_sprayvel(t, dir, noise, znoise, speed);
        memcpy(t + TE_ORIGIN, pos, 12);
        F32(t, TE_FRAMEMAX) = (float)last;
        I32(t, TE_FRAME) = 0;
    }
}

/* 036530: R_PlayerSprites - count sprites around player client: the first flies off, the others stay attached */
void R_PlayerSprites(int client, int modelIndex, int count, int size)
{
    model_t *mod;
    byte *ent, *t;
    int last, i;
    float lo, hi, frlo, pos[3], dir[3];
    xreal fl, d0, d1;

    frlo = (float)(1.0 - size * 0.01);
    if (client < 1 || client > cl_maxclients) {
        Con_Printf("Bad ent in R_PlayerSprites!\n");
        return;
    }
    ent = cl_entities + client * ENT_SIZE_W35;
    mod = CL_GetModelByIndex(modelIndex);
    if (!mod) {
        Con_Printf("No model %d!\n", modelIndex);
        return;
    }
    last = ModelFrameCount(mod) - 1;
    for (i = 0; i < count; i++) {
        lo = -10.0f; hi = 10.0f;
        fl = w37_ranf(&lo, &hi);
        pos[0] = (float)(((xreal)hi - lo) * fl + F32(ent, ENT_ORIGIN_W35) + lo);
        lo = -10.0f; hi = 10.0f;
        fl = w37_ranf(&lo, &hi);
        pos[1] = (float)(((xreal)hi - lo) * fl + lo + F32(ent, ENT_ORIGIN_W35 + 4));
        lo = -20.0f; hi = 36.0f;
        fl = w37_ranf(&lo, &hi);
        pos[2] = (float)(((xreal)hi - lo) * fl + F32(ent, ENT_ORIGIN_W35 + 8) + lo);
        t = efx_CL_TempEntAlloc(pos, mod);
        if (!t)
            return;
        F32(t, TE_TENTOFFSET) = F32(t, TE_ORIGIN) - F32(ent, ENT_ORIGIN_W35);
        F32(t, TE_TENTOFFSET + 4) = F32(t, TE_ORIGIN + 4) - F32(ent, ENT_ORIGIN_W35 + 4);
        F32(t, TE_TENTOFFSET + 8) = F32(t, TE_ORIGIN + 8) - F32(ent, ENT_ORIGIN_W35 + 8);
        if (i == 0) {
            dir[0] = pos[0] - F32(ent, ENT_ORIGIN_W35);
            dir[1] = pos[1] - F32(ent, ENT_ORIGIN_W35 + 4);
            dir[2] = pos[2] - F32(ent, ENT_ORIGIN_W35 + 8);
            VectorNormalize(dir);
            d0 = dir[0] * 60.0f;
            d1 = dir[1] * 60.0f;
            dir[2] = dir[2] * 60.0f;
            F32(t, TE_VEL) = (float)d0;
            F32(t, TE_VEL + 4) = (float)d1;
            F32(t, TE_VEL + 8) = RandomFloat(20.0f, 60.0f);
        } else {
            I32(t, TE_FLAGS) |= FTENT_PLYRATTACHMENT;
            EF(t, TE_CLIENTINDEX, short) = (short)client;
        }
        I32(t, TE_RENDERMODE) = 0;
        EF(t, TE_RENDERAMT, byte) = 255;
        EF(t, TE_BASERENDERAMT, byte) = 255;
        I32(t, TE_RENDERFX) = kRenderFxNoDissipation_W37;
        F32(t, TE_FRAMERATE) = RandomFloat(frlo, 1.0f);
        if (last > 1) {
            I32(t, TE_FLAGS) |= FTENT_SPRANIMATE;
            F32(t, TE_FRAMERATE) = 20.0f;
            F32(t, TE_DIE) = (float)(last * 0.05 + cl_time);
        } else {
            F32(t, TE_DIE) = (float)(cl_time + 0.35);
        }
        I32(t, TE_FRAME) = 0;
        F32(t, TE_FRAMEMAX) = (float)last;
    }
}

/* 036880: R_FireField - count fire sprites in the square (cube unless planar) of radius around org */
void R_FireField(float *org, int radius, int modelIndex, int count, int flags, float life)
{
    model_t *mod;
    byte *t;
    int last, i, planar;
    float lo, hi, rad, nrad, pos[3], time;
    xreal fl;

    mod = CL_GetModelByIndex(modelIndex);
    if (!mod) {
        Con_Printf("No model %d!\n", modelIndex);
        return;
    }
    last = w37_framecount(mod) - 1;
    if (count <= 0)
        return;
    rad = (float)radius;
    nrad = (float)-radius;
    planar = flags & TEFIRE_FLAG_PLANAR;
    for (i = 0; i < count; i++) {
        lo = nrad; hi = rad;
        fl = w37_ranf(&lo, &hi);
        pos[0] = (float)(((xreal)hi - lo) * fl + org[0] + lo);
        lo = nrad; hi = rad;
        fl = w37_ranf(&lo, &hi);
        pos[1] = (float)(((xreal)hi - lo) * fl + lo + org[1]);
        if (planar) {
            pos[2] = org[2];
        } else {
            lo = nrad; hi = rad;
            fl = w37_ranf(&lo, &hi);
            pos[2] = (float)(((xreal)hi - lo) * fl + org[2] + lo);
        }
        t = efx_CL_TempEntAlloc(pos, mod);
        if (!t)
            return;
        if (flags & TEFIRE_FLAG_ALPHA) {
            I32(t, TE_RENDERMODE) = kRenderTransAlpha_W37;
            EF(t, TE_RENDERAMT, byte) = 128;
            EF(t, TE_BASERENDERAMT, byte) = 128;
            I32(t, TE_RENDERFX) = kRenderFxNoDissipation_W37;
        } else if (flags & TEFIRE_FLAG_ADDITIVE) {
            I32(t, TE_RENDERMODE) = kRenderTransAdd_W37;
            EF(t, TE_RENDERAMT, byte) = 180;
        } else {
            I32(t, TE_RENDERMODE) = 0;
            EF(t, TE_RENDERAMT, byte) = 255;
            EF(t, TE_BASERENDERAMT, byte) = 255;
            I32(t, TE_RENDERFX) = kRenderFxNoDissipation_W37;
        }
        F32(t, TE_FRAMERATE) = (float)w37_randf(0.75f, 1.25f);
        time = (float)(w37_randf(-0.25f, 0.5f) + life);
        F32(t, TE_DIE) = (float)(time + cl_time);
        if (last > 1) {
            I32(t, TE_FLAGS) |= FTENT_SPRANIMATE;
            if (flags & TEFIRE_FLAG_LOOP) {
                I32(t, TE_FLAGS) |= FTENT_SPRANIMATELOOP;
                F32(t, TE_FRAMERATE) = 15.0f;
            } else {
                F32(t, TE_FRAMERATE) = (float)((xreal)last / time);
            }
        }
        I32(t, TE_FRAME) = 0;
        F32(t, TE_FRAMEMAX) = (float)last;
        I32(t, TE_VEL) = 0;
        I32(t, TE_VEL + 4) = 0;
        I32(t, TE_VEL + 8) = 0;
        if ((flags & TEFIRE_FLAG_ALLFLOAT) || ((flags & TEFIRE_FLAG_SOMEFLOAT) && !RandomLong(0, 1)))
            F32(t, TE_VEL + 8) = (float)w37_randf(10.0f, 30.0f);   /* drift upward */
    }
}

/* 036C90: R_AttachTentToPlayer2 (edi = client) - model on player client (when in the last packet), zoffset above
 * its origin, for life seconds; a sprite animates in a loop */
void R_AttachTentToPlayer2(int client, model_t *model, float zoffset, float life)
{
    byte *ent, *t;
    float pos[3];

    if (client < 0 || client > cl_maxclients) {
        Con_Printf("Bad client in R_AttachTentToPlayer()!\n");
        return;
    }
    ent = cl_entities + client * ENT_SIZE_W35;
    if (I32(ent, ENT_MESSAGENUM_W37) != cl_parsecount)
        return;
    pos[0] = F32(ent, ENT_ORIGIN_W35);
    pos[1] = F32(ent, ENT_ORIGIN_W35 + 4);
    pos[2] = zoffset + F32(ent, ENT_ORIGIN_W35 + 8);
    t = efx_CL_TempEntAllocHigh(pos, model);
    if (!t) {
        Con_Printf("No temp ent.\n");
        return;
    }
    EF(t, TE_RENDERAMT, byte) = 255;
    EF(t, TE_BASERENDERAMT, byte) = 255;
    I32(t, TE_RENDERMODE) = 0;
    I32(t, TE_RENDERFX) = kRenderFxNoDissipation_W37;
    F32(t, TE_FRAMERATE) = 1.0f;
    EF(t, TE_CLIENTINDEX, short) = (short)client;
    I32(t, TE_TENTOFFSET) = 0;
    I32(t, TE_TENTOFFSET + 4) = 0;
    F32(t, TE_TENTOFFSET + 8) = zoffset;
    I32(t, TE_FLAGS) |= FTENT_PLYRATTACHMENT | FTENT_PERSIST;
    F32(t, TE_DIE) = (float)(life + cl_time);
    if (EF(EF(t, TE_ENTMODEL, byte *), MOD_TYPE_W37, int) == 1) {
        F32(t, TE_FRAMEMAX) = (float)ModelFrameCount(model);
        I32(t, TE_FRAME) = 0;
        I32(t, TE_FLAGS) |= FTENT_SPRANIMATE | FTENT_SPRANIMATELOOP;
        F32(t, TE_FRAMERATE) = 10.0f;
    } else {
        I32(t, TE_FRAMEMAX) = 0;
        I32(t, TE_FRAME) = 0;
    }
}

/* 036DD0: R_AttachTentToPlayer - the same by model index */
void R_AttachTentToPlayer(int client, int modelIndex, float zoffset, float life)
{
    model_t *mod = CL_GetModelByIndex(modelIndex);

    if (!mod) {
        Con_Printf("No model %d!\n", modelIndex);
        return;
    }
    R_AttachTentToPlayer2(client, mod, zoffset, life);
}

/* 036E10: R_KillAttachedTents - the temp entities attached to player client die now */
void R_KillAttachedTents(int client)
{
    byte *t;

    if (client < 0 || client > cl_maxclients) {
        Con_Printf("Bad client in R_KillAttachedTents()!\n");
        return;
    }
    for (t = gpTempEntActive; t; t = EF(t, TE_NEXT, byte *))
        if ((I32(t, TE_FLAGS) & FTENT_PLYRATTACHMENT) && EF(t, TE_CLIENTINDEX, short) == client)
            F32(t, TE_DIE) = (float)cl_time;
}

/* 036E60: R_SparkEffect - spark streaks and a ricochet sprite at pos */
void R_SparkEffect(float *pos, int count, int velocityMin, int velocityMax)
{
    efx_R_SparkStreaks(pos, count, velocityMin, velocityMax);
    efx_R_RicochetSprite(pos, (model_t *)TRES(0x7486C0), 0.1f, (float)w37_randf(0.5f, 1.0f));
}

/* 0372F0: R_RicochetSprite - a quickly fading glow sprite at pos, randomly rolled (duration is not used) */
void R_RicochetSprite(float *pos, model_t *model, float duration, float scale)
{
    byte *t = efx_CL_TempEntAlloc(pos, model);

    if (!t)
        return;
    EF(t, TE_RENDERAMT, byte) = 200;
    EF(t, TE_BASERENDERAMT, byte) = 200;
    I32(t, TE_RENDERMODE) = kRenderGlow_W37;
    I32(t, TE_RENDERFX) = kRenderFxNoDissipation_W37;
    F32(t, TE_SCALE) = scale;
    I32(t, TE_FLAGS) = FTENT_FADEOUT;
    I32(t, TE_VEL) = 0;
    I32(t, TE_VEL + 4) = 0;
    I32(t, TE_VEL + 8) = 0;
    memcpy(t + TE_ORIGIN, pos, 12);
    F32(t, TE_FADESPEED) = 8.0f;
    F32(t, TE_DIE) = (float)cl_time;
    I32(t, TE_FRAME) = 0;
    F32(t, TE_ANGLES + 8) = (float)(45 * RandomLong(0, 7));
}

/* 036F00: R_FunnelSprite - 9 x 9 glowing sprites on a grid 64 apart, 100..800 above org, flying down into org (or
 * out of it when reverse) */
void R_FunnelSprite(float *org, int modelIndex, int reverse)
{
    model_t *mod;
    byte *t;
    int frames, i, j;
    float lo, hi, dir[3], dest[2], vel, dist;
    xreal fl, dz, v, inv;

    if (!modelIndex) {
        Con_Printf("No modelindex for funnel!!\n");
        return;
    }
    mod = CL_GetModelByIndex(modelIndex);
    if (!mod) {
        Con_Printf("No model %d!\n", modelIndex);
        return;
    }
    frames = w37_framecount(mod);
    for (i = -256; i <= 256; i += 64) {
        for (j = -256; j <= 256; j += 64) {
            t = efx_CL_TempEntAlloc(org, mod);
            if (!t)
                return;
            if (reverse) {
                memcpy(t + TE_ORIGIN, org, 12);
                dest[0] = (float)(i + org[0]);
                dest[1] = (float)(j + org[1]);
                lo = 100.0f; hi = 800.0f;
                fl = w37_ranf(&lo, &hi);
                dz = ((xreal)hi - lo) * fl + org[2] + lo;
                dir[0] = dest[0] - F32(t, TE_ORIGIN);
                dir[1] = dest[1] - F32(t, TE_ORIGIN + 4);
                dir[2] = (float)(dz - F32(t, TE_ORIGIN + 8));
            } else {
                F32(t, TE_ORIGIN) = (float)(i + org[0]);
                F32(t, TE_ORIGIN + 4) = (float)(j + org[1]);
                lo = 100.0f; hi = 800.0f;
                fl = w37_ranf(&lo, &hi);
                dz = ((xreal)hi - lo) * fl + org[2] + lo;
                F32(t, TE_ORIGIN + 8) = (float)dz;
                dir[0] = org[0] - F32(t, TE_ORIGIN);
                dir[1] = org[1] - F32(t, TE_ORIGIN + 4);
                dir[2] = (float)(org[2] - dz);
            }
            vel = (float)(dz * 0.125f);
            F32(t, TE_FRAMERATE) = 10.0f;
            I32(t, TE_RENDERMODE) = kRenderGlow_W37;
            I32(t, TE_RENDERFX) = kRenderFxNoDissipation_W37;
            EF(t, TE_RENDERAMT, byte) = 200;
            EF(t, TE_BASERENDERAMT, byte) = 200;
            F32(t, TE_FRAMEMAX) = (float)frames;
            F32(t, TE_FRAMERATE) = (float)w37_randf(0.1f, 0.4f);
            I32(t, TE_FLAGS) = FTENT_ROTATE | FTENT_FADEOUT;
            dist = (float)w33_sqrt((xreal)dir[2] * dir[2] + (xreal)dir[1] * dir[1] + (xreal)dir[0] * dir[0]);
            if (dist != 0.0f) {
                inv = 1.0f / (xreal)dist;
                dir[0] = (float)(dir[0] * inv);
                dir[1] = (float)(dir[1] * inv);
                dir[2] = (float)(inv * dir[2]);
            }
            if (vel < 64.0f)
                vel = 64.0f;
            lo = 64.0f; hi = 128.0f;
            fl = w37_ranf(&lo, &hi);
            v = ((xreal)hi - lo) * fl + lo + vel;
            F32(t, TE_VEL) = (float)(dir[0] * v);
            F32(t, TE_VEL + 4) = (float)(dir[1] * v);
            F32(t, TE_VEL + 8) = (float)(dir[2] * v);
            F32(t, TE_FADESPEED) = 2.0f;
            F32(t, TE_DIE) = (float)(dist / v - 0.5 + cl_time);
        }
    }
}

/* 0373B0: R_RocketFlare - a glow sprite at pos for this frame (not while paused) */
void R_RocketFlare(float *pos)
{
    model_t *mod;
    byte *t;
    int frames;

    if (cl_time == cl_oldtime)
        return;
    mod = (model_t *)TRES(0x7486C8);   /* sprites/animglow01.spr */
    frames = mod ? w37_framecount(mod) : 1;
    t = efx_CL_TempEntAlloc(pos, mod);
    if (!t)
        return;
    I32(t, TE_RENDERMODE) = kRenderGlow_W37;
    EF(t, TE_RENDERAMT, byte) = 255;
    I32(t, TE_RENDERFX) = kRenderFxNoDissipation_W37;
    F32(t, TE_FRAMEMAX) = (float)frames;
    F32(t, TE_FRAMERATE) = 1.0f;
    memcpy(t + TE_ORIGIN, pos, 12);
    F32(t, TE_DIE) = (float)(cl_time + 0.01);
    F32(t, TE_FRAME) = (float)RandomLong(0, frames - 1);
}

/* 0374A0: R_BloodSprite - blood: 2..16 (+ size) drops of modelIndex2 in a darker shade, then a splat of
 * modelIndex, colored from the palette at colorIndex + 1..3 */
void R_BloodSprite(float *org, int colorIndex, int modelIndex, int modelIndex2, float size)
{
    model_t *mod;
    byte *t, *p, color[3], dark[3];
    int frames, n, r1;
    xreal fps;

    p = host_basepal + (RandomLong(1, 3) + colorIndex) * 8;
    color[0] = p[4];
    color[1] = p[2];
    color[2] = p[0];
    dark[0] = p[-4];
    dark[1] = p[-6];
    dark[2] = p[-8];
    if (modelIndex2 && (mod = CL_GetModelByIndex(modelIndex2)) != NULL) {
        frames = w37_framecount(mod);
        r1 = RandomLong(1, 8);
        n = Q_ftol((r1 + RandomLong(1, 8)) + (xreal)size);
        for (; n > 0; n--) {
            t = efx_CL_TempEntAlloc(org, mod);
            if (!t)
                continue;
            I32(t, TE_RENDERMODE) = 0;
            I32(t, TE_RENDERFX) = kRenderFxClampMinScale_W37;
            EF(t, TE_BASERENDERAMT, byte) = 250;
            EF(t, TE_RENDERAMT, byte) = 250;
            F32(t, TE_SCALE) = RandomFloat(size * 0.06666667f, size * 0.04f);
            EF(t, TE_RENDERCOLOR, byte) = dark[0];
            EF(t, TE_RENDERCOLOR + 1, byte) = dark[1];
            EF(t, TE_RENDERCOLOR + 2, byte) = dark[2];
            I32(t, TE_FLAGS) = FTENT_ROTATE | FTENT_SLOWGRAVITY | FTENT_COLLIDEWORLD;
            F32(t, TE_VEL) = (float)w37_randf(-96.0f, 95.0f);
            F32(t, TE_VEL + 4) = (float)w37_randf(-96.0f, 95.0f);
            F32(t, TE_VEL + 8) = (float)w37_randf(-32.0f, 95.0f);
            F32(t, TE_AVEL) = (float)w37_randf(-256.0f, -255.0f);
            F32(t, TE_AVEL + 4) = (float)w37_randf(-256.0f, -255.0f);
            I32(t, TE_FRAMERATE) = 0;
            F32(t, TE_AVEL + 8) = (float)w37_randf(-256.0f, -255.0f);
            F32(t, TE_DIE) = (float)(w37_randf(1.0f, 2.0f) + cl_time);
            F32(t, TE_FRAME) = (float)RandomLong(1, frames - 1);
            if (F32(t, TE_FRAME) > 8.0f)
                F32(t, TE_FRAME) = (float)(frames - 1);
            I32(t, TE_BOUNCEFACTOR) = 0;
            F32(t, TE_ANGLES + 8) = (float)RandomLong(0, 360);
        }
    }
    if (modelIndex && (mod = CL_GetModelByIndex(modelIndex)) != NULL) {
        frames = w37_framecount(mod);
        t = efx_CL_TempEntAllocHigh(org, mod);
        if (!t)
            return;
        I32(t, TE_RENDERMODE) = 0;
        I32(t, TE_RENDERFX) = kRenderFxClampMinScale_W37;
        EF(t, TE_BASERENDERAMT, byte) = 250;
        EF(t, TE_RENDERAMT, byte) = 250;
        F32(t, TE_SCALE) = RandomFloat(size * 0.04f, size * 0.028571429f);
        EF(t, TE_RENDERCOLOR, byte) = color[0];
        EF(t, TE_RENDERCOLOR + 1, byte) = color[1];
        EF(t, TE_RENDERCOLOR + 2, byte) = color[2];
        fps = frames * 4;
        I32(t, TE_FLAGS) = FTENT_SPRANIMATE;
        F32(t, TE_FRAMERATE) = (float)fps;
        I32(t, TE_VEL) = 0;
        I32(t, TE_VEL + 4) = 0;
        I32(t, TE_VEL + 8) = 0;
        F32(t, TE_DIE) = (float)(frames / fps + cl_time);
        I32(t, TE_FRAME) = 0;
        F32(t, TE_FRAMEMAX) = (float)frames;
        I32(t, TE_BOUNCEFACTOR) = 0;
        F32(t, TE_ANGLES + 8) = (float)RandomLong(0, 360);
    }
}

/* 037A50: R_DefaultSprite - a sprite at pos animating once through its frames (framerate, default 10) */
byte *R_DefaultSprite(float *pos, int spriteIndex, float framerate)
{
    model_t *mod;
    byte *t;
    int frames;

    if (cl_time == cl_oldtime)            /* paused */
        return NULL;
    mod = CL_GetModelByIndex(spriteIndex);
    if (!spriteIndex || !mod || EF(mod, MOD_TYPE_W37, int) != 1)
        return NULL;
    frames = ModelFrameCount(mod);
    t = efx_CL_TempEntAlloc(pos, mod);
    if (!t)
        return NULL;
    I32(t, TE_FLAGS) |= FTENT_SPRANIMATE;
    F32(t, TE_FRAMEMAX) = (float)frames;
    F32(t, TE_FRAMERATE) = 1.0f;
    if (framerate == 0.0f)
        framerate = 10.0f;
    F32(t, TE_FRAMERATE) = framerate;
    F32(t, TE_DIE) = (float)(frames / (xreal)framerate + cl_time);
    I32(t, TE_FRAME) = 0;
    memcpy(t + TE_ORIGIN, pos, 12);
    return t;
}

/* 037B30: R_Sprite_Smoke - pTemp becomes a gray smoke puff rising 30 units/s */
void R_Sprite_Smoke(byte *pTemp, float scale)
{
    int c;

    if (!pTemp)
        return;
    I32(pTemp, TE_RENDERMODE) = kRenderTransAlpha_W37;
    EF(pTemp, TE_RENDERAMT, byte) = 255;
    I32(pTemp, TE_RENDERFX) = 0;
    F32(pTemp, TE_VEL + 8) = 30.0f;
    c = RandomLong(20, 35);
    EF(pTemp, TE_RENDERCOLOR, byte) = (byte)c;
    EF(pTemp, TE_RENDERCOLOR + 1, byte) = (byte)c;
    EF(pTemp, TE_RENDERCOLOR + 2, byte) = (byte)c;
    F32(pTemp, TE_ORIGIN + 8) = F32(pTemp, TE_ORIGIN + 8) + 20.0f;
    F32(pTemp, TE_SCALE) = scale;
}

/* 037BA0: R_Sprite_Explode - pTemp becomes an explosion (additive unless TE_EXPLFLAG_NOADDITIVE) rising 8 units/s */
void R_Sprite_Explode(byte *pTemp, float scale, int flags)
{
    if (!pTemp)
        return;
    if (flags & TE_EXPLFLAG_NOADDITIVE_W37) {
        I32(pTemp, TE_RENDERMODE) = 0;
        EF(pTemp, TE_RENDERAMT, byte) = 255;
    } else {
        I32(pTemp, TE_RENDERMODE) = kRenderTransAdd_W37;
        EF(pTemp, TE_RENDERAMT, byte) = 180;
    }
    I32(pTemp, TE_RENDERFX) = 0;
    EF(pTemp, TE_RENDERCOLOR, byte) = 0;
    EF(pTemp, TE_RENDERCOLOR + 1, byte) = 0;
    EF(pTemp, TE_RENDERCOLOR + 2, byte) = 0;
    F32(pTemp, TE_ORIGIN + 8) = F32(pTemp, TE_ORIGIN + 8) + 10.0f;
    F32(pTemp, TE_VEL + 8) = 8.0f;
    F32(pTemp, TE_SCALE) = scale;
}

/* 037C10: R_Sprite_WallPuff - pTemp becomes a puff of dust, randomly rolled, for one frame */
void R_Sprite_WallPuff(byte *pTemp, float scale)
{
    if (!pTemp)
        return;
    I32(pTemp, TE_RENDERMODE) = kRenderTransAlpha_W37;
    EF(pTemp, TE_RENDERAMT, byte) = 255;
    I32(pTemp, TE_RENDERFX) = 0;
    EF(pTemp, TE_RENDERCOLOR, byte) = 0;
    EF(pTemp, TE_RENDERCOLOR + 1, byte) = 0;
    EF(pTemp, TE_RENDERCOLOR + 2, byte) = 0;
    F32(pTemp, TE_SCALE) = scale;
    F32(pTemp, TE_DIE) = (float)(cl_time + 0.01);
    I32(pTemp, TE_FRAME) = 0;
    F32(pTemp, TE_ANGLES + 8) = (float)RandomLong(0, 359);
}

/* 037C90: R_MultiGunshot - count shotgun pellets from org along dir, spread by noise (circular gaussian): ricochet
 * sounds, impact particles and decals (one of decalIndices) where they hit */
void R_MultiGunshot(float *org, float *dir, float *noise, int count, int decalCount, int *decalIndices)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    float angles[3], right[3], up[3], end[3];
    float lo1, hi1, lo2, hi2, x, y, fa, r1A, r2A, u0B, u1B, u2B, S2, D0;
    xreal fl, A, B, r0A, S0, S1, D1, D2;
    w33_pmtrace_t trace;
    int i, r, info;

    VectorAngles(dir, angles);
    AngleVectors(angles, NULL, right, up);
    for (i = 0; i < count; i++) {
        do {
            lo1 = -0.5f; hi1 = 0.5f;
            fa = (float)w37_ranf(&lo1, &hi1);
            lo2 = -0.5f; hi2 = 0.5f;
            fl = w37_ranf(&lo2, &hi2);
            x = (float)(((xreal)hi2 - lo2) * fl + ((xreal)hi1 - lo1) * fa + lo2 + lo1);
            lo1 = -0.5f; hi1 = 0.5f;
            fa = (float)w37_ranf(&lo1, &hi1);
            lo2 = -0.5f; hi2 = 0.5f;
            fl = w37_ranf(&lo2, &hi2);
            y = (float)(((xreal)hi2 - lo2) * fl + ((xreal)hi1 - lo1) * fa + lo2 + lo1);
        } while ((xreal)x * x + (xreal)y * y > 1.0f);
        r = RandomLong(0, decalCount - 1);
        A = x * (xreal)noise[0];
        r0A = right[0] * A;
        r1A = (float)(right[1] * A);
        r2A = (float)(right[2] * A);
        B = y * (xreal)noise[1];
        u0B = (float)(up[0] * B);
        u1B = (float)(up[1] * B);
        u2B = (float)(up[2] * B);
        S0 = u0B + r0A;
        S1 = u1B + (xreal)r1A;
        S2 = (float)(u2B + (xreal)r2A);
        D0 = (float)(S0 + dir[0]);
        D1 = S1 + dir[1];
        D2 = S2 + (xreal)dir[2];
        end[0] = (float)((float)(D0 * 4096.0f) + (xreal)org[0]);
        end[1] = (float)((float)(D1 * 4096.0f) + (xreal)org[1]);
        end[2] = (float)(D2 * 4096.0f + org[2]);
        EF(pmove, PM_USEHULL, int) = 2;
        trace = PM_PlayerTraceExt(org, end, 1, EF(pmove, PM_NUMPHYSENT_W37, int), (byte *)pmove + PM_PHYSENTS_W37, -1,
                                  NULL);
        if (trace.fraction != 1.0) {
            if (i & 2)
                efx_R_RicochetSound(trace.endpos);
            efx_R_BulletImpactParticles(trace.endpos);
            if (r_decals.value != 0.0f) {
                info = EF((byte *)pmove + PM_PHYSENTS_W37 + trace.ent * PE_SIZE, PE_INFO_W37, int);
                efx_R_DecalShoot(efx_Draw_DecalIndex(decalIndices[r]), info, 0, trace.endpos, 0);
            }
        }
    }
}

/* 038090: R_MuzzleFlash - a muzzle flash sprite at pos for one frame; type: the sprite (one of three, % 10) and
 * the scale (/ 10, tenths; 0 = 0.5) */
void R_MuzzleFlash(float *pos, int type)
{
    model_t *mod;
    byte *t;
    int idx, frames;
    float scale;

    idx = (type % 10) % 3;
    scale = (float)((type / 10) * 0.1);
    if (scale == 0.0f)
        scale = 0.5f;
    mod = (model_t *)cl_tentres[(0x7486F0 - 0x748674) / 4 + idx];   /* sprites/muzzleflash1..3.spr */
    frames = mod ? w37_framecount(mod) : 1;
    t = efx_CL_TempEntAlloc(pos, (model_t *)cl_tentres[(0x7486F0 - 0x748674) / 4 + idx]);
    if (!t)
        return;
    I32(t, TE_RENDERMODE) = kRenderTransAdd_W37;
    EF(t, TE_RENDERAMT, byte) = 255;
    I32(t, TE_RENDERFX) = 0;
    EF(t, TE_RENDERCOLOR, byte) = 255;
    EF(t, TE_RENDERCOLOR + 1, byte) = 255;
    EF(t, TE_RENDERCOLOR + 2, byte) = 255;
    F32(t, TE_SCALE) = scale;
    memcpy(t + TE_ORIGIN, pos, 12);
    F32(t, TE_DIE) = (float)(cl_time + 0.01);
    F32(t, TE_FRAME) = (float)RandomLong(0, frames - 1);
    I32(t, TE_ANGLES) = 0;
    I32(t, TE_ANGLES + 4) = 0;
    I32(t, TE_ANGLES + 8) = 0;
    F32(t, TE_FRAMEMAX) = (float)frames;
    if (idx == 0)
        F32(t, TE_ANGLES + 8) = (float)RandomLong(0, 20);   /* rifle flash */
    else
        F32(t, TE_ANGLES + 8) = (float)RandomLong(0, 359);
    R_AddTEntity(t + TE_ENTITY);
}

/* 038220: R_ParticleLine - a line of particles from start to end in the palette color nearest r, g, b */
void R_ParticleLine(float *start, float *end, int r, int g, int b, float life)
{
    PM_ParticleLine(start, end, R_LookupColor(r, g, b), life, 0);
}

/* 038260: R_ParticleBox - the edges of the box mins..maxs in particles */
void R_ParticleBox(float *mins, float *maxs, int r, int g, int b, float life)
{
    float org[3], tmaxs[3], tmins[3];
    int color = R_LookupColor(r, g, b);

    org[0] = (float)((mins[0] + (xreal)maxs[0]) * 0.5);
    tmaxs[0] = maxs[0] - org[0];
    tmins[0] = mins[0] - org[0];
    org[1] = (float)((mins[1] + (xreal)maxs[1]) * 0.5);
    tmaxs[1] = maxs[1] - org[1];
    tmins[1] = mins[1] - org[1];
    org[2] = (float)((maxs[2] + (xreal)mins[2]) * 0.5);
    tmaxs[2] = maxs[2] - org[2];
    tmins[2] = mins[2] - org[2];
    PM_DrawBBox(tmins, tmaxs, org, color, life);
}

/* the original's inlined MSG_ReadByte, MSG_ReadShort and MSG_ReadWord (byte reading only) */
static int w37_readbyte(void)
{
    if (msg_readcount + 1 > net_message.cursize) {
        msg_badread = 1;
        return -1;
    }
    return net_message.data[msg_readcount++];
}

static int w37_readshort(void)
{
    int c;

    if (msg_readcount + 2 > net_message.cursize) {
        msg_badread = 1;
        return -1;
    }
    c = (short)(net_message.data[msg_readcount] + (net_message.data[msg_readcount + 1] << 8));
    msg_readcount += 2;
    return c;
}

static int w37_readword(void)
{
    int c;

    if (msg_readcount + 2 > net_message.cursize) {
        msg_badread = 1;
        return -1;
    }
    c = net_message.data[msg_readcount] + (net_message.data[msg_readcount + 1] << 8);
    msg_readcount += 2;
    return c;
}

/* 03AF80: CL_FxBlend (eax = e) - the entity's alpha for its renderfx: pulses, fades (which change renderamt),
 * strobes, flickers, the distance fade of holograms; 0..255 */
int CL_FxBlend(byte *e)
{
    int blend, v;
    float offset, tmp0;
    xreal tmp1, tmp2, dist;
    byte *amt = e + ENT_RENDERAMT_W37;

    offset = (float)(EF(e, ENT_NUMBER_W37, short) * 363.0);   /* de-syncs the entities */
    switch (I32(e, ENT_RENDERFX_W37)) {
    case 1:     /* kRenderFxPulseSlow */
        blend = Q_ftol(R_sin_w33((xreal)cl_time + cl_time + offset) * 16.0 + *amt);
        break;
    case 2:     /* kRenderFxPulseFast */
        blend = Q_ftol(R_sin_w33(cl_time * (xreal)8.0 + offset) * 16.0 + *amt);
        break;
    case 3:     /* kRenderFxPulseSlowWide */
        blend = Q_ftol(R_sin_w33((xreal)cl_time + cl_time + offset) * 64.0 + *amt);
        break;
    case 4:     /* kRenderFxPulseFastWide */
        blend = Q_ftol(R_sin_w33(cl_time * (xreal)8.0 + offset) * 64.0 + *amt);
        break;
    case 5:     /* kRenderFxFadeSlow */
        if (*amt > 0)
            (*amt)--;
        else
            *amt = 0;
        blend = *amt;
        break;
    case 6:     /* kRenderFxFadeFast */
        if (*amt > 3)
            *amt -= 4;
        else
            *amt = 0;
        blend = *amt;
        break;
    case 7:     /* kRenderFxSolidSlow */
        if (*amt < 255)
            (*amt)++;
        else
            *amt = 255;
        blend = *amt;
        break;
    case 8:     /* kRenderFxSolidFast */
        if (*amt < 252)
            *amt += 4;
        else
            *amt = 255;
        blend = *amt;
        break;
    case 9:     /* kRenderFxStrobeSlow */
        v = Q_ftol(R_sin_w33(cl_time * (xreal)4.0 + offset) * 20.0);
        goto strobe;
    case 10:    /* kRenderFxStrobeFast */
        v = Q_ftol(R_sin_w33(cl_time * (xreal)16.0 + offset) * 20.0);
        goto strobe;
    case 11:    /* kRenderFxStrobeFaster */
        v = Q_ftol(R_sin_w33(cl_time * (xreal)36.0 + offset) * 20.0);
        goto strobe;
    case 12:    /* kRenderFxFlickerSlow */
        v = Q_ftol((R_sin_w33(cl_time * (xreal)17.0 + offset) + R_sin_w33((xreal)cl_time + cl_time)) * 20.0);
        goto strobe;
    case 13:    /* kRenderFxFlickerFast */
        v = Q_ftol((R_sin_w33(cl_time * (xreal)23.0 + offset) + R_sin_w33(cl_time * (xreal)16.0)) * 20.0);
    strobe:
        if (v < 0)
            return 0;
        blend = *amt;
        break;
    case 15:    /* kRenderFxDistort */
    case 16:    /* kRenderFxHologram: fades out with the distance */
        tmp0 = F32(e, ENT_ORIGIN_W35) - r_origin[0];
        tmp1 = (xreal)F32(e, ENT_ORIGIN_W35 + 4) - r_origin[1];
        tmp2 = (xreal)F32(e, ENT_ORIGIN_W35 + 8) - r_origin[2];
        dist = vpn[2] * tmp2 + vpn[1] * tmp1 + vpn[0] * (xreal)tmp0;
        if (I32(e, ENT_RENDERFX_W37) == 15)
            dist = 1.0f;
        else if (dist <= 0.0f)
            return 0;
        *amt = 180;
        if (dist <= 100.0f)
            blend = 180 + RandomLong(-32, 31);
        else
            blend = Q_ftol((1.0 - (dist - 100.0f) * 0.0025) * 180.0) + RandomLong(-32, 31);
        break;
    default:
        blend = *amt;
        break;
    }
    if (blend > 255)
        return 255;
    if (blend < 0)
        return 0;
    return blend;
}
