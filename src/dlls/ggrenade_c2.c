/* ggrenade_c2.c - grenades and the C4 (decompiled from default.xbe; ReGameDLL ggrenade.cpp) */
#include "gamerules_c2.h"

GLOBAL(void *, CWeaponEffectsPoint_vtbl[]);                         /* 353570 */
GLOBAL(TYPEDESCRIPTION, CGrenade_m_SaveData[15]);        /* 37FBF8 */
GLOBAL(globalvars_t *, g_pClientGlobals);                /* 552B94 */
extern void (*g_pfnAngleVectors)(const float *angles, float *forward, float *right, float *up);   /* 543148 */
GLOBAL(CShotStats *, g_pShotStats);                      /* 552B08 */
GLOBAL(short, g_sModelIndexSmoke);                       /* 5283C8 */
GLOBAL(short, g_sModelIndexC4Glow);                      /* 5283C0 */
GLOBAL(unsigned short, m_usC4Explosion);                 /* 5425F4 */
GLOBAL(unsigned short, m_usExplosion);                   /* 5425F8 */
enum { CONTENTS_WATER = -3, MAT_WEAPON_SMOKEGRENADE = 9, HUD_PRINTCENTER_ = 4, SND_STOP = 1 << 5, TE_GLOWSPRITE = 23, SF_DETONATE = 1, bits_SOUND_COMBAT = 1, bits_SOUND_DANGER = 0x20, DMG_BLAST_ = 0x40,
    DMG_EXPLOSION = 1 << 24, SMOKE_THINKS = 20 };
/* events for the bots */
enum { EVENT_HE_GRENADE_EXPLODED = 3, EVENT_FLASHBANG_GRENADE_EXPLODED, EVENT_SMOKE_GRENADE_EXPLODED, EVENT_BOMB_BEEP = 20, EVENT_BOMB_DEFUSING, EVENT_BOMB_DEFUSE_ABORTED, EVENT_BOMB_DEFUSED, EVENT_BOMB_EXPLODED };
CGrenade *GetClassPtr_CGrenade(entvars_t *pev);
CBasePlayer *UTIL_GetLocalPlayer(void);
CBaseEntity *CBaseEntity_Create(const char *szName, const float *vecOrigin, const float *vecAngles, edict_t *pentOwner);
void CLIENT_PlaybackEvent(int flags, edict_t *invoker, int eventindex, float delay, const float *origin, const float *angles, float f1, float f2, int i1, int i2, int b1, int b2);
void CBotManager_AddGrenade(CBotManager *self, int type, CBaseEntity *grenade);
void CBotManager_RemoveGrenade(CBotManager *self, CBaseEntity *grenade);
void CBasePlayer_SetProgressBarTime(CBasePlayer *self, int time);
void CareerTasks_OnBombDefused(void);
float CBaseAnimating_StudioFrameAdvance(CBaseAnimating *self, float flInterval);
void CGrenade_Detonate(CGrenade *self);
void CGrenade_Detonate2(CGrenade *self);
void CGrenade_Detonate3(CGrenade *self);
void CGrenade_Smoke(CGrenade *self);
void CGrenade_Smoke2(CGrenade *self);
void CGrenade_SG_Smoke(CGrenade *self);
void CGrenade_SG_Detonate(CGrenade *self);
void CGrenade_BounceTouch(CGrenade *self, CBaseEntity *pOther);
void CGrenade_TumbleThink(CGrenade *self);
void CGrenade_SG_TumbleThink(CGrenade *self);
void CGrenade_C4Think(CGrenade *self);
void CBaseEntity_TouchNothing(CBaseEntity *self, CBaseEntity *pOther);   /* 10C990: CGrenade::C4Touch, empty */

static void Scale(float *v, float scale) { for (int i = 0; i < 3; i++) v[i] = (xreal)v[i] * scale; }
static void PlaybackEvent(int flags, int event, const float *origin, float f1, float f2, int i1, int i2, int b1, int b2)
{
    if (g_fClientSide) CLIENT_PlaybackEvent(flags, NULL, event, 0, origin, g_vecZero, f1, f2, i1, i2, b1, b2);
    else g_engfuncs.pfnPlaybackEvent(flags, NULL, event, 0, origin, g_vecZero, f1, f2, i1, i2, b1, b2);
}
static CBaseEntity *Owner(CGrenade *self) { return CBaseEntity_InstanceEdict(self->pev->owner); }
static void Sound(CGrenade *self, int channel, const char *sample, float volume, float attenuation) { EMIT_SOUND_DYN(sample, ENT(self->pev), channel, volume, attenuation, 0, 100); }
static void DecalScorch(TraceResult *pTrace) { UTIL_DecalTrace(pTrace, g_engfuncs.pfnRandomFloat(0, 1) < 0.5 ? DECAL_SCORCH1 : DECAL_SCORCH2); }

static void HideAndDisarm(CGrenade *self)
{
    self->pev->model = 0;               /* invisible */
    self->pev->solid = SOLID_NOT;       /* intangible */
    self->pev->takedamage = DAMAGE_NO;
}

/* pull out of the wall a bit */
static void PullOut(CGrenade *self, const TraceResult *pTrace)
{
    if (pTrace->flFraction == 1.0) return;
    float *org = self->pev->origin;
    xreal d = (xreal)self->pev->dmg - 24;
    float y = pTrace->vecPlaneNormal[1] * d, z = pTrace->vecPlaneNormal[2] * d;
    z = (xreal)z * 0.6f;
    org[0] = pTrace->vecPlaneNormal[0] * d * 0.6f + pTrace->vecEndPos[0];
    org[1] = (xreal)y * 0.6f + pTrace->vecEndPos[1];
    org[2] = (xreal)z + pTrace->vecEndPos[2];
}

static void DebrisSound(CGrenade *self)
{
    static const char *const sounds[] = { "weapons/debris1.wav", "weapons/debris2.wav", "weapons/debris3.wav" };
    g_engfuncs.pfnRandomFloat(0, 1);   /* flRndSound, not used */
    int i = g_engfuncs.pfnRandomLong(0, 2);
    if (i >= 0 && i <= 2) Sound(self, CHAN_VOICE, sounds[i], 0.55f, 0.8f);
}

CBaseEntity *GetClassPtr_CWeaponEffectsPoint(entvars_t *pev);

/* 15C200: weapon_effectspoint */
void weapon_effectspoint(entvars_t *pev) { GetClassPtr_CWeaponEffectsPoint(pev); }

/* 15C240: grenade */
void grenade(entvars_t *pev) { GetClassPtr_CGrenade(pev); }

/* 15C250: CGrenade_Explode (a flashbang) */
void CGrenade_Explode(CGrenade *self, TraceResult *pTrace, int bitsDamageType)
{
    entvars_t *pev = self->pev;
    HideAndDisarm(self);
    if (pTrace->flFraction != 1.0) {   /* pull out of the wall a bit */
        xreal d = (xreal)pev->dmg - 24;
        if (d < 4) d = 4;
        float y = pTrace->vecPlaneNormal[1] * d, z = pTrace->vecPlaneNormal[2] * d;
        z = (xreal)z * 0.6f;
        y = (xreal)y * 0.6f;
        float x = pTrace->vecPlaneNormal[0] * d * 0.6f;
        pev->origin[0] = (xreal)x + pTrace->vecEndPos[0];
        pev->origin[1] = (xreal)y + pTrace->vecEndPos[1];
        pev->origin[2] = (xreal)z + pTrace->vecEndPos[2];
    }
    int iContents = g_engfuncs.pfnPointContents(pev->origin);
    CSoundEnt_InsertSound(bits_SOUND_COMBAT, pev->origin, 1024, 3);
    V_CBotManager_OnEvent(TheBots, EVENT_FLASHBANG_GRENADE_EXPLODED, Owner(self), NULL);
    pev->owner = NULL;   /* can't traceline attack owner if this is set */
    RadiusFlash(pev->origin[0], pev->origin[1], pev->origin[2], pev, 4);
    DecalScorch(pTrace);
    g_engfuncs.pfnRandomFloat(0, 1);   /* flRndSound, not used */
    Sound(self, CHAN_VOICE, g_engfuncs.pfnRandomLong(0, 1) ? "weapons/flashbang-1.wav" : "weapons/flashbang-2.wav", 0.55f, 0.8f);
    pev->effects |= EF_NODRAW;
    self->m_pfnThink = CGrenade_Smoke;
    SetVec(pev->velocity, g_vecZero);
    pev->nextthink = gpGlobals->time + 0.3;
    if (iContents != CONTENTS_WATER)
        for (int sparkCount = g_engfuncs.pfnRandomLong(0, 3); sparkCount > 0; sparkCount--) CBaseEntity_Create("spark_shower", pev->origin, pTrace->vecPlaneNormal, NULL);
}

static void DirectorMessage(edict_t *ed, int flags)
{
    MESSAGE_BEGIN(MSG_SPEC, SVC_DIRECTOR, NULL, NULL);
    WRITE_BYTE(9);                 /* command length in bytes */
    WRITE_BYTE(DRC_CMD_EVENT);
    WRITE_SHORT(g_engfuncs.pfnIndexOfEdict(ed));   /* index number of primary entity */
    WRITE_SHORT(0);                /* index number of secondary entity */
    WRITE_LONG(flags);             /* eventflags (priority and flags) */
    MESSAGE_END();
}

/* 15C4E0: CGrenade_Explode2 (the C4) */
void CGrenade_Explode2(CGrenade *self, TraceResult *pTrace, int bitsDamageType)
{
    entvars_t *pev = self->pev;
    CHalfLifeMultiplay *mp = g_pGameRules;
    HideAndDisarm(self);
    UTIL_ScreenShake(pTrace->vecEndPos, 25, 150, 1, 3000);
    mp->m_bTargetBombed = TRUE;
    self->m_bJustBlew = TRUE;
    V_CHalfLifeMultiplay_CheckWinConditions(mp);
    PullOut(self, pTrace);
    g_engfuncs.pfnPointContents(pev->origin);
    PlaybackEvent(FEV_GLOBAL, m_usC4Explosion, pev->origin, 0, 0, 0, 0, 0, 0);
    Sound(self, CHAN_WEAPON, "weapons/c4_explode1.wav", 1, 0.25f);
    Sound(self, CHAN_STATIC, "weapons/c4_distexplode.wav", 1, 0.25f);
    CSoundEnt_InsertSound(bits_SOUND_COMBAT, pev->origin, 1024, 3);
    entvars_t *pevOwner = pev->owner ? VARS(pev->owner) : NULL;
    pev->owner = NULL;   /* can't traceline attack owner if this is set */
    CBaseMonster_RadiusDamage((CBaseMonster *)self, pev, pevOwner, mp->m_flBombRadius, CLASS_NONE, bitsDamageType);
    DirectorMessage(ENT(pev), 15 | DRC_FLAG_FINAL);
    DecalScorch(pTrace);
    DebrisSound(self);
    pev->effects |= EF_NODRAW;
    SetVec(pev->velocity, g_vecZero);
    pev->nextthink = gpGlobals->time + 0.85;
    UTIL_Remove((CBaseEntity *)self);
}

/* 15C850: CGrenade_Explode3 (a HE grenade) */
void CGrenade_Explode3(CGrenade *self, TraceResult *pTrace, int bitsDamageType)
{
    entvars_t *pev = self->pev;
    HideAndDisarm(self);
    PullOut(self, pTrace);
    if (g_engfuncs.pfnPointContents(pev->origin) != CONTENTS_WATER) PlaybackEvent(FEV_GLOBAL, m_usExplosion, pev->origin, 0, 0, 0, 0, 0, 0);
    CSoundEnt_InsertSound(bits_SOUND_COMBAT, pev->origin, 1024, 3);
    entvars_t *pevOwner = pev->owner ? VARS(pev->owner) : NULL;
    V_CBotManager_OnEvent(TheBots, EVENT_HE_GRENADE_EXPLODED, Owner(self), NULL);
    pev->owner = NULL;   /* can't traceline attack owner if this is set */
    CBaseEntity *pThis = CBaseEntity_InstanceEdict(ENT(pev)), *pOwner = CBaseEntity_InstanceEdict(ENT(pevOwner));
    V_CShotStats_BeginShot(g_pShotStats, pOwner, pThis);
    CBaseMonster_RadiusDamage((CBaseMonster *)self, pev, pevOwner, pev->dmg, CLASS_NONE, bitsDamageType);
    V_CShotStats_EndShot(g_pShotStats);
    DecalScorch(pTrace);
    DebrisSound(self);
    pev->effects |= EF_NODRAW;
    self->m_pfnThink = CGrenade_Smoke2;
    SetVec(pev->velocity, g_vecZero);
    pev->nextthink = gpGlobals->time + 0.55;
}

/* 15CB50: CGrenade_Smoke2 (the smoke is part of the explosion event) */
void CGrenade_Smoke2(CGrenade *self)
{
    g_engfuncs.pfnPointContents(self->pev->origin);
    UTIL_Remove((CBaseEntity *)self);
}

/* 15CB90: CGrenade_Smoke */
void CGrenade_Smoke(CGrenade *self)
{
    entvars_t *pev = self->pev;
    if (g_engfuncs.pfnPointContents(pev->origin) != CONTENTS_WATER) {
        MESSAGE_BEGIN(MSG_PVS, SVC_TEMPENTITY, pev->origin, NULL);
        WRITE_BYTE(TE_SMOKE);
        for (int i = 0; i < 3; i++) WRITE_COORD(pev->origin[i]);
        WRITE_SHORT(g_sModelIndexSmoke);
        WRITE_BYTE(25);   /* scale * 10 */
        WRITE_BYTE(6);    /* framerate */
        MESSAGE_END();
    }
    UTIL_Remove((CBaseEntity *)self);
}

/* 15CC40: CGrenade_SG_Smoke (a smoke grenade puffs once per second) */
void CGrenade_SG_Smoke(CGrenade *self)
{
    entvars_t *pev = self->pev;
    if (g_engfuncs.pfnPointContents(pev->origin) != CONTENTS_WATER) {
        globalvars_t *globals = g_fClientSide ? g_pClientGlobals : gpGlobals;   /* UTIL_MakeVectors */
        g_pfnAngleVectors(pev->angles, globals->v_forward, globals->v_right, globals->v_up);
        float speed = g_engfuncs.pfnRandomFloat(3, 8);
        float x = (xreal)speed * gpGlobals->v_forward[0], y = (xreal)speed * gpGlobals->v_forward[1];
        /* turn it by the angle of this puff */
        xreal angle = self->m_angle * (xreal)0.01745287222222222;   /* 3.141517 / 180 */
        self->m_angle = (self->m_angle + 30) % 360;
        float angle_cos = cos(angle);
        xreal angle_sin = sin(angle);
        float dirx = (xreal)angle_cos * x - angle_sin * y, diry = angle_sin * x + (xreal)angle_cos * y;
        int size = g_engfuncs.pfnRandomFloat(1.5f, 3.5f) * (xreal)100;
        PlaybackEvent(0, self->m_usEvent, pev->origin, dirx, diry, size, 0, self->m_bLightSmoke, 6);
    }
    if (self->m_SGSmoke <= SMOKE_THINKS) {
        pev->nextthink = (xreal)gpGlobals->time + 1;
        self->m_pfnThink = CGrenade_SG_Smoke;
        self->m_SGSmoke++;
    } else {
        pev->effects |= EF_NODRAW;
        CBotManager_RemoveGrenade(TheBots, (CBaseEntity *)self);
        UTIL_Remove((CBaseEntity *)self);
    }
}

/* 15CE20: CGrenade_Killed */
void CGrenade_Killed(CGrenade *self, entvars_t *pevAttacker, int iGib) { CGrenade_Detonate(self); }

/* the ground below the grenade */
static void TraceGround(CGrenade *self, TraceResult *tr)
{
    float vecSpot[3], vecEnd[3];   /* trace starts here! */
    SetVec(vecSpot, self->pev->origin);
    vecSpot[2] = (xreal)vecSpot[2] + 8;
    SetVec(vecEnd, vecSpot);
    vecEnd[2] = (xreal)vecSpot[2] - 40;
    UTIL_TraceLine(vecSpot, vecEnd, TRUE, ENT(self->pev), tr);
}

/* 15CE30: CGrenade_Detonate */
void CGrenade_Detonate(CGrenade *self)
{
    TraceResult tr;
    TraceGround(self, &tr);
    CGrenade_Explode(self, &tr, DMG_BLAST_);
}

/* 15CEF0: CGrenade_SG_Detonate */
void CGrenade_SG_Detonate(CGrenade *self)
{
    TraceResult tr;
    entvars_t *pev = self->pev;
    TraceGround(self, &tr);
    V_CBotManager_OnEvent(TheBots, EVENT_SMOKE_GRENADE_EXPLODED, Owner(self), NULL);
    CBotManager_AddGrenade(TheBots, MAT_WEAPON_SMOKEGRENADE, (CBaseEntity *)self);
    Sound(self, CHAN_WEAPON, "weapons/sg_explode.wav", 1, 0.8f);
    /* another smoke grenade nearby that has already gone off: make a lighter smoke */
    edict_t *pentFind = g_engfuncs.pfnFindEntityByString(NULL, "classname", "grenade");
    while (!FNullEnt(pentFind)) {
        CBaseEntity *pEnt = PRIVATE_(pentFind);
        if (pEnt) {
            const float *a = pEnt->pev->origin, *b = pev->origin;
            xreal x = (xreal)a[0] - b[0], y = (xreal)a[1] - b[1], z = (xreal)a[2] - b[2], distance = sqrt(z * z + y * y + x * x);
            if (distance != 0 && distance <= 250 && pEnt->pev->dmgtime < gpGlobals->time) self->m_bLightSmoke = TRUE;
        }
        pentFind = g_engfuncs.pfnFindEntityByString(pentFind, "classname", "grenade");
    }
    self->m_bDetonated = TRUE;
    PlaybackEvent(0, self->m_usEvent, pev->origin, 0, 0, 0, 1, self->m_bLightSmoke, 0);
    SetVec(self->m_vSmokeDetonate, pev->origin);
    pev->velocity[0] = g_engfuncs.pfnRandomFloat(-175, 175);
    pev->velocity[1] = g_engfuncs.pfnRandomFloat(-175, 175);
    pev->velocity[2] = g_engfuncs.pfnRandomFloat(250, 350);
    pev->avelocity[2] = g_engfuncs.pfnRandomFloat(150, 450);
    pev->avelocity[1] = g_engfuncs.pfnRandomFloat(150, 450);
    pev->avelocity[0] = g_engfuncs.pfnRandomFloat(150, 450);
    pev->nextthink = (xreal)gpGlobals->time + 0.1f;
    self->m_pfnThink = CGrenade_SG_Smoke;
}

/* 15D1F0: CGrenade_Detonate2 (the C4) */
void CGrenade_Detonate2(CGrenade *self)
{
    TraceResult tr;
    TraceGround(self, &tr);
    CGrenade_Explode2(self, &tr, DMG_BLAST_);
}

/* 15D2B0: CGrenade_Detonate3 (a HE grenade) */
void CGrenade_Detonate3(CGrenade *self)
{
    TraceResult tr;
    TraceGround(self, &tr);
    CGrenade_Explode3(self, &tr, DMG_EXPLOSION);
}

/* 15D370: CGrenade_BounceTouch */
void CGrenade_BounceTouch(CGrenade *self, CBaseEntity *pOther)
{
    entvars_t *pev = self->pev;
    /* don't hit the guy that launched this grenade */
    if (ENT(pOther->pev) == pev->owner) return;
    if (FStrEq(STRING(pOther->pev->classname), "func_breakable") && pOther->pev->rendermode != 0) {   /* a window: bounce off */
        Scale(pev->velocity, -2);
        return;
    }
    /* this is my heuristic for modulating the grenade velocity because grenades dropped purely vertical or thrown very far tend to slow down too quickly for me to always
     * catch just by testing velocity.  Trimming the Z velocity a bit seems to help quite a bit */
    if (!self->m_fRegisteredSound) {
        float x = pev->velocity[0], y = pev->velocity[1];
        xreal z = pev->velocity[2] * (xreal)0.7;
        if (sqrt((xreal)y * y + (xreal)x * x + z * z) <= 60) {
            /* grenade is moving really slow.  It's probably very close to where it will ultimately stop moving.  Go ahead and emit the danger sound.  Register a radius louder
             * than the explosion, so we make sure everyone gets out of the way */
            CSoundEnt_InsertSound(bits_SOUND_DANGER, pev->origin, pev->dmg * (xreal)2.5, 0.3f);
            self->m_fRegisteredSound = TRUE;
        }
    }
    if (pev->flags & FL_ONGROUND) {
        /* add a bit of static friction */
        Scale(pev->velocity, 0.8f);
        pev->sequence = g_engfuncs.pfnRandomLong(1, 1);
    } else
        V_CGrenade_BounceSound(self);   /* play bounce sound */
    const float *v = pev->velocity;
    pev->framerate = sqrt((xreal)v[0] * v[0] + (xreal)v[1] * v[1] + (xreal)v[2] * v[2]) * (xreal)0.005;
    if (pev->framerate > 1.0) pev->framerate = 1;
    else if (pev->framerate < 0.5) pev->framerate = 0;
}

/* 15D580: CGrenade_BounceSound */
void CGrenade_BounceSound(CGrenade *self)
{
    static const char *const sounds[] = { "weapons/grenade_hit1.wav", "weapons/grenade_hit2.wav", "weapons/grenade_hit3.wav" };
    if (self->pev->dmg > 50) Sound(self, CHAN_VOICE, "weapons/he_bounce-1.wav", 0.25f, 0.8f);
    else {
        int i = g_engfuncs.pfnRandomLong(0, 2);
        if (i >= 0 && i <= 2) Sound(self, CHAN_VOICE, sounds[i], 0.25f, 0.8f);
    }
}

/* what both kinds of flying grenades do: warn, and slow down in water */
static void WarnBeforeExplosion(CGrenade *self)
{
    entvars_t *pev = self->pev;
    if (!((xreal)pev->dmgtime - 1 < gpGlobals->time)) return;
    xreal t = (xreal)pev->dmgtime - gpGlobals->time;
    float vecSpot[3], y = t * pev->velocity[1], z = t * pev->velocity[2];
    vecSpot[0] = t * pev->velocity[0] + pev->origin[0];
    vecSpot[1] = (xreal)y + pev->origin[1];
    vecSpot[2] = (xreal)z + pev->origin[2];
    CSoundEnt_InsertSound(bits_SOUND_DANGER, vecSpot, 400, 0.1f);
}
static void SlowInWater(entvars_t *pev)
{
    if (!pev->waterlevel) return;
    Scale(pev->velocity, 0.5f);
    pev->framerate = 0.2f;
}

/* 15D660: CGrenade_TumbleThink */
void CGrenade_TumbleThink(CGrenade *self)
{
    entvars_t *pev = self->pev;
    if (!V_CBaseEntity_IsInWorld(self)) {
        UTIL_Remove((CBaseEntity *)self);
        return;
    }
    CBaseAnimating_StudioFrameAdvance((CBaseAnimating *)self, 0);
    pev->nextthink = gpGlobals->time + 0.1;
    WarnBeforeExplosion(self);
    if (pev->dmgtime <= gpGlobals->time) self->m_pfnThink = pev->dmg > 40 ? CGrenade_Detonate3 : CGrenade_Detonate;
    SlowInWater(pev);
}

/* 15D7C0: CGrenade_SG_TumbleThink (a smoke grenade goes off when it lies on the ground) */
void CGrenade_SG_TumbleThink(CGrenade *self)
{
    entvars_t *pev = self->pev;
    if (!V_CBaseEntity_IsInWorld(self)) {
        UTIL_Remove((CBaseEntity *)self);
        return;
    }
    if (pev->flags & FL_ONGROUND) Scale(pev->velocity, 0.95f);
    CBaseAnimating_StudioFrameAdvance((CBaseAnimating *)self, 0);
    pev->nextthink = gpGlobals->time + 0.1;
    WarnBeforeExplosion(self);
    if (pev->dmgtime <= gpGlobals->time && (pev->flags & FL_ONGROUND)) self->m_pfnThink = CGrenade_SG_Detonate;
    SlowInWater(pev);
}

static void SetModel(CGrenade *self, const char *model)
{
    if (!g_fClientSide) g_engfuncs.pfnSetModel(ENT(self->pev), model);
}

/* 15D960: CGrenade_Spawn */
void CGrenade_Spawn(CGrenade *self)
{
    float mins[3] = { 0, 0, 0 }, maxs[3] = { 0, 0, 0 };
    self->pev->movetype = MOVETYPE_BOUNCE;
    self->pev->classname = MAKE_STRING("grenade");
    self->m_bIsC4 = FALSE;
    self->pev->solid = SOLID_BBOX;
    SetModel(self, "models/grenade.mdl");
    g_engfuncs.pfnSetSize(ENT(self->pev), mins, maxs);
    self->pev->dmg = 30;
    self->m_fRegisteredSound = FALSE;
}

/* a grenade that was thrown */
static CGrenade *Throw(entvars_t *pevOwner, const float *start, float velX, float velY, float velZ, float time)
{
    CGrenade *pGrenade = GetClassPtr_CGrenade(NULL);
    V_CBaseEntity_Spawn(pGrenade);
    entvars_t *pev = pGrenade->pev;
    if (!g_fClientSide) g_engfuncs.pfnSetOrigin(ENT(pev), start);
    pev->velocity[0] = velX;
    pev->velocity[1] = velY;
    pev->velocity[2] = velZ;
    SetVec(pev->angles, pevOwner->angles);
    pev->owner = ENT(pevOwner);
    pGrenade->m_pfnTouch = CGrenade_BounceTouch;   /* bounce if touched */
    /* take one second off of the desired detonation time and set the think to PreDetonate.  PreDetonate will insert a DANGER sound into the world sound list and delay
     * detonation for one second so that the grenade explodes after the exact amount of time specified in the call to ShootTimed() */
    pev->dmgtime = (xreal)time + gpGlobals->time;
    pGrenade->m_pfnThink = CGrenade_TumbleThink;
    pev->nextthink = gpGlobals->time + 0.1;
    return pGrenade;
}
static void DropAtOnce(entvars_t *pev, float time)
{
    if (!(time < 0.1)) return;
    pev->nextthink = gpGlobals->time;
    pev->velocity[0] = 0;
    pev->velocity[1] = 0;
    pev->velocity[2] = 0;
}
static void Tumble(CGrenade *self, float gravity, float friction)
{
    self->pev->sequence = g_engfuncs.pfnRandomLong(3, 6);
    self->pev->framerate = 1;
    self->m_bJustBlew = TRUE;
    self->pev->gravity = gravity;
    self->pev->friction = friction;
}

/* 15DA30: CGrenade_ShootTimed2 (a HE grenade) */
CGrenade *CGrenade_ShootTimed2(entvars_t *pevOwner, float startX, float startY, float startZ, float velX, float velY, float velZ, float time, int iTeam, int usEvent)
{
    float start[3] = { startX, startY, startZ };
    if (g_fClientSide) return NULL;
    CGrenade *pGrenade = Throw(pevOwner, start, velX, velY, velZ, time);
    pGrenade->m_usEvent = usEvent;
    Tumble(pGrenade, 0.55f, 0.7f);
    pGrenade->m_iTeam = iTeam;
    SetModel(pGrenade, "models/w_hegrenade.mdl");
    pGrenade->pev->dmg = 100;
    return pGrenade;
}

/* 15DB90: CGrenade_ShootTimed (a flashbang) */
CGrenade *CGrenade_ShootTimed(entvars_t *pevOwner, float startX, float startY, float startZ, float velX, float velY, float velZ, float time)
{
    float start[3] = { startX, startY, startZ };
    if (g_fClientSide) return NULL;
    CGrenade *pGrenade = Throw(pevOwner, start, velX, velY, velZ, time);
    DropAtOnce(pGrenade->pev, time);
    Tumble(pGrenade, 0.5f, 0.8f);
    SetModel(pGrenade, "models/w_flashbang.mdl");
    pGrenade->pev->dmg = 35;
    return pGrenade;
}

/* 15DD10: CGrenade_CanBeUsedBy (terrorists do not defuse) */
byte CGrenade_CanBeUsedBy(CGrenade *self, CBaseEntity *pActivator)
{
    CBasePlayer *player = GetClassPtr_CBasePlayer(pActivator->pev);
    return !(self->m_bIsC4 && player->m_iTeam == TERRORIST);
}

/* 15DD40: CGrenade_Use (a counter-terrorist defuses the bomb) */
void CGrenade_Use(CGrenade *self, CBaseEntity *pActivator, CBaseEntity *pCaller, int useType, float value)
{
    if (!self->m_bIsC4) return;
    CBasePlayer *player = GetClassPtr_CBasePlayer(pActivator->pev);
    if (player->m_iTeam != CT) return;
    if (self->m_bStartDefuse) {
        self->m_fNextDefuse = gpGlobals->time + 0.5;
        return;
    }
    edict_t *ed = ENT(player->pev);
    g_engfuncs.pfnSetClientMaxspeed(ed, 1);
    V_CBotManager_OnEvent(TheBots, EVENT_BOMB_DEFUSING, pActivator, NULL);
    BOOL kit = player->m_bHasDefuser == TRUE;
    const char *authId = g_engfuncs.pfnGetPlayerAuthId(ed);
    int userId = g_engfuncs.pfnGetPlayerUserId(ed);
    UTIL_LogPrintf(kit ? "\"%s<%i><%s><CT>\" triggered \"Begin_Bomb_Defuse_With_Kit\"\n" : "\"%s<%i><%s><CT>\" triggered \"Begin_Bomb_Defuse_Without_Kit\"\n", STRING(player->pev->netname), userId, authId);
    ClientPrint(player->pev, HUD_PRINTCENTER_, kit ? "#Defusing_Bomb_With_Defuse_Kit" : "#Defusing_Bomb_Without_Defuse_Kit", NULL, NULL);
    EMIT_SOUND_DYN("weapons/c4_disarm.wav", ed, CHAN_ITEM, 1, 0.8f, 0, 100);   /* TODO: play the defuse sound */
    player->m_bIsDefusing = TRUE;
    self->m_bStartDefuse = TRUE;
    self->m_pBombDefuser = (CBasePlayer *)pActivator;
    self->m_flDefuseCountDown = gpGlobals->time + (kit ? 5.0 : 10.0);
    self->m_fNextDefuse = gpGlobals->time + 0.5;
    CBasePlayer_SetProgressBarTime(player, kit ? 5 : 10);   /* start the progress bar */
}

/* 15DFC0: CGrenade_ShootSatchelCharge (the C4 is planted) */
CGrenade *CGrenade_ShootSatchelCharge(entvars_t *pevOwner, float startX, float startY, float startZ, float angX, float angY, float angZ)
{
    float start[3] = { startX, startY, startZ }, mins[3] = { 0, 0, 0 }, maxs[3] = { 8, 8, 8 };
    CGrenade *pGrenade = GetClassPtr_CGrenade(NULL);
    entvars_t *pev = pGrenade->pev;
    pev->movetype = MOVETYPE_TOSS;
    pev->classname = MAKE_STRING("grenade");
    pev->solid = SOLID_BBOX;
    SetModel(pGrenade, "models/w_c4.mdl");   /* change this to c4 model */
    g_engfuncs.pfnSetSize(ENT(pev), mins, maxs);
    pev->dmg = 100;
    if (!g_fClientSide) g_engfuncs.pfnSetOrigin(ENT(pev), start);
    SetVec(pev->velocity, g_vecZero);
    pev->angles[0] = angX;
    pev->angles[1] = angY;
    pev->angles[2] = angZ;
    pev->owner = ENT(pevOwner);
    /* detonate in "time" seconds */
    pGrenade->m_pfnThink = CGrenade_C4Think;
    pGrenade->m_pfnTouch = CBaseEntity_TouchNothing;
    pev->spawnflags = SF_DETONATE;
    pev->nextthink = gpGlobals->time + 0.1;
    pGrenade->m_flC4Blow = (xreal)g_pGameRules->m_iC4Timer + gpGlobals->time;
    pGrenade->m_flNextFreqInterval = g_pGameRules->m_iC4Timer / 4;
    pGrenade->m_flNextFreq = gpGlobals->time;
    pGrenade->m_iCurWave = 0;
    pGrenade->m_fAttenu = 0;
    pGrenade->m_sBeepName = NULL;
    pGrenade->m_flNextBeep = gpGlobals->time + 0.5;
    pGrenade->m_bIsC4 = TRUE;
    pGrenade->m_fNextDefuse = 0;
    pGrenade->m_bStartDefuse = FALSE;
    pGrenade->m_flNextBlink = gpGlobals->time + 2.0;
    pev->friction = 0.9f;
    pGrenade->m_bJustBlew = FALSE;
    CBaseEntity *pOwner = CBaseEntity_InstanceEdict(ENT(pevOwner));
    if (pOwner && V_CBaseEntity_IsPlayer(pOwner)) pGrenade->m_pentCurBombTarget = ((CBasePlayer *)pOwner)->m_pentCurBombTarget;
    else pGrenade->m_pentCurBombTarget = NULL;
    return pGrenade;
}

/* 15E200: CGrenade_ShootSmokeGrenade */
CGrenade *CGrenade_ShootSmokeGrenade(entvars_t *pevOwner, float startX, float startY, float startZ, float velX, float velY, float velZ, float time, int usEvent)
{
    float start[3] = { startX, startY, startZ };
    if (g_fClientSide) return NULL;
    CGrenade *pGrenade = Throw(pevOwner, start, velX, velY, velZ, time);
    pGrenade->m_usEvent = usEvent;
    pGrenade->m_bLightSmoke = FALSE;
    pGrenade->m_bDetonated = FALSE;
    pGrenade->m_pfnThink = CGrenade_SG_TumbleThink;
    DropAtOnce(pGrenade->pev, time);
    Tumble(pGrenade, 0.5f, 0.8f);
    pGrenade->m_SGSmoke = 0;
    SetModel(pGrenade, "models/w_smokegrenade.mdl");
    pGrenade->pev->dmg = 35;
    return pGrenade;
}

static void StopDefusing(CGrenade *self, CBasePlayer *player)
{
    V_CBasePlayer_ResetMaxSpeed(player);
    self->m_pBombDefuser->m_bIsDefusing = FALSE;
}

/* 15E3B0: CGrenade_C4Think */
void CGrenade_C4Think(CGrenade *self)
{
    static const struct { const char *sound; float attenuation; } beeps[] = { { "weapons/c4_beep1.wav", 1.5f }, { "weapons/c4_beep2.wav", 1 }, { "weapons/c4_beep3.wav", 0.8f }, { "weapons/c4_beep4.wav", 0.5f },
        { "weapons/c4_beep5.wav", 0.2f } };
    entvars_t *pev = self->pev;
    if (!V_CBaseEntity_IsInWorld(self)) {
        UTIL_Remove((CBaseEntity *)self);
        return;
    }
    pev->nextthink = gpGlobals->time + 0.12;
    if (gpGlobals->time >= self->m_flNextFreq) {
        self->m_flNextFreq = (xreal)self->m_flNextFreqInterval + gpGlobals->time;
        self->m_flNextFreqInterval = self->m_flNextFreqInterval * (xreal)0.9;
        if ((unsigned)self->m_iCurWave < sizeof(beeps) / sizeof(beeps[0])) {
            self->m_sBeepName = (void *)beeps[self->m_iCurWave].sound;
            self->m_fAttenu = beeps[self->m_iCurWave].attenuation;
        }
        self->m_iCurWave++;
    }
    if (gpGlobals->time >= self->m_flNextBeep) {
        self->m_flNextBeep = gpGlobals->time + 1.4;
        Sound(self, CHAN_VOICE, self->m_sBeepName, 1, self->m_fAttenu);
        V_CBotManager_OnEvent(TheBots, EVENT_BOMB_BEEP, (CBaseEntity *)self, NULL);   /* let the bots hear the bomb beeping */
    }
    if (gpGlobals->time >= self->m_flNextBlink) {
        self->m_flNextBlink = gpGlobals->time + 2.0;
        MESSAGE_BEGIN(MSG_PVS, SVC_TEMPENTITY, pev->origin, NULL);
        WRITE_BYTE(TE_GLOWSPRITE);
        WRITE_COORD(pev->origin[0]);
        WRITE_COORD(pev->origin[1]);
        WRITE_COORD((xreal)pev->origin[2] + 5);
        WRITE_SHORT(g_sModelIndexC4Glow);
        WRITE_BYTE(1);     /* (life in 0.1's) */
        WRITE_BYTE(3);     /* (scale in 0.1's) */
        WRITE_BYTE(255);   /* (brightness) */
        MESSAGE_END();
    }
    /* if the timer has expired ! blow this bomb up! */
    if (self->m_flC4Blow <= gpGlobals->time) {
        V_CBotManager_OnEvent(TheBots, EVENT_BOMB_EXPLODED, NULL, NULL);   /* give the defuser credit for defusing the bomb */
        if (self->m_pentCurBombTarget) {
            g_pGameRules->m_bTargetBombed = TRUE;
            CBaseEntity *pTarget = CBaseEntity_InstanceEdict(self->m_pentCurBombTarget);
            if (pTarget) V_CBaseEntity_Use(pTarget, Owner(self), self, USE_TOGGLE, 0);
        }
        if (!pev->waterlevel) self->m_pfnThink = CGrenade_Detonate2;
        else UTIL_Remove((CBaseEntity *)self);
        return;
    }
    /* if the defusing process has started */
    CBasePlayer *player = self->m_pBombDefuser;
    if (self->m_bStartDefuse != TRUE || !player) return;
    if (self->m_flDefuseCountDown > gpGlobals->time) {   /* if the defusing process has not ended yet */
        BOOL iOnGround = (player->pev->flags & FL_ONGROUND) != 0;
        /* if the bomb defuser has stopped defusing the bomb */
        if (self->m_fNextDefuse < gpGlobals->time || !iOnGround) {
            if (!iOnGround) ClientPrint(player->pev, HUD_PRINTCENTER_, "#C4_Defuse_Must_Be_On_Ground", NULL, NULL);
            StopDefusing(self, player);   /* release the player from being frozen */
            CBasePlayer_SetProgressBarTime(self->m_pBombDefuser, 0);
            /* cancel the progress bar */
            self->m_pBombDefuser = NULL;
            self->m_bStartDefuse = FALSE;
            self->m_flDefuseCountDown = 0;
            V_CBotManager_OnEvent(TheBots, EVENT_BOMB_DEFUSE_ABORTED, NULL, NULL);   /* tell the bots someone has aborted defusing */
        }
        return;
    }
    if (player->pev->deadflag == DEAD_NO) {   /* if the defuse process has ended, kill the c4 */
        V_CBotManager_OnEvent(TheBots, EVENT_BOMB_DEFUSED, NULL, NULL);
        Broadcast("BOMBDEF");
        DirectorMessage(ENT(player->pev), 15 | DRC_FLAG_FINAL | DRC_FLAG_FACEPLAYER | DRC_FLAG_DRAMATIC);
        edict_t *ed = ENT(player->pev);
        const char *authId = g_engfuncs.pfnGetPlayerAuthId(ed);
        int userId = g_engfuncs.pfnGetPlayerUserId(ed);
        UTIL_LogPrintf("\"%s<%i><%s><CT>\" triggered \"Defused_The_Bomb\"\n", STRING(player->pev->netname), userId, authId);
        /* this must be removed or the bomb keeps beeping */
        UTIL_EmitAmbientSound(ENT(pev), pev->origin, "weapons/c4_beep5.wav", 0, 0, SND_STOP, 0);
        EMIT_SOUND_DYN("weapons/c4_disarmed.wav", ENT(player->pev), CHAN_WEAPON, 1, 0.8f, 0, 100);
        UTIL_Remove((CBaseEntity *)self);
        self->m_bJustBlew = TRUE;
        StopDefusing(self, player);   /* release the player from being frozen */
        if (UTIL_GetLocalPlayer() && ENT(player->pev) == ENT(UTIL_GetLocalPlayer()->pev)) CareerTasks_OnBombDefused();
        g_pGameRules->m_bBombDefused = TRUE;
        V_CHalfLifeMultiplay_CheckWinConditions(g_pGameRules);
        self->m_pBombDefuser = NULL;
        self->m_bStartDefuse = FALSE;
    } else {   /* if it gets here then the previous defuser has died */
        StopDefusing(self, player);
        self->m_bStartDefuse = FALSE;
        self->m_pBombDefuser = NULL;
        V_CBotManager_OnEvent(TheBots, EVENT_BOMB_DEFUSE_ABORTED, NULL, NULL);
    }
}

/* 15E900: CGrenade_Save */
int CGrenade_Save(CGrenade *self, CSave *save) { return CBaseToggle_Save((CBaseToggle *)self, save) ? CSave_WriteFields(save, "CGrenade", self, CGrenade_m_SaveData, 15) : FALSE; }

/* 15E930: CGrenade_Restore */
int CGrenade_Restore(CGrenade *self, CRestore *restore) { return CBaseToggle_Restore((CBaseToggle *)self, restore) ? CRestore_ReadFields(restore, "CGrenade", self, CGrenade_m_SaveData, 15) : FALSE; }

/* 15E980: GetClassPtr_CWeaponEffectsPoint */
CBaseEntity *GetClassPtr_CWeaponEffectsPoint(entvars_t *pev) { return GetClassPtr(pev, 0xA8, CWeaponEffectsPoint_vtbl); }
