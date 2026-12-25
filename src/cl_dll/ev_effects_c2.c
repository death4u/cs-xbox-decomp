/* ev_effects_c2.c: the events of explosions, smoke and glass */
#include "ev_hldm_c2.h"
/* Vita: a float in a packed Xbox structure (entity_state_t sits at odd offsets): unaligned-safe access */
#define F_AT(p) (((struct __attribute__((packed)) { float v; } *)(p))->v)
GLOBAL(char, g_szSmokeSprite[]);                 /* 549770 */
GLOBAL(TEMPENTITY *, g_Corpses[64]);

/* one cloud of black smoke */
static void AddBlackSmoke(float *origin, const float *velocity, int speed, int color, float framerate, float range, float minScale)
{
    TEMPENTITY *te;
    int model;

    TimedList_Add(&g_SmokePuffs, gHUD.m_flTime);
    strcpy_(g_szSmokeSprite, "sprites/black_smoke1.spr");
    switch (gEngfuncs.pfnRandomLong(0, 3)) {
    case 1: g_szSmokeSprite[19] = '2'; break;
    case 2: g_szSmokeSprite[19] = '3'; break;
    case 3: g_szSmokeSprite[19] = '4'; break;
    default: g_szSmokeSprite[19] = '1'; break;
    }
    model = EVAPI->EV_FindModelIndex(g_szSmokeSprite);
    if (FASTSPRITES() > 1)
        model = EVAPI->EV_FindModelIndex("sprites/fast_wallpuff1.spr");
    if (!model)
        model = 0x125;
    te = EFXAPI->R_DefaultSprite(origin, model, framerate);
    if (!te)
        return;
    te->flags |= 0x80020;                        /* FTENT_COLLIDEWORLD | FTENT_CLIENTCUSTOM */
    te->entity.curstate.scale = gEngfuncs.pfnRandomFloat(0, range) + minScale;
    if (FASTSPRITES() == 1) {
        te->entity.curstate.rendermode = kRenderTransAdd;
        te->entity.curstate.renderamt = 200;
    } else if (FASTSPRITES() > 1)
        te->entity.curstate.rendermode = kRenderNormal;
    else {
        te->entity.curstate.rendermode = kRenderTransAlpha;
        te->entity.curstate.renderamt = 200;
    }
    te->callback = (void (*)(TEMPENTITY *, float, float))TempEnt_FadeAndGrow;
    F_AT(&te->entity.baseline.iuser4) = 1;   /* how far it grows */
    if (FASTSPRITES() > 1)
        F_AT(&te->entity.baseline.iuser4) = F_AT(&te->entity.baseline.iuser4) - (xreal)3;
    te->hitcallback = TempEnt_SlideAlong;
    te->entity.curstate.rendercolor[0] = te->entity.curstate.rendercolor[1] = te->entity.curstate.rendercolor[2] = color;
    if (speed)
        speed += gEngfuncs.pfnRandomLong(0, 5);
    if (!EV_SameVector(velocity, origin)) {
        VectorCopy(origin, te->entity.origin);
        SetVec(te->entity.baseline.origin, (xreal)velocity[0] * speed, (xreal)velocity[1] * speed, (xreal)velocity[2] * speed);
    }
}

/* a puff of the smoke grenade that starts at the grenade: with this speed forward and up in the direction yaw */
static void ThrowSmokePuff(const float *origin, float yaw, int upSpeed, int bMakeRings)
{
    vec3_t angles = { 0, yaw, 0 }, forward, right, up;
    float x, y, upX, upY;
    xreal z;

    gEngfuncs.pfnAngleVectors(angles, forward, right, up);
    NormalizeVec(forward);
    upY = (xreal)up[1] * upSpeed;
    upX = (xreal)up[0] * upSpeed;
    y = (xreal)forward[1] * 375;
    x = (xreal)forward[0] * 375;
    z = (xreal)forward[2] * 375 + (xreal)up[2] * upSpeed;
    CreateSmokeGrenadePuff(VEC(origin), (xreal)x + upX, (xreal)y + upY, z, FALSE, bMakeRings, TRUE);
}

/* 1F35F0: EV_ExplodeSmokeGrenade */
void EV_ExplodeSmokeGrenade(event_args_t *args)
{
    int yaw;

    for (yaw = 0; yaw < 360; yaw += 45)
        ThrowSmokePuff(args->origin, yaw, 165, FALSE);
    for (yaw = 0; yaw < 360; yaw += 45)
        ThrowSmokePuff(args->origin, yaw, 265, FALSE);
    ThrowSmokePuff(args->origin, 45, 120, FALSE);
    ThrowSmokePuff(args->origin, 270, 120, TRUE);
}

/* 1F3BD0: EV_CreateSmoke - iparam2: 1 the smoke grenade explodes, 0 smoke in the direction (fparam1, fparam2, iparam1 / 100) */
void EV_CreateSmoke(event_args_t *args)
{
    vec3_t velocity, origin, turned;
    int color, speed;
    float z;

    if (args->iparam2 == 1) {
        EV_ExplodeSmokeGrenade(args);
        return;
    }
    VectorCopy(args->origin, origin);
    SetVec(velocity, args->fparam1, args->fparam2, args->iparam1 * 0.01);
    color = gEngfuncs.pfnRandomLong(155, 175);
    speed = (int)gEngfuncs.pfnRandomFloat(5, 10);
    if (g_SmokePuffs.m_nCount < g_SmokePuffs.m_nMax)
        AddBlackSmoke(origin, velocity, speed, color, 25, 0.5f, 1);
    z = velocity[2];
    VectorRotateYaw(velocity, 15, turned);
    SetVec(velocity, turned[0] * 0.75, turned[1] * 0.75, z * 0.75);
    speed = (int)gEngfuncs.pfnRandomFloat(2, 5);
    if (g_SmokePuffs.m_nCount < g_SmokePuffs.m_nMax)
        AddBlackSmoke(origin, velocity, speed, color, 20, 0.6f, 1.2f);
}

/* 1F4480: EV_DecalReset - a new round: no holes, no particles, no bodies */
void EV_DecalReset(event_args_t *args)
{
    int i;

    for (i = 0; i < (int)CVAR_GET_FLOAT_CL("r_decals"); i++)
        EFXAPI->R_DecalRemoveAll(i);
    if (g_pParticleMan)
        V_IParticleMan_ResetParticles(g_pParticleMan);
    if (g_Corpses[0])
        for (i = 0; i < 64; i++)
            if (g_Corpses[i]) {
                g_Corpses[i]->die = 0;
                g_Corpses[i] = NULL;
            }
}

/* 1F5CA0: EV_CreateGlass - bparam1: 0 a new pane, 1 it breaks */
void EV_CreateGlass(event_args_t *args)
{
    if (!args->bparam1)
        CreateGlass(VEC(args->origin), VEC(args->angles), args->fparam1, args->fparam2, args->iparam1);
    else
        BreakGlass(args->iparam1, args->origin[0], args->origin[1], args->iparam2, VEC(args->angles));
}

/* 1F5D20: EV_Explosion - bparam2: a rocket */
void EV_Explosion(event_args_t *args)
{
    static const char *const sounds[3] = { "weapons/explode3.wav", "weapons/explode4.wav", "weapons/explode5.wav" };
    float *origin = args->origin;
    pmtrace_t tr;
    vec3_t below;
    material_info_t *found, info;
    dlight_t *dl;
    int i, count;

    for (i = 0; i < 16; i++) {                   /* smoke in all directions */
        vec3_t angles = { 0, i * 22.5, 0 }, forward, right, up, velocity;
        float x, y, z, upX, upY, upZ;
        xreal speed;

        gEngfuncs.pfnAngleVectors(angles, forward, right, up);
        NormalizeVec(forward);
        upZ = (xreal)up[2] * 25;
        upY = (xreal)up[1] * 25;
        upX = (xreal)up[0] * 25;
        speed = gEngfuncs.pfnRandomFloat(300, 500);
        z = forward[2] * speed;
        y = forward[1] * speed;
        x = forward[0] * speed;
        SetVec(velocity, (xreal)x + upX, (xreal)y + upY, (xreal)z + upZ);
        SetVec(below, origin[0], origin[1], (xreal)origin[2] - 100);
        EVAPI->EV_SetTraceHull(2);
        EVAPI->EV_PlayerTrace(origin, below, 0, -1, &tr);
        if (tr.fraction != 1) {
            float life = RandomFloat_(1, 4);

            CreateExploSmoke(VEC(tr.endpos), VEC(velocity), gEngfuncs.pfnRandomFloat(75, 95), life);
        }
    }
    for (i = gEngfuncs.pfnRandomLong(0, 2); i < 3; i++)      /* sic: a missing break, the rest of the sounds as well */
        PlaySound_(-1, origin, CHAN_AUTO_, args->bparam2 ? "weapons/law_explode.wav" : sounds[i], ATTN_NORM_, 100);
    dl = EFXAPI->CL_AllocDlight(0);
    VectorCopy(origin, dl->origin);
    dl->radius = 300;
    dl->r = 255;
    dl->g = 190;
    dl->b = 40;
    dl->die = gEngfuncs.GetClientTime() + 1;
    dl->decay = 275;
    SetVec(below, origin[0], origin[1], (xreal)origin[2] - 100);
    EVAPI->EV_SetTraceHull(2);
    EVAPI->EV_PlayerTrace(origin, below, 0, -1, &tr);
    CreateFlare(VEC(tr.endpos), 1);
    CreateFlare(VEC(tr.endpos), 3);
    for (i = 0; i < 3; i++)
        CreateExploSpark(VEC(tr.endpos));
    found = Material_GetInfo(Material_FromTrace(&tr, tr.endpos, below));
    if (!found)
        return;
    MaterialInfo_Copy(&info, found);
    if (!info.allowDebris)
        return;
    count = gEngfuncs.pfnRandomLong(30, 55);
    for (i = 0; i < count; i++) {                /* pieces of the ground: 20 and 10 units large by turns */
        float x = tr.endpos[0], y = tr.endpos[1], z = tr.endpos[2];

        x = gEngfuncs.pfnRandomFloat(-50, 50) + x;
        y = gEngfuncs.pfnRandomFloat(-50, 50) + y;
        info.size = info.size < 3 ? 20 : 10;
        info.originalGravity = 0.3f;
        CreateDebris(&info, info.sprite, x, y, (xreal)z + 1, VEC(tr.plane.normal), 3);
    }
}

/* 1F6470: EV_C4Explosion */
void EV_C4Explosion(event_args_t *args)
{
    vec3_t angles = { 0, 0, 0 }, forward, right, up, origin, pos;
    int i;

    EVAPI->EV_SetTraceHull(2);
    gEngfuncs.pfnAngleVectors(angles, forward, right, up);       /* the original never sets the angles */
    VectorCopy(args->origin, origin);
    for (i = 0; i < 200; i++) {                  /* smoke far around; what is near flies faster */
        float velX, velY, life;
        pmtrace_t tr;

        pos[2] = gEngfuncs.pfnRandomFloat(0, 20) + origin[2];
        pos[0] = gEngfuncs.pfnRandomFloat(-300, 300) + origin[0];
        pos[1] = gEngfuncs.pfnRandomFloat(-300, 300) + origin[1];
        EVAPI->EV_PlayerTrace(origin, pos, 0, -1, &tr);
        if (tr.fraction == 1) {
            float dx = (xreal)pos[0] - origin[0], dy = (xreal)pos[1] - origin[1], dz = (xreal)pos[2] - origin[2], speed;

            speed = (424 - sqrtl((xreal)dz * dz + (xreal)dy * dy + (xreal)dx * dx)) * 0.02f;
            velX = (xreal)speed * dx;
            velY = (xreal)speed * dy;
        } else {
            VectorCopy(tr.endpos, pos);
            velX = velY = 0;
        }
        life = RandomFloat_(4, 14);
        CreateExploSmoke(VEC(pos), velX, velY, 0, gEngfuncs.pfnRandomFloat(75, 145), life);
        if (i % 5 == 0)
            CreateExploSpark(VEC(pos));
    }
    for (i = 0; i < 16; i++) {                   /* the column */
        float height = i, x, y, z, velX, velY, velZ;

        z = (xreal)height * 10 * up[2];
        y = (xreal)height * 10 * up[1];
        x = (xreal)height * 10 * up[0];
        SetVec(pos, (xreal)x + origin[0], (xreal)y + origin[1], (xreal)z + origin[2]);
        velX = RandomFloat_(-30, 30);
        velY = RandomFloat_(-30, 30);
        velZ = gEngfuncs.pfnRandomFloat(75, 100) * height;
        CreateGasSmoke(VEC(pos), velX, velY, velZ, FALSE, gEngfuncs.pfnRandomFloat(5, 8));
    }
    for (i = 0; i < 16; i++) {                   /* and what is thrown up */
        float velZ;

        pos[2] = gEngfuncs.pfnRandomFloat(0, 20) + origin[2];
        pos[0] = gEngfuncs.pfnRandomFloat(-200, 200) + origin[0];
        pos[1] = gEngfuncs.pfnRandomFloat(-200, 200) + origin[1];
        velZ = RandomFloat_(1200, 1450);
        CreateGasSmoke(VEC(pos), 0, 0, velZ, FALSE, gEngfuncs.pfnRandomFloat(4, 14));
    }
}
