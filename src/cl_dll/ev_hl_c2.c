/* ev_hl_c2.c: the events of Half-Life's own weapons, trains and vehicles (hlsdk cl_dll/ev_hldm.cpp).  Counter-Strike never fires the
 * weapons, but Game_HookEvents still knows them */
#include "ev_hldm_c2.h"
extern vec3_t ev_punchangle;                     /* 56D6C0 */
extern vec3_t vec3_origin_cl;                    /* 552F14 */
#define SHOTGUNSHELL "models/shotgunshell.mdl"
#define V_PunchAxis(axis, punch) (ev_punchangle[axis] = (punch))

typedef struct { int idx, shell; vec3_t origin, angles, velocity, forward, right, up; } shot_t;

static void ReadShotArgs(shot_t *shot, event_args_t *args)
{
    shot->idx = args->entindex;
    VectorCopy(args->origin, shot->origin);
    VectorCopy(args->angles, shot->angles);
    VectorCopy(args->velocity, shot->velocity);
}
#define ANGLEVECTORS(s) gEngfuncs.pfnAngleVectors((s)->angles, (s)->forward, (s)->right, (s)->up)

static void EjectShellOf(shot_t *shot, event_args_t *args, float forwardScale, float upScale, float rightScale, int soundtype)
{
    vec3_t ShellVelocity, ShellOrigin;

    EV_GetDefaultShellInfo(args, shot->origin, shot->velocity, ShellVelocity, ShellOrigin, shot->forward, shot->right, shot->up, forwardScale, upScale, rightScale, FALSE);
    EV_EjectBrass(shot->idx, ShellOrigin, ShellVelocity, shot->angles[1], 1, shot->shell, soundtype);
}

static void FireShots(shot_t *shot, event_args_t *args, int cShots, const float *spread, float distance, int iBulletType, int iTracerFreq)
{
    vec3_t vecSrc, vecAiming, vecSpread;

    EV_GetGunPosition(args, vecSrc, shot->origin);
    VectorCopy(shot->forward, vecAiming);
    VectorCopy(spread, vecSpread);
    EV_HLDM_FireBullets(shot->idx, shot->forward, shot->right, shot->up, cShots, vecSrc, vecAiming, vecSpread, distance, iBulletType, iTracerFreq, &g_rgTracerCount[shot->idx], 1);
}

/* 9mm handgun; empty: the last shot */
static void FireGlock(event_args_t *args, int bEmpty, const float *spread)
{
    shot_t data, *shot = &data;
    int pitch;

    ReadShotArgs(shot, args);
    ANGLEVECTORS(shot);
    shot->shell = EVAPI->EV_FindModelIndex("models/shell.mdl");
    if (EV_IsLocal_(shot->idx)) {
        EV_MuzzleFlash();
        EVAPI->EV_WeaponAnimation(3 + bEmpty, 2);
    }
    EjectShellOf(shot, args, 20, -12, 4, 1);
    pitch = 98 + gEngfuncs.pfnRandomLong(0, 3);
    EVAPI->EV_PlaySound(shot->idx, shot->origin, CHAN_WEAPON_, "weapons/pl_gun3.wav", gEngfuncs.pfnRandomFloat(0.92f, 1), ATTN_NORM_, 0, pitch);
    FireShots(shot, args, 1, spread, 8192, 1, 0);
    if (EV_IsLocal_(shot->idx))
        V_PunchAxis(0, -2);
}

/* 1E0610: EV_FireGlock1 */
void EV_FireGlock1(event_args_t *args)
{
    static const vec3_t spread = { 0.01f, 0.01f, 0.01f };

    FireGlock(args, args->bparam1 != 0, spread);
}

/* 1E0BD0: EV_FireGlock2 */
void EV_FireGlock2(event_args_t *args)
{
    static const vec3_t spread = { 0.1f, 0.1f, 0.1f };

    FireGlock(args, FALSE, spread);
}

/* both barrels or one; the spread is another one with several players */
static void FireShotgun(event_args_t *args, int barrels, const char *sample, float minVolume, int minPitch, const float *spreadMulti, int punch)
{
    static const vec3_t spread = { 0.08716f, 0.08716f, 0.08716f };
    shot_t data, *shot = &data;
    vec3_t vecSrc, vecAiming, vecSpread;
    int j, pitch, multi;

    ReadShotArgs(shot, args);
    ANGLEVECTORS(shot);
    shot->shell = EVAPI->EV_FindModelIndex(SHOTGUNSHELL);        /* brass shell */
    if (EV_IsLocal_(shot->idx)) {
        EV_MuzzleFlash();                        /* add muzzle flash to current weapon model */
        EVAPI->EV_WeaponAnimation(barrels, 2);
    }
    for (j = 0; j < barrels; j++)
        EjectShellOf(shot, args, 32, -12, 6, 2);
    pitch = minPitch + gEngfuncs.pfnRandomLong(0, 0x1F);
    EVAPI->EV_PlaySound(shot->idx, shot->origin, CHAN_WEAPON_, sample, gEngfuncs.pfnRandomFloat(minVolume, 1), ATTN_NORM_, 0, pitch);
    EV_GetGunPosition(args, vecSrc, shot->origin);
    VectorCopy(shot->forward, vecAiming);
    multi = gEngfuncs.GetMaxClients() > 1;
    if (multi)
        VectorCopy(spreadMulti, vecSpread);
    else
        VectorCopy(spread, vecSpread);
    EV_HLDM_FireBullets(shot->idx, shot->forward, shot->right, shot->up, (multi ? 4 : 6) * barrels, vecSrc, vecAiming, vecSpread, 2048, 4, 0, &g_rgTracerCount[shot->idx], 1);
    if (EV_IsLocal_(shot->idx))
        V_PunchAxis(0, punch);
}

/* 1E1180: EV_FireShotGunDouble */
void EV_FireShotGunDouble(event_args_t *args)
{
    static const vec3_t spread = { 0.17365f, 0.04362f, 0 };

    FireShotgun(args, 2, "weapons/dbarrel1.wav", 0.98f, 85, spread, -10);
}

/* 1E1480: EV_FireShotGunSingle */
void EV_FireShotGunSingle(event_args_t *args)
{
    static const vec3_t spread = { 0.08716f, 0.04362f, 0 };

    FireShotgun(args, 1, "weapons/sbarrel1.wav", 0.95f, 93, spread, -5);
}

/* 1E1760: EV_FireMP5 */
void EV_FireMP5(event_args_t *args)
{
    shot_t data, *shot = &data;
    vec3_t vecSrc, vecAiming, vecSpread;

    ReadShotArgs(shot, args);
    if (!EV_IsLocal_(shot->idx))
        shot->angles[0] = (xreal)shot->angles[0] * -0.333333343f;
    ANGLEVECTORS(shot);
    shot->shell = EVAPI->EV_FindModelIndex("models/shell.mdl");
    if (EV_IsLocal_(shot->idx)) {
        EV_MuzzleFlash();
        EVAPI->EV_WeaponAnimation(5 + gEngfuncs.pfnRandomLong(0, 2), 2);
    }
    EjectShellOf(shot, args, 20, -12, 4, 2);
    switch (gEngfuncs.pfnRandomLong(0, 1)) {
    case 0: PlaySound_(shot->idx, shot->origin, CHAN_WEAPON_, "weapons/hks1.wav", ATTN_NORM_, 94 + gEngfuncs.pfnRandomLong(0, 0xF)); break;
    case 1: PlaySound_(shot->idx, shot->origin, CHAN_WEAPON_, "weapons/hks2.wav", ATTN_NORM_, 94 + gEngfuncs.pfnRandomLong(0, 0xF)); break;
    }
    EV_GetGunPosition(args, vecSrc, shot->origin);
    VectorCopy(shot->forward, vecAiming);
    vecSpread[0] = vecSpread[1] = vecSpread[2] = gEngfuncs.GetMaxClients() > 1 ? 0.05234f : 0.02618f;
    EV_HLDM_FireBullets(shot->idx, shot->forward, shot->right, shot->up, 1, vecSrc, vecAiming, vecSpread, 8192, 2, 2, &g_rgTracerCount[shot->idx], 1);
    if (EV_IsLocal_(shot->idx))
        V_PunchAxis(0, gEngfuncs.pfnRandomFloat(-2, 2));
}

/* 1E2160: EV_FirePython - .357 */
void EV_FirePython(event_args_t *args)
{
    static const vec3_t spread = { 0.00873f, 0.00873f, 0.00873f };
    shot_t data, *shot = &data;

    ReadShotArgs(shot, args);
    ANGLEVECTORS(shot);
    if (EV_IsLocal_(shot->idx)) {
        int multiplayer = gEngfuncs.GetMaxClients() != 1;        /* Python uses different body in multiplayer versus single player */

        EV_MuzzleFlash();
        EVAPI->EV_WeaponAnimation(2, multiplayer);
    }
    switch (gEngfuncs.pfnRandomLong(0, 1)) {
    case 0: EVAPI->EV_PlaySound(shot->idx, shot->origin, CHAN_WEAPON_, "weapons/357_shot1.wav", gEngfuncs.pfnRandomFloat(0.8f, 0.9f), ATTN_NORM_, 0, 100); break;
    case 1: EVAPI->EV_PlaySound(shot->idx, shot->origin, CHAN_WEAPON_, "weapons/357_shot2.wav", gEngfuncs.pfnRandomFloat(0.8f, 0.9f), ATTN_NORM_, 0, 100); break;
    }
    FireShots(shot, args, 1, spread, 8192, 3, 0);
    if (EV_IsLocal_(shot->idx))
        V_PunchAxis(0, -10);
}

/* ---- gauss cannon ---- */
static float TrailSize(void) { return gEngfuncs.pfnRandomFloat(10, 20) * 0.01; }
static void AddScaled(vec3_t result, const float *start, const float *dir, int length)
{
    SetVec(result, (xreal)dir[0] * length + start[0], (xreal)dir[1] * length + start[1], (xreal)dir[2] * length + start[2]);
}

/* the beam from the gun (or from where it was reflected) to the wall */
static void DrawGaussBeam(int entity, float *start, float *end, int model, int fPrimaryFire, float flDamage)
{
    float width = fPrimaryFire ? 1 : 2.5f, brightness = fPrimaryFire ? 128 : flDamage;
    float g = fPrimaryFire ? 128 : 255, b = fPrimaryFire ? 0 : 255;

    if (!start)
        EFXAPI->R_BeamEntPoint(entity | 0x1000, end, model, 0.1f, width, 0, brightness, 0, 0, 0, 255, g, b);
    else
        EFXAPI->R_BeamPoints(start, end, model, 0.1f, width, 0, brightness, 0, 0, 0, 255, g, b);
}

/* 1E2730: EV_FireGauss - fparam1: the damage, bparam1: primary fire */
void EV_FireGauss(event_args_t *args)
{
    int idx = args->entindex, fPrimaryFire = args->bparam1, fHasPunched = FALSE, fFirstBeam = TRUE, nMaxHits = 10;
    int iBeam, iGlow, pitch;
    float flDamage = args->fparam1, n, size;
    double power;
    vec3_t origin, angles, vecSrc, vecDest, forward, right, up, fwd;
    pmtrace_t tr, beam_tr;

    VectorCopy(args->origin, origin);
    VectorCopy(args->angles, angles);
    EVAPI->EV_KillEvents(idx, "events/gaussspin.sc");
    EV_GetGunPosition(args, vecSrc, origin);
    iBeam = EVAPI->EV_FindModelIndex("sprites/smoke.spr");
    iGlow = EVAPI->EV_FindModelIndex("sprites/hotglow.spr");
    gEngfuncs.pfnAngleVectors(angles, forward, right, up);
    AddScaled(vecDest, vecSrc, forward, 8192);
    if (EV_IsLocal_(idx)) {
        V_PunchAxis(0, -2);
        EVAPI->EV_WeaponAnimation(6, 2);         /* GAUSS_FIRE2 */
    }
    EVAPI->EV_StopSound(idx, CHAN_WEAPON_, "ambience/pulsemachine.wav");
    pitch = 85 + gEngfuncs.pfnRandomLong(0, 0x1F);
    EVAPI->EV_PlaySound(idx, origin, CHAN_WEAPON_, "weapons/gauss2.wav", flDamage * 0.0025 + 0.5, ATTN_NORM_, 0, pitch);

    while (flDamage > 10 && nMaxHits > 0) {
        physent_t *pEntity;
        xreal cosine;

        nMaxHits--;
        EVAPI->EV_SetUpPlayerPrediction(FALSE, TRUE);
        EVAPI->EV_PushPMStates();                /* store off the old count */
        EVAPI->EV_SetSolidPlayers(idx - 1);      /* now add in all of the players */
        EVAPI->EV_SetTraceHull(2);
        EVAPI->EV_PlayerTrace(vecSrc, vecDest, 2, -1, &tr);
        EVAPI->EV_PopPMStates();
        if (tr.allsolid)
            break;
        pEntity = EVAPI->EV_GetPhysent(tr.ent);
        if (!pEntity)
            break;
        if (fFirstBeam && EV_IsLocal_(idx))
            EV_MuzzleFlash();                    /* add muzzle flash to current weapon model */
        DrawGaussBeam(idx, fFirstBeam ? NULL : vecSrc, tr.endpos, iBeam, fPrimaryFire, flDamage);
        fFirstBeam = FALSE;

        if (pEntity->solid != 4 /* SOLID_BSP */) {
            AddScaled(vecSrc, tr.endpos, forward, 1);
            continue;
        }
        cosine = -((xreal)tr.plane.normal[2] * forward[2] + (xreal)tr.plane.normal[1] * forward[1] + (xreal)tr.plane.normal[0] * forward[0]);
        n = cosine;
        if (cosine < 0.5) {                      /* 60 degrees: reflect */
            xreal x = cosine * 2 * tr.plane.normal[0] + forward[0];

            forward[1] = cosine * 2 * tr.plane.normal[1] + forward[1];
            forward[2] = cosine * 2 * tr.plane.normal[2] + forward[2];
            forward[0] = x;
            AddScaled(vecSrc, tr.endpos, forward, 8);
            vecSrc[0] = x * 8 + tr.endpos[0];
            AddScaled(vecDest, vecSrc, forward, 8192);
            vecDest[0] = x * 8192 + vecSrc[0];
            power = (xreal)n * flDamage;         /* bounce wall glow */
            EFXAPI->R_TempSprite(tr.endpos, vec3_origin_cl, 0.2f, iGlow, 3, 14, power * 0.00392156862745098, power * 0.05, 0x80);
            AddScaled(fwd, tr.endpos, tr.plane.normal, 1);
            size = TrailSize();
            EFXAPI->R_Sprite_Trail(15, tr.endpos, fwd, iGlow, (int)(power * 0.3), 0.1f, size, 100, 255, 200);
            if (n == 0)                          /* lose energy */
                n = 0.1f;
            flDamage = (1 - (xreal)n) * flDamage;
            continue;
        }
        EV_HLDM_DecalGunshot(&tr, -1, 8, 'C');   /* tunnel */
        EFXAPI->R_TempSprite(tr.endpos, vec3_origin_cl, 1, iGlow, 3, 14, flDamage * 0.00392156862745098, 6, 0x80);
        if (fHasPunched)                         /* limit it to one hole punch */
            break;
        fHasPunched = TRUE;
        if (fPrimaryFire) {                      /* slug doesn't punch through ever with primary fire, so leave a little glowy bit and make some balls */
            EFXAPI->R_TempSprite(tr.endpos, vec3_origin_cl, 0.2f, iGlow, 3, 14, 200.0f / 255.0f, 0.3f, 0x80);
            AddScaled(fwd, tr.endpos, tr.plane.normal, 1);
            size = TrailSize();
            EFXAPI->R_Sprite_Trail(15, tr.endpos, fwd, iGlow, 8, 0.6f, size, 100, 255, 200);
            return;
        }
        {                                        /* try punching through wall if secondary attack */
            vec3_t start;

            AddScaled(start, tr.endpos, forward, 8);
            EVAPI->EV_PushPMStates();
            EVAPI->EV_SetSolidPlayers(idx - 1);
            EVAPI->EV_SetTraceHull(2);
            EVAPI->EV_PlayerTrace(start, vecDest, 2, -1, &beam_tr);
            if (!beam_tr.allsolid) {
                xreal dx, dy, dz, length;

                EVAPI->EV_PlayerTrace(beam_tr.endpos, tr.endpos, 2, -1, &beam_tr);       /* trace backwards to find exit point */
                dx = (xreal)beam_tr.endpos[0] - tr.endpos[0];
                dy = (xreal)beam_tr.endpos[1] - tr.endpos[1];
                dz = (xreal)beam_tr.endpos[2] - tr.endpos[2];
                length = sqrtl(dx * dx + dy * dy + dz * dz);
                if (length < flDamage) {
                    if (length == 0)
                        length = 1;
                    flDamage = flDamage - length;
                    AddScaled(fwd, tr.endpos, forward, -1);      /* absorption balls */
                    size = TrailSize();
                    EFXAPI->R_Sprite_Trail(15, tr.endpos, fwd, iGlow, 3, 0.1f, size, 100, 255, 100);
                    EV_HLDM_DecalGunshot(&beam_tr, -1, 8, 'C');
                    power = flDamage;
                    EFXAPI->R_TempSprite(beam_tr.endpos, vec3_origin_cl, 0.1f, iGlow, 3, 14, power * 0.00392156862745098, 6, 0x80);
                    AddScaled(fwd, beam_tr.endpos, forward, -1); /* balls */
                    size = TrailSize();
                    EFXAPI->R_Sprite_Trail(15, beam_tr.endpos, fwd, iGlow, (int)(power * 0.3), 0.1f, size, 200, 255, 40);
                    AddScaled(vecSrc, beam_tr.endpos, forward, 1);
                }
            } else
                flDamage = 0;
            EVAPI->EV_PopPMStates();
        }
    }
}

/* ---- trains and vehicles ---- */
/* iparam1: 6 bits volume, 6 bits pitch, 3 bits number of the sound; bparam1: stop */
static void AdjustPitch(event_args_t *args, const char *const *sounds)
{
    vec3_t origin;
    unsigned short us_params = args->iparam1;
    float flVolume = (us_params & 0x3F) * 0.025;
    int pitch = (int)((us_params >> 6 & 0x3F) * 10.0), noise = us_params >> 12 & 7;

    VectorCopy(args->origin, origin);
    if (noise < 1 || noise > 6)                  /* no sound */
        return;
    if (args->bparam1)
        EVAPI->EV_StopSound(args->entindex, CHAN_STATIC_, sounds[noise - 1]);
    else
        EVAPI->EV_PlaySound(args->entindex, origin, CHAN_STATIC_, sounds[noise - 1], flVolume, ATTN_NORM_, SND_CHANGE_PITCH_, pitch);
}

/* 1E31F0: EV_VehiclePitchAdjust */
void EV_VehiclePitchAdjust(event_args_t *args)
{
    static const char *const sounds[] = { "plats/vehicle1.wav", "plats/vehicle2.wav", "plats/vehicle3.wav", "plats/vehicle4.wav", "plats/vehicle6.wav", "plats/vehicle7.wav" };

    AdjustPitch(args, sounds);
}

/* 1E3460: EV_TrainPitchAdjust */
void EV_TrainPitchAdjust(event_args_t *args)
{
    static const char *const sounds[] = { "plats/ttrain1.wav", "plats/ttrain2.wav", "plats/ttrain3.wav", "plats/ttrain4.wav", "plats/ttrain6.wav", "plats/ttrain7.wav" };

    AdjustPitch(args, sounds);
}
