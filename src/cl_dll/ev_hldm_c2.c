/* ev_hldm_c2.c: the parts that the weapon events share: bullets, their holes, sounds and sparks (hlsdk cl_dll/ev_hldm.cpp with
 * Counter-Strike's penetration), and the table of the events */
#include "ev_hldm_c2.h"
/* Vita: a float in a packed Xbox structure (entity_state_t sits at odd offsets): unaligned-safe access */
#define F_AT(p) (((struct __attribute__((packed)) { float v; } *)(p))->v)
#include <stddef.h>
GLOBAL(char, g_szDecalName[]);                   /* 5BDAB0 */
char PM_FindTextureType(const char *name);

/* 1DEE40: VectorRotateYaw - turns the first two numbers by an angle in degrees */
void VectorRotateYaw(const float *in, int angle, float *out)
{
    vec3_t v = { in[0], in[1], 0 };
    xreal a = angle * 0.017452872222222221;      /* sic: not quite pi / 180 */
    float c = cosl(a), s = sinl(a);

    out[2] = 0;
    out[0] = (xreal)c * v[0] - (xreal)s * v[1];
    out[1] = (xreal)s * v[0] + (xreal)c * v[1];
}

/* 1DEEA0: EV_HLDM_PlayTextureSound - play a strike sound based on the texture that was hit by the attack traceline; returns the
 * type of the texture */
char EV_HLDM_PlayTextureSound(pmtrace_t *ptr, float *vecSrc, float *vecEnd, int iBulletType)
{
    char chTextureType = 0, texname[64], szbuffer[64];
    const char *rgsz[4];
    float fvol = 0.9f, fattn = 0.8f;
    int cnt, entity, pitch;

    entity = EVAPI->EV_IndexFromTrace(ptr);
    if (entity >= 1 && entity <= gEngfuncs.GetMaxClients())
        chTextureType = 'F';                     /* hit body */
    else if (entity == 0) {
        const char *pTextureName = EVAPI->EV_TraceTexture(ptr->ent, vecSrc, vecEnd);     /* get texture from entity or world (world is ent(0)) */

        if (pTextureName) {
            strcpy_(texname, pTextureName);
            strcpy_(szbuffer, BaseTextureName(texname));
            szbuffer[12] = 0;
            chTextureType = PM_FindTextureType(szbuffer);
        }
    }
    switch (chTextureType) {
    default:
        rgsz[0] = "player/pl_step1.wav";
        rgsz[1] = "player/pl_step2.wav";
        cnt = 2;
        break;
    case 'M':
        rgsz[0] = "player/pl_metal1.wav";
        rgsz[1] = "player/pl_metal2.wav";
        cnt = 2;
        break;
    case 'D':
        rgsz[0] = "player/pl_dirt1.wav";
        rgsz[1] = "player/pl_dirt2.wav";
        rgsz[2] = "player/pl_dirt3.wav";
        cnt = 3;
        break;
    case 'V':
        fvol = 0.5f;
        rgsz[0] = "player/pl_duct1.wav";
        rgsz[1] = "player/pl_duct1.wav";
        cnt = 2;
        break;
    case 'G':
        rgsz[0] = "player/pl_grate1.wav";
        rgsz[1] = "player/pl_grate4.wav";
        cnt = 2;
        break;
    case 'T':
        fvol = 0.8f;
        rgsz[0] = "player/pl_tile1.wav";
        rgsz[1] = "player/pl_tile3.wav";
        rgsz[2] = "player/pl_tile2.wav";
        rgsz[3] = "player/pl_tile4.wav";
        cnt = 4;
        break;
    case 'S':
        rgsz[0] = "player/pl_slosh1.wav";
        rgsz[1] = "player/pl_slosh3.wav";
        rgsz[2] = "player/pl_slosh2.wav";
        rgsz[3] = "player/pl_slosh4.wav";
        cnt = 4;
        break;
    case 'N':
        fvol = 0.7f;
        rgsz[0] = "player/pl_snow1.wav";
        rgsz[1] = "player/pl_snow2.wav";
        rgsz[2] = "player/pl_snow3.wav";
        rgsz[3] = "player/pl_snow4.wav";
        cnt = 4;
        break;
    case 'W':
        rgsz[0] = "debris/wood1.wav";
        rgsz[1] = "debris/wood2.wav";
        rgsz[2] = "debris/wood3.wav";
        cnt = 3;
        break;
    case 'P':
    case 'Y':
        fvol = 0.8f;
        rgsz[0] = "debris/glass1.wav";
        rgsz[1] = "debris/glass2.wav";
        rgsz[2] = "debris/glass3.wav";
        cnt = 3;
        break;
    case 'F':
        if (iBulletType == 5)                    /* crowbar already makes this sound */
            return chTextureType;
        fvol = 1;
        rgsz[0] = "weapons/bullet_hit1.wav";
        rgsz[1] = "weapons/bullet_hit2.wav";
        fattn = 1;
        cnt = 2;
        break;
    }
    pitch = 96 + gEngfuncs.pfnRandomLong(0, 15);
    EVAPI->EV_PlaySound(0, ptr->endpos, CHAN_STATIC_, rgsz[gEngfuncs.pfnRandomLong(0, cnt - 1)], fvol, fattn, 0, pitch);
    return chTextureType;
}

/* 1DF1D0: TempEnt_FadeAndGrow - callback: a puff of smoke that fades and grows to its final size */
void TempEnt_FadeAndGrow(TEMPENTITY *ent)
{
    if (ent->entity.curstate.renderamt >= 75)
        ent->entity.curstate.renderamt -= gEngfuncs.pfnRandomLong(0, 9) == 0;
    if (ent->entity.curstate.scale < F_AT(&ent->entity.baseline.iuser4))
        ent->entity.curstate.scale = (xreal)ent->entity.curstate.scale * 1.025f;
}

/* 1DF230: TempEnt_Rise - callback: after the 7th picture it slows down and rises */
void TempEnt_Rise(TEMPENTITY *ent)
{
    float *velocity = ent->entity.baseline.origin;

    if (ent->entity.curstate.frame > 7) {
        xreal z;

        velocity[0] = velocity[0] * 0.97;
        velocity[1] = velocity[1] * 0.97;
        z = velocity[2] * 0.97 + 0.7;
        velocity[2] = z;
        if (z > 70)
            velocity[2] = 70;
    }
}

/* 1DF2A0: TempEnt_SlideAlong - hit callback: goes on along the wall */
void TempEnt_SlideAlong(TEMPENTITY *ent, pmtrace_t *ptr)
{
    float *velocity = ent->entity.baseline.origin;
    vec3_t v, normal, cross, along;
    xreal speed, x = 0, y = 0, z = 0;

    VectorCopy(velocity, v);
    VectorCopy(ptr->plane.normal, normal);
    speed = sqrtl((xreal)v[2] * v[2] + (xreal)v[1] * v[1] + (xreal)v[0] * v[0]);
    if (speed != 0) {
        float s = 1 / speed;

        x = (1 / speed) * v[0];
        y = (xreal)s * v[1];
        z = (xreal)s * v[2];
    }
    SetVec(cross, normal[2] * y - normal[1] * z, z * normal[0] - normal[2] * x, normal[1] * x - normal[0] * y);
    SetVec(along, (xreal)cross[1] * normal[2] - (xreal)cross[2] * normal[1], (xreal)cross[2] * normal[0] - (xreal)normal[2] * cross[0], (xreal)normal[1] * cross[0] - (xreal)cross[1] * normal[0]);
    if (speed > 2000)
        speed = 2000;
    SetVec(velocity, along[0] * speed * 1.5, along[1] * speed * 1.5, along[2] * speed * 1.5);
}

/* 1DF440: EV_HLDM_DamageDecal */
char *EV_HLDM_DamageDecal(physent_t *pe)
{
    if (pe->classnumber == 1)
        sprintf(g_szDecalName, "{break%i", gEngfuncs.pfnRandomLong(0, 2) + 1);
    else if (pe->rendermode != kRenderNormal)
        sprintf(g_szDecalName, "{bproof1");
    else
        sprintf(g_szDecalName, "{shot%i", gEngfuncs.pfnRandomLong(0, 4) + 1);
    return g_szDecalName;
}

/* 1DF4B0: EV_MetalSparks - a bundle of short lines: the first in the direction of the wall, the others near it */
void EV_MetalSparks(float x, float y, float z, float dirX, float dirY, float dirZ)
{
    vec3_t origin = { x, y, z }, dir = { dirX, dirY, dirZ }, first, line, end;
    int model, count, i, k;
    float length, step = 0;

    model = EVAPI->EV_FindModelIndex("sprites/metalspark.spr");
    count = gEngfuncs.pfnRandomLong(4, 6);
    length = RandomFloat_(8, 10);
    if (!model)
        return;
    if (gEngfuncs.pfnRandomLong(0, 3) == 1)
        EVAPI->EV_PlaySound(-1, origin, CHAN_AUTO_, gEngfuncs.pfnRandomLong(0, 1) ? "debris/r_metal3.wav" : "debris/r_metal4.wav", 1, ATTN_NORM_, 0, 100);
    for (i = 0; i < count; i++) {
        if (i == 0) {
            for (k = 0; k < 3; k++)
                first[k] = gEngfuncs.pfnRandomFloat(-0.2f, 0.2f) + dir[k];
            VectorCopy(first, line);
            for (k = 0; k < 3; k++)
                end[k] = (xreal)line[k] * length + origin[k];
            length = (xreal)length * 0.75f;
            step = (xreal)length / count;
        } else {
            for (k = 0; k < 3; k++)
                line[k] = gEngfuncs.pfnRandomFloat(-0.2f, 0.2f) + first[k];
            length = (xreal)length - step;
            NormalizeVec(line);
            for (k = 0; k < 3; k++)
                end[k] = (xreal)line[k] * length + origin[k];
        }
        EFXAPI->R_BeamPoints(origin, end, model, 0.05f, 0.8f, 0, 255, 0, 0, 0, 250, 220, 192);
    }
}

/* 1DF710: EV_HLDM_GunshotDecalTrace */
void EV_HLDM_GunshotDecalTrace(pmtrace_t *pTrace, char *decalName, char chTextureType, int bRicochet)
{
    static const char *const metal[] = { "weapons/ric_metal-2.wav", "weapons/ric_metal-1.wav" };
    static const char *const snow[] = { "player/pl_snow1.wav", "player/pl_snow2.wav", "player/pl_snow3.wav", "player/pl_snow4.wav", "player/pl_snow5.wav" };
    static const char *const other[] = { "weapons/ric1.wav", "weapons/ric2.wav", "weapons/ric3.wav", "weapons/ric4.wav", "weapons/ric5.wav", "weapons/ric_conc-1.wav" };
    physent_t *pe;
    int iRand;

    EFXAPI->R_BulletImpactParticles(pTrace->endpos);
    iRand = gEngfuncs.pfnRandomLong(0, 0x7FFF);
    if (iRand < 0x7FFF / 2 && bRicochet) {       /* not every bullet makes a sound */
        const char *sample;

        switch (chTextureType) {
        case 'M': case 'V':
            sample = metal[iRand % 2 != 0];
            break;
        case 'L': case 'N':
            sample = snow[iRand % 5];
            break;
        default:
            sample = other[iRand % 6];
            break;
        }
        EVAPI->EV_PlaySound(-1, pTrace->endpos, CHAN_AUTO_, sample, 1, ATTN_NORM_, 0, 100);
    }
    pe = EVAPI->EV_GetPhysent(pTrace->ent);
    /* only decal brush models such as the world etc. */
    if (decalName && decalName[0] && pe && (pe->solid == 4 /* SOLID_BSP */ || pe->movetype == MOVETYPE_PUSHSTEP)) {
        if (CVAR_GET_FLOAT_CL("r_decals") != 0) {
            int entity = EVAPI->EV_IndexFromTrace(pTrace);

            EFXAPI->R_DecalShoot(EFXAPI->Draw_DecalIndex(EFXAPI->Draw_DecalIndexFromName(decalName)), entity, 0, pTrace->endpos, 0);
        }
    }
}

/* 1DFA60: EV_HLDM_MaterialEffects - smoke, sparks and debris as the material of the wall says */
void EV_HLDM_MaterialEffects(pmtrace_t *pTrace, int material, int iBulletType)
{
    const float *endpos = pTrace->endpos, *normal = pTrace->plane.normal;
    material_info_t *info;
    vec3_t pos;
    float scale = 1;
    int entity, count = 4, i;

    if (material == -1)
        return;
    entity = EVAPI->EV_IndexFromTrace(pTrace);
    if (entity >= 1 && entity <= gEngfuncs.GetMaxClients())
        return;
    info = Material_GetInfo(material);
    if (!info)
        return;
    SetVec(pos, (xreal)normal[0] * 5 + endpos[0], (xreal)normal[1] * 5 + endpos[1], (xreal)normal[2] * 5 + endpos[2]);
    switch (iBulletType) {
    case 1: case 9:
        scale = 1.05f;
        count = 4 + gEngfuncs.pfnRandomLong(0, 2);
        break;
    case 11:
        scale = 1.2f;
        count = 4 + gEngfuncs.pfnRandomLong(2, 4);
        break;
    case 12:
        scale = 1.3f;
        count = 4 + gEngfuncs.pfnRandomLong(1, 3);
        break;
    case 10:
        scale = 1.5f;
        count = 4 + gEngfuncs.pfnRandomLong(3, 5);
        break;
    case 14:
        scale = 1.15f;
        count = 4 + gEngfuncs.pfnRandomLong(0, 2);
        break;
    case 13: case 15:
        scale = 1.15f;
        count = 4 + gEngfuncs.pfnRandomLong(1, 3);
        break;
    case 4:
        scale = 1;
        count = 4 + gEngfuncs.pfnRandomLong(1, 3);
        break;
    }
    if (info->allowSmoke && gEngfuncs.PM_PointContents(pos, NULL) != CONTENTS_WATER) {
        gEngfuncs.pfnRandomFloat(0, 0.2f);       /* not used */
        for (i = 0; i < 4; i++) {
            xreal dist = gEngfuncs.pfnRandomLong(1, 3);
            float z = dist * normal[2], y = dist * normal[1], x = dist * normal[0];

            CreateWallPuff((xreal)x + pos[0], (xreal)y + pos[1], (xreal)z + pos[2], VEC(normal), VEC(info->smokeColor), FALSE, i);
        }
    }
    if (info->allowSparks) {
        dlight_t *dl;

        EV_MetalSparks(VEC(endpos), VEC(normal));
        for (i = 0; i < 5; i++)
            CreateSpark(VEC(endpos), VEC(normal), "sprites/richo1.spr");
        dl = EFXAPI->CL_AllocDlight(0);
        VectorCopy(endpos, dl->origin);
        dl->radius = 55;
        dl->r = 240;
        dl->g = 240;
        dl->b = 180;
        dl->die = gHUD.m_flTime + 0.1;
        dl->decay = 5;
    }
    if (info->allowDebris)
        for (i = 0; i < count; i++)
            CreateDebris(info, info->sprite, VEC(pos), VEC(normal), scale);
}

/* 1DFDB0: EV_HLDM_DecalGunshot */
void EV_HLDM_DecalGunshot(pmtrace_t *pTrace, int material, int iBulletType, char chTextureType)
{
    physent_t *pe = EVAPI->EV_GetPhysent(pTrace->ent);
    material_info_t *info;
    char decal[256];

    if (!pe || pe->solid != 4 /* SOLID_BSP */)
        return;
    info = Material_GetInfo(material);
    if (info) {
        strcpy_(decal, info->decalName);
        chTextureType = info->type;
    } else
        strcpy_(decal, EV_HLDM_DamageDecal(pe));
    EV_HLDM_GunshotDecalTrace(pTrace, decal, chTextureType, TRUE);
    EV_HLDM_MaterialEffects(pTrace, material, iBulletType);
}

/* 1DFE80: EV_HLDM_CheckTracer */
int EV_HLDM_CheckTracer(int idx, float *vecSrc, float *end, float *forward, float *right, int iTracerFreq, int *tracerCount)
{
    int tracer = 0;
    int player = idx >= 1 && idx <= gEngfuncs.GetMaxClients();

    if (iTracerFreq != 0 && (*tracerCount)++ % iTracerFreq == 0) {
        vec3_t vecTracerSrc;

        if (player) {                            /* adjust tracer position for player */
            vecTracerSrc[0] = (xreal)right[0] * 2 + (xreal)forward[0] * 16 + vecSrc[0];
            vecTracerSrc[1] = (xreal)right[1] * 2 + (xreal)forward[1] * 16 + vecSrc[1];
            vecTracerSrc[2] = (xreal)right[2] * 2 + (xreal)forward[2] * 16 + vecSrc[2] - 4;
        } else
            VectorCopy(vecSrc, vecTracerSrc);
        if (iTracerFreq != 1)                    /* guns that always trace also always decal */
            tracer = 1;
        EFXAPI->R_TracerEffect(vecTracerSrc, end);
    }
    return tracer;
}

/* 1DFF70: EV_HLDM_FireBullets - go to the trouble of combining multiple pellets into a single damage call; the bullets go through
 * walls: iPenetration of them, as far as their power allows */
void EV_HLDM_FireBullets(int idx, float *forward, float *right, float *up, int cShots, float *vecSrc, float *vecDirShooting, float *vecSpread, float flDistance, int iBulletType, int iTracerFreq, int *tracerCount, int iPenetration)
{
    int iPenetrationPower, k;
    float flPenetrationDistance;
    vec3_t vecRight;
    char cTextureType = 'C';

    switch (iBulletType) {
    case 1: iPenetrationPower = 21; flPenetrationDistance = 800; break;
    case 9: iPenetrationPower = 15; flPenetrationDistance = 500; break;
    case 10: iPenetrationPower = 45; flPenetrationDistance = 8000; break;
    case 11: iPenetrationPower = 39; flPenetrationDistance = 5000; break;
    case 12: iPenetrationPower = 35; flPenetrationDistance = 4000; break;
    case 13: iPenetrationPower = 30; flPenetrationDistance = 1000; break;
    case 14: iPenetrationPower = 30; flPenetrationDistance = 2000; break;
    case 15: iPenetrationPower = 25; flPenetrationDistance = 800; break;
    case 4: iPenetrationPower = 8; flPenetrationDistance = 500; break;
    default: iPenetrationPower = 0; flPenetrationDistance = 0; break;
    }
    iPenetrationPower *= 2;
    VectorCopy(right, vecRight);
    for (; cShots > 0; cShots--) {               /* power and distance are not set back for the next pellet */
        int iPenetrationLeft = iPenetration;
        vec3_t vecDir, vecEnd;

        if (iBulletType != 4) {                  /* no circular gaussian spread: the prediction knows it already */
            for (k = 0; k < 3; k++) {
                if (EV_IsLocal_(idx))
                    vecDir[k] = (xreal)up[k] * vecSpread[1] + (xreal)right[k] * vecSpread[0] + vecDirShooting[k];
                else
                    vecDir[k] = vecDirShooting[k];
                vecEnd[k] = (xreal)flDistance * vecDir[k] + vecSrc[k];
            }
        } else {                                 /* buckshot */
            float x, first;
            xreal y, z;

            do {
                first = RandomFloat_(-0.5f, 0.5f);
                x = gEngfuncs.pfnRandomFloat(-0.5f, 0.5f) + first;
                first = RandomFloat_(-0.5f, 0.5f);
                y = gEngfuncs.pfnRandomFloat(-0.5f, 0.5f) + first;
                z = y * y + (xreal)x * x;
            } while (z > 1);
            for (k = 0; k < 3; k++) {
                xreal d = y * up[k] * vecSpread[1] + (xreal)x * vecSpread[0] * vecRight[k] + vecDirShooting[k];

                vecDir[k] = d;
                vecEnd[k] = d * flDistance + vecSrc[k];
            }
        }
        EVAPI->EV_SetUpPlayerPrediction(FALSE, TRUE);
        EVAPI->EV_PushPMStates();                /* store off the old count */
        EVAPI->EV_SetSolidPlayers(idx - 1);      /* now add in all of the players */
        EVAPI->EV_SetTraceHull(2);
        cTextureType = 'C';
        while (iPenetrationLeft != 0) {
            pmtrace_t tr;
            xreal current;
            float flCurrentDistance;
            int tracer, material;

            EVAPI->EV_PlayerTrace(vecSrc, vecEnd, 0, -1, &tr);
            tracer = EV_HLDM_CheckTracer(idx, vecSrc, tr.endpos, forward, right, iTracerFreq, tracerCount);
            current = (xreal)tr.fraction * flDistance;
            if (current == 0)
                break;
            flCurrentDistance = current;
            iPenetrationLeft--;
            if (current > flPenetrationDistance)
                iPenetrationLeft = 0;
            if (!(iBulletType == 4 || (iBulletType >= 1 && iBulletType <= 3 && tracer)))
                cTextureType = EV_HLDM_PlayTextureSound(&tr, vecSrc, vecEnd, iBulletType);
            switch (cTextureType) {
            case 'M': iPenetrationPower = (int)(iPenetrationPower * 0.15); break;
            case 'C': iPenetrationPower = (int)(iPenetrationPower * 0.25); break;
            case 'G': case 'V': iPenetrationPower = (int)(iPenetrationPower * 0.5); break;
            case 'T': iPenetrationPower = (int)(iPenetrationPower * 0.65); break;
            case 'P': iPenetrationPower = (int)(iPenetrationPower * 0.4); break;
            }
            material = Material_FromTrace(&tr, tr.endpos, vecEnd);
            EV_HLDM_DecalGunshot(&tr, material, iBulletType, cTextureType);
            if (iPenetrationLeft == 0)
                break;
            flDistance = ((xreal)flDistance - flCurrentDistance) * 0.5;
            for (k = 0; k < 3; k++) {            /* it goes on behind the wall */
                xreal start = (xreal)vecDir[k] * iPenetrationPower + tr.endpos[k];

                vecSrc[k] = start;
                vecEnd[k] = (xreal)vecDir[k] * flDistance + start;
            }
        }
        EVAPI->EV_PopPMStates();
    }
}

/* 1E26D0: EV_SpinGauss */
void EV_SpinGauss(event_args_t *args)
{
    vec3_t origin;

    VectorCopy(args->origin, origin);
    EVAPI->EV_PlaySound(args->entindex, origin, CHAN_WEAPON_, "ambience/pulsemachine.wav", 1, ATTN_NORM_, args->bparam1 ? SND_CHANGE_PITCH_ : 0, args->iparam1);
}

/* ---- the bodies of killed players ---- */
GLOBAL(TEMPENTITY *, g_Corpses[64]);             /* 549670 */

/* 1F4500: Corpse_Callback - after its time it sinks into the ground */
void Corpse_Callback(TEMPENTITY *ent, float frametime, float currenttime)
{
    if (CVAR_GET_FLOAT_CL("cl_corpsestay") + ent->entity.curstate.fuser1 + 5 <= currenttime)
        ent->entity.origin[2] = ent->entity.origin[2] - (xreal)frametime * 5;
}

/* 1F4540: Corpse_HitCallback - on the floor it lies still */
void Corpse_HitCallback(TEMPENTITY *ent, pmtrace_t *ptr)
{
    if (ptr->plane.normal[2] > 0)
        ent->flags |= 0x200000;                  /* FTENT_NOTHING_ELSE */
}

/* 1F4560: CreateCorpse */
void CreateCorpse(float x, float y, float z, float pitch, float yaw, float roll, const char *model, float animtime, int sequence, int body)
{
    vec3_t origin = { x, y, z }, angles = { pitch, yaw, roll }, dir = { 0, 0, 0 };
    TEMPENTITY *ent;
    int i;

    EVAPI->EV_FindModelIndex(model);
    ent = EFXAPI->R_TempModel(origin, dir, angles, 100, EVAPI->EV_FindModelIndex(model), 0);
    if (!ent)
        return;
    ent->flags |= 0x182120;                      /* FTENT_COLLIDEWORLD | FTENT_PERSIST | FTENT_... */
    ent->frameMax = 255;
    ent->entity.curstate.animtime = animtime;
    ent->entity.curstate.framerate = 1;
    ent->entity.curstate.sequence = sequence;
    ent->entity.curstate.frame = 0;
    ent->entity.curstate.body = body;
    ent->entity.curstate.renderamt = 255;
    F_AT(&ent->entity.curstate.iuser4) = (xreal)gHUD.m_flTime + 1;
    ent->entity.curstate.fuser1 = CVAR_GET_FLOAT_CL("cl_corpsestay") + gHUD.m_flTime;
    ent->die = gEngfuncs.GetClientTime() + ent->entity.curstate.fuser1 + 5;
    ent->callback = Corpse_Callback;
    ent->hitcallback = Corpse_HitCallback;
    ent->bounceFactor = 0;
    for (i = 0; i < 64; i++)
        if (!g_Corpses[i]) {
            g_Corpses[i] = ent;
            return;
        }
}
