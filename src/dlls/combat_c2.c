/* combat_c2.c - gibs, damage, death and sight of monsters (decompiled from default.xbe; ReGameDLL combat.cpp) */
#include "gamerules_c2.h"

GLOBAL(vec3_t, g_vecAttackDir);                  /* 562304 */
GLOBAL(entvars_t *, g_pevLastInflictor);         /* 527A94 */
GLOBAL(multidamage_c2_t, gMultiDamage);          /* 5283D8 */
GLOBAL(globalvars_t *, g_pClientGlobals);        /* 552B94 */
extern void (*g_pfnAngleVectors)(const float *angles, float *forward, float *right, float *up);   /* 543148 */
enum { CLASS_HUMAN_PASSIVE = 3, CLASS_HUMAN_MILITARY, CLASS_ALIEN_MILITARY, CLASS_ALIEN_PASSIVE, CLASS_ALIEN_MONSTER, CLASS_ALIEN_PREY, CLASS_ALIEN_PREDATOR, CLASS_INSECT, CLASS_PLAYER_ALLY };
enum { ACT_DIESIMPLE = 36, ACT_DIEBACKWARD, ACT_DIEFORWARD, ACT_DIE_HEADSHOT = 66, ACT_DIE_CHESTSHOT, ACT_DIE_GUTSHOT };
enum { HITGROUP_GENERIC, HITGROUP_HEAD, HITGROUP_CHEST, HITGROUP_STOMACH, HITGROUP_LEFTARM, HITGROUP_RIGHTARM, HITGROUP_LEFTLEG, HITGROUP_RIGHTLEG, HITGROUP_SHIELD };
enum { GIB_HEALTH_VALUE = -30 };
enum { MONSTERSTATE_SCRIPT = 6, MONSTERSTATE_DEAD = 8, bits_MEMORY_KILLED = 0x80, bits_COND_SEE_ENEMY = 0x10, bits_COND_LIGHT_DAMAGE = 0x100, bits_COND_HEAVY_DAMAGE = 0x200, bits_SOUND_MEAT = 0x10 };
enum { DMG_NEVERGIB = 1 << 12, DMG_ALWAYSGIB = 1 << 13, DMG_TIMEBASED = 0xFFC000, DMG_GIB_CORPSE = 0x2E1 };
enum { FL_MONSTER = 0x20, FL_NOTARGET = 0x80, CONTENTS_WATER = -3, MAT_NONE = 9, HEAD_HULL = 3, kRenderTransTexture = 2, IGNORE_MONSTERS_GLASS = 0x101 };
CGib *GetClassPtr_CGib(entvars_t *pev);
int LookupActivity(void *pmodel, int activity);
void CBreakable_MaterialSoundRandom(edict_t *pEdict, int soundMaterial, float volume);
void AddMultiDamage(entvars_t *pevInflictor, CBaseEntity *pEntity, float flDamage, int bitsDamageType);
void CCSBot_Blind(CBasePlayer *self, float duration);
int CBaseEntity_TakeHealth(CBaseEntity *self, float health, int bitsDamageType);
int FNullEnt_pev(entvars_t *pev);

/* UTIL_MakeVectors; the callers below read gpGlobals */
static void MakeVectors(const float *angles)
{
    globalvars_t *globals = g_fClientSide ? g_pClientGlobals : gpGlobals;
    g_pfnAngleVectors(angles, globals->v_forward, globals->v_right, globals->v_up);
}
static inline xreal fabs_(xreal x) { return x < 0 ? -x : x; }
static void CopyVec(float *d, const float *s) { SetVec(d, s); }   /* for the result of a function */
static void Scale(float *v, float scale) { v[0] = v[0] * (xreal)scale; v[1] = v[1] * (xreal)scale; v[2] = v[2] * (xreal)scale; }
static xreal Distance(const float *a, const float *b)
{
    xreal x = (xreal)a[0] - b[0], y = (xreal)a[1] - b[1], z = (xreal)a[2] - b[2];
    return sqrt(z * z + y * y + x * x);
}

/* 153A30: CGib_LimitVelocity */
void CGib_LimitVelocity(CGib *self)
{
    float *v = self->pev->velocity, dir[3];
    /* ceiling at 1500.  The gib velocity equation is not bounded properly.  Rather than tune it in 3 separate places again, I'll just limit it here */
    if (sqrt((xreal)v[0] * v[0] + (xreal)v[1] * v[1] + (xreal)v[2] * v[2]) > 1500.0) {
        Vector_Normalize(v, dir);
        for (int i = 0; i < 3; i++) v[i] = (xreal)dir[i] * 1500;   /* this should really be sv_maxvelocity * 0.75 or something */
    }
}

/* the blood of the victim, and a speed that depends on how dead it is */
static void GibFromVictim(CGib *pGib, entvars_t *pevVictim)
{
    pGib->pev->avelocity[0] = g_engfuncs.pfnRandomFloat(100, 200);
    pGib->pev->avelocity[1] = g_engfuncs.pfnRandomFloat(100, 300);
    /* copy owner's blood color */
    pGib->m_bloodColor = V_CBaseEntity_BloodColor(CBaseEntity_InstanceEdict(ENT(pevVictim)));
    if (pevVictim->health > -50) Scale(pGib->pev->velocity, 0.7f);
    else if (pevVictim->health > -200) Scale(pGib->pev->velocity, 2);
    else Scale(pGib->pev->velocity, 4);
}

/* 153AC0: CGib_SpawnHeadGib */
void CGib_SpawnHeadGib(entvars_t *pevVictim)
{
    CGib *pGib = GetClassPtr_CGib(NULL);
    if (g_Language == LANGUAGE_GERMAN) {
        CGib_Spawn(pGib, "models/germangibs.mdl");   /* throw one head */
        pGib->pev->body = 0;
    } else {
        CGib_Spawn(pGib, "models/hgibs.mdl");
        pGib->pev->body = 0;
    }
    if (pevVictim) {
        float vecNewVelocity[3];
        for (int i = 0; i < 3; i++) pGib->pev->origin[i] = (xreal)pevVictim->view_ofs[i] + pevVictim->origin[i];
        edict_t *pentPlayer = g_engfuncs.pfnFindClientInPVS(ENT(pGib->pev));
        if (g_engfuncs.pfnRandomLong(0, 100) <= 5 && pentPlayer) {
            /* 5% chance head will be thrown at player's face */
            const entvars_t *pevPlayer = VARS(pentPlayer);
            float z = (xreal)pevPlayer->view_ofs[2] + pevPlayer->origin[2], dir[3];
            vecNewVelocity[0] = (xreal)pevPlayer->view_ofs[0] + pevPlayer->origin[0] - pGib->pev->origin[0];
            vecNewVelocity[1] = (xreal)pevPlayer->view_ofs[1] + pevPlayer->origin[1] - pGib->pev->origin[1];
            vecNewVelocity[2] = (xreal)z - pGib->pev->origin[2];
            Vector_Normalize(vecNewVelocity, dir);
            for (int i = 0; i < 3; i++) pGib->pev->velocity[i] = (xreal)dir[i] * 300;
            pGib->pev->velocity[2] = (xreal)pGib->pev->velocity[2] + 100;
        } else {
            pGib->pev->velocity[2] = g_engfuncs.pfnRandomFloat(200, 300);
            pGib->pev->velocity[1] = g_engfuncs.pfnRandomFloat(-100, 100);
            pGib->pev->velocity[0] = g_engfuncs.pfnRandomFloat(-100, 100);
        }
        GibFromVictim(pGib, pevVictim);
    }
    CGib_LimitVelocity(pGib);
}

/* 153DD0: CGib_SpawnRandomGibs */
void CGib_SpawnRandomGibs(entvars_t *pevVictim, int cGibs, int human)
{
    for (int cSplat = 0; cSplat < cGibs; cSplat++) {
        CGib *pGib = GetClassPtr_CGib(NULL);
        if (g_Language == LANGUAGE_GERMAN) {
            CGib_Spawn(pGib, "models/germangibs.mdl");
            pGib->pev->body = g_engfuncs.pfnRandomLong(0, 3);
        } else if (human) {   /* human pieces */
            CGib_Spawn(pGib, "models/hgibs.mdl");
            pGib->pev->body = g_engfuncs.pfnRandomLong(1, 5);   /* start at one to avoid throwing random amounts of skulls (0th gib) */
        } else {   /* aliens */
            CGib_Spawn(pGib, "models/agibs.mdl");
            pGib->pev->body = g_engfuncs.pfnRandomLong(0, 3);
        }
        if (pevVictim) {
            entvars_t *pev = pGib->pev;
            /* spawn the gib somewhere in the monster's bounding volume */
            pev->origin[0] = g_engfuncs.pfnRandomFloat(0, 1) * (xreal)pevVictim->size[0] + pevVictim->absmin[0];
            pev->origin[1] = g_engfuncs.pfnRandomFloat(0, 1) * (xreal)pevVictim->size[1] + pevVictim->absmin[1];
            pev->origin[2] = g_engfuncs.pfnRandomFloat(0, 1) * (xreal)pevVictim->size[2] + pevVictim->absmin[2] + 1;   /* absmin.z is in the floor because the engine subtracts 1 to enlarge the box */
            /* make the gib fly away from the attack vector */
            for (int i = 0; i < 3; i++) pev->velocity[i] = -g_vecAttackDir[i];
            /* mix in some noise */
            for (int i = 0; i < 3; i++) pev->velocity[i] = (xreal)g_engfuncs.pfnRandomFloat(-0.25f, 0.25f) + pev->velocity[i];
            float flSpeed = g_engfuncs.pfnRandomFloat(300, 400);
            Scale(pev->velocity, flSpeed);
            GibFromVictim(pGib, pevVictim);
            pev->solid = SOLID_BBOX;
            float mins[3] = { 0, 0, 0 }, maxs[3] = { 0, 0, 0 };
            g_engfuncs.pfnSetSize(ENT(pev), mins, maxs);
        }
        CGib_LimitVelocity(pGib);
    }
}

/* 154130: CBaseMonster_HasHumanGibs */
int CBaseMonster_HasHumanGibs(CBaseMonster *self)
{
    int myClass = V_CBaseEntity_Classify(self);
    return myClass == CLASS_HUMAN_MILITARY || myClass == CLASS_PLAYER_ALLY || myClass == CLASS_HUMAN_PASSIVE || myClass == CLASS_PLAYER;
}

/* 154160: CBaseMonster_HasAlienGibs */
int CBaseMonster_HasAlienGibs(CBaseMonster *self)
{
    int myClass = V_CBaseEntity_Classify(self);
    return myClass >= CLASS_ALIEN_MILITARY && myClass <= CLASS_INSECT;
}

/* 154190: CBaseMonster_FadeMonster */
void CBaseMonster_FadeMonster(CBaseMonster *self)
{
    entvars_t *pev = self->pev;
    pev->framerate = 0;   /* StopAnimation */
    SetVec(pev->velocity, g_vecZero);
    pev->movetype = MOVETYPE_NONE;
    SetVec(pev->avelocity, g_vecZero);
    pev->animtime = gpGlobals->time;
    pev->effects |= EF_NOINTERP;
    CBaseEntity_SUB_StartFadeOut(self);
}

/* 154210: CBaseMonster_GibMonster (create some gore and get rid of a monster's model) */
void CBaseMonster_GibMonster(CBaseMonster *self)
{
    BOOL gibbed = FALSE;
    EMIT_SOUND_DYN("common/bodysplat.wav", ENT(self->pev), CHAN_WEAPON, 1, 0.8f, 0, 100);
    /* only humans throw skulls */
    if (V_CBaseMonster_HasHumanGibs(self)) {
        if (g_engfuncs.pfnCVarGetFloat("violence_hgibs") != 0) {   /* should never get here, but someone might call it directly */
            CGib_SpawnHeadGib(self->pev);
            CGib_SpawnRandomGibs(self->pev, 4, 1);   /* throw some human gibs */
        }
        gibbed = TRUE;
    } else if (V_CBaseMonster_HasAlienGibs(self)) {
        if (g_engfuncs.pfnCVarGetFloat("violence_agibs") != 0) CGib_SpawnRandomGibs(self->pev, 4, 0);   /* throw alien gibs */
        gibbed = TRUE;
    }
    if (V_CBaseEntity_IsPlayer(self)) return;
    if (gibbed) {
        /* don't remove players! */
        self->m_pfnThink = CBaseEntity_SUB_Remove;
        self->pev->nextthink = gpGlobals->time;
    } else
        V_CBaseMonster_FadeMonster(self);
}

/* 154310: CBaseMonster_GetDeathActivity (determines the best type of death anim to play) */
int CBaseMonster_GetDeathActivity(CBaseMonster *self)
{
    int deathActivity = ACT_DIESIMPLE;
    BOOL fTriedDirection = FALSE;
    float vecSrc[3], vecEnd[3], center[3];
    TraceResult tr;
    if (self->pev->deadflag != DEAD_NO) return self->m_IdealActivity;   /* don't run this while dying */
    CopyVec(vecSrc, V_CBaseEntity_Center(self, center));
    MakeVectors(self->pev->angles);
    const float *forward = gpGlobals->v_forward;
    float flDot = -(xreal)g_vecAttackDir[1] * forward[1] + -(xreal)g_vecAttackDir[2] * forward[2] + -(xreal)g_vecAttackDir[0] * forward[0];
    switch (self->m_LastHitGroup) {
    case HITGROUP_HEAD: deathActivity = ACT_DIE_HEADSHOT; break;   /* try to pick a region-specific death */
    case HITGROUP_STOMACH: deathActivity = ACT_DIE_GUTSHOT; break;
    case HITGROUP_GENERIC:   /* try to pick a death based on attack direction */
    default:   /* try to pick a death based on attack direction */
        fTriedDirection = TRUE;
        if (flDot > 0.3) deathActivity = ACT_DIEFORWARD;
        else if (flDot <= -0.3) deathActivity = ACT_DIEBACKWARD;
        break;
    }
    /* can we perform the prescribed death? */
    if (LookupActivity(g_engfuncs.pfnGetModelPtr(ENT(self->pev)), deathActivity) == -1) {
        /* no! did we fail to perform a directional death? */
        if (fTriedDirection) deathActivity = ACT_DIESIMPLE;   /* if yes, we're out of options.  Go simple */
        else if (flDot > 0.3) deathActivity = ACT_DIEFORWARD;   /* cannot perform the ideal region-specific death, so try a direction */
        else if (flDot <= -0.3) deathActivity = ACT_DIEBACKWARD;
    }
    if (LookupActivity(g_engfuncs.pfnGetModelPtr(ENT(self->pev)), deathActivity) == -1) deathActivity = ACT_DIESIMPLE;   /* if we're still invalid, simple is our only option */
    if (deathActivity == ACT_DIEFORWARD || deathActivity == ACT_DIEBACKWARD) {
        /* make sure there's room to fall */
        int sign = deathActivity == ACT_DIEFORWARD ? 64 : -64;
        float dz = (xreal)gpGlobals->v_forward[2] * 64;
        vecEnd[0] = (xreal)gpGlobals->v_forward[0] * sign + vecSrc[0];
        vecEnd[1] = (xreal)gpGlobals->v_forward[1] * sign + vecSrc[1];
        vecEnd[2] = sign > 0 ? (xreal)vecSrc[2] + dz : (xreal)vecSrc[2] - dz;
        tr.flFraction = 1;   /* on the client side there is no trace; uninitialized in the original */
        if (!g_fClientSide) g_engfuncs.pfnTraceHull(vecSrc, vecEnd, FALSE, HEAD_HULL, ENT(self->pev), &tr);
        if (tr.flFraction != 1.0) deathActivity = ACT_DIESIMPLE;
    }
    return deathActivity;
}

/* 1545C0: CBaseMonster_BecomeDead */
void CBaseMonster_BecomeDead(CBaseMonster *self)
{
    self->pev->takedamage = DAMAGE_YES;   /* don't let autoaim aim at corpses */
    /* give the corpse half of the monster's original maximum health */
    self->pev->health = (xreal)self->pev->max_health * 0.5f;
    self->pev->max_health = 5;   /* max_health now becomes a counter for how many blood decals the corpse can place */
    /* make the corpse fly away from the attack vector */
    self->pev->movetype = MOVETYPE_TOSS;
}

/* 154600: CBaseMonster_CallGibMonster */
void CBaseMonster_CallGibMonster(CBaseMonster *self)
{
    BOOL fade = FALSE;
    if (V_CBaseMonster_HasHumanGibs(self)) {
        if (g_engfuncs.pfnCVarGetFloat("violence_hgibs") == 0) fade = TRUE;
    } else if (V_CBaseMonster_HasAlienGibs(self)) {
        if (g_engfuncs.pfnCVarGetFloat("violence_agibs") == 0) fade = TRUE;
    }
    self->pev->takedamage = DAMAGE_NO;
    self->pev->solid = SOLID_NOT;   /* do something with the body.  while monster blows up */
    if (fade) V_CBaseMonster_FadeMonster(self);
    else {
        self->pev->effects = EF_NODRAW;   /* make the model invisible */
        V_CBaseMonster_GibMonster(self);
    }
    self->pev->deadflag = DEAD_DEAD;
    /* don't let the status bar glitch for players with <0 health */
    if (self->pev->health < -99) self->pev->health = 0;
    if (V_CBaseMonster_ShouldFadeOnDeath(self) && !fade) UTIL_Remove((CBaseEntity *)self);
}

static BOOL ShouldGibMonster(CBaseMonster *self, int iGib) { return (iGib == GIB_NORMAL && self->pev->health < GIB_HEALTH_VALUE) || iGib == GIB_ALWAYS; }

/* 1546E0: CBaseMonster_Killed */
void CBaseMonster_Killed(CBaseMonster *self, entvars_t *pevAttacker, int iGib)
{
    if (self->m_afMemory & bits_MEMORY_KILLED) {
        if (ShouldGibMonster(self, iGib)) CBaseMonster_CallGibMonster(self);
        return;
    }
    self->m_afMemory |= bits_MEMORY_KILLED;
    /* clear the deceased's sound channels.  (may have been firing or reloading when killed) */
    EMIT_SOUND_DYN("common/null.wav", ENT(self->pev), CHAN_WEAPON, 1, 0.8f, 0, 100);
    self->m_IdealMonsterState = MONSTERSTATE_DEAD;
    /* make sure this condition is fired too (TakeDamage breaks out before this happens on death) */
    self->m_afConditions |= bits_COND_LIGHT_DAMAGE;
    /* tell owner (if any) that we're dead.  This is mostly for MonsterMaker functionality */
    CBaseEntity *pOwner = CBaseEntity_InstanceEdict(self->pev->owner);
    if (pOwner) V_CBaseEntity_DeathNotice(pOwner, self->pev);
    if (ShouldGibMonster(self, iGib)) {
        CBaseMonster_CallGibMonster(self);
        return;
    }
    if (self->pev->flags & FL_MONSTER) {
        self->m_pfnTouch = NULL;
        V_CBaseMonster_BecomeDead(self);
    }
    /* don't let the status bar glitch for players with <0 health */
    if (self->pev->health < -99) self->pev->health = 0;
    self->m_IdealMonsterState = MONSTERSTATE_DEAD;
}

/* 154820: CBaseEntity_SUB_StartFadeOut (slowly fades a entity out, then removes it.  DON'T USE ME FOR GIBS AND STUFF IN MULTIPLAYER!  SET A FUTURE THINK AND A
 * RENDERMODE!!) */
void CBaseEntity_SUB_StartFadeOut(void *selfp)
{
    CBaseEntity *self = selfp;
    if (self->pev->rendermode == 0) {
        self->pev->renderamt = 255;
        self->pev->rendermode = kRenderTransTexture;
    }
    self->pev->solid = SOLID_NOT;
    SetVec(self->pev->avelocity, g_vecZero);
    self->pev->nextthink = gpGlobals->time + 0.1;
    self->m_pfnThink = CBaseEntity_SUB_FadeOut;
}

/* 154890: CBaseEntity_SUB_FadeOut */
void CBaseEntity_SUB_FadeOut(CBaseEntity *self)
{
    if (self->pev->renderamt > 7) {
        self->pev->renderamt = (xreal)self->pev->renderamt - 7;
        self->pev->nextthink = gpGlobals->time + 0.1;
    } else {
        self->pev->renderamt = 0;
        self->pev->nextthink = gpGlobals->time + 0.2;
        self->m_pfnThink = CBaseEntity_SUB_Remove;
    }
}

/* 154900: CGib_WaitTillLand (in order to emit their meaty scent from the proper location, gibs should wait until they stop bouncing to emit their scent.  That's
 * what this function does) */
void CGib_WaitTillLand(CGib *self)
{
    const float *v = self->pev->velocity;
    if (!V_CBaseEntity_IsInWorld(self)) {
        UTIL_Remove((CBaseEntity *)self);
        return;
    }
    if (v[0] == g_vecZero[0] && v[1] == g_vecZero[1] && v[2] == g_vecZero[2]) {
        self->m_pfnThink = CBaseEntity_SUB_StartFadeOut;
        self->pev->nextthink = (xreal)self->m_lifeTime + gpGlobals->time;
        /* if you bleed, you stink! */
        if (self->m_bloodColor != DONT_BLEED) CSoundEnt_InsertSound(bits_SOUND_MEAT, self->pev->origin, 384, 25);   /* ok, start stinkin'! */
    } else
        self->pev->nextthink = gpGlobals->time + 0.5;   /* wait and check again in another half second */
}

/* 1549D0: CGib_BounceGibTouch (gib bounces on the ground or wall, sponges some blood down, too!) */
void CGib_BounceGibTouch(CGib *self, CBaseEntity *pOther)
{
    entvars_t *pev = self->pev;
    if (pev->flags & FL_ONGROUND) {
        Scale(pev->velocity, 0.9f);
        pev->angles[0] = 0;
        pev->angles[2] = 0;
        pev->avelocity[0] = 0;
        pev->avelocity[2] = 0;
        return;
    }
    if (g_Language != LANGUAGE_GERMAN && self->m_cBloodDecals > 0 && self->m_bloodColor != DONT_BLEED) {
        TraceResult tr;
        float vecSpot[3], vecEnd[3];
        SetVec(vecSpot, pev->origin);
        vecSpot[2] = (xreal)pev->origin[2] + 8;   /* move up a bit, and trace down */
        SetVec(vecEnd, vecSpot);
        vecEnd[2] = (xreal)vecSpot[2] - 24;
        UTIL_TraceLine(vecSpot, vecEnd, TRUE, ENT(pev), &tr);
        UTIL_BloodDecalTrace(&tr, self->m_bloodColor);
        self->m_cBloodDecals--;
    }
    if (self->m_material != MAT_NONE && g_engfuncs.pfnRandomLong(0, 2) == 0) {
        xreal volume = fabs_((xreal)pev->velocity[2]) * (1.0 / 450.0);
        if (volume > 1.0) volume = 1.0;
        CBreakable_MaterialSoundRandom(ENT(pev), self->m_material, volume * 0.8);
    }
}

/* 154B80: CGib_Spawn (throw a chunk) */
void CGib_Spawn(CGib *self, const char *szGibModel)
{
    entvars_t *pev = self->pev;
    float mins[3] = { 0, 0, 0 }, maxs[3] = { 0, 0, 0 };
    pev->movetype = MOVETYPE_BOUNCE;
    pev->friction = 0.55f;   /* deading the bounce a bit */
    /* sometimes an entity inherits the edict from a former piece of glass, and will spawn using the same render FX or rendermode! bad! */
    pev->renderamt = 255;
    pev->rendermode = 0;
    pev->renderfx = 0;
    pev->solid = SOLID_SLIDEBOX;   /* hopefully this will fix the VELOCITY TOO LOW crap */
    pev->classname = MAKE_STRING("gib");
    if (!g_fClientSide) g_engfuncs.pfnSetModel(ENT(pev), szGibModel);
    g_engfuncs.pfnSetSize(ENT(pev), mins, maxs);
    pev->nextthink = (xreal)gpGlobals->time + 4;
    self->m_lifeTime = 25;
    self->m_pfnThink = CGib_WaitTillLand;
    self->m_pfnTouch = CGib_BounceGibTouch;
    self->m_material = MAT_NONE;
    self->m_cBloodDecals = 5;   /* how many blood decals this gib can place (1 per bounce until none remain) */
}

/* 154C90: CBaseMonster_TakeHealth (override of CBaseEntity::TakeHealth that adds the timed damage bits) */
int CBaseMonster_TakeHealth(CBaseMonster *self, float flHealth, int bitsDamageType)
{
    if (self->pev->takedamage == 0) return 0;
    /* clear out any damage types we healed.  UNDONE: generic health should not heal any time-based damage */
    self->m_bitsDamageType &= ~(bitsDamageType & ~DMG_TIMEBASED);
    return CBaseEntity_TakeHealth((CBaseEntity *)self, flHealth, bitsDamageType);
}

/* grab the vector of the incoming attack.  (pretend that the inflictor is a little lower than it really is, so the body will tend to fly upward a bit) */
static void SetAttackDir(CBaseMonster *self, entvars_t *pevInflictor)
{
    float vecDir[3], tmp[3], tmp2[3];
    if (!pevInflictor || FNullEnt(ENT(pevInflictor))) return;
    CBaseEntity *pInflictor = CBaseEntity_InstanceEdict(ENT(pevInflictor));
    if (!pInflictor) return;
    const float *c = V_CBaseEntity_Center(pInflictor, tmp);
    float from[3] = { c[0], c[1], (xreal)c[2] - 10 };
    c = V_CBaseEntity_Center(self, tmp2);
    for (int i = 0; i < 3; i++) vecDir[i] = (xreal)from[i] - c[i];
    Vector_Normalize(vecDir, tmp);
    Vector_Normalize(tmp, tmp2);
    SetVec(g_vecAttackDir, tmp2);
}

/* 154CE0: CBaseMonster_TakeDamage (the damage is coming from inflictor, but get mad at attacker.  This should be the only function that ever reduces health.
 * bitsDamageType indicates the type of damage sustained, ie: DMG_SHOCK.  Time-based damage: only occurs while the monster is within the trigger_hurt.  When a monster
 * is poisoned via an arrow etc it takes all the poison damage at once) */
int CBaseMonster_TakeDamage(CBaseMonster *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType)
{
    if (self->pev->takedamage == 0) return 0;
    if (!V_CBaseEntity_IsAlive(self)) return CBaseMonster_DeadTakeDamage(self, pevInflictor, pevAttacker, flDamage, bitsDamageType);
    if (self->pev->deadflag == DEAD_NO) V_CBaseMonster_PainSound(self);   /* no pain sound during death animation */
    /* add to the damage total for clients, which will be sent as a single message at the end of the frame */
    self->m_bitsDamageType |= bitsDamageType;
    SetAttackDir(self, pevInflictor);
    if (V_CBaseEntity_IsPlayer(self)) {
        if (pevInflictor) self->pev->dmg_inflictor = ENT(pevInflictor);
        self->pev->dmg_take = (xreal)self->pev->dmg_take + flDamage;
    }
    /* do the damage */
    self->pev->health = (xreal)self->pev->health - flDamage;
    /* HACKHACK Don't kill monsters in a script.  Let them break their scripts first */
    if (self->m_MonsterState == MONSTERSTATE_SCRIPT) {
        self->m_afConditions |= bits_COND_LIGHT_DAMAGE;
        return 0;
    }
    if (self->pev->health <= 0) {
        g_pevLastInflictor = pevInflictor;
        if (bitsDamageType & DMG_ALWAYSGIB) V_CBaseEntity_Killed(self, pevAttacker, GIB_ALWAYS);
        else if (bitsDamageType & DMG_NEVERGIB) V_CBaseEntity_Killed(self, pevAttacker, GIB_NEVER);
        else V_CBaseEntity_Killed(self, pevAttacker, GIB_NORMAL);
        g_pevLastInflictor = NULL;
        return 0;
    }
    /* react to the damage (get mad) */
    if ((self->pev->flags & FL_MONSTER) && !FNullEnt_pev(pevAttacker) && (pevAttacker->flags & (FL_MONSTER | FL_CLIENT))) {
        /* only if the attack was a monster or client: enemy's last known position is somewhere down the vector that the attack came from */
        if (pevInflictor) {
            CBaseEntity *enemy = EHANDLE_Get(&self->m_hEnemy);
            if (!enemy || pevInflictor == enemy->pev || !(self->m_afConditions & bits_COND_SEE_ENEMY)) SetVec(self->m_vecEnemyLKP, pevInflictor->origin);
        } else {
            float z = (xreal)g_vecAttackDir[2] * 64;
            self->m_vecEnemyLKP[0] = (xreal)g_vecAttackDir[0] * 64 + self->pev->origin[0];
            self->m_vecEnemyLKP[1] = (xreal)g_vecAttackDir[1] * 64 + self->pev->origin[1];
            self->m_vecEnemyLKP[2] = (xreal)z + self->pev->origin[2];
        }
        /* add pain to the conditions; TODO: this could be done on a percentage basis based on health */
        if (flDamage > 0) self->m_afConditions |= bits_COND_LIGHT_DAMAGE;
        if (flDamage >= 20) self->m_afConditions |= bits_COND_HEAVY_DAMAGE;
    }
    return 1;
}

/* 155020: CBaseMonster_DeadTakeDamage (takedamage function called when a monster's corpse is damaged) */
int CBaseMonster_DeadTakeDamage(CBaseMonster *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType)
{
    SetAttackDir(self, pevInflictor);
    /* kill the corpse if enough damage was done to destroy the corpse and the damage is of a type that is allowed to destroy the corpse */
    if (bitsDamageType & DMG_GIB_CORPSE) {
        if (self->pev->health <= flDamage) {
            self->pev->health = -50;
            V_CBaseEntity_Killed(self, pevAttacker, GIB_ALWAYS);
            return 0;
        }
        /* accumulate corpse gibbing damage, so you can gib with multiple hits */
        self->pev->health = self->pev->health - (xreal)flDamage * 0.1;
    }
    return 1;
}

/* the next entity with an object in a sphere, NULL at the end */
static CBaseEntity *FindInSphere(CBaseEntity *start, const float *center, float radius)
{
    edict_t *ed = g_engfuncs.pfnFindEntityInSphere(start ? ENT(start->pev) : NULL, center, radius);
    return FNullEnt(ed) ? NULL : PRIVATE_(ed);
}
/* a blast under water does not reach entities above it, and the other way round */
static BOOL BlastReaches(BOOL bInWater, const entvars_t *pev) { return bInWater ? pev->waterlevel != 0 : pev->waterlevel != 3; }

/* 155170: RadiusFlash (a flashbang explodes) */
void RadiusFlash(float srcx, float srcy, float srcz, entvars_t *pevInflictor, float flDamage)
{
    float vecSrc[3] = { srcx, srcy, srcz }, falloff = (xreal)flDamage * (1.0f / 1500.0f);
    CBaseEntity *pEntity = NULL;
    BOOL bInWater = g_engfuncs.pfnPointContents(vecSrc) == CONTENTS_WATER;
    vecSrc[2] = (xreal)vecSrc[2] + 1;   /* in case grenade is lying on the ground */
    /* iterate on all entities in the vicinity */
    while ((pEntity = FindInSphere(pEntity, vecSrc, 1500))) {
        TraceResult tr;
        float tmp[3], vecSpot[3], vecLOS[3];
        const entvars_t *pev = pEntity->pev;
        if (!V_CBaseEntity_IsPlayer(pEntity) || pev->takedamage == 0 || pev->deadflag != DEAD_NO || !BlastReaches(bInWater, pev)) continue;
        CopyVec(vecSpot, V_CBaseEntity_BodyTarget(pEntity, tmp, vecSrc));
        UTIL_TraceLine(vecSrc, vecSpot, FALSE, ENT(pevInflictor), &tr);
        if (tr.flFraction != 1.0 && tr.pHit != ENT(pev)) continue;
        /* the explosion can 'see' this entity, so hurt them! */
        if (tr.fStartSolid) {   /* if we're stuck inside them, fixup the position and distance */
            SetVec(tr.vecEndPos, vecSrc);
            tr.flFraction = 0;
        }
        /* decrease damage for an ent that's farther from the grenade */
        float flAdjustedDamage = flDamage - Distance(vecSrc, tr.vecEndPos) * falloff;
        if (flAdjustedDamage < 0) flAdjustedDamage = 0;
        MakeVectors(pev->v_angle);
        float eyez = (xreal)pev->view_ofs[2] + pev->origin[2];
        vecLOS[0] = vecSrc[0] - ((xreal)pev->origin[0] + pev->view_ofs[0]);
        vecLOS[1] = vecSrc[1] - ((xreal)pev->view_ofs[1] + pev->origin[1]);
        vecLOS[2] = (xreal)vecSrc[2] - eyez;
        const float *f = gpGlobals->v_forward;
        float fadeTime, fadeHold, color[3] = { 255, 255, 255 };
        int alpha;
        if ((xreal)vecLOS[1] * f[1] + (xreal)vecLOS[2] * f[2] + (xreal)vecLOS[0] * f[0] >= 0.0) {   /* they look at it */
            fadeTime = (xreal)flAdjustedDamage * 1.5f;
            fadeHold = (xreal)flAdjustedDamage * (2.0f / 3.0f);
            alpha = 255;
        } else {
            fadeTime = (xreal)flAdjustedDamage * 0.75f;
            fadeHold = (xreal)flAdjustedDamage * 0.5f;
            alpha = 200;
        }
        ScreenFade fade;
        UTIL_ScreenFadeBuild(&fade, color, fadeTime, fadeHold, alpha, 0x10);
        UTIL_ScreenFadeWrite(&fade, pEntity);
        if (V_CBasePlayer_IsBot(pEntity)) CCSBot_Blind((CBasePlayer *)pEntity, (xreal)fadeTime * 1.5f);
    }
}

/* 155510: RadiusDamage (damages everything around an explosion, also behind walls) */
void RadiusDamage(float srcx, float srcy, float srcz, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, float flRadius, int iClassIgnore, int bitsDamageType)
{
    float vecSrc[3] = { srcx, srcy, srcz }, falloff = flRadius != 0 ? (xreal)flDamage / flRadius : 1;
    CBaseEntity *pEntity = NULL;
    BOOL bInWater = g_engfuncs.pfnPointContents(vecSrc) == CONTENTS_WATER;
    vecSrc[2] = (xreal)vecSrc[2] + 1;   /* in case grenade is lying on the ground */
    if (!pevAttacker) pevAttacker = pevInflictor;
    while ((pEntity = FindInSphere(pEntity, vecSrc, flRadius))) {
        /* UNDONE: this should check a damage mask, not an ignore */
        if (pEntity->pev->takedamage == DAMAGE_NO || (iClassIgnore != CLASS_NONE && V_CBaseEntity_Classify(pEntity) == iClassIgnore) || !BlastReaches(bInWater, pEntity->pev)) continue;
        float flAdjustedDamage = flDamage - Distance(vecSrc, pEntity->pev->origin) * falloff;
        if (flAdjustedDamage < 0) flAdjustedDamage = 0;
        V_CBaseEntity_TakeDamage(pEntity, pevInflictor, pevAttacker, flAdjustedDamage, bitsDamageType);
    }
}

/* 155680: RadiusDamage2 (the same for small explosions: walls protect from it, and it does at most 75 points of damage) */
void RadiusDamage2(float srcx, float srcy, float srcz, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, float flRadius, int iClassIgnore, int bitsDamageType)
{
    float vecSrc[3] = { srcx, srcy, srcz }, falloff = flRadius != 0 ? (xreal)flDamage / flRadius : 1;
    CBaseEntity *pEntity = NULL;
    BOOL bInWater = g_engfuncs.pfnPointContents(vecSrc) == CONTENTS_WATER;
    vecSrc[2] = (xreal)vecSrc[2] + 1;
    if (!pevAttacker) pevAttacker = pevInflictor;
    while ((pEntity = FindInSphere(pEntity, vecSrc, flRadius))) {
        TraceResult tr;
        float tmp[3], vecSpot[3];
        if (pEntity->pev->takedamage == DAMAGE_NO || (iClassIgnore != CLASS_NONE && V_CBaseEntity_Classify(pEntity) == iClassIgnore) || !BlastReaches(bInWater, pEntity->pev)) continue;
        CopyVec(vecSpot, V_CBaseEntity_BodyTarget(pEntity, tmp, vecSrc));
        UTIL_TraceLine(vecSrc, vecSpot, FALSE, ENT(pevInflictor), &tr);
        if (tr.flFraction != 1.0 && tr.pHit != ENT(pEntity->pev)) continue;
        /* the explosion can 'see' this entity, so hurt them! */
        if (tr.fStartSolid) {
            SetVec(tr.vecEndPos, vecSrc);
            tr.flFraction = 0;
        }
        float flAdjustedDamage = flDamage - Distance(vecSrc, pEntity->pev->origin) * falloff;
        if (flAdjustedDamage < 0) flAdjustedDamage = 0;
        else if (flAdjustedDamage > 75) flAdjustedDamage = 75;
        if (tr.flFraction != 1.0) {
            float vecDir[3];
            for (int i = 0; i < 3; i++) tmp[i] = (xreal)tr.vecEndPos[i] - vecSrc[i];
            gMultiDamage.pEntity = NULL;   /* ClearMultiDamage */
            gMultiDamage.amount = 0;
            gMultiDamage.type = 0;
            Vector_Normalize(tmp, vecDir);
            V_CBaseEntity_TraceAttack(pEntity, pevInflictor, flAdjustedDamage, vecDir[0], vecDir[1], vecDir[2], &tr, bitsDamageType);
            if (gMultiDamage.pEntity) V_CBaseEntity_TakeDamage(gMultiDamage.pEntity, pevInflictor, pevAttacker, gMultiDamage.amount, gMultiDamage.type);   /* ApplyMultiDamage */
        } else
            V_CBaseEntity_TakeDamage(pEntity, pevInflictor, pevAttacker, flAdjustedDamage, bitsDamageType);
    }
}

/* 1559A0: CBaseMonster_RadiusDamage */
void CBaseMonster_RadiusDamage(CBaseMonster *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int iClassIgnore, int bitsDamageType)
{
    const float *org = self->pev->origin;
    if (flDamage > 80) RadiusDamage(org[0], org[1], org[2], pevInflictor, pevAttacker, flDamage, flDamage * 3.5, iClassIgnore, bitsDamageType);
    else {
        float radius = (g_engfuncs.pfnRandomFloat(0.5f, 1.5f) + (xreal)3) * flDamage;
        RadiusDamage2(org[0], org[1], org[2], pevInflictor, pevAttacker, flDamage, radius, iClassIgnore, bitsDamageType);
    }
}

/* 155A50: CBaseMonster_FInViewConeEntity (returns true if the passed ent is in the caller's forward view cone.  The dot product is performed in 2d, making the view
 * cone infinitely tall) */
int CBaseMonster_FInViewConeEntity(CBaseMonster *self, CBaseEntity *pEntity) { return CBaseMonster_FInViewCone(self, pEntity->pev->origin); }

/* 155B80: CBaseMonster_FInViewCone (returns true if the passed vector is in the caller's forward view cone) */
int CBaseMonster_FInViewCone(CBaseMonster *self, const float *pOrigin)
{
    MakeVectors(self->pev->angles);
    float x = (xreal)pOrigin[0] - self->pev->origin[0], y = (xreal)pOrigin[1] - self->pev->origin[1];
    xreal flLen = sqrt((xreal)y * y + (xreal)x * x);
    if (flLen == 0) x = y = 0;
    else {
        flLen = 1 / flLen;
        x = x * flLen;
        y = y * flLen;
    }
    return (xreal)gpGlobals->v_forward[1] * y + (xreal)gpGlobals->v_forward[0] * x > self->m_flFieldOfView;
}

/* 155CA0: CBaseEntity_FVisible (returns true if a line can be traced from the caller's eyes to the target) */
int CBaseEntity_FVisible(CBaseEntity *self, CBaseEntity *pEntity)
{
    TraceResult tr;
    float vecLookerOrigin[3], vecTargetOrigin[3], tmp[3];
    if (pEntity->pev->flags & FL_NOTARGET) return FALSE;
    /* don't look through water */
    if ((self->pev->waterlevel != 3 && pEntity->pev->waterlevel == 3) || (self->pev->waterlevel == 3 && pEntity->pev->waterlevel == 0)) return FALSE;
    for (int i = 0; i < 3; i++) vecLookerOrigin[i] = (xreal)self->pev->view_ofs[i] + self->pev->origin[i];   /* look through the caller's 'eyes' */
    CopyVec(vecTargetOrigin, V_CBaseEntity_EyePosition(pEntity, tmp));
    g_engfuncs.pfnTraceLine(vecLookerOrigin, vecTargetOrigin, IGNORE_MONSTERS_GLASS, ENT(self->pev), &tr);
    return tr.flFraction == 1.0;   /* else line of sight is not established */
}

/* 155DA0: CBaseEntity_FVisibleVec (returns true if a line can be traced from the caller's eyes to the target vector) */
int CBaseEntity_FVisibleVec(CBaseEntity *self, const float *vecOrigin)
{
    TraceResult tr;
    float vecLookerOrigin[3], tmp[3];
    CopyVec(vecLookerOrigin, V_CBaseEntity_EyePosition(self, tmp));
    g_engfuncs.pfnTraceLine(vecLookerOrigin, vecOrigin, IGNORE_MONSTERS_GLASS, ENT(self->pev), &tr);
    return tr.flFraction == 1.0;
}

/* where the blood comes out: a bit in front of the hit */
static void BloodAt(CBaseEntity *self, float flDamage, const float *vecOrigin)
{
    int blood = V_CBaseEntity_BloodColor(self);
    if (blood != DONT_BLEED) UTIL_BloodDrips(vecOrigin, blood, flDamage);
}

/* 155E20: CBaseEntity_TraceAttack */
void CBaseEntity_TraceAttack(CBaseEntity *self, entvars_t *pevAttacker, float flDamage, float dirx, float diry, float dirz, TraceResult *ptr, int bitsDamageType)
{
    float vecOrigin[3] = { ptr->vecEndPos[0] - (xreal)dirx * 4, ptr->vecEndPos[1] - (xreal)diry * 4, ptr->vecEndPos[2] - (xreal)dirz * 4 };
    if (self->pev->takedamage == 0) return;
    AddMultiDamage(pevAttacker, self, flDamage, bitsDamageType);
    int blood = V_CBaseEntity_BloodColor(self);
    if (blood == DONT_BLEED) return;
    UTIL_BloodDrips(vecOrigin, blood, flDamage);   /* a little surface blood */
    V_CBaseEntity_TraceBleed(self, flDamage, dirx, diry, dirz, ptr, bitsDamageType);
}

/* 155F10: CBaseMonster_TraceAttack */
void CBaseMonster_TraceAttack(CBaseMonster *self, entvars_t *pevAttacker, float flDamage, float dirx, float diry, float dirz, TraceResult *ptr, int bitsDamageType)
{
    if (self->pev->takedamage == 0) return;
    self->m_LastHitGroup = ptr->iHitgroup;
    switch (ptr->iHitgroup) {
    case HITGROUP_SHIELD: flDamage = 0; break;
    case HITGROUP_HEAD: flDamage = (xreal)flDamage * 3; break;
    case HITGROUP_CHEST:
    case HITGROUP_STOMACH: flDamage = flDamage * 1.5; break;
    case HITGROUP_LEFTLEG:
    case HITGROUP_RIGHTLEG: flDamage = flDamage * 0.75; break;
    }
    float vecOrigin[3] = { ptr->vecEndPos[0] - (xreal)dirx * 4, ptr->vecEndPos[1] - (xreal)diry * 4, ptr->vecEndPos[2] - (xreal)dirz * 4 };
    AddMultiDamage(pevAttacker, (CBaseEntity *)self, flDamage, bitsDamageType);
    BloodAt((CBaseEntity *)self, flDamage, vecOrigin);
}

/* 156BA0: CBaseEntity_TraceBleed */
void CBaseEntity_TraceBleed(CBaseEntity *self, float flDamage, float dirx, float diry, float dirz, TraceResult *ptr, int bitsDamageType)
{
    if (V_CBaseEntity_BloodColor(self) == DONT_BLEED || flDamage == 0 || !(bitsDamageType & 0x8000C7)) return;   /* crush, bullet, slash, blast, club, mortar */
    /* make blood decal on the wall! */
    float flNoise = 0.3f;
    int cCount = 4;
    if (flDamage < 10) {
        flNoise = 0.1f;
        cCount = 1;
    } else if (flDamage < 25) {
        flNoise = 0.2f;
        cCount = 2;
    }
    for (int i = 0; i < cCount; i++) {
        TraceResult bloodTr;
        float vecTraceDir[3] = { -dirx, -diry, -dirz }, vecEnd[3];   /* trace in the opposite direction the shot came from (the direction the shot is going) */
        vecTraceDir[0] = (xreal)g_engfuncs.pfnRandomFloat(-flNoise, flNoise) + vecTraceDir[0];
        vecTraceDir[1] = (xreal)g_engfuncs.pfnRandomFloat(-flNoise, flNoise) + vecTraceDir[1];
        float z = ((xreal)g_engfuncs.pfnRandomFloat(-flNoise, flNoise) + vecTraceDir[2]) * -172, y = (xreal)vecTraceDir[1] * -172;
        vecEnd[0] = (xreal)vecTraceDir[0] * -172 + ptr->vecEndPos[0];
        vecEnd[1] = (xreal)y + ptr->vecEndPos[1];
        vecEnd[2] = (xreal)z + ptr->vecEndPos[2];
        UTIL_TraceLine(ptr->vecEndPos, vecEnd, TRUE, ENT(self->pev), &bloodTr);
        if (bloodTr.flFraction != 1.0 && g_engfuncs.pfnRandomLong(0, 2) == 0) UTIL_BloodDecalTrace(&bloodTr, V_CBaseEntity_BloodColor(self));
    }
}

/* 156DB0: CBaseMonster_BloodSplat */
void CBaseMonster_BloodSplat(const float *vecSrc, const float *vecDir, int HitLocation, int iVelocity)
{
    if (HitLocation != HITGROUP_HEAD) return;
    MESSAGE_BEGIN(MSG_PVS, SVC_TEMPENTITY, vecSrc, NULL);
    WRITE_BYTE(TE_BLOODSTREAM);
    for (int i = 0; i < 3; i++) WRITE_COORD(vecSrc[i]);
    for (int i = 0; i < 3; i++) WRITE_COORD(vecDir[i]);
    WRITE_BYTE(223);
    WRITE_BYTE(iVelocity + g_engfuncs.pfnRandomLong(0, 100));
    MESSAGE_END();
}
