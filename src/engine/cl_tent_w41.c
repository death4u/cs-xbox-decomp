/* cl_tent_w41.c - CL_ParseTEnt (cl_tent.c), agent w41 */
#include <stddef.h>
#include "cl_w41.h"

#define I32(p, o) EF(p, o, int)
#define F32(p, o) EF(p, o, float)
#define W41_1_255 ((double)(1.0 / 255))      /* the original's double constant 365E20 */

/* the message's bytes as the original converts them: through unsigned int (a bad read's -1 becomes 4294967295) */
static xreal w41_ubyte(void)
{
    return (xreal)(unsigned int)MSG_ReadByte();
}

static void w41_readvec(float *v)
{
    v[0] = (float)MSG_ReadCoord();
    v[1] = (float)MSG_ReadCoord();
    v[2] = (float)MSG_ReadCoord();
}

/* an explosion sound at pos: one of the three explosion samples */
static void w41_explodesound(float *pos)
{
    switch (RandomLong(0, 2)) {
    case 0:
        S_StartDynamicSound(-1, 0, TRES(0x74868C), pos, 1.0f, 0.3f, 100, 1);
        break;
    case 1:
        S_StartDynamicSound(-1, 0, TRES(0x748708), pos, 1.0f, 0.3f, 100, 1);
        break;
    case 2:
        S_StartDynamicSound(-1, 0, TRES(0x7486AC), pos, 1.0f, 0.3f, 100, 1);
        break;
    }
}

/* 0386A0: CL_ParseTEnt - svc_temp_entity: one TE_ effect, its arguments read from the message */
void CL_ParseTEnt(void)
{
    int type, ent, ent2, modelIndex, modelIndex2, texture, flags, count, speed, color, i, n;
    int decal[1];
    float pos[3], pos2[3], ang[3], vel[3], ofs1[3], ofs2[3], vel2[3];
    float life, scale, framerate, width, amplitude, r, g, b, brightness, f;
    byte cr, cg, cb;
    xreal x;
    byte *p, *cust, *tex;

    if (msg_readcount + 1 > net_message.cursize) {
        msg_badread = 1;
        Sys_Error("CL_ParseTEnt: bad type");
        return;
    }
    type = net_message.data[msg_readcount++];
    switch (type) {
    case TE_BEAMPOINTS:
    case TE_BEAMENTPOINT:
    case TE_BEAMENTS:
        if (type == TE_BEAMENTS) {
            ent = MSG_ReadShort();
            ent2 = MSG_ReadShort();
        } else if (type == TE_BEAMENTPOINT) {
            ent = MSG_ReadShort();
            w41_readvec(pos2);
        } else {
            w41_readvec(pos);
            w41_readvec(pos2);
        }
        modelIndex = MSG_ReadShort();
        i = MSG_ReadByte();                                   /* startFrame */
        framerate = (float)(w41_ubyte() * 0.1);
        life = (float)(w41_ubyte() * 0.1);
        width = (float)w41_ubyte();
        amplitude = (float)MSG_ReadByte();
        r = (float)(w41_ubyte() * W41_1_255);
        g = (float)(w41_ubyte() * W41_1_255);
        b = (float)(w41_ubyte() * W41_1_255);
        brightness = (float)(w41_ubyte() * W41_1_255);
        speed = Q_ftol(MSG_ReadByte() * (xreal)0.1);
        if (type == TE_BEAMENTS)
            cl_efxapi.R_BeamEnts(ent, ent2, modelIndex, life, (float)(width * 0.1), (float)(amplitude * 0.01), brightness,
                                 (float)speed, i, framerate, r, g, b);
        else if (type == TE_BEAMENTPOINT)
            cl_efxapi.R_BeamEntPoint(ent, pos2, modelIndex, life, (float)(width * 0.1), (float)(amplitude * 0.01),
                                     brightness, (float)speed, i, framerate, r, g, b);
        else if (type == TE_BEAMPOINTS)
            cl_efxapi.R_BeamPoints(pos, pos2, modelIndex, life, (float)(width * 0.1), (float)(amplitude * 0.01),
                                   brightness, (float)speed, i, framerate, r, g, b);
        break;
    case TE_GUNSHOT:
        w41_readvec(pos);
        cl_efxapi.R_RunParticleEffect(pos, vec3_origin, 0, 20);
        cl_efxapi.R_RicochetSound(pos);
        break;
    case TE_EXPLOSION:
        w41_readvec(pos);
        modelIndex = MSG_ReadShort();
        scale = (float)(MSG_ReadByte() * 0.1);
        framerate = (float)MSG_ReadByte();
        flags = MSG_ReadByte();
        if (scale != 0.0f) {
            cl_efxapi.R_Sprite_Explode(R_DefaultSprite(pos, modelIndex, framerate), scale, flags);
            if (!(flags & 8))
                cl_efxapi.R_FlickerParticles(pos);
            if (!(flags & 2)) {
                p = cl_efxapi.CL_AllocDlight(0);
                F32(p, 0) = pos[0];
                F32(p, 4) = pos[1];
                F32(p, 8) = pos[2];
                F32(p, DL_RADIUS) = 200.0f;
                EF(p, DL_COLOR + 1, byte) = 250;
                EF(p, DL_COLOR, byte) = 250;
                EF(p, DL_COLOR + 2, byte) = 150;
                F32(p, DL_DECAY) = 800.0f;
                F32(p, DL_DIE) = (float)((xreal)cl_time + 0.01);
                p = cl_efxapi.CL_AllocDlight(0);
                F32(p, 0) = pos[0];
                F32(p, 4) = pos[1];
                F32(p, 8) = pos[2];
                F32(p, DL_RADIUS) = 150.0f;
                EF(p, DL_COLOR, byte) = 255;
                EF(p, DL_COLOR + 1, byte) = 190;
                EF(p, DL_COLOR + 2, byte) = 40;
                F32(p, DL_DECAY) = 200.0f;
                F32(p, DL_DIE) = (float)((xreal)cl_time + 1.0);
            }
        }
        if (!(flags & 4))
            w41_explodesound(pos);
        break;
    case TE_TAREXPLOSION:
        w41_readvec(pos);
        cl_efxapi.R_BlobExplosion(pos);
        S_StartDynamicSound(-1, 0, TRES(0x74868C), pos, 1.0f, 1.0f, 100, 1);
        break;
    case TE_SMOKE:
        w41_readvec(pos);
        modelIndex = MSG_ReadShort();
        scale = (float)(MSG_ReadByte() * 0.1);
        framerate = (float)MSG_ReadByte();
        cl_efxapi.R_Sprite_Smoke(R_DefaultSprite(pos, modelIndex, framerate), scale);
        break;
    case TE_TRACER:
        w41_readvec(pos);
        w41_readvec(pos2);
        cl_efxapi.R_TracerEffect(pos, pos2);
        break;
    case TE_LIGHTNING:
        w41_readvec(pos);
        w41_readvec(pos2);
        i = MSG_ReadByte();
        width = (float)MSG_ReadByte();
        amplitude = (float)MSG_ReadByte();
        modelIndex = MSG_ReadShort();
        cl_efxapi.R_BeamLightning(pos, pos2, modelIndex, (float)(i * 0.1), (float)(width * 0.1), (float)(amplitude * 0.01),
                                  0.6f, 3.5f);
        break;
    case TE_SPARKS:
        w41_readvec(pos);
        cl_efxapi.R_SparkEffect(pos, 8, -200, 200);
        break;
    case TE_LAVASPLASH:
        w41_readvec(pos);
        cl_efxapi.R_LavaSplash(pos);
        break;
    case TE_TELEPORT:
        w41_readvec(pos);
        cl_efxapi.R_TeleportSplash(pos);
        break;
    case TE_EXPLOSION2:
        w41_readvec(pos);
        i = MSG_ReadByte();
        n = MSG_ReadByte();
        cl_efxapi.R_ParticleExplosion2(pos, i, n);
        p = cl_efxapi.CL_AllocDlight(0);
        F32(p, 0) = pos[0];
        F32(p, 4) = pos[1];
        F32(p, 8) = pos[2];
        F32(p, DL_RADIUS) = 350.0f;
        F32(p, DL_DECAY) = 300.0f;
        F32(p, DL_DIE) = (float)((xreal)cl_time + 0.5);
        S_StartDynamicSound(-1, 0, TRES(0x74868C), pos, 1.0f, 0.6f, 100, 1);
        break;
    case TE_BSPDECAL:
    case TE_DECAL:
    case TE_WORLDDECAL:
    case TE_WORLDDECALHIGH:
    case TE_DECALHIGH:
        w41_readvec(pos);
        flags = 0;
        modelIndex = 0;
        if (type == TE_BSPDECAL) {
            flags = FDECAL_PERMANENT_W41;
            texture = MSG_ReadShort();
            ent = MSG_ReadShort();
            if (ent)
                modelIndex = MSG_ReadShort();
        } else {
            texture = MSG_ReadByte();
            if (type == TE_DECAL || type == TE_DECALHIGH)
                ent = MSG_ReadShort();
            else
                ent = 0;
            if (type == TE_DECALHIGH || type == TE_WORLDDECALHIGH)
                texture += 256;
        }
        if (ent >= cl_max_edicts)
            Sys_Error("Decal: entity = %i", ent);
        if (r_decals.value != 0.0f)
            cl_efxapi.R_DecalShoot(cl_efxapi.Draw_DecalIndex(texture), ent, modelIndex, pos, flags);
        break;
    case TE_IMPLOSION:
        w41_readvec(pos);
        f = (float)MSG_ReadByte();
        x = (float)MSG_ReadByte();
        life = (float)(MSG_ReadByte() * 0.1);
        cl_efxapi.R_Implosion(pos, f, Q_ftol(x), life);
        break;
    case TE_SPRITETRAIL:
        w41_readvec(pos);
        w41_readvec(pos2);
        modelIndex = MSG_ReadShort();
        count = MSG_ReadByte();
        life = (float)(w41_ubyte() * 0.1);
        x = w41_ubyte();
        if (x != 0)
            scale = (float)(x * 0.1);
        else
            scale = 1.0f;
        amplitude = (float)(MSG_ReadByte() * 10.0);
        speed = Q_ftol(MSG_ReadByte() * (xreal)10.0);
        cl_efxapi.R_Sprite_Trail(TE_SPRITETRAIL, pos, pos2, modelIndex, count, life, scale, amplitude, 255, (float)speed);
        break;
    case TE_SPRITE:
        w41_readvec(pos);
        modelIndex = MSG_ReadShort();
        scale = (float)(MSG_ReadByte() * 0.1);
        brightness = (float)(w41_ubyte() * W41_1_255);
        cl_efxapi.R_TempSprite(pos, vec3_origin, scale, modelIndex, kRenderTransAdd_W41, 0, brightness, 0.0f,
                               FTENT_SPRANIMATE);
        break;
    case TE_BEAMSPRITE:
        w41_readvec(pos);
        w41_readvec(pos2);
        modelIndex = MSG_ReadShort();
        modelIndex2 = MSG_ReadShort();
        cl_efxapi.R_BeamPoints(pos, pos2, modelIndex, 0.01f, 0.4f, 0.0f, RandomFloat(0.5f, 0.655f), 5.0f, 0, 0.0f, 1.0f,
                               0.0f, 0.0f);
        cl_efxapi.R_TempSprite(pos2, vec3_origin, 0.1f, modelIndex2, kRenderTransAdd_W41, 0, 0.35f, 0.01f, 0);
        break;
    case TE_BEAMTORUS:
    case TE_BEAMDISK:
    case TE_BEAMCYLINDER:
        w41_readvec(pos);
        w41_readvec(pos2);
        modelIndex = MSG_ReadShort();
        i = MSG_ReadByte();                                   /* startFrame */
        framerate = (float)(w41_ubyte() * 0.1);
        life = (float)(w41_ubyte() * 0.1);
        width = (float)w41_ubyte();
        amplitude = (float)MSG_ReadByte();
        r = (float)(w41_ubyte() * W41_1_255);
        g = (float)(w41_ubyte() * W41_1_255);
        b = (float)(w41_ubyte() * W41_1_255);
        brightness = (float)(w41_ubyte() * W41_1_255);
        speed = Q_ftol(MSG_ReadByte() * (xreal)0.1);
        cl_efxapi.R_BeamCirclePoints(type, pos, pos2, modelIndex, life, width, (float)(amplitude * 0.01), brightness,
                                     (float)speed, i, framerate, r, g, b);
        break;
    case TE_BEAMFOLLOW:
        ent = MSG_ReadShort();
        modelIndex = MSG_ReadShort();
        life = (float)(w41_ubyte() * 0.1);
        width = (float)w41_ubyte();
        r = (float)(w41_ubyte() * W41_1_255);
        g = (float)(w41_ubyte() * W41_1_255);
        b = (float)(w41_ubyte() * W41_1_255);
        brightness = (float)(w41_ubyte() * W41_1_255);
        cl_efxapi.R_BeamFollow(ent, modelIndex, life, width, r, g, b, brightness);
        break;
    case TE_GLOWSPRITE:
        w41_readvec(pos);
        modelIndex = MSG_ReadShort();
        life = (float)(w41_ubyte() * 0.1);
        scale = (float)(MSG_ReadByte() * 0.1);
        brightness = (float)(w41_ubyte() * W41_1_255);
        cl_efxapi.R_TempSprite(pos, vec3_origin, scale, modelIndex, kRenderGlow_W37, kRenderFxNoDissipation_W37, brightness,
                               life, FTENT_FADEOUT);
        break;
    case TE_BEAMRING:
        ent = MSG_ReadShort();
        ent2 = MSG_ReadShort();
        modelIndex = MSG_ReadShort();
        i = MSG_ReadByte();                                   /* startFrame */
        framerate = (float)(w41_ubyte() * 0.1);
        life = (float)(w41_ubyte() * 0.1);
        width = (float)w41_ubyte();
        amplitude = (float)MSG_ReadByte();
        r = (float)(w41_ubyte() * W41_1_255);
        g = (float)(w41_ubyte() * W41_1_255);
        b = (float)(w41_ubyte() * W41_1_255);
        brightness = (float)(w41_ubyte() * W41_1_255);
        speed = Q_ftol(MSG_ReadByte() * (xreal)0.1);
        cl_efxapi.R_BeamRing(ent, ent2, modelIndex, life, (float)(width * 0.1), (float)(amplitude * 0.01), brightness,
                             (float)speed, i, framerate, r, g, b);
        break;
    case TE_STREAK_SPLASH:
        w41_readvec(pos);
        w41_readvec(pos2);
        color = MSG_ReadByte();
        count = MSG_ReadShort();
        i = MSG_ReadShort();
        n = MSG_ReadShort();
        cl_efxapi.R_StreakSplash(pos, pos2, color, count, (float)i, -n, n);
        break;
    case TE_DLIGHT:
        w41_readvec(pos);
        p = cl_efxapi.CL_AllocDlight(0);
        F32(p, 0) = pos[0];
        F32(p, 4) = pos[1];
        F32(p, 8) = pos[2];
        F32(p, DL_RADIUS) = (float)(MSG_ReadByte() * 10);
        EF(p, DL_COLOR, byte) = MSG_ReadByte();
        EF(p, DL_COLOR + 1, byte) = MSG_ReadByte();
        EF(p, DL_COLOR + 2, byte) = MSG_ReadByte();
        F32(p, DL_DIE) = (float)(MSG_ReadByte() * 0.1 + (xreal)cl_time);
        F32(p, DL_DECAY) = (float)(MSG_ReadByte() * 10);
        break;
    case TE_ELIGHT:
        p = cl_efxapi.CL_AllocElight(MSG_ReadShort());
        F32(p, 0) = (float)MSG_ReadCoord();
        F32(p, 4) = (float)MSG_ReadCoord();
        F32(p, 8) = (float)MSG_ReadCoord();
        F32(p, DL_RADIUS) = (float)MSG_ReadCoord();
        EF(p, DL_COLOR, byte) = MSG_ReadByte();
        EF(p, DL_COLOR + 1, byte) = MSG_ReadByte();
        EF(p, DL_COLOR + 2, byte) = MSG_ReadByte();
        x = MSG_ReadByte() * (xreal)0.1;
        life = (float)x;
        F32(p, DL_DIE) = (float)(x + cl_time);
        x = MSG_ReadCoord();
        F32(p, DL_DECAY) = (float)x;
        if (life != 0.0f)
            F32(p, DL_DECAY) = (float)(x / life);
        break;
    case TE_TEXTMESSAGE:
        CL_ParseTextMessage();
        break;
    case TE_LINE:
    case TE_BOX:
        w41_readvec(pos);
        w41_readvec(pos2);
        life = (float)(MSG_ReadShort() * 0.1);
        cr = MSG_ReadByte();
        cg = MSG_ReadByte();
        cb = MSG_ReadByte();
        if (type == TE_LINE)
            R_ParticleLine(pos, pos2, cr, cg, cb, life);
        else
            R_ParticleBox(pos, pos2, cr, cg, cb, life);
        break;
    case TE_MODEL_OFFSET_W41:
        /* a model thrown from pos (a shell): offset by ofs1, or for the local player's own by ofs2 with velocity vel2
         * (left-handed when cl_righthand is 0: no offset) */
        w41_readvec(pos);
        w41_readvec(vel);
        ang[0] = 0.0f;
        ang[1] = (float)MSG_ReadAngle();
        ang[2] = 0.0f;
        modelIndex = MSG_ReadShort();
        flags = MSG_ReadByte();                               /* soundtype */
        i = MSG_ReadByte();                                   /* the owner (a player number + 1) */
        w41_readvec(ofs1);
        w41_readvec(ofs2);
        vel2[0] = (float)MSG_ReadCoord();
        vel2[1] = (float)MSG_ReadCoord();
        x = MSG_ReadCoord();
        if (i - 1 != cl_playernum) {
            pos[0] = ofs1[0] + pos[0];
            pos[1] = ofs1[1] + pos[1];
            pos[2] = ofs1[2] + pos[2];
        } else if (cl_righthand_w41->value != 0.0f) {
            pos[0] = ofs2[0] + pos[0];
            vel[0] = vel2[0];
            vel[1] = vel2[1];
            pos[1] = ofs2[1] + pos[1];
            pos[2] = ofs2[2] + pos[2];
            vel[2] = (float)x;
        }
        cl_efxapi.R_TempModel(pos, vel, ang, (float)(MSG_ReadByte() * 0.1), modelIndex, flags);
        break;
    case TE_KILLBEAM:
        cl_efxapi.R_BeamKill(MSG_ReadShort());
        break;
    case TE_LARGEFUNNEL:
        w41_readvec(pos);
        modelIndex = MSG_ReadShort();
        flags = MSG_ReadShort();
        cl_efxapi.R_LargeFunnel(pos, flags);
        cl_efxapi.R_FunnelSprite(pos, modelIndex, flags);
        break;
    case TE_BLOODSTREAM:
    case TE_BLOOD:
        w41_readvec(pos);
        w41_readvec(pos2);
        color = MSG_ReadByte();
        speed = MSG_ReadByte();
        if (!CL_BloodEnabled())
            break;
        if (type == TE_BLOODSTREAM)
            cl_efxapi.R_BloodStream(pos, pos2, color, speed);
        else
            cl_efxapi.R_Blood(pos, pos2, color, speed);
        break;
    case TE_SHOWLINE:
        w41_readvec(pos);
        w41_readvec(pos2);
        cl_efxapi.R_ShowLine(pos, pos2);
        break;
    case TE_FIZZ:
        ent = MSG_ReadShort();
        if (ent >= cl_max_edicts)
            Sys_Error("Bubble: entity = %i", ent);
        modelIndex = MSG_ReadShort();
        i = MSG_ReadByte();
        cl_efxapi.R_FizzEffect(cl_entities + ent * ENT_SIZE_W35, modelIndex, i);
        break;
    case TE_MODEL:
        w41_readvec(pos);
        w41_readvec(vel);
        ang[0] = 0.0f;
        ang[1] = (float)MSG_ReadAngle();
        ang[2] = 0.0f;
        modelIndex = MSG_ReadShort();
        flags = MSG_ReadByte();
        cl_efxapi.R_TempModel(pos, vel, ang, (float)(MSG_ReadByte() * 0.1), modelIndex, flags);
        break;
    case TE_EXPLODEMODEL:
        w41_readvec(pos);
        f = (float)MSG_ReadCoord();
        modelIndex = MSG_ReadShort();
        count = MSG_ReadShort();
        cl_efxapi.R_TempSphereModel(pos, f, (float)(MSG_ReadByte() * 0.1), count, modelIndex);
        break;
    case TE_BREAKMODEL:
        w41_readvec(pos);
        w41_readvec(ofs1);                                    /* size */
        w41_readvec(vel);
        f = (float)(MSG_ReadByte() * 10.0);                   /* random velocity */
        modelIndex = MSG_ReadShort();
        count = MSG_ReadByte();
        life = (float)(MSG_ReadByte() * 0.1);
        cl_efxapi.R_BreakModel(pos, ofs1, vel, f, life, count, modelIndex, (char)MSG_ReadByte());
        break;
    case TE_GUNSHOTDECAL:
        w41_readvec(pos);
        ent = MSG_ReadShort();
        texture = MSG_ReadByte();
        cl_efxapi.R_BulletImpactParticles(pos);
        n = RandomLong(0, 0x7FFF);
        if (n < 0x3FFF) {
            switch (n % 5) {
            case 0:
                S_StartDynamicSound(-1, 0, TRES(0x7486A4), pos, 1.0f, 1.0f, 100, 1);
                break;
            case 1:
                S_StartDynamicSound(-1, 0, TRES(0x7486CC), pos, 1.0f, 1.0f, 100, 1);
                break;
            case 2:
                S_StartDynamicSound(-1, 0, TRES(0x748700), pos, 1.0f, 1.0f, 100, 1);
                break;
            case 3:
                S_StartDynamicSound(-1, 0, TRES(0x7486BC), pos, 1.0f, 1.0f, 100, 1);
                break;
            case 4:
                S_StartDynamicSound(-1, 0, TRES(0x748724), pos, 1.0f, 1.0f, 100, 1);
                break;
            }
        }
        if (ent >= cl_max_edicts)
            Sys_Error("Decal: entity = %i", ent);
        if (r_decals.value != 0.0f)
            cl_efxapi.R_DecalShoot(cl_efxapi.Draw_DecalIndex(texture), ent, 0, pos, 0);
        break;
    case TE_SPRITE_SPRAY:
        w41_readvec(pos);
        w41_readvec(vel);
        modelIndex = MSG_ReadShort();
        count = MSG_ReadByte();
        speed = MSG_ReadByte();
        i = MSG_ReadByte();
        cl_efxapi.R_Sprite_Spray(pos, vel, modelIndex, count, speed * 2, i);
        break;
    case TE_ARMOR_RICOCHET:
        w41_readvec(pos);
        scale = (float)(MSG_ReadByte() * 0.1);
        cl_efxapi.R_RicochetSprite(pos, TRES(0x7486C0), 0.1f, scale);
        cl_efxapi.R_RicochetSound(pos);
        break;
    case TE_PLAYERDECAL:
        tex = NULL;
        i = MSG_ReadByte() - 1;                               /* the player */
        cust = NULL;
        if (i >= 0 && i < 17)
            cust = EF(cl_players + i * PLAYERINFO_SIZE, CUST_PNEXT_W41, byte *);
        w41_readvec(pos);
        ent = MSG_ReadShort();
        texture = MSG_ReadByte();
        if (ent >= cl_max_edicts)
            Sys_Error("Decal: entity = %i", ent);
        if (cust && EF(cust, 0x9C, void *) && EF(cust, 0x98, byte *) && (EF(cust, 0x50, byte) & RES_CUSTOM_W41) &&
            I32(cust, 0x44) == T_DECAL_W41 && I32(cust, 0x8C)) {
            n = I32(EF(cust, 0x98, byte *), 0x14) - 1;
            if (texture >= n)
                texture = n;
            I32(cust, 0x90) = texture;
            tex = Draw_CustomCacheGet(EF(cust, 0x98, void *), EF(cust, 0x9C, void *), I32(cust, 0x4C), texture);
        }
        if (r_decals.value != 0.0f) {
            if (!cust)
                cl_efxapi.R_DecalShoot(cl_efxapi.Draw_DecalIndex(texture), ent, 0, pos, FDECAL_CUSTOM_W41);
            else if (tex)
                R_CustomDecalShoot(tex, i, ent, 0, pos, FDECAL_CUSTOM_W41);
        }
        break;
    case TE_BUBBLES:
        w41_readvec(pos);
        w41_readvec(pos2);
        f = (float)MSG_ReadCoord();
        modelIndex = MSG_ReadShort();
        count = MSG_ReadByte();
        cl_efxapi.R_Bubbles(pos, pos2, f, modelIndex, count, (float)MSG_ReadCoord());
        break;
    case TE_BUBBLETRAIL:
        w41_readvec(pos);
        w41_readvec(pos2);
        f = (float)MSG_ReadCoord();
        modelIndex = MSG_ReadShort();
        count = MSG_ReadByte();
        cl_efxapi.R_BubbleTrail(pos, pos2, f, modelIndex, count, (float)MSG_ReadCoord());
        break;
    case TE_BLOODSPRITE:
        w41_readvec(pos);
        modelIndex = MSG_ReadShort();
        modelIndex2 = MSG_ReadShort();
        color = MSG_ReadByte();
        f = (float)MSG_ReadByte();
        if (CL_BloodEnabled())
            cl_efxapi.R_BloodSprite(pos, color, modelIndex, modelIndex2, f);
        break;
    case TE_PROJECTILE:
        w41_readvec(pos);
        w41_readvec(vel);
        modelIndex = MSG_ReadShort();
        i = MSG_ReadByte();                                   /* life */
        n = MSG_ReadByte();                                   /* owner */
        cl_efxapi.R_Projectile(pos, vel, modelIndex, i, n, NULL);
        break;
    case TE_SPRAY:
        w41_readvec(pos);
        w41_readvec(vel);
        modelIndex = MSG_ReadShort();
        count = MSG_ReadByte();
        speed = MSG_ReadByte();
        i = MSG_ReadByte();
        n = MSG_ReadByte();
        cl_efxapi.R_Spray(pos, vel, modelIndex, count, speed, i, n);
        break;
    case TE_PLAYERSPRITES:
        ent = MSG_ReadShort();
        modelIndex = MSG_ReadShort();
        count = MSG_ReadByte();
        i = MSG_ReadByte();
        cl_efxapi.R_PlayerSprites(ent, modelIndex, count, i);
        break;
    case TE_PARTICLEBURST:
        w41_readvec(pos);
        i = MSG_ReadShort();
        color = MSG_ReadByte();
        cl_efxapi.R_ParticleBurst(pos, i, color, (float)(MSG_ReadByte() * 0.1));
        break;
    case TE_FIREFIELD:
        w41_readvec(pos);
        i = MSG_ReadShort();
        modelIndex = MSG_ReadShort();
        count = MSG_ReadByte();
        flags = MSG_ReadByte();
        cl_efxapi.R_FireField(pos, i, modelIndex, count, flags, (float)(MSG_ReadByte() * 0.1));
        break;
    case TE_PLAYERATTACHMENT:
        i = MSG_ReadByte();
        f = (float)MSG_ReadCoord();
        modelIndex = MSG_ReadShort();
        n = MSG_ReadShort();
        cl_efxapi.R_AttachTentToPlayer(i, modelIndex, f, (float)(n * (xreal)0.1f));
        break;
    case TE_KILLPLAYERATTACHMENTS:
        cl_efxapi.R_KillAttachedTents(MSG_ReadByte());
        break;
    case TE_MULTIGUNSHOT:
        w41_readvec(pos);
        vel[0] = (float)(MSG_ReadCoord() * 0.1);
        vel[1] = (float)(MSG_ReadCoord() * 0.1);
        vel[2] = (float)(MSG_ReadCoord() * 0.1);
        ofs1[0] = (float)MSG_ReadCoord();                     /* the noise */
        x = MSG_ReadCoord();
        ofs1[2] = 0.0f;
        ofs1[0] = (float)(ofs1[0] * 0.01);
        ofs1[1] = (float)(x * 0.01);
        count = MSG_ReadByte();
        decal[0] = MSG_ReadByte();
        cl_efxapi.R_MultiGunshot(pos, vel, ofs1, count, 1, decal);
        break;
    case TE_USERTRACER:
        w41_readvec(pos);
        w41_readvec(vel);
        x = MSG_ReadByte();                                   /* life */
        color = MSG_ReadByte();
        f = (float)(MSG_ReadByte() * 0.1);                    /* length */
        cl_efxapi.R_UserTracerParticle(pos, vel, (float)(x * 0.1), color, f, 0, NULL);
        break;
    default:
        Sys_Error("CL_ParseTEnt: bad type");
        break;
    }
}

/* 03B2A0: R_StudioFxTransform (ecx = ent, eax = transform) - the bone transform of a model with a distortion
 * renderfx: holograms and distorted ones now and then stretch an axis or jump; explosions swell along y (up to 2x) */
void R_StudioFxTransform(byte *ent, float transform[3][4])
{
    int axis;
    xreal scale;

    switch (EF(ent, ENT_RENDERFX_W37, int)) {
    case kRenderFxDistort_W41:
    case kRenderFxHologram_W41:
        if (RandomLong(0, 49) == 0) {
            axis = RandomLong(0, 1);
            if (axis == 1)
                axis = 2;
            scale = RandomFloat_x(1.0f, 1.484f);
            transform[axis][0] = (float)(scale * transform[axis][0]);
            transform[axis][1] = (float)(scale * transform[axis][1]);
            transform[axis][2] = (float)(scale * transform[axis][2]);
        } else if (RandomLong(0, 49) == 0) {
            RandomLong(0, 1);
            scale = RandomFloat_x(-10.0f, 10.0f);
            axis = RandomLong(0, 2);
            transform[axis][3] = (float)(scale + transform[axis][3]);
        }
        break;
    case kRenderFxExplode_W41:
        scale = ((xreal)cl_time - EF(ent, ENT_ANIMTIME_W41, float)) * 10.0 + 1.0;
        if (scale > 2.0f)
            scale = 2.0f;
        transform[0][1] = (float)(scale * transform[0][1]);
        transform[1][1] = (float)(scale * transform[1][1]);
        transform[2][1] = (float)(scale * transform[2][1]);
        break;
    }
}
