/* environment_c2.c: rain, snow, gusts of wind and blowing grass around the local player (environment.cpp of the client;
 * func_rain and func_snow of the map choose the weather) */
#include "environment_c2.h"
#include "materials_c2.h"
extern void *CPartWindPuff_vtbl[], *CPartGrass_vtbl[], *CPartRainDrop_vtbl[], *CPartSnowFlake_vtbl[];
GLOBAL(vec3_t, g_vPlayerVelocity);           /* 56938C */
GLOBAL(vec3_t, v_angles);                    /* 56D690 */
GLOBAL(vec3_t, pm_localorigin);              /* 56D69C */
float *Vector_Normalize(const float *v, float *result);
void VectorAngles(const float *forward, float *angles);
#define CHAR_TEX_GRASS 'A'
static inline xreal Distance(const float *a, const float *b)
{
    xreal x = (xreal)a[0] - b[0], y = (xreal)a[1] - b[1], z = (xreal)a[2] - b[2];

    return sqrtl(x * x + y * y + z * z);
}

/* ---- the default virtuals of a particle: CBaseParticle of particleman.h passes everything on to the manager ---- */
/* 1CC8B0: CBaseParticle_Think */
void CBaseParticle_Think(CBaseParticle *self, float time) { V_IParticleMan_CoreThink(g_pParticleMan, self, time); }
/* 1CC8D0: CBaseParticle_Draw */
void CBaseParticle_Draw(CBaseParticle *self) { V_IParticleMan_CoreDraw(g_pParticleMan, self); }
/* 1CC8E0: CBaseParticle_Animate */
void CBaseParticle_Animate(CBaseParticle *self, float time) { V_IParticleMan_CoreAnimate(g_pParticleMan, self, time); }
/* 1CC900: CBaseParticle_AnimateAndDie */
void CBaseParticle_AnimateAndDie(CBaseParticle *self, float time) { V_IParticleMan_CoreAnimateAndDie(g_pParticleMan, self, time); }
/* 1CC920: CBaseParticle_Expand */
void CBaseParticle_Expand(CBaseParticle *self, float time) { V_IParticleMan_CoreExpand(g_pParticleMan, self, time); }
/* 1CC940: CBaseParticle_Contract */
void CBaseParticle_Contract(CBaseParticle *self, float time) { V_IParticleMan_CoreContract(g_pParticleMan, self, time); }
/* 1CC960: CBaseParticle_Fade */
void CBaseParticle_Fade(CBaseParticle *self, float time) { V_IParticleMan_CoreFade(g_pParticleMan, self, time); }
/* 1CC980: CBaseParticle_Spin */
void CBaseParticle_Spin(CBaseParticle *self, float time) { V_IParticleMan_CoreSpin(g_pParticleMan, self, time); }
/* 1CC9A0: CBaseParticle_CalculateVelocity */
void CBaseParticle_CalculateVelocity(CBaseParticle *self, float time) { V_IParticleMan_CoreCalculateVelocity(g_pParticleMan, self, time); }
/* 1CC9C0: CBaseParticle_CheckCollision */
void CBaseParticle_CheckCollision(CBaseParticle *self, float time) { V_IParticleMan_CoreCheckCollision(g_pParticleMan, self, time); }
/* 1CC9E0: CBaseParticle_Touch */
void CBaseParticle_Touch(CBaseParticle *self, float x, float y, float z, float normalX, float normalY, float normalZ, int index)
{
    V_IParticleMan_CoreTouch(g_pParticleMan, self, x, y, z, normalX, normalY, normalZ, index);
}
/* 1CCA30: CBaseParticle_Die */
void CBaseParticle_Die(CBaseParticle *self) { V_IParticleMan_CoreDie(g_pParticleMan, self); }
/* 1CCA40: CBaseParticle_Force */
void CBaseParticle_Force(CBaseParticle *self) { V_IParticleMan_CoreForce(g_pParticleMan, self); }
/* 1CCA50: CBaseParticle_CheckVisibility */
bool_t CBaseParticle_CheckVisibility(CBaseParticle *self) { return V_IParticleMan_CoreCheckVisibility(g_pParticleMan, self); }
/* 1CCA60: CBaseParticle_InitializeSprite */
void CBaseParticle_InitializeSprite(CBaseParticle *self, float x, float y, float z, float normalX, float normalY, float normalZ, void *sprite, float size, float brightness)
{
    V_IParticleMan_CoreInitializeSprite(g_pParticleMan, self, x, y, z, normalX, normalY, normalZ, sprite, size, brightness);
}

/* ---- angles ---- */
/* 1CCAC0: VecToYaw_cl */
float VecToYaw_cl(float x, float y, float z)
{
    xreal yaw;

    if (y == 0 && x == 0)
        return 0;
    yaw = (int)(atan2l(y, x) * 180 * 0.31831927423205475);
    return yaw < 0 ? yaw + 360 : yaw;
}

/* 1CCB30: AngleMod_cl - wrong below -360 */
float AngleMod_cl(float angle)
{
    if (angle < 0)
        return (xreal)((1 - (int)(angle * -0.0027777778f)) * 360) + angle;
    if (angle >= 360)
        return angle - (xreal)((int)(angle * 0.0027777778f) * 360);
    return angle;
}

/* ---- blowing grass ---- */
/* 1CCD50: CEnvironment_CheckGrass - does the map have grass? */
void CEnvironment_CheckGrass(CClientEnvironment *self)
{
    int i;

    for (i = 0; i < MAX_MATERIALS; i++) {
        const material_info_t *info = Material_GetInfo(i);

        if (info && info->type == CHAR_TEX_GRASS) {
            self->m_bHasGrass = TRUE;
            self->m_bFirstGrass = TRUE;
            return;
        }
    }
}

/* 1CCBA0: CEnvironment_Reset */
void CEnvironment_Reset(CClientEnvironment *self)
{
    float x, y;

    VectorSet(self->m_vecWeatherOrigin, 0, 0, 0);
    VectorSet(self->m_vecGrassOrigin, 0, 0, 0);
    self->m_flWindMinX = self->m_flWindMinY = -80;
    self->m_flWindMaxX = self->m_flWindMaxY = 80;
    self->m_flWeatherTime = 0;
    self->m_bHasGrass = FALSE;
    self->m_bFirstGrass = TRUE;
    self->m_flGrassTime = 0;
    self->m_flMinWindWait = 15;
    self->m_flMaxWindWait = 30;
    self->m_iGrassAlive = 0;
    CEnvironment_CheckGrass(self);
    y = gEngfuncs.pfnRandomFloat(self->m_flWindMinY, self->m_flWindMaxY);
    x = gEngfuncs.pfnRandomFloat(self->m_flWindMinX, self->m_flWindMaxX);
    VectorSet(self->m_vecWind, x, y, 0);
    y = gEngfuncs.pfnRandomFloat(self->m_flWindMinY, self->m_flWindMaxY);
    x = gEngfuncs.pfnRandomFloat(self->m_flWindMinX, self->m_flWindMaxX);
    VectorSet(self->m_vecDesiredWind, x, y, 0);
    self->m_flWindTime = gEngfuncs.GetClientTime();
    self->m_pRainSprite = GetSpriteModel("sprites/rain.spr");
    self->m_pSnowSprite = GetSpriteModel("sprites/snowflake.spr");
    self->m_pRipple = GetSpriteModel("sprites/ripple.spr");
    self->m_pRainSplash = GetSpriteModel("sprites/wsplash3.spr");
    GetSpriteModel("sprites/glass_01.spr");
}

/* 1CD400: CEnvironment_CreateGrass - one blade 10 units above origin (which moves up) */
void CEnvironment_CreateGrass(CClientEnvironment *self, float *origin, float angleX, float angleY, float angleZ, float size)
{
    CBaseParticle *p;
    void *sprite;

    if (!g_pParticleMan)
        return;
    sprite = gEngfuncs.pfnRandomLong(0, 1) ? self->m_pGrassSprite1 : self->m_pGrassSprite2;
    if (!sprite)
        sprite = GetSpriteModel("sprites/grass_03.spr");
    if (!sprite)
        return;
    p = NewParticle(sizeof(CBaseParticle), CPartGrass_vtbl);
    if (!p)
        return;
    origin[2] += 10;
    V_CBaseParticle_InitializeSprite(p, VEC(origin), angleX, angleY, angleZ, sprite, size, 1);
    SetCullFlag(p, CULL_PVS | CULL_FRUSTUM_PLANE);
    SetLightFlag(p, LIGHT_COLOR);
    p->m_iAfterDampFlags = TRI_COLLIDEWORLD;
    p->m_iCollisionFlags |= TRI_COLLIDEWORLD;
    VectorSet(p->m_vVelocity, 0, 0, 0);
    VectorSet(p->m_vAVelocity, 0, 0, 0);
    VectorSet(p->m_vAngles, angleX, angleY, angleZ);
    p->m_flGravity = 0;
    p->m_iRendermode = kRenderTransAlpha;
    p->m_flSize = size;
    p->m_flDieTime = gEngfuncs.GetClientTime() + 99999;
    VectorSet(p->m_vColor, 125, 125, 125);
    p->m_flFadeSpeed = -1;
}

/* plant a blade below start when there is grass; end is the lowest point of the trace */
static inline void PlantGrass(CClientEnvironment *self, pmtrace_t *tr, float *end)
{
    vec3_t angles = { 0, gEngfuncs.pfnRandomFloat(0, 359), 0 };
    const material_info_t *info = Material_GetInfo(Material_FromTrace(tr, tr->endpos, end));

    if (info && info->type == CHAR_TEX_GRASS)
        CEnvironment_CreateGrass(self, tr->endpos, VEC(angles), gEngfuncs.pfnRandomFloat(self->m_flGrassMinSize, self->m_flGrassMaxSize));
}

/* 1CCD90: CEnvironment_CreateGrassField - blades all over the square around the player */
void CEnvironment_CreateGrassField(CClientEnvironment *self, int count, float radius)
{
    for (; count > 0; count--) {
        vec3_t start, end;
        pmtrace_t tr;

        VectorCopy(self->m_vecGrassOrigin, start);
        start[0] += gEngfuncs.pfnRandomFloat(-radius, radius);
        start[1] += gEngfuncs.pfnRandomFloat(-radius, radius);
        VectorSet(end, start[0], start[1], -800);
        start[2] += 36;
        gEngfuncs.pEventAPI->EV_SetTraceHull(2);
        gEngfuncs.pEventAPI->EV_PlayerTrace(start, end, 8, -1, &tr);
        PlantGrass(self, &tr, end);
    }
}

/* 1CCF20: CEnvironment_CreateGrassRing - the player moved: blades at the new edge that the old position did not cover */
void CEnvironment_CreateGrassRing(CClientEnvironment *self, int count, float minRadius, float maxRadius, const float *oldOrigin)
{
    for (; count > 0; count--) {
        float distance = gEngfuncs.pfnRandomFloat(minRadius, maxRadius);
        xreal angle = gEngfuncs.pfnRandomFloat(0, 359) * 3.14159265f * 0.0055555557f;
        vec3_t start, end;
        pmtrace_t tr;

        VectorCopy(self->m_vecGrassOrigin, start);
        start[0] += cosl(angle) * distance;
        start[1] += sinl(angle) * distance;
        start[2] += 36;
        if (!self->m_bFirstGrass && (xreal)self->m_flGrassRadius + 50 > Distance(oldOrigin, start))
            continue;
        VectorSet(end, start[0], start[1], -800);
        gEngfuncs.pEventAPI->EV_SetTraceHull(2);
        gEngfuncs.pEventAPI->EV_PlayerTrace(start, end, 8, -1, &tr);
        if (tr.startsolid || tr.allsolid)
            continue;
        PlantGrass(self, &tr, end);
    }
}

/* 1CD140: CEnvironment_UpdateGrass */
void CEnvironment_UpdateGrass(CClientEnvironment *self)
{
    vec3_t oldOrigin;

    if (gEngfuncs.GetClientTime() < self->m_flGrassTime)
        return;
    VectorCopy(self->m_vecGrassOrigin, oldOrigin);
    if (Distance(gEngfuncs.GetLocalPlayer()->origin, oldOrigin) < 50)
        return;
    VectorCopy(gEngfuncs.GetLocalPlayer()->origin, self->m_vecGrassOrigin);
    self->m_flGrassTime = gEngfuncs.GetClientTime() + 0.3f;
    if (!self->m_bFirstGrass)
        CEnvironment_CreateGrassRing(self, self->m_iGrassCount, self->m_flGrassRadius, self->m_flGrassRadius + 50, oldOrigin);
    else {
        xreal radius;

        CEnvironment_CreateGrassField(self, (int)(self->m_iGrassCount * 1.27323949f), self->m_flGrassRadius + 50);
        radius = self->m_flGrassRadius;
        self->m_iGrassCount = (int)((radius * 100 + 2500) / (radius * radius) * self->m_iGrassCount);
        self->m_bFirstGrass = FALSE;
    }
}

/* 1CD2C0: CPartGrass_Think - fades in the distance, invisible behind the player */
void CPartGrass_Think(CBaseParticle *self, float time)
{
    vec3_t offset, dir;
    float distance;
    xreal dot;
    int i;

    for (i = 0; i < 3; i++)
        offset[i] = self->m_vOrigin[i] - pm_localorigin[i];
    Vector_Normalize(offset, dir);
    dot = (xreal)dir[2] * g_Environment.m_vecForward[2] + (xreal)dir[1] * g_Environment.m_vecForward[1] + (xreal)dir[0] * g_Environment.m_vecForward[0];
    distance = Distance(self->m_vOrigin, pm_localorigin);
    if ((xreal)g_Environment.m_flGrassRadius + 50 < distance)
        self->m_flDieTime = time;
    else if (dot < 0.5)
        self->m_flBrightness = 0;
    else {
        xreal fadeStart = (xreal)g_Environment.m_flGrassRadius - 255;

        self->m_flBrightness = 255;
        if (distance > fadeStart) {
            xreal brightness = 255 - (distance - fadeStart);

            self->m_flBrightness = brightness <= 0 ? 1 : brightness;
        }
    }
    if (self->m_flDieTime <= time)
        g_Environment.m_iGrassAlive--;
    V_IParticleMan_CoreThink(g_pParticleMan, self, time);
}

/* ---- wind ---- */
/* 1CD5D0: CEnvironment_UpdateWind - turn the wind towards the desired direction; a new one after some time */
void CEnvironment_UpdateWind(CClientEnvironment *self)
{
    float frametime = gEngfuncs.GetClientTime() - self->m_flOldTime;
    vec3_t dir, angles, forward;
    float idealYaw, x, y;
    xreal yaw;
    int i;

    if (gEngfuncs.GetClientTime() >= self->m_flWindTime) {
        float wait;

        y = gEngfuncs.pfnRandomFloat(self->m_flWindMinY, self->m_flWindMaxY);
        x = gEngfuncs.pfnRandomFloat(self->m_flWindMinX, self->m_flWindMaxX);
        VectorSet(self->m_vecDesiredWind, x, y, 0);
        wait = gEngfuncs.pfnRandomFloat(self->m_flMinWindWait, self->m_flMaxWindWait);
        self->m_flWindTime = gEngfuncs.GetClientTime() + wait;
        self->m_flDesiredWindSpeed = sqrtl((xreal)self->m_vecDesiredWind[0] * self->m_vecDesiredWind[0] + (xreal)self->m_vecDesiredWind[1] * self->m_vecDesiredWind[1] + (xreal)self->m_vecDesiredWind[2] * self->m_vecDesiredWind[2]);
        Vector_Normalize(self->m_vecDesiredWind, dir);
        self->m_flIdealYaw = VecToYaw_cl(VEC(dir));
    }
    Vector_Normalize(self->m_vecWind, dir);
    VectorAngles(dir, angles);
    yaw = AngleMod_cl(angles[1]);
    idealYaw = self->m_flIdealYaw;
    if (yaw != idealYaw) {
        float step = (xreal)frametime * 5;
        xreal move = idealYaw - yaw;

        if (idealYaw > yaw) {
            if (move >= 180)
                move -= 360;
        } else if (move <= -180)
            move += 360;
        if (move > 0) {
            if (move > step)
                move = step;
        } else if (move < -step)
            move = -step;
        angles[1] = AngleMod_cl(yaw + move);
    }
    gEngfuncs.pfnAngleVectors(angles, forward, NULL, NULL);
    for (i = 0; i < 3; i++)
        self->m_vecWind[i] = (xreal)forward[i] * self->m_flDesiredWindSpeed;
}

/* 1CE870: CPartWindPuff_Touch - glides along the wall, faster */
void CPartWindPuff_Touch(CBaseParticle *self, float x, float y, float z, float normalX, float normalY, float normalZ, int index)
{
    vec3_t velocity, side, dir;
    float speed;
    xreal scale;
    int i;

    speed = sqrtl((xreal)self->m_vVelocity[2] * self->m_vVelocity[2] + (xreal)self->m_vVelocity[1] * self->m_vVelocity[1] + (xreal)self->m_vVelocity[0] * self->m_vVelocity[0]);
    if (speed == 0)
        VectorSet(velocity, 0, 0, 0);
    else
        Vector_Normalize(self->m_vVelocity, velocity);
    side[0] = (xreal)normalZ * velocity[1] - (xreal)normalY * velocity[2];
    side[1] = (xreal)normalX * velocity[2] - (xreal)normalZ * velocity[0];
    side[2] = (xreal)normalY * velocity[0] - (xreal)normalX * velocity[1];
    velocity[0] = (xreal)side[1] * normalZ - (xreal)side[2] * normalY;
    velocity[1] = (xreal)side[2] * normalX - (xreal)normalZ * side[0];
    velocity[2] = (xreal)normalY * side[0] - (xreal)side[1] * normalX;
    if (speed > 300)
        speed = 300;
    Vector_Normalize(velocity, dir);
    scale = (xreal)speed * 1.5f;
    for (i = 0; i < 3; i++)
        self->m_vVelocity[i] = dir[i] * scale;
}

/* 1CEA50: CPartWindPuff_Think - fades in, then out in the last three seconds */
void CPartWindPuff_Think(CBaseParticle *self, float time)
{
    if ((xreal)self->m_flDieTime - time > 3) {
        if (self->m_flBrightness < 100)
            self->m_flBrightness = ((xreal)time - self->m_flTimeCreated) * 5 + 3 + self->m_flBrightness;
    } else {
        if (self->m_flBrightness > 0)
            self->m_flBrightness -= ((xreal)time - self->m_flTimeCreated) * 0.4;
        if (self->m_flBrightness < 0) {
            self->m_flBrightness = 0;
            self->m_flDieTime = gEngfuncs.GetClientTime();
        }
    }
    V_IParticleMan_CoreThink(g_pParticleMan, self, time);
}

/* 1CEB00: CEnvironment_CreateWindPuff - a puff of dust that the wind drives over the ground */
void CEnvironment_CreateWindPuff(float *origin, CClientEnvironment *self)
{
    void *sprite = GetSpriteModel("sprites/gas_puff_01.spr");
    CBaseParticle *p;

    if (!sprite)
        return;
    p = NewParticle(sizeof(CBaseParticle), CPartWindPuff_vtbl);
    if (!p)
        return;
    origin[2] += 10;
    V_CBaseParticle_InitializeSprite(p, VEC(origin), 0, 0, 0, sprite, gEngfuncs.pfnRandomFloat(50, 75), 1);
    p->m_iNumFrames = SPRITE_NUMFRAMES(sprite);
    strcpy_(p->m_szClassname, "wind_particle");
    p->m_iFrame = gEngfuncs.pfnRandomLong(p->m_iNumFrames / 2, p->m_iNumFrames);
    p->m_vVelocity[0] = self->m_vecWind[0] / (xreal)gEngfuncs.pfnRandomFloat(1, 2);
    p->m_vVelocity[1] = self->m_vecWind[1] / (xreal)gEngfuncs.pfnRandomFloat(1, 2);
    p->m_flGravity = 0;
    p->m_iCollisionFlags |= TRI_COLLIDEWORLD;
    if (gEngfuncs.pfnRandomFloat(0, 1) < 0.1) {
        p->m_vVelocity[0] *= 0.5;
        p->m_vVelocity[1] *= 0.5;
    }
    SetCullFlag(p, CULL_PVS | CULL_FRUSTUM_SPHERE);
    SetLightFlag(p, LIGHT_NONE);
    p->m_iRenderFlags |= RENDER_FACEPLAYER_ROTATEZ;
    p->m_iRendermode = kRenderTransAlpha;
    p->m_vAVelocity[2] = gEngfuncs.pfnRandomFloat(-1, 1);
    VectorSet(p->m_vColor, 128, 128, 128);
    p->m_flScaleSpeed = 0.4f;
    p->m_flDampingTime = 0;
    p->m_iFrame = 0;
    p->m_flMass = 1;
    p->m_flBounceFactor = 0;
    p->m_flFadeSpeed = -1;
    p->m_flDieTime = gEngfuncs.GetClientTime() + 6.0;
}

/* ---- rain ---- */
/* 1CDE00: FindWaterSurface - where the contents change between start and the end of the trace; FALSE when both are the same */
int FindWaterSurface(float *start, pmtrace_t *tr, float *surface)
{
    int endContents = gEngfuncs.PM_PointContents(tr->endpos, NULL);
    vec3_t from, to;

    if (endContents == gEngfuncs.PM_PointContents(start, NULL))
        return FALSE;
    VectorCopy(start, from);
    VectorCopy(tr->endpos, to);
    for (;;) {
        xreal dx = (xreal)to[0] - from[0];
        float dy = to[1] - from[1], dz = to[2] - from[2], halfZ;
        vec3_t middle;
        int contents;

        if (!(sqrtl(dx * dx + (xreal)dy * dy + (xreal)dz * dz) > 4))
            break;
        halfZ = (xreal)dz * 0.5f;
        middle[0] = dx * 0.5f + from[0];
        middle[1] = (xreal)dy * 0.5f + from[1];
        middle[2] = (xreal)halfZ + from[2];
        contents = gEngfuncs.PM_PointContents(from, NULL);
        if (gEngfuncs.PM_PointContents(middle, NULL) == contents)
            VectorCopy(middle, from);
        else
            VectorCopy(middle, to);
    }
    VectorCopy(from, surface);
    return TRUE;
}

/* 1CDF60: CPartRainDrop_Touch - a ripple when it fell into water, and a splash */
void CPartRainDrop_Touch(CPartRainDrop *self, float x, float y, float z, float normalX, float normalY, float normalZ, int index)
{
    vec3_t start, end, surface, angles;
    CBaseParticle *p;
    pmtrace_t tr;
    float time, size;

    if (self->m_bTouched == TRUE)
        return;
    self->m_bTouched = TRUE;
    VectorSet(start, self->m_vOrigin[0], self->m_vOrigin[1], self->m_vOrigin[2] + 32);
    VectorSet(end, self->m_vOrigin[0], self->m_vOrigin[1], self->m_vOrigin[2] - 16);
    gEngfuncs.pEventAPI->EV_PlayerTrace(start, end, 8, -1, &tr);
    {
        vec3_t down = { normalX, normalY, -normalZ };

        VectorAngles(down, angles);
    }
    if (FindWaterSurface(start, &tr, surface)) {
        p = NewParticle(sizeof(CBaseParticle), CBaseParticle_vtbl);
        if (p) {
            V_CBaseParticle_InitializeSprite(p, VEC(surface), VEC(angles), g_Environment.m_pRipple, 15, 110);
            SetCullFlag(p, CULL_PVS | CULL_FRUSTUM_SPHERE);
            SetLightFlag(p, LIGHT_INTENSITY);
            VectorSet(p->m_vColor, 255, 255, 255);
            p->m_iRendermode = kRenderTransAdd;
            p->m_flFadeSpeed = 2;
            p->m_flScaleSpeed = 1;
            p->m_flDieTime = gEngfuncs.GetClientTime() + 2.0;
        }
    }
    time = gEngfuncs.GetClientTime();
    p = NewParticle(sizeof(CBaseParticle), CBaseParticle_vtbl);
    if (!p)
        return;
    size = gEngfuncs.pfnRandomLong(20, 25);
    V_CBaseParticle_InitializeSprite(p, self->m_vOrigin[0] + (float)(normalX * 5), self->m_vOrigin[1] + (float)(normalY * 5), self->m_vOrigin[2] + (xreal)normalZ * 5, 90, 0, 0, g_Environment.m_pRainSplash, size, 125);
    SetCullFlag(p, CULL_PVS | CULL_FRUSTUM_SPHERE);
    SetLightFlag(p, LIGHT_INTENSITY);
    VectorSet(p->m_vColor, 255, 255, 255);
    p->m_iRendermode = kRenderTransAdd;
    p->m_flMass = 1;
    p->m_flGravity = 0.1f;
    p->m_iNumFrames = SPRITE_NUMFRAMES(g_Environment.m_pRainSplash);
    p->m_iFramerate = gEngfuncs.pfnRandomLong(30, 60);
    p->m_flDieTime = time + 0.3;
    p->m_iCollisionFlags |= TRI_ANIMATEDIE;
    p->m_iRenderFlags |= RENDER_FACEPLAYER;
}

/* 1CE260: CPartRainDrop_Think - the streak leans with the wind as the viewer sees it */
void CPartRainDrop_Think(CPartRainDrop *self, float time)
{
    vec3_t view, forward, right, up;

    gEngfuncs.GetViewAngles(view);
    gEngfuncs.pfnAngleVectors(view, forward, right, up);
    self->m_vAngles[1] = view[1];
    self->m_vAngles[2] = atan2l(((xreal)right[0] * self->m_vVelocity[0] + (xreal)right[1] * self->m_vVelocity[1] + (xreal)right[2] * self->m_vVelocity[2]) / self->m_vVelocity[2], 1) * 57.29746936176985;
    if (self->m_flBrightness < 155)
        self->m_flBrightness += 6.5;
    V_IParticleMan_CoreThink(g_pParticleMan, self, time);
}

/* 1CE300: CEnvironment_CreateRainDrop */
void CEnvironment_CreateRainDrop(const float *origin, CClientEnvironment *self)
{
    CPartRainDrop *p;
    float time;

    if (!g_Environment.m_pRainSprite)
        return;
    p = NewParticle(sizeof(CPartRainDrop), CPartRainDrop_vtbl);
    if (!p)
        return;
    time = gEngfuncs.GetClientTime();
    V_CBaseParticle_InitializeSprite(p, VEC(origin), 0, 0, 0, g_Environment.m_pRainSprite, 2, 1);
    p->m_flStretchY = 40;
    p->m_flDieTime = time + 1;
    strcpy_(p->m_szClassname, "particle_rain");
    p->m_vVelocity[0] = self->m_vecWind[0];
    p->m_vVelocity[1] = self->m_vecWind[1];
    p->m_vVelocity[2] = gEngfuncs.pfnRandomFloat(-500, -800);
    SetCullFlag((CBaseParticle *)p, CULL_PVS | CULL_FRUSTUM_PLANE);
    SetLightFlag((CBaseParticle *)p, LIGHT_NONE);
    p->m_iCollisionFlags |= TRI_COLLIDEWORLD | TRI_COLLIDEKILL | TRI_WATERTRACE;
    VectorSet(p->m_vColor, 255, 255, 255);
    p->m_flGravity = 0;
    p->m_iRendermode = kRenderTransAlpha;
    p->m_bTouched = FALSE;
}

static inline int IsSky(const char *texture) { return texture && texture[0] == 's' && texture[1] == 'k' && texture[2] == 'y'; }
/* the direction times the length of the player's velocity: the velocity again */
static inline void PlayerVelocity(float *velocity)
{
    vec3_t v, dir;
    xreal speed;
    int i;

    VectorCopy(g_vPlayerVelocity, v);
    Vector_Normalize(v, dir);
    speed = sqrtl((xreal)g_vPlayerVelocity[2] * g_vPlayerVelocity[2] + (xreal)g_vPlayerVelocity[1] * g_vPlayerVelocity[1] + (xreal)g_vPlayerVelocity[0] * g_vPlayerVelocity[0]);
    for (i = 0; i < 3; i++)
        velocity[i] = dir[i] * speed;
}

/* a random point above the viewer; TRUE when there is only sky over it */
static inline int FindSkyPoint(const CClientEnvironment *self, const float *velocity, float range, float *start, float *end, pmtrace_t *tr)
{
    xreal distance = gEngfuncs.pfnRandomFloat(0, range);
    vec3_t point;
    xreal z;

    if (gEngfuncs.pfnRandomLong(0, 5) < 3)
        distance = -distance;
    point[0] = self->m_vecWeatherOrigin[0] + distance;
    point[1] = gEngfuncs.pfnRandomFloat(-range, range) + (xreal)self->m_vecWeatherOrigin[1];
    z = gEngfuncs.pfnRandomFloat(100, 300) + (xreal)self->m_vecWeatherOrigin[2];
    start[0] = (xreal)velocity[0] + point[0];
    start[1] = (xreal)velocity[1] + point[1];
    start[2] = velocity[2] + z;
    VectorSet(end, start[0], start[1], 8000);
    gEngfuncs.pEventAPI->EV_SetTraceHull(2);
    gEngfuncs.pEventAPI->EV_PlayerTrace(start, end, 8, -1, tr);
    return IsSky(gEngfuncs.pEventAPI->EV_TraceTexture(tr->ent, tr->endpos, end));
}

/* 1CDAF0: CEnvironment_UpdateRain - 250 drops, a puff of wind for every 15th */
void CEnvironment_UpdateRain(CClientEnvironment *self)
{
    double jitter = gEngfuncs.pfnRandomFloat(-0.1f, 0.1f);
    vec3_t velocity, start, end;
    pmtrace_t tr;
    int i, count = 0;

    self->m_flWeatherTime = gEngfuncs.GetClientTime() + jitter + 0.3;
    PlayerVelocity(velocity);
    for (i = 250; i > 0; i--) {
        if (!FindSkyPoint(self, velocity, 400, start, end, &tr))
            continue;
        CEnvironment_CreateRainDrop(start, self);
        if (count == 15) {
            vec3_t point = { start[0], start[1], gHUD.m_vecOrigin[2] };

            if (gEngfuncs.pTriAPI->BoxInPVS(point, point)) {
                end[2] = 8000;
                gEngfuncs.pEventAPI->EV_SetTraceHull(2);
                gEngfuncs.pEventAPI->EV_PlayerTrace(point, end, 8, -1, &tr);
                if (IsSky(gEngfuncs.pEventAPI->EV_TraceTexture(tr.ent, tr.endpos, end))) {
                    end[2] = -8000;
                    gEngfuncs.pEventAPI->EV_SetTraceHull(2);
                    gEngfuncs.pEventAPI->EV_PlayerTrace(point, end, 8, -1, &tr);
                    CEnvironment_CreateWindPuff(tr.endpos, self);
                }
            }
            count = 0;
        }
        count++;
    }
}

/* ---- snow ---- */
/* 1CE450: CPartSnowFlake_Think */
void CPartSnowFlake_Think(CPartSnowFlake *self, float time)
{
    float frametime = time - g_Environment.m_flOldTime;

    if (self->m_flBrightness < 130 && !self->m_bTouched)
        self->m_flBrightness += 4.5;
    V_IParticleMan_CoreFade(g_pParticleMan, self, time);
    V_IParticleMan_CoreSpin(g_pParticleMan, self, time);
    if (gEngfuncs.GetClientTime() >= self->m_flSpiralTime) {
        float wait = gEngfuncs.pfnRandomLong(2, 4);

        self->m_flSpiralTime = gEngfuncs.GetClientTime() + wait;
        self->m_bSpiral = !self->m_bSpiral;
    }
    if (self->m_bSpiral == TRUE && !self->m_bTouched) {
        self->m_vOrigin[0] += sinl((xreal)time * 5 + (int)self) * 2 * 0.3 + (xreal)frametime * self->m_vVelocity[0];
        self->m_vOrigin[1] += (xreal)frametime * self->m_vVelocity[1];
        self->m_vOrigin[2] += (xreal)frametime * self->m_vVelocity[2];
    } else
        V_IParticleMan_CoreCalculateVelocity(g_pParticleMan, self, time);
    V_IParticleMan_CoreCheckCollision(g_pParticleMan, self, time);
}

/* p4 (round 6): where CPartSnowFlake_Think will put the flake this frame, for the trace prefetch (particleman_c2.c);
 * computed as the think computes it, from the real flake (the spiral term uses its address). Only a prediction:
 * EV_PlayerTrace uses a prefetched result only for bit-identical inputs. The spiral toggles when its time has come
 * (the think's RandomLong only sets the next toggle time). 0: the flake does not trace this frame */
int CPartSnowFlake_PredictOrigin(CPartSnowFlake *self, float time, float *out)
{
    float frametime = time - g_Environment.m_flOldTime;
    int spiral = self->m_bSpiral;
    if (!(self->m_iCollisionFlags & TRI_COLLIDEWORLD) || (self->m_iCollisionFlags & TRI_COLLIDEALL)) return 0;
    if (gEngfuncs.GetClientTime() >= self->m_flSpiralTime) spiral = !spiral;
    if (spiral == TRUE && !self->m_bTouched) {
        float o0 = self->m_vOrigin[0], o1 = self->m_vOrigin[1], o2 = self->m_vOrigin[2];
        o0 += sinl((xreal)time * 5 + (int)self) * 2 * 0.3 + (xreal)frametime * self->m_vVelocity[0];
        o1 += (xreal)frametime * self->m_vVelocity[1];
        o2 += (xreal)frametime * self->m_vVelocity[2];
        out[0] = o0; out[1] = o1; out[2] = o2;
        return 1;
    }
    return 2;                                    /* CoreCalculateVelocity: the caller runs it on a copy */
}

/* 1CE580: CPartSnowFlake_Touch - lies there and fades */
void CPartSnowFlake_Touch(CPartSnowFlake *self, float x, float y, float z, float normalX, float normalY, float normalZ, int index)
{
    if (self->m_bTouched == TRUE)
        return;
    self->m_bTouched = TRUE;
    VectorSet(self->m_vVelocity, 0, 0, 0);
    self->m_flFadeSpeed = 0;
    self->m_flScaleSpeed = 0;
    self->m_flDampingTime = 0;
    self->m_iFrame = 0;
    self->m_flGravity = 0;
    VectorSet(self->m_vColor, 128, 128, 128);
    self->m_flOriginalBrightness = self->m_flBrightness;
    self->m_iRendermode = kRenderTransAdd;
    self->m_flMass = 1;
    self->m_iRenderFlags |= RENDER_FACEPLAYER;
    self->m_flDieTime = gEngfuncs.GetClientTime() + 0.5;
    self->m_flTimeCreated = gEngfuncs.GetClientTime();
}

/* 1CE640: CEnvironment_CreateSnowFlake */
void CEnvironment_CreateSnowFlake(const float *origin, CClientEnvironment *self)
{
    CPartSnowFlake *p;
    void *sprite;
    float wait;
    xreal kind;

    if (!g_Environment.m_pSnowSprite)
        return;
    p = NewParticle(sizeof(CPartSnowFlake), CPartSnowFlake_vtbl);
    if (!p)
        return;
    sprite = g_Environment.m_pSnowSprite;
    V_CBaseParticle_InitializeSprite(p, VEC(origin), 0, 0, 0, sprite, gEngfuncs.pfnRandomFloat(2, 2.5f), 1);
    p->m_iNumFrames = SPRITE_NUMFRAMES(g_Environment.m_pSnowSprite);
    strcpy_(p->m_szClassname, "snow_particle");
    p->m_vVelocity[0] = (xreal)self->m_vecWind[0] * 0.5f;
    p->m_vVelocity[1] = (xreal)self->m_vecWind[1] * 0.5f;
    p->m_vVelocity[2] = -100;
    p->m_iCollisionFlags |= TRI_COLLIDEWORLD;
    kind = gEngfuncs.pfnRandomFloat(0, 1);
    if (kind < 0.1) {
        p->m_vVelocity[0] *= 0.5;
        p->m_vVelocity[1] *= 0.5;
    } else if (kind < 0.2)
        p->m_vVelocity[2] = -65;
    else if (kind < 0.3)
        p->m_vVelocity[2] = -75;
    SetCullFlag((CBaseParticle *)p, CULL_PVS | CULL_FRUSTUM_SPHERE);
    SetLightFlag((CBaseParticle *)p, LIGHT_NONE);
    p->m_iRenderFlags |= RENDER_FACEPLAYER;
    VectorSet(p->m_vColor, 128, 128, 128);
    p->m_iRendermode = kRenderTransAdd;
    p->m_flScaleSpeed = 0;
    p->m_flDampingTime = 0;
    p->m_iFrame = 0;
    p->m_flMass = 1;
    p->m_flGravity = 0;
    p->m_flBounceFactor = 0;
    p->m_flDieTime = gEngfuncs.GetClientTime() + 3.0;
    p->m_bTouched = FALSE;
    p->m_bSpiral = gEngfuncs.pfnRandomLong(0, 1) != 0;
    wait = gEngfuncs.pfnRandomLong(2, 4);
    p->m_flSpiralTime = gEngfuncs.GetClientTime() + wait;
}

/* 1CD8F0: CEnvironment_UpdateSnow - 150 flakes */
void CEnvironment_UpdateSnow(CClientEnvironment *self)
{
    vec3_t velocity, start, end;
    pmtrace_t tr;
    int i;

    self->m_flWeatherTime = gEngfuncs.GetClientTime() + 0.7;
    gEngfuncs.GetLocalPlayer();
    PlayerVelocity(velocity);
    for (i = 150; i > 0; i--)
        if (FindSkyPoint(self, velocity, 300, start, end, &tr))
            CEnvironment_CreateSnowFlake(start, self);
}

/* 1CD830: CEnvironment_Update - every frame */
void CEnvironment_Update(CClientEnvironment *self)
{
    vec3_t dir;

    VectorCopy(gHUD.m_vecOrigin, self->m_vecWeatherOrigin);
    gEngfuncs.pfnAngleVectors(v_angles, self->m_vecForward, NULL, NULL);
    Vector_Normalize(self->m_vecForward, dir);
    VectorCopy(dir, self->m_vecForward);
    CEnvironment_UpdateWind(self);
    if (self->m_bHasGrass == TRUE)
        CEnvironment_UpdateGrass(self);
    if (!(gEngfuncs.GetClientTime() < self->m_flWeatherTime)) {
        if (self->m_WeatherType == WEATHER_SNOW)
            CEnvironment_UpdateSnow(self);
        if (self->m_WeatherType == WEATHER_RAIN)
            CEnvironment_UpdateRain(self);
    }
    self->m_flOldTime = gEngfuncs.GetClientTime();
}
