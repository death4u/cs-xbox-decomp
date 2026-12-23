/* effects_c2.c: Counter-Strike's own particles: puffs of smoke from walls, debris, sparks, the smoke grenade, the C4 */
#include "effects_c2.h"
extern void *CWallPuff_vtbl[];                   /* 365518 */
extern void *CExploSmoke_vtbl[];                 /* 3655C0 */
extern void *CGasSmoke_vtbl[];                   /* 3655FC */
extern void *CDebris_vtbl[];                     /* 365698 */
extern void *CSmokeGrenadePuff_vtbl[];           /* 3656E0 */
#define PLAIN_NORMAL 0, 0, 1
#define GAS_PUFF "sprites/gas_puff_01.spr"

/* 1F6320: MaterialInfo_Copy */
material_info_t *MaterialInfo_Copy(material_info_t *dst, const material_info_t *src)
{
    dst->type = src->type;
    memcpy(dst->sprite, src->sprite, 0x20);      /* the text is 32 bytes long */
    *(int *)&dst->sprite[0x23] = *(const int *)&src->sprite[0x23];
    memcpy(&dst->spriteNum, &src->spriteNum, sizeof(material_info_t) - 0x28);
    return dst;
}

/* ---- the smoke that bullets raise from walls ---- */
/* 1F6A20: CWallPuff_Think */
void CWallPuff_Think(CWallPuff *self, float time)
{
    if (self->m_iFrame < 8)
        V_CBaseParticle_Animate(self, time);
    V_CBaseParticle_Contract(self, time);
    V_CBaseParticle_Expand(self, time);
    V_CBaseParticle_Fade(self, time);
    V_CBaseParticle_Spin(self, time);
    V_CBaseParticle_CheckCollision(self, time);
    V_CBaseParticle_CalculateVelocity(self, time);
    if (self->m_flDampTime != 0 && self->m_flDampTime <= time) {     /* the push of the bullet is over, it floats */
        SetVec(self->m_vAVelocity, 0, 0, 0.4f);
        self->m_flDampTime = 0;
        self->m_flGravity = -0.02f;
        ScaleVec(self->m_vVelocity, 0.1f);
    }
}

/* 1F6B10: CreateWallPuff - num: 0 the cloud itself, 1.. small ones that fly on */
void CreateWallPuff(float x, float y, float z, float dirX, float dirY, float dirZ, float r, float g, float b, int bDirt, int num)
{
    void *pTexture = GetSpriteModel(bDirt == 1 || num == 0 ? "sprites/large_smoke_01_ind.spr" : "sprites/puff.spr");
    CWallPuff *p;
    float size, brightness, spin;

    if (!pTexture) {
        gEngfuncs.Con_DPrintf("Couldn't load Sprite: sprites/large_smoke_01_ind.spr\n");
        return;
    }
    size = RandomFloat_(15, 20);
    if (num > 0)
        size = RandomFloat_(num * 5, num * 10);
    if (!bDirt)
        brightness = num == 0 ? 255 : 100;
    else
        brightness = 215;
    p = NewParticle(sizeof(CWallPuff), CWallPuff_vtbl);
    if (!p)
        return;
    V_CBaseParticle_InitializeSprite(p, x, y, z, PLAIN_NORMAL, pTexture, size, brightness);
    p->m_iCollisionFlags |= TRI_COLLIDEWORLD;
    SetLightFlag((CBaseParticle *)p, LIGHT_NONE);
    p->m_iRenderFlags |= RENDER_FACEPLAYER_ROTATEZ;
    p->m_flGravity = -0.1f;
    p->m_iRendermode = kRenderTransAlpha;
    p->m_flSize = size;
    spin = RandomFloat_(-1.5f, 1.5f);
    SetVec(p->m_vAVelocity, 0, 0, spin);
    p->m_flDampTime = gEngfuncs.GetClientTime() + 0.1;
    p->m_flFadeSpeed = 7.5f;
    p->m_flMass = RandomFloat_(2, 3);
    if (num > 0)
        SetVec(p->m_vVelocity, (xreal)dirX * (num * 30), (xreal)dirY * (num * 30), (xreal)dirZ * (num * 30));
    else
        SetVec(p->m_vVelocity, (xreal)dirX * 95, (xreal)dirY * 95, (xreal)dirZ * 95);
    if (num > 0 && !bDirt) {
        p->m_iNumFrames = 9;
        p->m_iFramerate = 15;
        p->m_flScaleSpeed = 0.5f;
        p->m_flDieTime = gEngfuncs.GetClientTime() + 0.7f;
        SetVec(p->m_vColor, r, g, b);
        return;
    }
    p->m_flScaleSpeed = 0.9f;
    p->m_flDieTime = gEngfuncs.GetClientTime() + 3;
    if (!bDirt)
        SetVec(p->m_vColor, r, g, b);
    else
        SetVec(p->m_vColor, 80, 15, 0);
}

/* ---- explosions ---- */
/* 1F6E30: CExploSmoke_Think */
void CExploSmoke_Think(CExploSmoke *self, float time)
{
    if (self->m_flDampTime != 0 && self->m_flDampTime <= time) {
        self->m_flDampTime = 0;
        self->m_flGravity = -0.035f;
        ScaleVec(self->m_vVelocity, 0.05f);
    }
    if (self->m_vAVelocity[2] != 0) {            /* it turns slower and slower */
        xreal spin = self->m_vAVelocity[2] - 0.01;

        self->m_vAVelocity[2] = spin;
        if (spin < 0)
            self->m_vAVelocity[2] = 0;
    }
    V_IParticleMan_CoreThink(g_pParticleMan, self, time);
}

/* what the puffs of gas have in common */
static inline void SetupGasPuff(CBaseParticle *p)
{
    p->m_iCollisionFlags |= TRI_COLLIDEWORLD;
    SetCullFlag(p, CULL_PVS | CULL_FRUSTUM_SPHERE);
    SetLightFlag(p, LIGHT_NONE);
    p->m_iRenderFlags |= RENDER_FACEPLAYER_ROTATEZ;
}

static void *GetGasPuffModel(void)
{
    void *pTexture = GetSpriteModel(GAS_PUFF);

    if (!pTexture)
        gEngfuncs.Con_DPrintf("Couldn't load Sprite: sprites/gas_puff_01.spr\n");
    return pTexture;
}

/* 1F6EE0: CreateExploSmoke */
void CreateExploSmoke(float x, float y, float z, float velX, float velY, float velZ, float size, float life)
{
    void *pTexture = GetGasPuffModel();
    CExploSmoke *p;
    float f;

    if (!pTexture)
        return;
    p = NewParticle(sizeof(CExploSmoke), CExploSmoke_vtbl);
    if (!p)
        return;
    V_CBaseParticle_InitializeSprite(p, x, y, z, PLAIN_NORMAL, pTexture, size, 235);
    SetVec(p->m_vVelocity, velX, velY, velZ);
    p->m_flGravity = 0;
    p->m_iRendermode = kRenderTransAlpha;
    p->m_flSize = size;
    f = RandomFloat_(1, -3);
    SetVec(p->m_vAVelocity, 0, 0, f);
    f = RandomFloat_(0.15f, 0.4f);
    p->m_flDampTime = gEngfuncs.GetClientTime() + f;
    p->m_flScaleSpeed = 0.2f;
    p->m_flFadeSpeed = 0;
    p->m_flDieTime = gEngfuncs.GetClientTime() + life;
    p->m_flMass = RandomFloat_(2, 3);
    SetVec(p->m_vColor, 150, 150, 120);
    ScaleVec(p->m_vColor, gEngfuncs.pfnRandomFloat(0.5f, 1.1f));
    p->m_iFrame = gEngfuncs.pfnRandomLong(0, 1);
    SetupGasPuff((CBaseParticle *)p);
}

/* 1F70E0: CGasSmoke_Think */
void CGasSmoke_Think(CGasSmoke *self, float time)
{
    if (self->m_flBrightness >= 105 && (xreal)self->m_flDieTime - time < 3) {
        SetVec(self->m_vAVelocity, 0, 0, 0);
        self->m_flScaleSpeed = 0;
    }
    V_IParticleMan_CoreThink(g_pParticleMan, self, time);
    if (self->m_flDampTime != 0 && self->m_flDampTime <= time && !self->m_bDark) {
        self->m_flDampTime = 0;
        ScaleVec(self->m_vVelocity, 0.2f);
    }
}

/* 1F71D0: CreateGasSmoke */
void CreateGasSmoke(float x, float y, float z, float dirX, float dirY, float dirZ, int bDark, float life)
{
    void *pTexture = GetGasPuffModel();
    CGasSmoke *p;
    float size, f;

    if (!pTexture)
        return;
    size = RandomFloat_(140, 180);
    p = NewParticle(sizeof(CGasSmoke), CGasSmoke_vtbl);
    if (!p)
        return;
    V_CBaseParticle_InitializeSprite(p, x, y, z, PLAIN_NORMAL, pTexture, size, 255);
    SetVec(p->m_vVelocity, (xreal)dirX * 0.5f, (xreal)dirY * 0.5f, (xreal)dirZ * 0.5f);
    p->m_flGravity = 0;
    p->m_iRendermode = kRenderTransAlpha;
    p->m_flFadeSpeed = 0;
    p->m_flSize = RandomFloat_(size * 0.125, size);
    p->m_flScaleSpeed = 0.2f;
    p->m_iFrame = gEngfuncs.pfnRandomLong(0, 1);
    p->m_flDieTime = gEngfuncs.GetClientTime() + life;
    if (bDark == 1) {
        f = RandomFloat_(-1.5f, 1.5f);
        SetVec(p->m_vAVelocity, 0, 0, f);
        p->m_flDampTime = gEngfuncs.GetClientTime() + 0.2;
        SetVec(p->m_vColor, 75, 75, 75);
    } else {
        f = RandomFloat_(-1.7f, 1.7f);
        SetVec(p->m_vAVelocity, 0, 0, f);
        p->m_flDampTime = gEngfuncs.GetClientTime() + 0.05;
        f = RandomFloat_(15.5f, 200.5f);
        SetVec(p->m_vColor, f, f, f);
    }
    p->m_bDark = bDark;
    p->m_flMass = RandomFloat_(5, 10);
    SetupGasPuff((CBaseParticle *)p);
}

/* 1F7460: CreateFlare */
void CreateFlare(float x, float y, float z, int num)
{
    char name[64];
    void *pTexture;
    CBaseParticle *p;

    sprintf(name, "sprites/flare%d.spr", num);
    pTexture = GetSpriteModel(name);
    if (!pTexture) {
        gEngfuncs.Con_DPrintf("Couldn't load Sprite: %s\n", name);
        return;
    }
    gEngfuncs.GetLocalPlayer();
    p = NewParticle(sizeof(CBaseParticle), CBaseParticle_vtbl);
    if (!p)
        return;
    V_CBaseParticle_InitializeSprite(p, x, y, z, 0, 0, 0, pTexture, num == 1 ? 75 : 135, 255);
    SetCullFlag(p, CULL_PVS | CULL_FRUSTUM_SPHERE);
    SetLightFlag(p, LIGHT_NONE);
    p->m_iRendermode = kRenderTransAdd;
    if (num == 1)
        p->m_flScaleSpeed = 35;
    else {
        p->m_vAngles[2] = 90;
        p->m_flScaleSpeed = 55;
    }
    SetVec(p->m_vColor, 255, 225, 175);
    p->m_flFadeSpeed = 0;
    p->m_iFrame = 0;
    p->m_flDieTime = gEngfuncs.GetClientTime() + 0.15;
    p->m_iRenderFlags |= RENDER_FACEPLAYER_ROTATEZ;
}

/* 1F75D0: CreateExploSpark */
void CreateExploSpark(float x, float y, float z)
{
    void *pTexture = GetSpriteModel("sprites/zerog-frag1.spr");
    CBaseParticle *p;

    if (!pTexture) {
        gEngfuncs.Con_DPrintf("Couldn't load Sprite: %s\n", "sprites/zerog-frag1.spr");
        return;
    }
    gEngfuncs.GetLocalPlayer();
    p = NewParticle(sizeof(CBaseParticle), CBaseParticle_vtbl);
    if (!p)
        return;
    x = gEngfuncs.pfnRandomFloat(-50, 50) + x;
    y = gEngfuncs.pfnRandomFloat(-50, 50) + y;
    z = gEngfuncs.pfnRandomFloat(0, 50) + z;
    V_CBaseParticle_InitializeSprite(p, x, y, z, 0, 0, 0, pTexture, 300, 150);
    p->m_iCollisionFlags |= TRI_ANIMATEDIE;
    SetCullFlag(p, CULL_PVS | CULL_FRUSTUM_SPHERE);
    SetLightFlag(p, LIGHT_NONE);
    SetVec(p->m_vColor, 155, 125, 125);
    p->m_iRendermode = kRenderTransAdd;
    p->m_flFadeSpeed = 0;
    p->m_iFrame = 0;
    p->m_flDieTime = gEngfuncs.GetClientTime() + 10.1;
    p->m_iRenderFlags |= RENDER_FACEPLAYER_ROTATEZ;
    p->m_vVelocity[0] = RandomFloat_(-100, 100);
    p->m_vVelocity[1] = RandomFloat_(-100, 100);
    p->m_vVelocity[2] = RandomFloat_(10, 50);
    p->m_iNumFrames = SPRITE_NUMFRAMES(pTexture);
    p->m_iFramerate = rand() % 15 + 15;
}

/* ---- sparks and debris that bullets tear out of walls ---- */
/* 1F7790: CreateSpark */
void CreateSpark(float x, float y, float z, float dirX, float dirY, float dirZ, const char *sprite)
{
    void *pTexture = GetSpriteModel(sprite);
    vec3_t dir = { dirX, dirY, dirZ }, angles, forward, right, up, u, r, velocity;
    float speed, minSpeed, fx, fy;
    xreal f, fz;
    CBaseParticle *p;

    if (!pTexture) {
        gEngfuncs.Con_DPrintf("Couldn't load Sprite: %s\n", sprite);
        return;
    }
    VectorAngles(dir, angles);
    gEngfuncs.pfnAngleVectors(angles, forward, right, up);
    f = gEngfuncs.pfnRandomFloat(20, 80);
    speed = f;
    minSpeed = f * -1;
    f = gEngfuncs.pfnRandomFloat(minSpeed, speed);       /* up and down */
    SetVec(u, up[0] * f, up[1] * f, up[2] * f);
    f = gEngfuncs.pfnRandomFloat(minSpeed, speed);       /* to the sides */
    SetVec(r, right[0] * f, right[1] * f, right[2] * f);
    f = gEngfuncs.pfnRandomFloat((xreal)speed * 0.5f, speed);    /* away from the wall */
    fz = forward[2] * f;
    fy = forward[1] * f;
    fx = forward[0] * f;
    fz += r[2];
    fy = (xreal)fy + r[1];
    fx = (xreal)fx + r[0];
    SetVec(velocity, (xreal)fx + u[0], (xreal)fy + u[1], fz + u[2]);
    p = NewParticle(sizeof(CBaseParticle), CBaseParticle_vtbl);
    if (!p)
        return;
    V_CBaseParticle_InitializeSprite(p, x, y, z, PLAIN_NORMAL, pTexture, 0.25f, 255);
    p->m_iCollisionFlags |= TRI_COLLIDEWORLD;
    p->m_iAfterDampFlags = TRI_COLLIDEWORLD;
    VectorCopy(velocity, p->m_vVelocity);
    SetVec(p->m_vAVelocity, 0, 0, 0);
    SetVec(p->m_vColor, 255, 255, 255);
    p->m_flGravity = 0.4f;
    p->m_flDampingVelocity = 0.5f;
    p->m_flAfterDampGrav = 0.7f;
    p->m_iRendermode = kRenderTransAdd;
    p->m_flBrightness = 255;
    p->m_iFrame = 0;
    VectorCopy(angles, p->m_vAngles);
    p->m_flDieTime = gEngfuncs.GetClientTime() + 0.2f;
    p->m_flFadeSpeed = 5;
    p->m_flSize = 1.5f;
}

/* 1F7A40: CDebris_Think */
void CDebris_Think(CDebris *self, float time)
{
    V_IParticleMan_CoreThink(g_pParticleMan, self, time);
    if (self->m_flDampTime != 0 && self->m_flDampTime < time) {
        self->m_iCollisionFlags |= self->m_iAfterDampFlags;
        self->m_flDampTime = 0;
        ScaleVec(self->m_vVelocity, self->m_flDampingVelocity);
        self->m_flGravity = self->m_flAfterDampGrav;
    }
}

/* 1F7AF0: CDebris_Touch */
void CDebris_Touch(CDebris *self, float posX, float posY, float posZ, float normalX, float normalY, float normalZ, int index)
{
    if (self->m_iCollisionFlags != 0)
        return;
    if (normalZ > 0.5) {                         /* lies on the ground */
        SetVec(self->m_vAVelocity, 0, 0, 0);
        SetVec(self->m_vVelocity, 0, 0, 0);
        self->m_flGravity = 0;
        self->m_flDieTime = gEngfuncs.GetClientTime() + 20;
    } else
        self->m_flFadeSpeed = 6;
}

/* 1F7BA0: CreateDebris */
void CreateDebris(const material_info_t *info, const char *sprite, float x, float y, float z, float dirX, float dirY, float dirZ, float scale)
{
    vec3_t dir = { dirX, dirY, dirZ }, angles, forward, right, up, u, r, velocity;
    char name[64];
    void *pTexture;
    float size, forwardScale = 1, speed, minSpeed, fx, fy, spinX, spinY, spinZ;
    xreal f;
    CDebris *p;

    if (!info)
        return;
    if (!sprite[0]) {
        sprintf(name, "%s%d.spr", info->sprite, gEngfuncs.pfnRandomLong(1, info->spriteNum));
        pTexture = GetSpriteModel(name);
    } else
        pTexture = GetSpriteModel(sprite);
    if (!pTexture) {
        gEngfuncs.Con_DPrintf("Couldn't load Sprite: %s\n", sprite);
        return;
    }
    VectorAngles(dir, angles);
    gEngfuncs.pfnAngleVectors(angles, forward, right, up);
    size = RandomFloat_(0.5f, 5);
    speed = gEngfuncs.pfnRandomFloat(50, 200) * scale * info->velMod;
    if (info->type == 'X') {
        forwardScale = 5;
        if (!(dirZ > 0))
            forwardScale = 1.5f;
    }
    minSpeed = -speed;
    f = gEngfuncs.pfnRandomFloat(minSpeed, speed);
    SetVec(u, up[0] * f, up[1] * f, up[2] * f);
    f = gEngfuncs.pfnRandomFloat(minSpeed, speed);
    SetVec(r, right[0] * f, right[1] * f, right[2] * f);
    f = gEngfuncs.pfnRandomFloat((xreal)speed * 0.5f, speed);
    fy = forward[1] * f;
    fx = forward[0] * f;
    fx = (xreal)fx * forwardScale;
    velocity[1] = (xreal)fy * forwardScale + r[1];
    velocity[0] = (xreal)fx + r[0];
    velocity[0] = (xreal)velocity[0] + u[0];
    velocity[1] = (xreal)velocity[1] + u[1];
    velocity[2] = RandomFloat_((xreal)speed * -0.2f, speed * 1.25);      /* mostly upwards, whatever the wall */
    p = NewParticle(sizeof(CDebris), CDebris_vtbl);
    if (!p)
        return;
    V_CBaseParticle_InitializeSprite(p, x, y, z, PLAIN_NORMAL, pTexture, size, 255);
    spinZ = RandomFloat_(-5, 5);
    spinY = RandomFloat_(-5, 5);
    spinX = RandomFloat_(-5, 5);
    p->m_flGravity = info->originalGravity;
    p->m_flDampingVelocity = info->dampVelMod;
    p->m_flAfterDampGrav = info->afterDampGravity;
    p->m_iRendermode = info->renderMode;
    p->m_iCollisionFlags |= info->flags;
    SetCullFlag((CBaseParticle *)p, CULL_PVS | CULL_FRUSTUM_SPHERE);
    SetLightFlag((CBaseParticle *)p, LIGHT_INTENSITY);
    p->m_iAfterDampFlags = info->afterDampFlags;
    p->m_flBrightness = info->brightness;
    VectorCopy(velocity, p->m_vVelocity);
    SetVec(p->m_vAVelocity, spinX, spinY, spinZ);
    VectorCopy(info->color, p->m_vColor);
    p->m_iFrame = info->_x4C[0];
    p->m_flDieTime = gEngfuncs.GetClientTime() + info->life;
    p->m_flFadeSpeed = info->fadeSpeed;
    if (info->dampingTime != 0)
        p->m_flDampTime = gEngfuncs.GetClientTime() + info->dampingTime;
    p->m_flSize = info->size == 0 ? size : info->size;
}

/* ---- the smoke grenade ---- */
/* 1F7FD0: CSmokeGrenadePuff_Think */
void CSmokeGrenadePuff_Think(CSmokeGrenadePuff *self, float time)
{
    if (self->m_flBrightness >= 255 && (xreal)self->m_flDieTime - time < 3) {
        SetVec(self->m_vAVelocity, 0, 0, 0);
        self->m_flTimeCreated = time;
        self->m_flScaleSpeed = 0;
    }
    if ((xreal)self->m_flDieTime - time > 5) {   /* it becomes thicker */
        if (self->m_flBrightness < 255 && self->m_flFadeSpeed == 0)
            self->m_flBrightness = ((xreal)time - self->m_flTimeCreated) * 5 + (self->m_bSecond ? 8 : 10) + self->m_flBrightness;
        if (self->m_flBrightness > 255)
            self->m_flBrightness = 255;
    } else {                                     /* and in the last five seconds thinner */
        if (self->m_flBrightness > 0)
            self->m_flBrightness = self->m_flBrightness - ((xreal)time - self->m_flTimeCreated) * 0.1f;
        if (self->m_flBrightness < 0) {
            self->m_flBrightness = 0;
            self->m_flDieTime = gEngfuncs.GetClientTime();
        }
    }
    V_IParticleMan_CoreThink(g_pParticleMan, self, time);
    if (self->m_flDampingTime != 0 && self->m_flDampingTime <= time && !self->m_bSpread) {   /* the first puff makes the others */
        self->m_flDampingTime = gEngfuncs.GetClientTime() + 0.2;
        self->m_bSpread = TRUE;
        if (self->m_bMakeRings)
            CreateSmokeRings(VEC(self->m_vStart));
    }
    if (self->m_flDampingTime != 0 && self->m_flDampingTime <= time && self->m_bSpread == TRUE) {
        self->m_flDampingTime = 0;
        ScaleVec(self->m_vVelocity, 0.035f);
    }
}

/* 1F8210: CreateSmokeGrenadePuff */
void CreateSmokeGrenadePuff(float x, float y, float z, float velX, float velY, float velZ, int bSecond, int bMakeRings, int bFar)
{
    void *pTexture;
    CSmokeGrenadePuff *p;
    float size, life, f;

    if (!g_pParticleMan)
        return;
    pTexture = GetGasPuffModel();
    if (!pTexture)
        return;
    size = RandomFloat_(150, 250);
    p = NewParticle(sizeof(CSmokeGrenadePuff), CSmokeGrenadePuff_vtbl);
    if (!p)
        return;
    V_CBaseParticle_InitializeSprite(p, x, y, z, PLAIN_NORMAL, pTexture, size, 190);
    p->m_iCollisionFlags |= TRI_COLLIDEWORLD;
    SetVec(p->m_vStart, x, y, z);
    SetVec(p->m_vVelocity, velX, velY, velZ);
    p->m_flGravity = 0;
    p->m_iRendermode = kRenderTransAlpha;
    p->m_flFadeSpeed = -1;
    p->m_flSize = size;
    p->m_iFrame = gEngfuncs.pfnRandomLong(0, 1);
    p->m_flScaleSpeed = 0.1f;
    if (!bSecond) {
        f = RandomFloat_(-1, 1);
        SetVec(p->m_vAVelocity, 0, 0, f);
        p->m_flDampingTime = gEngfuncs.GetClientTime() + 0.001;
        life = RandomFloat_(15, 25);
        p->m_flDieTime = gEngfuncs.GetClientTime() + life;
        p->m_bSecond = FALSE;
        p->m_bSpread = FALSE;
    } else {
        f = RandomFloat_(-0.8f, 0.8f);
        SetVec(p->m_vAVelocity, 0, 0, f);
        p->m_flDampingTime = 0;
        life = RandomFloat_(25, 35);
        p->m_flDieTime = gEngfuncs.GetClientTime() + life;
        p->m_bSecond = TRUE;
        p->m_flScaleSpeed = 0.05f;
    }
    p->m_bMakeRings = bMakeRings;
    p->m_flMass = RandomFloat_(1, 1.5f);
    f = RandomFloat_(155, 175);
    SetVec(p->m_vColor, f, f, f);
    SetCullFlag((CBaseParticle *)p, CULL_PVS | CULL_FRUSTUM_PLANE);
    SetLightFlag((CBaseParticle *)p, LIGHT_NONE);
    p->m_iRenderFlags |= RENDER_FACEPLAYER;
    p->m_bNear = !(bFar & 0xFF);
}

/* a puff beside the grenade: in the direction yaw, so far away and so high */
static void AddRingPuff(const float *origin, float yaw, float dist, int height)
{
    vec3_t angles = { 0, yaw, 0 }, forward, right, up;
    float x, y, z, upX, upY;

    gEngfuncs.pfnAngleVectors(angles, forward, right, up);
    NormalizeVec(forward);
    upX = (xreal)up[0] * height;
    upY = (xreal)up[1] * height;
    x = (xreal)forward[0] * dist;
    x = (xreal)x + origin[0];
    y = (xreal)forward[1] * dist + origin[1];
    z = (xreal)forward[2] * dist + origin[2];
    CreateSmokeGrenadePuff((xreal)x + upX, (xreal)y + upY, (xreal)up[2] * height + z, 0, 0, 0, TRUE, FALSE, TRUE);
}

/* 1F84A0: CreateSmokeRings - two rings of eight puffs around the smoke grenade, two above it and one in the middle */
void CreateSmokeRings(float x, float y, float z)
{
    vec3_t origin = { x, y, z };
    int yaw;

    for (yaw = 0; yaw < 360; yaw += 45) {        /* its distance is random: known after the direction only */
        vec3_t angles = { 0, yaw, 0 }, forward, right, up;
        float px, py, upX, upY, upZ;
        xreal dist;

        gEngfuncs.pfnAngleVectors(angles, forward, right, up);
        NormalizeVec(forward);
        upZ = (xreal)up[2] * 45;
        upY = (xreal)up[1] * 45;
        upX = (xreal)up[0] * 45;
        dist = gEngfuncs.pfnRandomFloat(90, 110);
        py = forward[1] * dist;
        px = forward[0] * dist;
        py = (xreal)py + y;
        px = (xreal)px + x;
        CreateSmokeGrenadePuff((xreal)px + upX, (xreal)py + upY, forward[2] * dist + z + upZ, 0, 0, 0, TRUE, FALSE, TRUE);
    }
    for (yaw = 0; yaw < 360; yaw += 45)
        AddRingPuff(origin, yaw, 90, 60);
    AddRingPuff(origin, 45, 45, 55);
    AddRingPuff(origin, 270, 45, 55);
    CreateSmokeGrenadePuff(x, y, z, 0, 0, 0, TRUE, FALSE, TRUE);
}
