/* ev_guns_c2.c: the events of Counter-Strike's guns: sound, animation, shell, smoke at the muzzle and the holes of the bullets */
#include "ev_hldm_c2.h"

/* the smoke at the muzzle of the gun in the player's hands: colour, smallest scale and how much more, slowest speed */
static void AddGunSmoke(float *origin, const float *forward, const float *velocity, const char *sprite, int color, float range, float minScale, int minSpeed)
{
    TEMPENTITY *te = EFXAPI->R_DefaultSprite(origin, EVAPI->EV_FindModelIndex(sprite), 35);
    float *vel;
    int speed;

    if (!te)
        return;
    te->flags |= 0x80020;                        /* FTENT_COLLIDEWORLD | FTENT_CLIENTCUSTOM */
    te->entity.curstate.scale = gEngfuncs.pfnRandomFloat(0, range) + minScale;
    te->callback = (void (*)(TEMPENTITY *, float, float))TempEnt_Rise;
    te->entity.curstate.rendermode = kRenderTransAdd;
    te->entity.curstate.renderamt = 150;
    te->entity.curstate.renderfx = 5;
    te->hitcallback = TempEnt_SlideAlong;
    te->entity.curstate.rendercolor[0] = te->entity.curstate.rendercolor[1] = te->entity.curstate.rendercolor[2] = color;
    speed = gEngfuncs.pfnRandomLong(0, 5) + minSpeed;
    if (EV_SameVector(origin, forward))
        return;
    VectorCopy(origin, te->entity.origin);
    vel = te->entity.baseline.origin;            /* it goes on with the player */
    vel[0] = (xreal)speed * forward[0] + velocity[0] * 0.9;
    vel[1] = (xreal)speed * forward[1] + velocity[1] * 0.9;
    vel[2] = (xreal)speed * forward[2] + velocity[2] * 0.5;
}

static int RoomForSmoke(void)
{
    if (g_SmokePuffs.m_nCount >= g_SmokePuffs.m_nMax)
        return FALSE;
    TimedList_Add(&g_SmokePuffs, gHUD.m_flTime);
    return TRUE;
}

static const char *PistolSmokeSprite(void) { return gEngfuncs.pfnRandomLong(0, 1) ? "sprites/pistol_smoke1.spr" : "sprites/pistol_smoke2.spr"; }
static const char *WallPuffSprite(void)
{
    static const char *const names[4] = { "sprites/wall_puff1.spr", "sprites/wall_puff2.spr", "sprites/wall_puff3.spr", "sprites/wall_puff4.spr" };
    unsigned i = gEngfuncs.pfnRandomLong(0, 3);

    return names[i > 3 ? 0 : i];
}

/* 1E8F90: EV_FireM3 */
void EV_FireM3(event_args_t *args)
{
    cl_entity_t *viewmodel = gEngfuncs.GetViewModel();
    vec3_t origin, angles, velocity, forward, right, up, vecSrc, vecAiming, vecSpread;
    int idx = args->entindex;

    VectorCopy(args->origin, origin);
    VectorCopy(args->angles, angles);
    VectorCopy(args->velocity, velocity);
    if (!EV_IsLocal_(idx))
        angles[0] = (xreal)angles[0] * -0.333333343f;        /* the models of the others look up and down only a third as far */
    gEngfuncs.pfnAngleVectors(angles, forward, right, up);
    if (EV_IsLocal_(idx)) {
        g_iShotsFired++;
        EV_MuzzleFlash();
        EVAPI->EV_WeaponAnimation(gEngfuncs.pfnRandomLong(0, 1) + 1, 2);
        if (gHUD.m_bGunSmoke == TRUE) {
            float *muzzle = viewmodel->attachment[0];

            if (RoomForSmoke())
                AddGunSmoke(muzzle, forward, velocity, PistolSmokeSprite(), 25, 0.25f, 0.5f, 3);
            if (RoomForSmoke())
                AddGunSmoke(muzzle, forward, velocity, WallPuffSprite(), 20, 0.25f, 0.5f, 25);
            if (RoomForSmoke())
                AddGunSmoke(muzzle, forward, velocity, WallPuffSprite(), 15, 0.225f, 0.45f, 50);
            if (RoomForSmoke())
                AddGunSmoke(muzzle, forward, velocity, WallPuffSprite(), 7, 0.175f, 0.35f, 75);
        }
    }
    PlaySound_(idx, origin, CHAN_STATIC_, "weapons/m3-1.wav", 0.48f, gEngfuncs.pfnRandomLong(0, 15) + 94);
    EV_GetGunPosition(args, vecSrc, origin);
    VectorCopy(forward, vecAiming);
    SetVec(vecSpread, 0.0675f, 0.0675f, 0);
    EV_HLDM_FireBullets(idx, forward, right, up, 9, vecSrc, vecAiming, vecSpread, 8192, 4, 0, &g_rgTracerCount[idx], 1);
}
