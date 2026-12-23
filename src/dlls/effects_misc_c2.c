/* effects_misc_c2.c - gib shooters, blood, screen shake and fade, messages, soda cans (decompiled from default.xbe;
 * ReGameDLL effects.cpp) */
#include "effects_c2.h"

GLOBAL(int, g_Language);                          /* 5425C8 */
#define LANGUAGE_GERMAN 1
#define SF_GIBSHOOTER_REPEATABLE 1
enum { matGlass, matWood, matMetal, matFlesh, matCinderBlock, matCeilingTile, matComputer, matUnbreakableGlass, matRocks, matNone };
#define DONT_BLEED (-1)
#define BLOOD_COLOR_RED 247
#define BLOOD_COLOR_YELLOW 195

/* --- gibshooter --- */
GLOBAL(TYPEDESCRIPTION, CGibShooter_m_SaveData[7]);

/* 12E8D0: CGibShooter_Save */
int CGibShooter_Save(CGibShooter *self, void *save)
{
    if (!CBaseDelay_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CGibShooter", self, CGibShooter_m_SaveData, 7);
}

/* 12E900: CGibShooter_Restore */
int CGibShooter_Restore(CGibShooter *self, void *restore)
{
    if (!CBaseDelay_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CGibShooter", self, CGibShooter_m_SaveData, 7);
}

/* 12E960: CGibShooter_Precache */
void CGibShooter_Precache(CGibShooter *self)
{
    if (g_Language == LANGUAGE_GERMAN) self->m_iGibModelIndex = PRECACHE_MODEL("models/germanygibs.mdl");
    else self->m_iGibModelIndex = PRECACHE_MODEL("models/hgibs.mdl");
}

/* 12E9B0: CGibShooter_KeyValue */
void CGibShooter_KeyValue(CGibShooter *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "m_iGibs")) self->m_iGibs = self->m_iGibCapacity = atoi(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "m_flVelocity")) self->m_flGibVelocity = atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "m_flVariance")) self->m_flVariance = atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "m_flGibLife")) self->m_flGibLife = atof(pkvd->szValue);
    else {
        CBaseDelay_KeyValue(self, pkvd);
        return;
    }
    pkvd->fHandled = TRUE;
}

/* 12EAA0: CGibShooter_Use */
void CGibShooter_Use(CGibShooter *self, void *activator, void *caller, int useType, float value)
{
    self->m_pfnThink = CGibShooter_ShootThink;
    self->pev->nextthink = gpGlobals->time;
}

/* 12EAC0: CGibShooter_Spawn */
void CGibShooter_Spawn(CGibShooter *self)
{
    V_CBaseEntity_Precache(self);
    self->pev->solid = SOLID_NOT;
    self->pev->effects = EF_NODRAW;
    if (self->m_flDelay == 0) self->m_flDelay = 0.1f;
    if (self->m_flGibLife == 0) self->m_flGibLife = 25;
    SetMovedir(self->pev);
    self->pev->body = g_engfuncs.pfnModelFrames(self->m_iGibModelIndex);
}

/* 12EB50: CGibShooter_CreateGib */
CGib *CGibShooter_CreateGib(CGibShooter *self)
{
    if (g_engfuncs.pfnCVarGetFloat("violence_hgibs") == 0) return NULL;
    CGib *gib = GetClassPtr_CGib(NULL);
    CGib_Spawn(gib, "models/hgibs.mdl");
    gib->m_bloodColor = BLOOD_COLOR_RED;
    if (self->pev->body <= 1) g_engfuncs.pfnAlertMessage(at_aiconsole, "GibShooter Body is <= 1!\n");
    gib->pev->body = g_engfuncs.pfnRandomLong(1, self->pev->body - 1);      /* 0 is a skull */
    return gib;
}

/* v += dir * random(-1, 1) * variance */
static void AddVariance(float *v, const float *dir, float variance)
{
    xreal crandom = g_engfuncs.pfnRandomFloat(-1, 1);
    xreal x = crandom * dir[0] * variance, y = (xreal)FloatStore(crandom * dir[1]) * variance;
    float z = FloatStore((xreal)FloatStore(crandom * dir[2]) * variance);
    v[0] += x;
    v[1] += y;
    v[2] += z;
}

/* 12EBE0: CGibShooter_ShootThink */
void CGibShooter_ShootThink(CGibShooter *self)
{
    vec3_t spread, dir;
    self->pev->nextthink = (xreal)self->m_flDelay + gpGlobals->time;
    VectorCopy(self->pev->movedir, spread);
    AddVariance(spread, gpGlobals->v_right, self->m_flVariance);
    AddVariance(spread, gpGlobals->v_forward, self->m_flVariance);
    AddVariance(spread, gpGlobals->v_up, self->m_flVariance);
    Vector_Normalize(spread, dir);

    CGib *gib = V_CGibShooter_CreateGib(self);
    if (gib) {
        VectorCopy(self->pev->origin, gib->pev->origin);
        for (int i = 0; i < 3; i++) gib->pev->velocity[i] = dir[i] * self->m_flGibVelocity;
        gib->pev->avelocity[0] = g_engfuncs.pfnRandomFloat(100, 200);
        gib->pev->avelocity[1] = g_engfuncs.pfnRandomFloat(100, 300);

        float thinkTime = FloatStore((xreal)gib->pev->nextthink - gpGlobals->time);
        xreal lifeTime = (xreal)g_engfuncs.pfnRandomFloat(0.95f, 1.05f) * self->m_flGibLife;
        gib->m_lifeTime = lifeTime;
        if (lifeTime < thinkTime) {
            gib->pev->nextthink = lifeTime + gpGlobals->time;
            gib->m_lifeTime = 0;
        }
    }

    if (--self->m_iGibs <= 0) {
        if (self->pev->spawnflags & SF_GIBSHOOTER_REPEATABLE) {
            self->m_iGibs = self->m_iGibCapacity;
            self->m_pfnThink = NULL;
        } else
            self->m_pfnThink = CBaseEntity_SUB_Remove;
        self->pev->nextthink = gpGlobals->time;
    }
}

/* --- env_shooter --- */

/* 12EF40: CEnvShooter_KeyValue */
void CEnvShooter_KeyValue(CGibShooter *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "shootmodel")) {
        self->pev->model = ALLOC_STRING(pkvd->szValue);
        pkvd->fHandled = TRUE;
    } else if (FStrEq(pkvd->szKeyName, "shootsounds")) {
        int noise = atoi(pkvd->szValue);
        pkvd->fHandled = TRUE;
        switch (noise) {
        case 0: self->m_iGibMaterial = matGlass; break;
        case 1: self->m_iGibMaterial = matWood; break;
        case 2: self->m_iGibMaterial = matMetal; break;
        case 3: self->m_iGibMaterial = matFlesh; break;
        case 4: self->m_iGibMaterial = matRocks; break;
        default: self->m_iGibMaterial = matNone; break;
        }
    } else
        CGibShooter_KeyValue(self, pkvd);
}

/* 12F040: CEnvShooter_Precache */
void CEnvShooter_Precache(CGibShooter *self)
{
    self->m_iGibModelIndex = PRECACHE_MODEL(STRING(self->pev->model));
    CBreakable_MaterialSoundPrecache(self->m_iGibMaterial);
}

/* 12F090: CEnvShooter_CreateGib */
CGib *CEnvShooter_CreateGib(CGibShooter *self)
{
    CGib *gib = GetClassPtr_CGib(NULL);
    CGib_Spawn(gib, STRING(self->pev->model));
    int bodyPart = 0;
    if (self->pev->body > 1) bodyPart = g_engfuncs.pfnRandomLong(0, self->pev->body - 1);
    gib->pev->body = bodyPart;
    gib->m_bloodColor = DONT_BLEED;
    gib->m_material = self->m_iGibMaterial;
    gib->pev->rendermode = self->pev->rendermode;
    gib->pev->renderamt = self->pev->renderamt;
    VectorCopy(self->pev->rendercolor, gib->pev->rendercolor);
    gib->pev->renderfx = self->pev->renderfx;
    gib->pev->scale = self->pev->scale;
    gib->pev->skin = self->pev->skin;
    return gib;
}

/* --- test_effect --- */
void CTestEffect_TestThink(CTestEffect *self);

/* 12F180: CTestEffect_Spawn (also CAutoTrigger_Spawn) */
void CTestEffect_Spawn(CTestEffect *self) { V_CBaseEntity_Precache(self); }

/* 12F190: CTestEffect_Precache */
void CTestEffect_Precache(CTestEffect *self) { PRECACHE_MODEL("sprites/lgtning.spr"); }

/* 12F1B0: CTestEffect_TestThink */
void CTestEffect_TestThink(CTestEffect *self)
{
    float t = FloatStore((xreal)gpGlobals->time - self->m_flStartTime);
    if (self->m_iBeam < 24) {
        CBeam *beam = GetClassPtr_CBeam(NULL);
        beam->pev->classname = MAKE_STRING("beam");
        CBeam_BeamInit(beam, "sprites/lgtning.spr", 100);

        TraceResult tr;
        vec3_t src, random, dir, end;
        VectorCopy(self->pev->origin, src);
        RandomVector(random, 1);
        Vector_Normalize(random, dir);
        float z = FloatStore((xreal)dir[2] * 128);
        end[0] = (xreal)dir[0] * 128 + src[0];
        end[1] = (xreal)dir[1] * 128 + src[1];
        end[2] = src[2] + z;
        UTIL_TraceLine(src, end, 1, ENT(self->pev), &tr);

        CBeam_PointsInit(beam, src, tr.vecEndPos);
        VectorSet(beam->pev->rendercolor, 255, 180, 100);
        beam->pev->scale = 100;         /* width */
        beam->pev->animtime = 12;       /* scroll rate */
        self->m_flBeamTime[self->m_iBeam] = gpGlobals->time;
        self->m_pBeam[self->m_iBeam] = beam;
        self->m_iBeam++;
    }
    if (t < 3.0) {
        for (int i = 0; i < self->m_iBeam; i++) {
            xreal age = ((xreal)gpGlobals->time - self->m_flBeamTime[i]) / ((xreal)self->m_flStartTime + 3 - self->m_flBeamTime[i]);
            ((CBeam *)self->m_pBeam[i])->pev->renderamt = (int)(age * 255);
        }
        self->pev->nextthink = gpGlobals->time + 0.1;
    } else {
        for (int i = 0; i < self->m_iBeam; i++) if (self->m_pBeam[i]) UTIL_RemoveNow(self->m_pBeam[i]);
        self->m_flStartTime = gpGlobals->time;
        self->m_iBeam = 0;
        self->m_pfnThink = NULL;
    }
}

/* 12F470: CTestEffect_Use */
void CTestEffect_Use(CTestEffect *self, void *activator, void *caller, int useType, float value)
{
    self->m_pfnThink = CTestEffect_TestThink;
    self->pev->nextthink = gpGlobals->time + 0.1;
    self->m_flStartTime = gpGlobals->time;
}

/* a point entity: no collision, no movement, first frame */
static inline void InitPointEntity(CBaseEntity *self)
{
    self->pev->solid = SOLID_NOT;
    self->pev->movetype = MOVETYPE_NONE;
    self->pev->effects = 0;
    self->pev->frame = 0;
}

/* --- env_blood: colour in impulse, amount in dmg --- */
#define SF_BLOOD_RANDOM 0x0001
#define SF_BLOOD_STREAM 0x0002
#define SF_BLOOD_PLAYER 0x0004
#define SF_BLOOD_DECAL 0x0008

/* 12F4B0: CBlood_Spawn */
void CBlood_Spawn(CBaseEntity *self)
{
    InitPointEntity(self);
    SetMovedir(self->pev);
}

/* 12F4E0: CBlood_KeyValue */
void CBlood_KeyValue(CBaseEntity *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "color")) {
        self->pev->impulse = atoi(pkvd->szValue) == 1 ? BLOOD_COLOR_YELLOW : BLOOD_COLOR_RED;
        pkvd->fHandled = TRUE;
    } else if (FStrEq(pkvd->szKeyName, "amount")) {
        self->pev->dmg = atof(pkvd->szValue);
        pkvd->fHandled = TRUE;
    } else
        pkvd->fHandled = FALSE;
}

/* 12F590: CBlood_BloodPosition */
float *CBlood_BloodPosition(CBaseEntity *self, CBaseEntity *activator, float *result)
{
    if (self->pev->spawnflags & SF_BLOOD_PLAYER) {
        edict_t *player;
        if (activator && V_CBaseEntity_IsPlayer(activator)) player = ENT(activator->pev);
        else player = g_engfuncs.pfnPEntityOfEntIndex(1);
        if (player) {
            vec3_t random;
            RandomVector(random, 10);
            for (int i = 0; i < 3; i++) result[i] = (xreal)player->v.origin[i] + player->v.view_ofs[i] + random[i];
            return result;
        }
    }
    VectorCopy(self->pev->origin, result);
    return result;
}

static inline void BloodDirection(CBaseEntity *self, float *result)
{
    if (self->pev->spawnflags & SF_BLOOD_RANDOM) UTIL_RandomBloodVector(result);
    else VectorCopy(self->pev->movedir, result);
}

/* 12F680: CBlood_Use */
void CBlood_Use(CBaseEntity *self, CBaseEntity *activator, CBaseEntity *caller, int useType, float value)
{
    vec3_t dir, pos;
    if (self->pev->spawnflags & SF_BLOOD_STREAM) {
        int color = self->pev->impulse == BLOOD_COLOR_RED ? 70 : self->pev->impulse;
        BloodDirection(self, dir);
        int amount = (int)self->pev->dmg;
        UTIL_BloodStream(CBlood_BloodPosition(self, activator, pos), dir, color, amount);
    } else {
        int color = self->pev->impulse;
        BloodDirection(self, dir);      /* not used by the drips */
        int amount = (int)self->pev->dmg;
        UTIL_BloodDrips(CBlood_BloodPosition(self, activator, pos), color, amount);
    }

    if (self->pev->spawnflags & SF_BLOOD_DECAL) {
        TraceResult tr;
        vec3_t end;
        BloodDirection(self, dir);
        CBlood_BloodPosition(self, activator, pos);
        float z = FloatStore((xreal)FloatStore((xreal)dir[2] * self->pev->dmg) * 2);
        end[0] = (xreal)dir[0] * self->pev->dmg * 2 + pos[0];
        end[1] = (xreal)FloatStore((xreal)dir[1] * self->pev->dmg) * 2 + pos[1];
        end[2] = pos[2] + z;
        UTIL_TraceLine(pos, end, 1, NULL, &tr);
        if (tr.flFraction != 1.0) UTIL_BloodDecalTrace(&tr, self->pev->impulse);
    }
}

/* --- env_shake: amplitude in scale, frequency in dmg_save, duration in dmg_take, radius in dmg --- */
#define SF_SHAKE_EVERYONE 0x0001

/* 12F870: CShake_Spawn */
void CShake_Spawn(CBaseEntity *self)
{
    InitPointEntity(self);
    if (self->pev->spawnflags & SF_SHAKE_EVERYONE) self->pev->dmg = 0;
}

/* 12F8B0: CShake_KeyValue */
void CShake_KeyValue(CBaseEntity *self, KeyValueData *pkvd)
{
    pkvd->fHandled = TRUE;
    if (FStrEq(pkvd->szKeyName, "amplitude")) self->pev->scale = atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "frequency")) self->pev->dmg_save = atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "duration")) self->pev->dmg_take = atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "radius")) self->pev->dmg = atof(pkvd->szValue);
    else pkvd->fHandled = FALSE;
}

/* 12F9C0: CShake_Use */
void CShake_Use(CBaseEntity *self, void *activator, void *caller, int useType, float value)
{
    UTIL_ScreenShake(self->pev->origin, self->pev->scale, self->pev->dmg_save, self->pev->dmg_take, self->pev->dmg);
}

/* --- env_fade: duration in dmg_take, hold time in dmg_save --- */
#define SF_FADE_IN 0x0001
#define SF_FADE_MODULATE 0x0002
#define SF_FADE_ONLYONE 0x0004
#define FFADE_OUT 1
#define FFADE_MODULATE 2

/* 12FA00: CFade_Spawn */
void CFade_Spawn(CBaseEntity *self) { InitPointEntity(self); }

/* 12FA30: CFade_KeyValue */
void CFade_KeyValue(CBaseEntity *self, KeyValueData *pkvd)
{
    pkvd->fHandled = TRUE;
    if (FStrEq(pkvd->szKeyName, "duration")) self->pev->dmg_take = atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "holdtime")) self->pev->dmg_save = atof(pkvd->szValue);
    else pkvd->fHandled = FALSE;
}

/* 12FAC0: CFade_Use */
void CFade_Use(CBaseEntity *self, CBaseEntity *activator, CBaseEntity *caller, int useType, float value)
{
    int flags = 0;
    if (!(self->pev->spawnflags & SF_FADE_IN)) flags |= FFADE_OUT;
    if (self->pev->spawnflags & SF_FADE_MODULATE) flags |= FFADE_MODULATE;
    if (self->pev->spawnflags & SF_FADE_ONLYONE) {
        if (V_CBaseEntity_IsNetClient(activator))
            UTIL_ScreenFade(activator, self->pev->rendercolor, self->pev->dmg_take, self->pev->dmg_save, (int)self->pev->renderamt, flags);
    } else
        UTIL_ScreenFadeAll(self->pev->rendercolor, self->pev->dmg_take, self->pev->dmg_save, (int)self->pev->renderamt, flags);
    CBaseEntity_SUB_UseTargets(self, self, USE_TOGGLE, 0);
}

/* --- env_message: volume in scale, attenuation in impulse, then speed --- */
#define SF_MESSAGE_ONCE 0x0001
#define SF_MESSAGE_ALL 0x0002

/* 12FBB0: CMessage_Spawn */
void CMessage_Spawn(CBaseEntity *self)
{
    V_CBaseEntity_Precache(self);
    self->pev->solid = SOLID_NOT;
    self->pev->movetype = MOVETYPE_NONE;
    switch (self->pev->impulse) {
    case 1: self->pev->speed = ATTN_STATIC; break;      /* medium radius */
    case 2: self->pev->speed = ATTN_NORM; break;        /* large radius */
    case 3: self->pev->speed = 0; break;                /* everywhere */
    default: self->pev->speed = ATTN_IDLE; break;       /* small radius */
    }
    self->pev->impulse = 0;
    if (self->pev->scale <= 0) self->pev->scale = 1;
}

/* 12FC40: CMessage_Precache */
void CMessage_Precache(CBaseEntity *self)
{
    if (self->pev->noise) PRECACHE_SOUND(STRING(self->pev->noise));
}

/* 12FC70: CMessage_KeyValue */
void CMessage_KeyValue(CBaseEntity *self, KeyValueData *pkvd)
{
    pkvd->fHandled = TRUE;
    if (FStrEq(pkvd->szKeyName, "messagesound")) self->pev->noise = ALLOC_STRING(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "messagevolume")) self->pev->scale = (xreal)atof(pkvd->szValue) * 0.1;
    else if (FStrEq(pkvd->szKeyName, "messageattenuation")) self->pev->impulse = atoi(pkvd->szValue);
    else pkvd->fHandled = FALSE;
}

/* 12FD30: CMessage_Use */
void CMessage_Use(CBaseEntity *self, CBaseEntity *activator, CBaseEntity *caller, int useType, float value)
{
    if (self->pev->spawnflags & SF_MESSAGE_ALL)
        UTIL_ShowMessageAll(STRING(self->pev->message));
    else {
        CBaseEntity *player = activator;
        if (!activator || !V_CBaseEntity_IsPlayer(activator)) player = Instance(g_engfuncs.pfnPEntityOfEntIndex(1));
        if (player) UTIL_ShowMessage(STRING(self->pev->message), player);
    }
    if (self->pev->noise) EMIT_SOUND(ENT(self->pev), CHAN_BODY, STRING(self->pev->noise), self->pev->scale, self->pev->speed);
    if (self->pev->spawnflags & SF_MESSAGE_ONCE) UTIL_RemoveNow(self);
    CBaseEntity_SUB_UseTargets(self, self, USE_TOGGLE, 0);
}

/* --- env_funnel --- */
#define SF_FUNNEL_REVERSE 1

/* 12FE50: CEnvFunnel_Precache */
void CEnvFunnel_Precache(CEnvFunnel *self) { self->m_iSprite = PRECACHE_MODEL("sprites/flare6.spr"); }

/* 12FE90: CEnvFunnel_Use */
void CEnvFunnel_Use(CEnvFunnel *self, void *activator, void *caller, int useType, float value)
{
    MESSAGE_BEGIN(MSG_BROADCAST, SVC_TEMPENTITY, NULL, NULL);
    WRITE_BYTE(TE_LARGEFUNNEL);
    WRITE_COORD(self->pev->origin[0]);
    WRITE_COORD(self->pev->origin[1]);
    WRITE_COORD(self->pev->origin[2]);
    WRITE_SHORT(self->m_iSprite);
    WRITE_SHORT(self->pev->spawnflags & SF_FUNNEL_REVERSE ? 1 : 0);     /* flow direction */
    MESSAGE_END();
    self->m_pfnThink = CBaseEntity_SUB_Remove;
    self->pev->nextthink = gpGlobals->time;
}

/* 12FF20: CEnvFunnel_Spawn */
void CEnvFunnel_Spawn(CEnvFunnel *self)
{
    V_CBaseEntity_Precache(self);
    self->pev->solid = SOLID_NOT;
    self->pev->effects = EF_NODRAW;
}

/* --- env_beverage: cans left in health, a can is out while frags is set --- */

/* 12FF50: CEnvBeverage_Precache */
void CEnvBeverage_Precache(CBaseEntity *self)
{
    PRECACHE_MODEL("models/can.mdl");
    PRECACHE_SOUND("weapons/g_bounce3.wav");
}

/* 12FF90: CEnvBeverage_Use */
void CEnvBeverage_Use(CBaseEntity *self, void *activator, void *caller, int useType, float value)
{
    if (self->pev->frags != 0 || self->pev->health <= 0) return;
    CBaseEntity *can = CBaseEntity_Create("item_sodacan", self->pev->origin, self->pev->angles, ENT(self->pev));
    if (self->pev->skin == 6) can->pev->skin = g_engfuncs.pfnRandomLong(0, 5);      /* random */
    else can->pev->skin = self->pev->skin;
    self->pev->frags = 1;
    self->pev->health -= 1;
}

/* 130040: CEnvBeverage_Spawn */
void CEnvBeverage_Spawn(CBaseEntity *self)
{
    V_CBaseEntity_Precache(self);
    self->pev->solid = SOLID_NOT;
    self->pev->effects = EF_NODRAW;
    self->pev->frags = 0;
    if (self->pev->health == 0) self->pev->health = 10;
}

/* --- item_sodacan --- */
void CItemSoda_CanThink(CBaseEntity *self);
void CItemSoda_CanTouch(CBaseEntity *self, CBaseEntity *other);

/* 1300A0: CItemSoda_Spawn */
void CItemSoda_Spawn(CBaseEntity *self)
{
    static const vec3_t zero = { 0, 0, 0 };
    V_CBaseEntity_Precache(self);
    self->pev->solid = SOLID_NOT;
    self->pev->movetype = MOVETYPE_TOSS;
    SET_MODEL(ENT(self->pev), "models/can.mdl");
    g_engfuncs.pfnSetSize(ENT(self->pev), zero, zero);
    self->m_pfnThink = CItemSoda_CanThink;
    self->pev->nextthink = gpGlobals->time + 0.5;
}

/* 130160: CItemSoda_CanThink */
void CItemSoda_CanThink(CBaseEntity *self)
{
    static const vec3_t mins = { -8, -8, 0 }, maxs = { 8, 8, 8 };
    EMIT_SOUND(ENT(self->pev), CHAN_WEAPON, "weapons/g_bounce3.wav", VOL_NORM, ATTN_NORM);
    self->pev->solid = SOLID_TRIGGER;
    g_engfuncs.pfnSetSize(ENT(self->pev), mins, maxs);
    self->m_pfnThink = NULL;
    self->m_pfnTouch = CItemSoda_CanTouch;
}

/* 130200: CItemSoda_CanTouch */
void CItemSoda_CanTouch(CBaseEntity *self, CBaseEntity *other)
{
    if (!V_CBaseEntity_IsPlayer(other)) return;
    V_CBaseEntity_TakeHealth(other, 1, 0);
    if (!ENT_IS_NULL(self->pev->owner)) self->pev->owner->v.frags = 0;     /* tell the machine the can was taken */
    self->pev->solid = SOLID_NOT;
    self->pev->movetype = MOVETYPE_NONE;
    self->pev->effects = EF_NODRAW;
    self->m_pfnTouch = NULL;
    self->m_pfnThink = CBaseEntity_SUB_Remove;
    self->pev->nextthink = gpGlobals->time;
}

/* entity factories and GetClassPtr<T> */
GLOBAL(void *, CBubbling_vtbl[]);
GLOBAL(void *, CBeam_vtbl[]);
GLOBAL(void *, CLightning_vtbl[]);
GLOBAL(void *, CLaser_vtbl[]);
GLOBAL(void *, CGlow_vtbl[]);
GLOBAL(void *, CBombGlow_vtbl[]);
GLOBAL(void *, CSprite_vtbl[]);
GLOBAL(void *, CGibShooter_vtbl[]);
GLOBAL(void *, CGib_vtbl[]);
GLOBAL(void *, CEnvShooter_vtbl[]);
GLOBAL(void *, CTestEffect_vtbl[]);
GLOBAL(void *, CBlood_vtbl[]);
GLOBAL(void *, CShake_vtbl[]);
GLOBAL(void *, CFade_vtbl[]);
GLOBAL(void *, CMessage_vtbl[]);
GLOBAL(void *, CEnvFunnel_vtbl[]);
GLOBAL(void *, CEnvBeverage_vtbl[]);
GLOBAL(void *, CItemSoda_vtbl[]);
GLOBAL(void *, CPointEntity_vtbl[]);

/* 1302E0: GetClassPtr_CBubbling */
void *GetClassPtr_CBubbling(entvars_t *pev) { return GetClassPtr(pev, 0xA4, CBubbling_vtbl); }

/* 12BB50: env_bubbles */
void env_bubbles(entvars_t *pev) { GetClassPtr_CBubbling(pev); }

/* 130330: GetClassPtr_CBeam */
void *GetClassPtr_CBeam(entvars_t *pev) { return GetClassPtr(pev, 0x94, CBeam_vtbl); }

/* 12BF70: beam */
void beam(entvars_t *pev) { GetClassPtr_CBeam(pev); }

/* 130380: GetClassPtr_CLightning */
void *GetClassPtr_CLightning(entvars_t *pev) { return GetClassPtr(pev, 0xC8, CLightning_vtbl); }

/* 12C4E0: env_lightning (also env_beam) */
void env_lightning(entvars_t *pev) { GetClassPtr_CLightning(pev); }

/* 1303D0: GetClassPtr_CLaser */
void *GetClassPtr_CLaser(entvars_t *pev) { return GetClassPtr(pev, 0xA8, CLaser_vtbl); }

/* 12D9D0: env_laser */
void env_laser(entvars_t *pev) { GetClassPtr_CLaser(pev); }

/* 130420: GetClassPtr_CGlow */
void *GetClassPtr_CGlow(entvars_t *pev) { return GetClassPtr(pev, 0x9C, CGlow_vtbl); }

/* 12E020: env_glow */
void env_glow(entvars_t *pev) { GetClassPtr_CGlow(pev); }

/* 130470: GetClassPtr_CBombGlow */
void *GetClassPtr_CBombGlow(entvars_t *pev) { return GetClassPtr(pev, 0xA8, CBombGlow_vtbl); }

/* 12E240: env_bombglow */
void env_bombglow(entvars_t *pev) { GetClassPtr_CBombGlow(pev); }

/* 1304C0: GetClassPtr_CSprite */
void *GetClassPtr_CSprite(entvars_t *pev) { return GetClassPtr(pev, 0x9C, CSprite_vtbl); }

/* 12E410: env_sprite */
void env_sprite(entvars_t *pev) { GetClassPtr_CSprite(pev); }

/* 130510: GetClassPtr_CGibShooter */
void *GetClassPtr_CGibShooter(entvars_t *pev) { return GetClassPtr(pev, 0xB8, CGibShooter_vtbl); }

/* 12E950: gibshooter */
void gibshooter(entvars_t *pev) { GetClassPtr_CGibShooter(pev); }

/* 130560: GetClassPtr_CGib */
void *GetClassPtr_CGib(entvars_t *pev) { return GetClassPtr(pev, 0xA4, CGib_vtbl); }

/* 1305B0: GetClassPtr_CEnvShooter */
void *GetClassPtr_CEnvShooter(entvars_t *pev) { return GetClassPtr(pev, 0xB8, CEnvShooter_vtbl); }

/* 12EF30: env_shooter */
void env_shooter(entvars_t *pev) { GetClassPtr_CEnvShooter(pev); }

/* 130600: GetClassPtr_CTestEffect */
void *GetClassPtr_CTestEffect(entvars_t *pev) { return GetClassPtr(pev, 0x168, CTestEffect_vtbl); }

/* 12F170: test_effect */
void test_effect(entvars_t *pev) { GetClassPtr_CTestEffect(pev); }

/* 130650: GetClassPtr_CBlood */
void *GetClassPtr_CBlood(entvars_t *pev) { return GetClassPtr(pev, 0x94, CBlood_vtbl); }

/* 12F4A0: env_blood */
void env_blood(entvars_t *pev) { GetClassPtr_CBlood(pev); }

/* 1306A0: GetClassPtr_CShake */
void *GetClassPtr_CShake(entvars_t *pev) { return GetClassPtr(pev, 0x94, CShake_vtbl); }

/* 12F860: env_shake */
void env_shake(entvars_t *pev) { GetClassPtr_CShake(pev); }

/* 1306F0: GetClassPtr_CFade */
void *GetClassPtr_CFade(entvars_t *pev) { return GetClassPtr(pev, 0x94, CFade_vtbl); }

/* 12F9F0: env_fade */
void env_fade(entvars_t *pev) { GetClassPtr_CFade(pev); }

/* 130740: GetClassPtr_CMessage */
void *GetClassPtr_CMessage(entvars_t *pev) { return GetClassPtr(pev, 0x94, CMessage_vtbl); }

/* 12FBA0: env_message */
void env_message(entvars_t *pev) { GetClassPtr_CMessage(pev); }

/* 130790: GetClassPtr_CEnvFunnel */
void *GetClassPtr_CEnvFunnel(entvars_t *pev) { return GetClassPtr(pev, 0xA0, CEnvFunnel_vtbl); }

/* 12FE80: env_funnel */
void env_funnel(entvars_t *pev) { GetClassPtr_CEnvFunnel(pev); }

/* 1307E0: GetClassPtr_CEnvBeverage */
void *GetClassPtr_CEnvBeverage(entvars_t *pev) { return GetClassPtr(pev, 0x9C, CEnvBeverage_vtbl); }

/* 12FF80: env_beverage */
void env_beverage(entvars_t *pev) { GetClassPtr_CEnvBeverage(pev); }

/* 130830: GetClassPtr_CItemSoda */
void *GetClassPtr_CItemSoda(entvars_t *pev) { return GetClassPtr(pev, 0x94, CItemSoda_vtbl); }

/* 130090: item_sodacan */
void item_sodacan(entvars_t *pev) { GetClassPtr_CItemSoda(pev); }

/* 130290: GetClassPtr_CPointEntity */
void *GetClassPtr_CPointEntity(entvars_t *pev) { return GetClassPtr(pev, 0x94, CPointEntity_vtbl); }
