/* glass_c2.c: panes of glass that break: 40 x 40 shards that fall one after the other (Counter-Strike on the Xbox) */
#include "effects_c2.h"
extern void *CGlassShard_vtbl[];                 /* 365284 */

/* 1DE6B0: CreateGlass */
void CreateGlass(float x, float y, float z, float normalX, float normalY, float normalZ, float width, float height, int pane)
{
    vec3_t normal = { normalX, normalY, normalZ }, angles, forward, right, up;
    int iWidth, iHeight, w, h;

    gEngfuncs.GetClientTime();
    VectorAngles(normal, angles);
    gEngfuncs.pfnAngleVectors(angles, forward, right, up);
    iWidth = (int)width;
    gEngfuncs.pfnRandomLong(0, iWidth);          /* the two numbers are not used */
    iHeight = (int)height;
    gEngfuncs.pfnRandomLong(0, iHeight);
    GlassPane_Clear(g_GlassPanes[pane]);
    for (h = 0; h < height; h += GLASS_SHARD_SIZE)
        for (w = 0; w < width; w += GLASS_SHARD_SIZE) {
            vec3_t across, pos;
            void *pTexture;
            CGlassShard *p;
            float f;

            SetVec(across, (xreal)right[0] * w, (xreal)right[1] * w, (xreal)right[2] * w);
            SetVec(pos, (xreal)up[0] * h, (xreal)up[1] * h, (xreal)up[2] * h + z);
            pos[1] = (xreal)up[1] * h + y;
            pos[0] = (xreal)pos[0] + x;
            SetVec(pos, (xreal)pos[0] + across[0], (xreal)pos[1] + across[1], (xreal)pos[2] + across[2]);
            if (normalZ != 0 && FStrEq(g_pszLevelName + 3, "militia"))       /* the roof windows of cs_militia are built the other way round */
                pos[2] = (xreal)up[2] * height * 3 + z - pos[2];
            pTexture = GetSpriteModel("sprites/glass_01.spr");
            p = NewParticle(sizeof(CGlassShard), CGlassShard_vtbl);
            if (!p)
                return;
            V_CBaseParticle_InitializeSprite(p, VEC(pos), normalX, normalY, normalZ, pTexture, 20, 225);
            p->m_iRendermode = kRenderTransAdd;
            p->m_flFallTime = 0;
            p->m_iX = w;
            p->m_iY = h;
            p->_x128[0] = p->_x128[1] = 0;
            p->m_iPaneWidth = iWidth;
            p->m_iPaneHeight = iHeight;
            p->m_flDieTime = gEngfuncs.GetClientTime() + 3;
            SetVec(p->m_vColor, 255, 255, 255);
            VectorCopy(angles, p->m_vAngles);
            f = RandomFloat_(0, 360);
            p->m_vAngles[2] = f;
            p->m_flGravity = 0;
            p->m_iFrame = gEngfuncs.pfnRandomLong(0, 2);
            p->m_iCollisionFlags |= TRI_COLLIDEWORLD;
            SetCullFlag((CBaseParticle *)p, CULL_PVS | CULL_FRUSTUM_PLANE);
            SetLightFlag((CBaseParticle *)p, LIGHT_INTENSITY);
            p->m_iRenderFlags |= RENDER_FACEPLAYER_ROTATEZ;
            p->m_flFadeSpeed = 0;
            p->m_bTouched = 0;
            p->_x13C = 0;
            SetVec(p->m_vVelocity, 0, 0, 0);
            p->m_flBounceFactor = 0.2f;
            g_GlassPanes[pane][w / GLASS_SHARD_SIZE][h / GLASS_SHARD_SIZE] = (CBaseParticle *)p;
        }
}

/* 1DEAE0: CGlassShard_Think */
void CGlassShard_Think(CGlassShard *self, float time)
{
    V_IParticleMan_CoreThink(g_pParticleMan, self, time);
    if (self->m_flFallTime != 0 && self->m_flFallTime < time) {
        vec3_t forward, right, up;
        float x, y, z, life;
        xreal speed;

        gEngfuncs.pfnAngleVectors(self->m_vAngles, forward, right, up);
        speed = gEngfuncs.pfnRandomFloat(-50, 50);
        SetVec(self->m_vVelocity, forward[0] * speed, forward[1] * speed, forward[2] * speed);
        self->m_flFallTime = 0;
        self->m_iCollisionFlags |= TRI_COLLIDEWORLD;
        self->m_flGravity = RandomFloat_(0.8f, 0.85f);
        life = RandomFloat_(3, 6);
        self->m_flDieTime = gEngfuncs.GetClientTime() + life;
        self->m_flSize = RandomFloat_((xreal)self->m_flSize * 0.25f, self->m_flSize);
        z = RandomFloat_(-1.5f, 1.5f);
        y = RandomFloat_(-1.5f, 1.5f);
        x = RandomFloat_(-1.5f, 1.5f);
        SetVec(self->m_vAVelocity, x, y, z);
    }
}

/* 1DEC60: CGlassShard_Touch */
void CGlassShard_Touch(CGlassShard *self, float posX, float posY, float posZ, float normalX, float normalY, float normalZ, int index)
{
    if (self->m_bTouched != TRUE) {
        float life;

        self->m_bTouched = TRUE;
        life = RandomFloat_(0.1f, 0.5f);
        self->m_flDieTime = gEngfuncs.GetClientTime() + life;
    }
}

/* 1DECB0: BreakGlass - x, y: where the pane is hit, in its own plane; the shards within radius fly away in the direction dir, the
 * others fall, the nearer ones and the upper ones first */
void BreakGlass(int pane, float x, float y, int radius, float dirX, float dirY, float dirZ)
{
    float time = gEngfuncs.GetClientTime();
    int h, w;

    for (h = 0; h < GLASS_PANE_SIZE; h++)
        for (w = 0; w < GLASS_PANE_SIZE; w++) {
            CGlassShard *p = (CGlassShard *)g_GlassPanes[pane][w][h];
            float fallTime, dist;
            xreal d, dx, dy;

            if (!p)
                break;                           /* the end of the row */
            fallTime = (26.666666f - (xreal)h) * 0.0333333351f + time;
            dx = (xreal)(w * GLASS_SHARD_SIZE) - x;
            dy = (xreal)(h * GLASS_SHARD_SIZE) - y;
            d = sqrtl(dy * dy + dx * dx);
            dist = d;
            if (d < radius) {
                xreal speed = -gEngfuncs.pfnRandomFloat(150, 250);

                SetVec(p->m_vVelocity, dirX * speed, dirY * speed, dirZ * speed);
                p->m_flGravity = RandomFloat_(0.5f, 1);
                p->m_flSize = RandomFloat_(5, 10);
            } else {
                xreal t = gEngfuncs.pfnRandomFloat(0.1f, 0.25f) * dist * 0.1f + time;

                if (t < fallTime)
                    fallTime = t;
                p->m_flFallTime = fallTime;
            }
        }
}
