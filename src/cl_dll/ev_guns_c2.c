/* ev_guns_c2.c: the events of Counter-Strike's guns: sound, animation, shell, smoke at the muzzle and the holes of the bullets.  The
 * compiler wrote EV_HLDM_FireBullets and the smoke into every one of them; here they are functions again.
 * The numbers of the bullets: 1 9mm, 4 buckshot, 9 .45, 10 .338, 11 7.62mm, 12 5.56mm, 13 .50 AE, 14 5.7mm, 15 .357 SIG */
#include "ev_hldm_c2.h"
enum { BULLET_9MM_ = 1, BULLET_BUCKSHOT_ = 4, BULLET_45ACP_ = 9, BULLET_338MAG_, BULLET_762MM_, BULLET_556MM_, BULLET_50AE_, BULLET_57MM_, BULLET_357SIG_ };
enum { TE_BOUNCE_SHELL_ = 1, TE_BOUNCE_SHOTSHELL_ };
GLOBAL(cvar_t *, cl_righthand);
#define PSHELL "models/pshell.mdl"
#define RSHELL "models/rshell.mdl"

/* what all the events begin with */
typedef struct {
    event_args_t *args;
    int idx, shell, bLeftHand, bShotgun;
    cl_entity_t *viewmodel;
    vec3_t origin, angles, velocity, forward, right, up;
} gun_t;

static void ReadGunArgs(gun_t *gun, event_args_t *args)
{
    gun->viewmodel = gEngfuncs.GetViewModel();
    gun->bLeftHand = cl_righthand->value == 0;   /* the models are made for the left hand */
    gun->bShotgun = FALSE;
    gun->args = args;
    gun->idx = args->entindex;
    VectorCopy(args->origin, gun->origin);
    VectorCopy(args->angles, gun->angles);
    VectorCopy(args->velocity, gun->velocity);
    if (!EV_IsLocal_(gun->idx))
        gun->angles[0] = (xreal)gun->angles[0] * -0.333333343f;      /* the models of the others look up and down only a third as far */
}

/* the kick of the gun turns the view already before the server says so */
static void AddPunchAngle(gun_t *gun)
{
    gun->angles[0] = gun->args->iparam1 * 0.01 + gun->angles[0];
    gun->angles[1] = gun->args->iparam2 * 0.01 + gun->angles[1];
}

static void AimGun(gun_t *gun, const char *shell)
{
    gEngfuncs.pfnAngleVectors(gun->angles, gun->forward, gun->right, gun->up);
    if (shell)
        gun->shell = EVAPI->EV_FindModelIndex(shell);
}

/* ---- smoke ---- */
#define NO_SPEED (-1)
/* the smoke at the muzzle of the gun in the player's hands: colour, smallest scale and how much more, slowest speed */
static void AddGunSmoke(gun_t *gun, float *origin, const char *(*sprite)(void), int color, float range, float minScale, int minSpeed)
{
    TEMPENTITY *te;
    float *vel;
    int speed = 0;

    if (g_SmokePuffs.m_nCount >= g_SmokePuffs.m_nMax)
        return;
    TimedList_Add(&g_SmokePuffs, gHUD.m_flTime);
    te = EFXAPI->R_DefaultSprite(origin, EVAPI->EV_FindModelIndex(sprite()), 35);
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
    if (minSpeed != NO_SPEED)
        speed = gEngfuncs.pfnRandomLong(0, 5) + minSpeed;
    if (EV_SameVector(origin, gun->forward))     /* sic */
        return;
    VectorCopy(origin, te->entity.origin);
    vel = te->entity.baseline.origin;            /* it goes on with the player */
    vel[0] = (xreal)speed * gun->forward[0] + gun->velocity[0] * 0.9;
    vel[1] = (xreal)speed * gun->forward[1] + gun->velocity[1] * 0.9;
    vel[2] = (xreal)speed * gun->forward[2] + gun->velocity[2] * 0.5;
}

static const char *PistolSmoke(void) { return gEngfuncs.pfnRandomLong(0, 1) ? "sprites/pistol_smoke1.spr" : "sprites/pistol_smoke2.spr"; }
static const char *RifleSmoke(void)
{
    static const char *const names[3] = { "sprites/rifle_smoke1.spr", "sprites/rifle_smoke2.spr", "sprites/rifle_smoke3.spr" };

    return names[gEngfuncs.pfnRandomLong(0, 2)];
}
static const char *WallPuff(void)
{
    static const char *const names[4] = { "sprites/wall_puff1.spr", "sprites/wall_puff2.spr", "sprites/wall_puff3.spr", "sprites/wall_puff4.spr" };
    unsigned i = gEngfuncs.pfnRandomLong(0, 3);

    return names[i > 3 ? 0 : i];
}
#define SMOKE(sprite, color, range, minScale, minSpeed) AddGunSmoke(gun, gun->viewmodel->attachment[0], sprite, color, range, minScale, minSpeed)

/* ---- animation ---- */
/* for the player that shoots: flash and animation; returns whether to add smoke */
static int PlayGunAnimation(gun_t *gun, int bFlash, int sequence, int count)
{
    if (bFlash)
        EV_MuzzleFlash();
    if (count > 1)
        sequence += gEngfuncs.pfnRandomLong(0, count - 1);
    EVAPI->EV_WeaponAnimation(sequence, 2);
    return gHUD.m_bGunSmoke == TRUE;
}

/* ---- the empty shell ---- */
static void EjectShell(gun_t *gun, float forwardScale, float upScale, float rightScale, float scale, float addZ, int bReverse, int attachment, int turn)
{
    vec3_t ShellVelocity, ShellOrigin;

    if (EV_IsLocal_(gun->idx)) {                 /* it comes out of the model in the hands */
        EV_GetDefaultShellInfo(gun->args, gun->origin, gun->velocity, ShellVelocity, ShellOrigin, gun->forward, gun->right, gun->up, forwardScale, upScale, rightScale, bReverse);
        if (scale != 1)
            ScaleVec(ShellVelocity, scale);
        ShellVelocity[2] = (xreal)ShellVelocity[2] + addZ;
        VectorCopy(gun->viewmodel->attachment[attachment], ShellOrigin);
    } else
        EV_GetDefaultShellInfo(gun->args, gun->origin, gun->velocity, ShellVelocity, ShellOrigin, gun->forward, gun->right, gun->up, 20, -12, 4, FALSE);
    EV_EjectBrass(gun->idx, ShellOrigin, ShellVelocity, gun->angles[1], turn, gun->shell, gun->bShotgun ? TE_BOUNCE_SHOTSHELL_ : TE_BOUNCE_SHELL_);
}
#define SHELL(forwardScale, upScale, rightScale, scale, addZ, bReverse, turn) EjectShell(gun, forwardScale, upScale, gun->bLeftHand ? -(rightScale) : rightScale, scale, addZ, bReverse, 1, turn)

/* ---- sound and bullets ---- */
static void PlayGunSound(gun_t *gun, const char *sample, float attenuation) { PlaySound_(gun->idx, gun->origin, CHAN_STATIC_, sample, attenuation, gEngfuncs.pfnRandomLong(0, 15) + 94); }

static void FireOneBullet(gun_t *gun, float *vecSrc, float spreadX, float spreadY, float distance, int iBulletType, int iPenetration)
{
    vec3_t vecAiming, vecSpread = { spreadX, spreadY, 0 };

    VectorCopy(gun->forward, vecAiming);
    EV_HLDM_FireBullets(gun->idx, gun->forward, gun->right, gun->up, 1, vecSrc, vecAiming, vecSpread, distance, iBulletType, 0, NULL, iPenetration);
}

static void FireGun(gun_t *gun, float distance, int iBulletType, int iPenetration)
{
    vec3_t vecSrc;

    EV_GetGunPosition(gun->args, vecSrc, gun->origin);
    FireOneBullet(gun, vecSrc, gun->args->fparam1, gun->args->fparam2, distance, iBulletType, iPenetration);
}

static void FireShotgun(gun_t *gun, int cShots, float spread)
{
    vec3_t vecSrc, vecAiming, vecSpread = { spread, spread, 0 };

    EV_GetGunPosition(gun->args, vecSrc, gun->origin);
    VectorCopy(gun->forward, vecAiming);
    EV_HLDM_FireBullets(gun->idx, gun->forward, gun->right, gun->up, cShots, vecSrc, vecAiming, vecSpread, 8192, BULLET_BUCKSHOT_, 0, &g_rgTracerCount[gun->idx], 1);
}

/* 1E4520: EV_FireMP5N */
void EV_FireMP5N(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AddPunchAngle(gun);
    AimGun(gun, PSHELL);
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        if (PlayGunAnimation(gun, TRUE, 3, 3)) {
            SMOKE(PistolSmoke, 10, 0.125f, 0.25f, 3);
        }
    }
    SHELL(34, -10, 11, 1, -50, FALSE, 13);
    PlayGunSound(gun, "weapons/mp5-1.wav", 0.64f);
    FireGun(gun, 8192, BULLET_9MM_, 2);
}

/* 1E4E00: EV_FireAK47 */
void EV_FireAK47(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AddPunchAngle(gun);
    AimGun(gun, RSHELL);
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        if (PlayGunAnimation(gun, TRUE, 3, 3)) {
            SMOKE(RifleSmoke, 20, 0.175f, 0.35f, 3);
        }
    }
    SHELL(20, -8, 10, 1, -75, FALSE, 9);
    PlayGunSound(gun, "weapons/ak47-1.wav", 0.4f);
    FireGun(gun, 8192, BULLET_762MM_, 2);
}

/* 1E5700: EV_FireAUG */
void EV_FireAUG(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AddPunchAngle(gun);
    AimGun(gun, RSHELL);
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        if (PlayGunAnimation(gun, TRUE, 3, 3)) {
            SMOKE(RifleSmoke, 15, 0.13f, 0.26f, 3);
        }
    }
    SHELL(17, -8, 14, 1.25f, -122, TRUE, 8);
    PlayGunSound(gun, "weapons/aug-1.wav", 0.48f);
    FireGun(gun, 8192, BULLET_556MM_, 2);
}

/* 1E6050: EV_FireDEAGLE */
void EV_FireDEAGLE(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AddPunchAngle(gun);
    AimGun(gun, PSHELL);
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        if (PlayGunAnimation(gun, TRUE, args->bparam1 ? 3 : 1, args->bparam1 ? 1 : 2)) {
            SMOKE(PistolSmoke, 10, 0.125f, 0.25f, NO_SPEED);
            SMOKE(WallPuff, 15, 0.15f, 0.3f, 25);
            SMOKE(WallPuff, 25, 0.1f, 0.2f, 50);
        }
    }
    SHELL(35, -11, 16, 0.75f, 25, FALSE, 5);
    PlayGunSound(gun, "weapons/deagle-1.wav", 0.6f);
    FireGun(gun, 8192, BULLET_50AE_, 2);
}

/* 1E6DA0: EV_FireG3SG1 */
void EV_FireG3SG1(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AddPunchAngle(gun);
    AimGun(gun, RSHELL);
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        if (PlayGunAnimation(gun, TRUE, 1, 2)) {
            SMOKE(RifleSmoke, 35, 0.15f, 0.3f, 3);
            SMOKE(WallPuff, 30, 0.175f, 0.35f, 35);
            SMOKE(WallPuff, 25, 0.15f, 0.3f, 70);
        }
    }
    EjectShell(gun, gun->bLeftHand ? 20 : 17, -8, gun->bLeftHand ? -10 : 10, 1.5f, -50, FALSE, 1, 17);
    PlayGunSound(gun, "weapons/g3sg1-1.wav", 0.4f);
    FireGun(gun, 8192, BULLET_762MM_, 2);
}

/* 1E7B10: EV_FireGlock18 */
void EV_FireGlock18(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AddPunchAngle(gun);
    AimGun(gun, PSHELL);
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        if (PlayGunAnimation(gun, TRUE, args->bparam1 ? 6 : 5, 1)) {
            SMOKE(PistolSmoke, 10, 0.1f, 0.2f, NO_SPEED);
            SMOKE(WallPuff, 20, 0.2f, 0.4f, 40);
        }
    }
    SHELL(36, -14, 14, 0.65f, 25, FALSE, 4);
    PlayGunSound(gun, "weapons/glock18-2.wav", 0.8f);
    FireGun(gun, 4096, BULLET_9MM_, 2);
}

/* 1E8640: EV_FireM249 */
void EV_FireM249(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AddPunchAngle(gun);
    AimGun(gun, RSHELL);
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        if (PlayGunAnimation(gun, TRUE, 1, 2)) {
            SMOKE(RifleSmoke, 15, 0.13f, 0.26f, 3);
        }
    }
    SHELL(20, -10, 13, 1.2f, -75, TRUE, 10);
    PlayGunSound(gun, "weapons/m249-1.wav", 0.52f);
    FireGun(gun, 8192, BULLET_556MM_, 2);
}

/* 1E8F90: EV_FireM3 */
void EV_FireM3(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AimGun(gun, NULL);
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        if (PlayGunAnimation(gun, TRUE, 1, 2)) {
            SMOKE(PistolSmoke, 25, 0.25f, 0.5f, 3);
            SMOKE(WallPuff, 20, 0.25f, 0.5f, 25);
            SMOKE(WallPuff, 15, 0.225f, 0.45f, 50);
            SMOKE(WallPuff, 7, 0.175f, 0.35f, 75);
        }
    }
    PlayGunSound(gun, "weapons/m3-1.wav", 0.48f);
    FireShotgun(gun, 9, 0.0675f);
}

/* 1E99D0: EV_FireM4A1 */
void EV_FireM4A1(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AddPunchAngle(gun);
    AimGun(gun, RSHELL);
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        if (PlayGunAnimation(gun, TRUE, args->bparam1 ? 1 : 8, 3)) {
            if (args->bparam1)                   /* with the silencer */
                SMOKE(PistolSmoke, 16, 0.15f, 0.3f, 3);
            else
                AddGunSmoke(gun, gun->viewmodel->attachment[2], RifleSmoke, 16, 0.1f, 0.2f, 3);
        }
    }
    SHELL(20, -8, 10, 1, -45, FALSE, 10);
    if (args->bparam1)
        PlayGunSound(gun, "weapons/m4a1-1.wav", 1.4f);
    else
        PlayGunSound(gun, gEngfuncs.pfnRandomLong(0, 1) ? "weapons/m4a1_unsil-1.wav" : "weapons/m4a1_unsil-2.wav", 0.52f);
    FireGun(gun, 8192, BULLET_556MM_, 2);
}

/* 1EA500: EV_FireMAC10 */
void EV_FireMAC10(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AddPunchAngle(gun);
    AimGun(gun, PSHELL);
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        if (PlayGunAnimation(gun, TRUE, 3, 3)) {
            SMOKE(PistolSmoke, 8, 0.125f, 0.25f, 2);
        }
    }
    SHELL(32, -9, 11, 0.75f, -65, FALSE, 7);
    PlayGunSound(gun, "weapons/mac10-1.wav", 0.72f);
    FireGun(gun, 8192, BULLET_9MM_, 2);
}

/* 1EAE30: EV_FireP228 */
void EV_FireP228(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AddPunchAngle(gun);
    AimGun(gun, PSHELL);
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        if (PlayGunAnimation(gun, TRUE, args->bparam1 ? 4 : 1, args->bparam1 ? 1 : 3)) {
            SMOKE(PistolSmoke, 10, 0.125f, 0.25f, NO_SPEED);
            SMOKE(WallPuff, 15, 0.15f, 0.3f, 25);
            SMOKE(WallPuff, 20, 0.1f, 0.2f, 50);
        }
    }
    SHELL(36, -14, 14, 0.75f, 35, FALSE, 4);
    PlayGunSound(gun, "weapons/p228-1.wav", 0.8f);
    FireGun(gun, 8192, BULLET_357SIG_, 2);
}

/* 1EBB80: EV_FireP90 */
void EV_FireP90(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AddPunchAngle(gun);
    AimGun(gun, RSHELL);
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        if (PlayGunAnimation(gun, TRUE, 3, 3)) {
            SMOKE(RifleSmoke, 7, 0.08f, 0.16f, 3);
        }
    }
    SHELL(35, -16, 22, 1.25f, -50, TRUE, 10);
    PlayGunSound(gun, "weapons/p90-1.wav", 0.64f);
    FireGun(gun, 8192, BULLET_57MM_, 2);
}

/* 1EC4E0: EV_FireXM1014 */
void EV_FireXM1014(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AddPunchAngle(gun);
    AimGun(gun, "models/shotgunshell.mdl");
    gun->bShotgun = TRUE;
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        if (PlayGunAnimation(gun, TRUE, 1, 2)) {
            SMOKE(PistolSmoke, 15, 0.225f, 0.45f, 3);
            SMOKE(WallPuff, 9, 0.175f, 0.35f, 40);
        }
    }
    SHELL(22, -9, 11, 1.25f, -50, FALSE, 3);
    PlayGunSound(gun, "weapons/xm1014-1.wav", 0.52f);
    FireShotgun(gun, 6, 0.0725f);
}

/* 1ECD10: EV_FireScout */
void EV_FireScout(event_args_t *args)
{
    gun_t data, *gun = &data;
    vec3_t vecSrc;

    ReadGunArgs(gun, args);
    AddPunchAngle(gun);
    AimGun(gun, NULL);
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        if (PlayGunAnimation(gun, TRUE, 1, 2)) {
            SMOKE(PistolSmoke, 25, 0.225f, 0.45f, 3);
            SMOKE(WallPuff, 20, 0.225f, 0.45f, 35);
            SMOKE(WallPuff, 15, 0.175f, 0.35f, 70);
        }
    }
    PlayGunSound(gun, "weapons/scout_fire-1.wav", 1.6f);
    EV_GetGunPosition(args, vecSrc, gun->origin);
    FireOneBullet(gun, vecSrc, args->fparam1 * 0.001, args->fparam2 * 0.001, 8192, BULLET_762MM_, 2);
}

/* 1ED870: EV_FireAWP */
void EV_FireAWP(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AddPunchAngle(gun);
    AimGun(gun, NULL);
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        if (PlayGunAnimation(gun, TRUE, 1, 3)) {
            SMOKE(PistolSmoke, 20, 0.25f, 0.5f, 3);
            SMOKE(WallPuff, 15, 0.25f, 0.5f, 40);
            SMOKE(WallPuff, 10, 0.225f, 0.45f, 80);
        }
    }
    PlayGunSound(gun, "weapons/awp1.wav", 0.28f);
    FireGun(gun, 8192, BULLET_338MAG_, 3);
}

/* 1EE3D0: EV_FireSG552 */
void EV_FireSG552(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AddPunchAngle(gun);
    AimGun(gun, RSHELL);
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        if (PlayGunAnimation(gun, TRUE, 3, 3)) {
            SMOKE(RifleSmoke, 18, 0.1f, 0.2f, 3);
        }
    }
    SHELL(20, -8, 10, 1.65f, -120, FALSE, 15);
    PlayGunSound(gun, "weapons/sg552-1.wav", 0.4f);
    FireGun(gun, 8192, BULLET_556MM_, 2);
}

/* 1EED20: EV_FireTMP */
void EV_FireTMP(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AddPunchAngle(gun);
    AimGun(gun, PSHELL);
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        if (PlayGunAnimation(gun, TRUE, 3, 3)) {
            SMOKE(PistolSmoke, 10, 0.1f, 0.2f, 3);
        }
    }
    SHELL(32, -6, 11, 1.2f, -50, FALSE, 8);
    PlayGunSound(gun, "weapons/tmp-1.wav", 1.6f);
    FireGun(gun, 8192, BULLET_9MM_, 2);
}

/* 1F1240: EV_FireFiveSeven */
void EV_FireFiveSeven(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AimGun(gun, PSHELL);
    AddPunchAngle(gun);                          /* too late for the bullet: only the shell turns */
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        if (PlayGunAnimation(gun, TRUE, args->bparam1 ? 3 : 1, args->bparam1 ? 1 : 2)) {
            SMOKE(PistolSmoke, 10, 0.125f, 0.25f, NO_SPEED);
            SMOKE(WallPuff, 15, 0.15f, 0.3f, 25);
            SMOKE(WallPuff, 20, 0.1f, 0.2f, 50);
        }
    }
    SHELL(36, -14, 14, 0.75f, 35, FALSE, 4);
    PlayGunSound(gun, "weapons/fiveseven-1.wav", 0.8f);
    FireGun(gun, 8192, BULLET_57MM_, 2);
}

/* 1F1F90: EV_FireUMP45 */
void EV_FireUMP45(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AddPunchAngle(gun);
    AimGun(gun, PSHELL);
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        if (PlayGunAnimation(gun, TRUE, 3, 3)) {
            SMOKE(PistolSmoke, 10, 0.125f, 0.25f, 3);
        }
    }
    SHELL(34, -10, 11, 1, -50, FALSE, 13);
    PlayGunSound(gun, "weapons/ump45-1.wav", 0.64f);
    FireGun(gun, 8192, BULLET_45ACP_, 2);
}

/* 1F2880: EV_FireSG550 */
void EV_FireSG550(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AimGun(gun, RSHELL);
    AddPunchAngle(gun);                          /* too late for the bullet: only the shell turns */
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        if (PlayGunAnimation(gun, TRUE, 1, 2)) {
            SMOKE(RifleSmoke, 35, 0.15f, 0.3f, 3);
            SMOKE(WallPuff, 30, 0.175f, 0.35f, 35);
            SMOKE(WallPuff, 25, 0.15f, 0.3f, 70);
        }
    }
    EjectShell(gun, gun->bLeftHand ? 20 : 17, -8, gun->bLeftHand ? -10 : 10, 1.5f, -50, FALSE, 1, 17);
    PlayGunSound(gun, "weapons/sg550-1.wav", 0.4f);
    FireGun(gun, 8192, BULLET_556MM_, 2);
}

/* 1F46A0: EV_FireGalil */
void EV_FireGalil(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AimGun(gun, RSHELL);
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        PlayGunAnimation(gun, TRUE, 3, 3);
    }
    SHELL(20, -8, 10, 1, -75, FALSE, 9);
    PlayGunSound(gun, gEngfuncs.pfnRandomLong(0, 1) ? "weapons/galil-1.wav" : "weapons/galil-2.wav", 0.4f);
    FireGun(gun, 8192, BULLET_762MM_, 2);
}

/* 1F4DD0: EV_FireFamas */
void EV_FireFamas(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AimGun(gun, RSHELL);
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        PlayGunAnimation(gun, TRUE, 3, 3);
    }
    SHELL(17, -8, 14, 1.25f, -122, TRUE, 8);
    PlayGunSound(gun, gEngfuncs.pfnRandomLong(0, 1) ? "weapons/famas-1.wav" : "weapons/famas-2.wav", 0.48f);
    FireGun(gun, 8192, BULLET_556MM_, 2);
}

/* 1F5550: EV_FireShieldGun */
void EV_FireShieldGun(event_args_t *args)
{
    gun_t data, *gun = &data;

    ReadGunArgs(gun, args);
    AimGun(gun, PSHELL);
    if (EV_IsLocal_(gun->idx)) {
        g_iShotsFired++;
        PlayGunAnimation(gun, TRUE, args->bparam1 ? 3 : 1, args->bparam1 ? 1 : 2);
    }
    SHELL(36, -14, 14, 0.75f, 35, FALSE, 4);
    PlayGunSound(gun, "weapons/fiveseven-1.wav", 0.8f);
    FireGun(gun, 8192, BULLET_57MM_, 2);
}

/* 1E36B0: EV_FireUSP - bparam1: the last shot, bparam2: with the silencer */
void EV_FireUSP(event_args_t *args)
{
    gun_t data, *gun = &data;
    vec3_t vecSrc;

    ReadGunArgs(gun, args);
    gun->angles[0] = args->iparam1 * 0.01 + gun->angles[0];
    AimGun(gun, PSHELL);
    if (EV_IsLocal_(gun->idx)) {
        int bSmoke;

        g_iShotsFired++;
        if (!args->bparam2)
            bSmoke = PlayGunAnimation(gun, TRUE, args->bparam1 ? 12 : 9, args->bparam1 ? 1 : 3);
        else
            bSmoke = PlayGunAnimation(gun, FALSE, args->bparam1 ? 4 : 1, args->bparam1 ? 1 : 3);
        if (bSmoke) {
            const float *attachment = gun->viewmodel->attachment[0];
            vec3_t muzzle;
            float scale, scale2;

            SetVec(muzzle, attachment[0] - (xreal)gun->forward[0] * 3, attachment[1] - (xreal)gun->forward[1] * 3, attachment[2] - (xreal)gun->forward[2] * 3);
            scale = RandomFloat_(0.1f, 0.25f);
            AddGunSmoke(gun, muzzle, PistolSmoke, 7, (xreal)scale * 0.5f, scale, NO_SPEED);
            scale2 = scale + 0.1;
            AddGunSmoke(gun, muzzle, WallPuff, 10, (xreal)scale2 * 0.5f, scale2, 20);
            AddGunSmoke(gun, muzzle, WallPuff, 13, (xreal)scale * 0.5f, scale, 40);
        }
    }
    SHELL(36, -14, 14, 0.5f, 45, FALSE, 5);
    if (args->bparam2)
        PlayGunSound(gun, "weapons/usp1.wav", 2);
    else
        PlaySound_(gun->idx, gun->origin, CHAN_STATIC_, "weapons/usp_unsil-1.wav", 0.8f, gEngfuncs.pfnRandomLong(0, 18) + 87);
    EV_GetGunPosition(args, vecSrc, gun->origin);
    FireOneBullet(gun, vecSrc, args->fparam1, args->fparam2, 4096, BULLET_45ACP_, 2);
}

/* the two pistols of the Elite: fparam1: seconds since the last shot, iparam2: shots that are left */
static void FireElite(event_args_t *args, int side, int firstSequence)
{
    gun_t data, *gun = &data;
    vec3_t vecSrc;
    float z;

    ReadGunArgs(gun, args);
    AimGun(gun, PSHELL);
    if (EV_IsLocal_(gun->idx)) {
        float time = args->fparam1;

        g_iShotsFired++;
        EV_MuzzleFlash();
        if (args->iparam2 <= 1)
            EVAPI->EV_WeaponAnimation(firstSequence + 5, 2);         /* empty */
        else if (time >= 0.5)
            EVAPI->EV_WeaponAnimation(firstSequence + 4, 2);
        else if (time >= 0.4)
            EVAPI->EV_WeaponAnimation(firstSequence + 3, 2);
        else if (time >= 0.3)
            EVAPI->EV_WeaponAnimation(firstSequence + 2, 2);
        else if (time >= 0.2)
            EVAPI->EV_WeaponAnimation(firstSequence + 1, 2);
        else if (time >= 0)
            EVAPI->EV_WeaponAnimation(firstSequence, 2);
        if (gHUD.m_bGunSmoke == TRUE) {
            float *muzzle = gun->viewmodel->attachment[side < 0 ? 0 : 1];

            AddGunSmoke(gun, muzzle, PistolSmoke, 10, 0.125f, 0.25f, NO_SPEED);
            AddGunSmoke(gun, muzzle, WallPuff, 15, 0.15f, 0.3f, 25);
            AddGunSmoke(gun, muzzle, WallPuff, 25, 0.1f, 0.2f, 50);
        }
    }
    EjectShell(gun, 35, -11, side * 16, 0.75f, 25, FALSE, side < 0 ? 2 : 3, 5);
    PlayGunSound(gun, "weapons/elite_fire.wav", 0.8f);
    EV_GetGunPosition(args, vecSrc, gun->origin);
    z = (xreal)gun->right[2] * 5;
    vecSrc[0] = (xreal)vecSrc[0] + (xreal)gun->right[0] * 5 * side;
    vecSrc[1] = (xreal)vecSrc[1] + (xreal)gun->right[1] * 5 * side;
    vecSrc[2] = (xreal)vecSrc[2] + (xreal)z * side;
    FireOneBullet(gun, vecSrc, args->fparam2, args->iparam1 * 0.01, 8192, BULLET_50AE_, 2);
}

/* 1EF650: EV_FireEliteLeft */
void EV_FireEliteLeft(event_args_t *args) { FireElite(args, -1, 2); }

/* 1F0410: EV_FireEliteRight */
void EV_FireEliteRight(event_args_t *args) { FireElite(args, 1, 8); }

/* 1F11D0: EV_Knife */
void EV_Knife(event_args_t *args)
{
    if (EV_IsLocal_(args->entindex))
        EVAPI->EV_WeaponAnimation(args->iparam1, 2);
}
