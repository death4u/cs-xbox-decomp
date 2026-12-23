/* func_break_c2.c - breakable and pushable brushes (decompiled from default.xbe; ReGameDLL func_break.cpp).  The panes of
 * "fancy glass" (SF_BREAK_FANCY_GLASS) exist only in the Xbox game: the client draws the shards (events/create_glass.sc). */
#include "basedll_c22.h"

enum { matGlass, matWood, matMetal, matFlesh, matCinderBlock, matCeilingTile, matComputer, matUnbreakableGlass, matRocks, matLastMaterial = 10 };
enum { expRandom, expDirected };
#define SF_BREAK_TRIGGER_ONLY 1     /* may only be broken by trigger */
#define SF_BREAK_TOUCH 2            /* can be broken by a running player */
#define SF_BREAK_PRESSURE 4         /* can be broken by a player standing on it */
#define SF_BREAK_FANCY_GLASS 8
#define SF_PUSH_BREAKABLE 128
#define SF_BREAK_CROWBAR 256        /* instant break if hit with a crowbar */
#define MAX_FANCY_GLASS 40
#define FL_WORLDBRUSH 0x2000000
#define FL_FLOAT 0x8000
#define DMG_CRUSH 1
#define DMG_SLASH 4
#define DMG_CLUB 128
#define DMG_POISON 0x20000
#define SND_STOP 0x20
#define SVC_TEMPENTITY 23
#define TE_BREAKMODEL 108
#define FEV_GLOBAL 4
enum { BREAK_GLASS = 0x01, BREAK_METAL = 0x02, BREAK_FLESH = 0x04, BREAK_WOOD = 0x08, BREAK_CONCRETE = 0x40 };
enum { EVENT_BREAK_GLASS = 12, EVENT_BREAK_WOOD, EVENT_BREAK_METAL, EVENT_BREAK_FLESH, EVENT_BREAK_CONCRETE };   /* CBotManager::OnEvent */

GLOBAL(CBotManager *, TheBots);                          /* 552A8C */
GLOBAL(float, g_vecAttackDir[3]);                        /* 562304 */
GLOBAL(int, g_iFancyGlassCount);                         /* 542B54: panes on this map */
GLOBAL(globalvars_t *, g_pClientGlobals);                /* 552B94 */
extern void (*g_pfnAngleVectors)(const float *angles, float *forward, float *right, float *up);   /* 543148 */
GLOBAL(TYPEDESCRIPTION, CBreakable_m_SaveData[5]);       /* 380328 */
GLOBAL(TYPEDESCRIPTION, CPushable_m_SaveData[2]);        /* 3803C0 */
GLOBAL(void *, CBreakable_vtbl[]);                       /* 354C08 */
GLOBAL(void *, CPushable_vtbl[]);                        /* 354D08 */

long atol(const char *);
double sqrt(double);
void UTIL_PrecacheOther(const char *szClassname);
void UTIL_Ricochet(const float *position, float scale);
int UTIL_EntitiesInBox(CBaseEntity **pList, int listMax, const float *mins, const float *maxs, int flagMask);
void VectorAngles(const float *forward, float *angles);
void ExplosionCreate(const float *center, const float *angles, edict_t *pOwner, int magnitude, int doDamage, float flScale);
void CBaseDelay_SUB_UseTargets(void *self, void *pActivator, int useType, float value);
void CBaseEntity_TraceAttack(void *self, entvars_t *pevAttacker, float flDamage, float dirx, float diry, float dirz, TraceResult *ptr, int bitsDamageType);
int CLIENT_PrecacheEvent(int type, const char *psz);
void CLIENT_PlaybackEvent(int flags, edict_t *invoker, int eventindex, float delay, const float *origin, const float *angles, float f1, float f2, int i1, int i2, int b1, int b2);

void CBreakable_BreakTouch(CBreakable *self, CBaseEntity *pOther);
void CBreakable_Die(CBreakable *self);
void CBreakable_DamageSound(CBreakable *self);
void CPushable_Move(CPushable *self, CBaseEntity *pOther, int push);
void *GetClassPtr_CBreakable(entvars_t *pev);
void *GetClassPtr_CPushable(entvars_t *pev);

static const char *const pSpawnObjects[32] = {
    NULL, "item_battery", "item_healthkit", "weapon_9mmhandgun", "ammo_9mmclip", "weapon_9mmAR", "ammo_9mmAR", "ammo_ARgrenades",
    "weapon_shotgun", "ammo_buckshot", "weapon_crossbow", "ammo_crossbow", "weapon_357", "ammo_357", "weapon_rpg", "ammo_rpgclip",
    "ammo_gaussclip", "weapon_handgrenade", "weapon_tripmine", "weapon_satchel", "weapon_snark", "weapon_hornetgun", "weapon_usp", "weapon_glock18",
    "weapon_awp", "weapon_mp5n", "weapon_m249", "weapon_m3", "weapon_m4a1", "weapon_tmp", "weapon_g3sg1", "weapon_flashbang",
};
static const char *const pSoundsWood[] = { "debris/wood1.wav", "debris/wood2.wav", "debris/wood3.wav" };
static const char *const pSoundsFlesh[] = { "debris/flesh1.wav", "debris/flesh2.wav", "debris/flesh3.wav", "debris/flesh5.wav", "debris/flesh6.wav", "debris/flesh7.wav" };
static const char *const pSoundsMetal[] = { "debris/metal1.wav", "debris/metal2.wav", "debris/metal3.wav" };
static const char *const pSoundsConcrete[] = { "debris/concrete1.wav", "debris/concrete2.wav", "debris/concrete3.wav" };
static const char *const pSoundsGlass[] = { "debris/glass1.wav", "debris/glass2.wav", "debris/glass3.wav" };
static const char *const pSoundsPush[] = { "debris/pushbox1.wav", "debris/pushbox2.wav", "debris/pushbox3.wav" };

static inline xreal Length(const float *v) { return sqrt((xreal)v[0] * v[0] + (xreal)v[1] * v[1] + (xreal)v[2] * v[2]); }
static inline xreal LengthX(const xreal *v) { return sqrt(v[0] * v[0] + v[2] * v[2] + v[1] * v[1]); }
/* UTIL_MakeVectors; the callers read gpGlobals */
static void MakeVectors(const float *angles)
{
    globalvars_t *globals = g_bClientDllCall ? g_pClientGlobals : gpGlobals;
    g_pfnAngleVectors(angles, globals->v_forward, globals->v_right, globals->v_up);
}
static void PLAYBACK_EVENT_FULL(int flags, edict_t *invoker, int eventindex, float delay, const float *origin, const float *angles, float f1, float f2, int i1, int i2, int b1, int b2)
{
    if (g_bClientDllCall) CLIENT_PlaybackEvent(flags, invoker, eventindex, delay, origin, angles, f1, f2, i1, i2, b1, b2);
    else g_engfuncs.pfnPlaybackEvent(flags, invoker, eventindex, delay, origin, angles, f1, f2, i1, i2, b1, b2);
}

/* 163390: CBreakable_KeyValue */
void CBreakable_KeyValue(CBreakable *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "explosion")) {
        if (!stricmp(pkvd->szValue, "directed")) self->m_Explosion = expDirected;
        else if (!stricmp(pkvd->szValue, "random")) self->m_Explosion = expRandom;
        else self->m_Explosion = expRandom;
    } else if (FStrEq(pkvd->szKeyName, "material")) {
        int i = atol(pkvd->szValue);
        self->m_Material = i < 0 || i >= matLastMaterial ? matWood : i;     /* 0:glass, 1:metal, 2:flesh, 3:wood */
    } else if (FStrEq(pkvd->szKeyName, "deadmodel") || FStrEq(pkvd->szKeyName, "shards")) {
    } else if (FStrEq(pkvd->szKeyName, "gibmodel")) {
        self->m_iszGibModel = g_engfuncs.pfnAllocString(pkvd->szValue);
    } else if (FStrEq(pkvd->szKeyName, "spawnobject")) {
        int object = atol(pkvd->szValue);
        if (object > 0 && object < 32) self->m_iszSpawnObject = MAKE_STRING(pSpawnObjects[object]);
    } else if (FStrEq(pkvd->szKeyName, "explodemagnitude")) {
        self->pev->impulse = atol(pkvd->szValue);
    } else if (!FStrEq(pkvd->szKeyName, "lip")) {
        CBaseDelay_KeyValue(self, pkvd);
        return;
    }
    pkvd->fHandled = TRUE;
}

/* 163560: func_breakable */
void func_breakable(entvars_t *pev) { GetClassPtr_CBreakable(pev); }

/* 163570: CBreakable_Save */
int CBreakable_Save(CBreakable *self, void *save)
{
    if (!CBaseEntity_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CBreakable", self, CBreakable_m_SaveData, 5);
}

/* 1635D0: CBreakable_Restore */
int CBreakable_Restore(CBreakable *self, void *restore)
{
    if (!CBaseEntity_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CBreakable", self, CBreakable_m_SaveData, 5);
}

static inline void Construct(CBreakable *self, void **vtbl)
{
    self->vtbl = vtbl;
    self->m_bAllowed = TRUE;
    VectorClear(self->m_xBC);
    self->m_x128 = 1;
    self->m_x12C = -1;
    self->m_idShard = 0;
    self->m_bBroken = FALSE;
}

/* 163600: CBreakable_CBreakable */
void CBreakable_CBreakable(CBreakable *self) { Construct(self, CBreakable_vtbl); }

/* what Spawn and Restart have in common at their end */
static void SetTouch(CBreakable *self)
{
    SET_MODEL(ENT(self->pev), STRING(self->pev->model));        /* set size and link into the world */
    self->m_pfnTouch = CBreakable_BreakTouch;
    if (self->pev->spawnflags & SF_BREAK_TRIGGER_ONLY) self->m_pfnTouch = NULL;     /* only break on trigger */
    /* flag unbreakable glass as "worldbrush" so it will block ALL tracelines */
    if (self->m_Material == matUnbreakableGlass && self->pev->rendermode != kRenderNormal) self->pev->flags |= FL_WORLDBRUSH;
}

/* 163650: CBreakable_Spawn */
void CBreakable_Spawn(CBreakable *self)
{
    self->pev->spawnflags |= SF_BREAK_FANCY_GLASS;
    if (g_iFancyGlassCount + 1 > MAX_FANCY_GLASS && self->pev->spawnflags & SF_BREAK_FANCY_GLASS) {
        self->m_bAllowed = FALSE;
        g_engfuncs.pfnAlertMessage(at_console, "Too Many fancy glass!\n");
    }
    if (!self->m_bAllowed) {
        self->m_pfnThink = CBaseEntity_SUB_Remove;
        self->pev->nextthink = gpGlobals->time + 1;
        return;
    }
    V_CBaseEntity_Precache(self);
    self->pev->takedamage = self->pev->spawnflags & SF_BREAK_TRIGGER_ONLY ? 0 : 1;
    self->m_flHealth = self->pev->health;
    self->pev->solid = SOLID_BSP;
    self->pev->movetype = MOVETYPE_PUSH;
    self->m_angle = self->pev->angles[1];
    self->pev->angles[1] = 0;
    /* HACK: matGlass can receive decals, we need the client to know about this */
    if (self->m_Material == matGlass) self->pev->playerclass = 1;
    if (self->pev->spawnflags & SF_BREAK_FANCY_GLASS) self->m_iGlassId = g_iFancyGlassCount++;
    self->m_x11C = 0;
    SetTouch(self);
}

/* 1637B0: CBreakable_Restart */
void CBreakable_Restart(CBreakable *self)
{
    self->pev->solid = SOLID_BSP;
    self->pev->movetype = MOVETYPE_PUSH;
    self->pev->deadflag = DEAD_NO;
    self->pev->takedamage = self->pev->spawnflags & SF_BREAK_TRIGGER_ONLY ? 0 : 1;
    self->pev->deadflag = DEAD_NO;
    self->pev->health = self->m_flHealth;
    self->pev->effects &= ~EF_NODRAW;
    self->m_bBroken = FALSE;
    self->m_angle = self->pev->angles[1];
    self->pev->angles[1] = 0;
    if (self->pev->spawnflags & SF_BREAK_FANCY_GLASS) {
        self->m_x11C = 0;
        VectorCopy(g_vecZero, self->m_vecShatterOffset);
    }
    SetTouch(self);
}

/* 1638C0: CBreakable_MaterialSoundList */
const char *const *CBreakable_MaterialSoundList(int precacheMaterial, int *soundCount)
{
    switch (precacheMaterial) {
    case matWood: *soundCount = 3; return pSoundsWood;
    case matFlesh: *soundCount = 6; return pSoundsFlesh;
    case matGlass:
    case matComputer:
    case matUnbreakableGlass: *soundCount = 3; return pSoundsGlass;
    case matMetal: *soundCount = 3; return pSoundsMetal;
    case matCinderBlock:
    case matRocks: *soundCount = 3; return pSoundsConcrete;
    default: *soundCount = 0; return NULL;
    }
}

/* 163940: CBreakable_MaterialSoundPrecache */
void CBreakable_MaterialSoundPrecache(int precacheMaterial)
{
    int soundCount = 0;
    const char *const *pSoundList = CBreakable_MaterialSoundList(precacheMaterial, &soundCount);
    for (int i = 0; i < soundCount; i++) PRECACHE_SOUND(pSoundList[i]);
}

/* 163990: CBreakable_MaterialSoundRandom */
void CBreakable_MaterialSoundRandom(edict_t *pEdict, int soundMaterial, float volume)
{
    int soundCount = 0;
    const char *const *pSoundList = CBreakable_MaterialSoundList(soundMaterial, &soundCount);
    if (soundCount) EMIT_SOUND(pEdict, CHAN_BODY, pSoundList[g_engfuncs.pfnRandomLong(0, soundCount - 1)], volume, 1.0f);
}

/* 1639F0: CBreakable_Precache */
void CBreakable_Precache(CBreakable *self)
{
    const char *pGibName = NULL;
    switch (self->m_Material) {
    case matWood:
        pGibName = "models/woodgibs.mdl";
        PRECACHE_SOUND("debris/bustcrate1.wav");
        PRECACHE_SOUND("debris/bustcrate2.wav");
        break;
    case matFlesh:
        pGibName = "models/fleshgibs.mdl";
        PRECACHE_SOUND("debris/bustflesh1.wav");
        PRECACHE_SOUND("debris/bustflesh2.wav");
        break;
    case matComputer:
        PRECACHE_SOUND("buttons/spark5.wav");
        PRECACHE_SOUND("buttons/spark6.wav");
        pGibName = "models/computergibs.mdl";
        PRECACHE_SOUND("debris/bustmetal1.wav");
        PRECACHE_SOUND("debris/bustmetal2.wav");
        break;
    case matGlass:
    case matUnbreakableGlass:
        pGibName = "models/glassgibs.mdl";
        PRECACHE_SOUND("debris/bustglass1.wav");
        PRECACHE_SOUND("debris/bustglass2.wav");
        break;
    case matMetal:
        pGibName = "models/metalplategibs.mdl";
        PRECACHE_SOUND("debris/bustmetal1.wav");
        PRECACHE_SOUND("debris/bustmetal2.wav");
        break;
    case matCinderBlock:
        pGibName = "models/cindergibs.mdl";
        PRECACHE_SOUND("debris/bustconcrete1.wav");
        PRECACHE_SOUND("debris/bustconcrete2.wav");
        break;
    case matRocks:
        pGibName = "models/rockgibs.mdl";
        PRECACHE_SOUND("debris/bustconcrete1.wav");
        PRECACHE_SOUND("debris/bustconcrete2.wav");
        break;
    case matCeilingTile:
        pGibName = "models/ceilinggibs.mdl";
        PRECACHE_SOUND("debris/bustceiling.wav");
        break;
    }
    CBreakable_MaterialSoundPrecache(self->m_Material);
    if (self->m_iszGibModel) pGibName = STRING(self->m_iszGibModel);
    self->m_idShard = PRECACHE_MODEL(pGibName);
    self->m_usCreateGlass = g_bClientDllCall ? CLIENT_PrecacheEvent(1, "events/create_glass.sc") : g_engfuncs.pfnPrecacheEvent(1, "events/create_glass.sc");
    /* precache the spawn item's data */
    if (self->m_iszSpawnObject) UTIL_PrecacheOther(STRING(self->m_iszSpawnObject));
}

/* 163C40: CBreakable_DamageSound (play the shard sound when the entity takes damage) */
void CBreakable_DamageSound(CBreakable *self)
{
    int material = self->m_Material;
    int pitch = g_engfuncs.pfnRandomLong(0, 2) ? 100 : 95 + g_engfuncs.pfnRandomLong(0, 34);
    float fvol = g_engfuncs.pfnRandomFloat(0.75f, 1.0f);
    const char *rgpsz[6];
    int i;

    if (material == matComputer && g_engfuncs.pfnRandomLong(0, 1)) material = matMetal;
    switch (material) {
    case matGlass:
    case matComputer:
    case matUnbreakableGlass:
        rgpsz[0] = "debris/glass1.wav";
        rgpsz[1] = "debris/glass2.wav";
        rgpsz[2] = "debris/glass3.wav";
        i = 3;
        break;
    case matWood:
        rgpsz[0] = "debris/wood1.wav";
        rgpsz[1] = "debris/wood2.wav";
        rgpsz[2] = "debris/wood3.wav";
        i = 3;
        break;
    case matMetal:
        rgpsz[0] = "debris/metal1.wav";
        rgpsz[1] = "debris/metal3.wav";
        rgpsz[2] = "debris/metal2.wav";
        i = 2;
        break;
    case matFlesh:
        rgpsz[0] = "debris/flesh1.wav";
        rgpsz[1] = "debris/flesh2.wav";
        rgpsz[2] = "debris/flesh3.wav";
        rgpsz[3] = "debris/flesh5.wav";
        rgpsz[4] = "debris/flesh6.wav";
        rgpsz[5] = "debris/flesh7.wav";
        i = 6;
        break;
    case matCinderBlock:
    case matRocks:
        rgpsz[0] = "debris/concrete1.wav";
        rgpsz[1] = "debris/concrete2.wav";
        rgpsz[2] = "debris/concrete3.wav";
        i = 3;
        break;
    default:            /* matCeilingTile: no sound */
        return;
    }
    EMIT_SOUND_DYN(rgpsz[g_engfuncs.pfnRandomLong(0, i - 1)], ENT(self->pev), CHAN_VOICE, fvol, ATTN_NORM, 0, pitch);
}

/* it is not solid for damage and invisible from now on, and falls to pieces in the direction in which it faced */
static void BreakForward(CBreakable *self)
{
    self->pev->angles[1] = self->m_angle;
    MakeVectors(self->pev->angles);
    VectorCopy(gpGlobals->v_forward, g_vecAttackDir);
    self->pev->takedamage = 0;
    self->pev->deadflag = DEAD_DEAD;
    self->pev->effects = EF_NODRAW;
    CBreakable_Die(self);
}

/* 163DE0: CBreakable_BreakTouch */
void CBreakable_BreakTouch(CBreakable *self, CBaseEntity *pOther)
{
    entvars_t *pevToucher = pOther->pev;
    /* only players can break these right now */
    if (!V_CBaseEntity_IsPlayer(pOther) || self->m_Material == matUnbreakableGlass) {
        if (self->pev->rendermode == kRenderNormal || !FStrEq(STRING(pOther->pev->classname), "grenade")) return;
        BreakForward(self);                 /* a grenade flies through glass */
    }
    if (self->pev->spawnflags & SF_BREAK_TOUCH) {               /* can be broken when run into */
        float flDamage = Length(pevToucher->velocity) * 0.01;
        if (flDamage >= self->pev->health) {
            self->m_pfnTouch = NULL;
            V_CBaseEntity_TakeDamage(self, pevToucher, pevToucher, flDamage, DMG_CRUSH);
            /* do a little damage to player if we broke glass or computer */
            V_CBaseEntity_TakeDamage(pOther, self->pev, self->pev, flDamage * 0.25f, DMG_SLASH);
        }
    }
    if (self->pev->spawnflags & SF_BREAK_PRESSURE && (xreal)self->pev->maxs[2] - 2 <= pevToucher->absmin[2]) {   /* can be broken when stood upon */
        CBreakable_DamageSound(self);       /* play creaking sound here */
        self->m_pfnThink = CBreakable_Die;
        self->m_pfnTouch = NULL;
        if (self->m_flDelay == 0) self->m_flDelay = 0.1f;       /* !!!BUGBUG - why doesn't zero delay work? */
        self->pev->nextthink = (xreal)self->pev->ltime + self->m_flDelay;
    }
}

/* 163FC0: CBreakable_Use */
void CBreakable_Use(CBreakable *self, void *pActivator, void *pCaller, int useType, float value)
{
    if (self->m_Material != matUnbreakableGlass) BreakForward(self);
}

/* 164070: CBreakable_TraceAttack */
void CBreakable_TraceAttack(CBreakable *self, entvars_t *pevAttacker, float flDamage, float dirx, float diry, float dirz, TraceResult *ptr, int bitsDamageType)
{
    /* random spark if this is a 'computer' object */
    if (g_engfuncs.pfnRandomLong(0, 1)) {
        if (self->m_Material == matComputer) {
            UTIL_Sparks(ptr->vecEndPos);
            float flVolume = g_engfuncs.pfnRandomFloat(0.7f, 1.0f);     /* random volume range */
            switch (g_engfuncs.pfnRandomLong(0, 1)) {
            case 0: EMIT_SOUND(ENT(self->pev), CHAN_VOICE, "buttons/spark5.wav", flVolume, ATTN_NORM); break;
            case 1: EMIT_SOUND(ENT(self->pev), CHAN_VOICE, "buttons/spark6.wav", flVolume, ATTN_NORM); break;
            }
        } else if (self->m_Material == matUnbreakableGlass)
            UTIL_Ricochet(ptr->vecEndPos, g_engfuncs.pfnRandomFloat(0.5f, 1.5f));
    }
    /* where a pane of glass was hit: Die needs it */
    VectorCopy(ptr->vecPlaneNormal, self->m_vecHitNormal);
    VectorCopy(ptr->vecEndPos, self->m_vecHitPos);
    VectorSet(self->m_vecHitDir, dirx, diry, dirz);
    CBaseEntity_TraceAttack(self, pevAttacker, flDamage, dirx, diry, dirz, ptr, bitsDamageType);
}

/* 1641C0: CBreakable_TakeDamage (special takedamage for func_breakable: allows it to break in the direction of the damage) */
int CBreakable_TakeDamage(CBreakable *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType)
{
    entvars_t *pev = self->pev;
    vec3_t vecTemp;
    if (self->m_bBroken) return 1;
    for (int i = 0; i < 3; i++) vecTemp[i] = pevInflictor->origin[i] - ((xreal)pev->size[i] * 0.5f + pev->absmin[i]);
    /* if a client hit the breakable with a crowbar, and breakable is crowbar-sensitive, break it now */
    if (pevAttacker == pevInflictor && pevAttacker->flags & FL_CLIENT && pev->spawnflags & SF_BREAK_CROWBAR && bitsDamageType & DMG_CLUB)
        flDamage = pev->health;
    if (self->m_Material == matUnbreakableGlass) return 0;
    /* breakables take double damage from the crowbar, and little from poison */
    if (bitsDamageType & DMG_CLUB) flDamage = (xreal)flDamage + flDamage;
    if (bitsDamageType & DMG_POISON) flDamage = flDamage * 0.1;
    /* this global is still used for glass and other non-monster killables, along with decals */
    vec3_t dir;
    VectorCopy(Vector_Normalize(vecTemp, dir), g_vecAttackDir);
    self->pev->health = (xreal)self->pev->health - flDamage;        /* do the damage */
    if (self->pev->health <= 0) {
        self->pev->takedamage = 0;
        self->pev->deadflag = DEAD_DEAD;
        self->pev->effects = EF_NODRAW;
        CBreakable_Die(self);
        if (self->m_flDelay == 0) self->m_flDelay = 0.1f;
        self->pev->nextthink = (xreal)self->pev->ltime + self->m_flDelay;
        return 0;
    }
    /* make a shard noise each time func breakable is hit; don't play shard noise if cbreakable actually died */
    CBreakable_DamageSound(self);
    return 1;
}

/* the position of a point of the pane, given as an offset from its corner: the parts along the width and the height.
 * offset: from the corner to the point, length L; right: the direction of the width */
static float SplitOffset(const xreal *offset, const xreal *right, float *across)
{
    float length = LengthX(offset);
    xreal dot = offset[0] * right[0] + offset[2] * right[2] + offset[1] * right[1];
    *across = dot / (LengthX(right) * length) * length;
    return sqrt((xreal)length * length - (xreal)*across * *across);
}

/* 1643B0: CBreakable_ShatterGlass (Xbox: break the pane where it was hit; the client event makes the shards) */
void CBreakable_ShatterGlass(CBreakable *self)
{
    vec3_t angles, anglesCopy, forward, right, up;
    xreal side[3], offset[3];
    const float *normal = self->m_vecGlassNormal, *corner = self->m_vecGlassCorner1, *hit = self->m_vecHitPos;
    VectorAngles(normal, angles);
    VectorCopy(angles, anglesCopy);
    g_engfuncs.pfnAngleVectors(anglesCopy, forward, right, up);
    /* move the point of the hit into the plane of the pane */
    xreal distance = 0;
    for (int i = 0; i < 3; i++) {
        side[i] = (xreal)right[i] + corner[i] - corner[i];
        distance += ((xreal)hit[i] - corner[i]) * normal[i];
    }
    xreal depth = (distance < 0 ? -distance : distance) / Length(normal);
    for (int i = 0; i < 3; i++) offset[i] = forward[i] * depth + hit[i] - corner[i];
    float across, along = SplitOffset(offset, side, &across);

    int force = (int)g_engfuncs.pfnRandomFloat(10, 15);
    if (self->m_vecShatterOffset[0] == g_vecZero[0] && self->m_vecShatterOffset[1] == g_vecZero[1] && self->m_vecShatterOffset[2] == g_vecZero[2]) {
        self->m_vecShatterOffset[0] = across;
        self->m_vecShatterOffset[1] = along;
    }
    PLAYBACK_EVENT_FULL(FEV_GLOBAL, NULL, self->m_usCreateGlass, 0, self->m_vecShatterOffset, g_vecAttackDir, across, along, self->m_iGlassId, force, TRUE, FALSE);
}

/* from the corner that is one unit to the right of mins (seen along dir) to maxs */
static void OffsetToFarCorner(entvars_t *pev, const float *dir, xreal *diagonal)
{
    vec3_t angles, anglesCopy, forward, right, up, corner;
    VectorAngles(dir, angles);
    VectorCopy(angles, anglesCopy);
    g_engfuncs.pfnAngleVectors(anglesCopy, forward, right, up);
    for (int i = 0; i < 3; i++) {
        corner[i] = (xreal)right[i] + pev->mins[i];
        diagonal[i] = (xreal)pev->maxs[i] - corner[i];
    }
}

/* 164630: CBreakable_CreateGlass (Xbox: tell the clients the size and place of a pane of glass that faces along dir) */
void CBreakable_CreateGlass(CBreakable *self, float dirx, float diry, float dirz)
{
    vec3_t dir = { dirx, diry, dirz }, reverse = { -dirx, -diry, -dirz };
    vec3_t normal, angles, anglesCopy, forward, right, up, corner1, corner2;
    xreal side[3], diagonal[3];
    /* which side of the pane is in front? */
    vec3_t diagonal1;
    OffsetToFarCorner(self->pev, dir, diagonal);
    for (int i = 0; i < 3; i++) diagonal1[i] = diagonal[i];
    OffsetToFarCorner(self->pev, reverse, diagonal);
    xreal squared1 = (xreal)diagonal1[2] * diagonal1[2] + (xreal)diagonal1[1] * diagonal1[1] + (xreal)diagonal1[0] * diagonal1[0];
    xreal squared2 = diagonal[0] * diagonal[0] + diagonal[2] * diagonal[2] + diagonal[1] * diagonal[1];
    VectorCopy(squared1 > squared2 ? reverse : dir, normal);
    VectorAngles(normal, angles);
    VectorCopy(angles, anglesCopy);
    g_engfuncs.pfnAngleVectors(anglesCopy, forward, right, up);

    entvars_t *pev = self->pev;
    VectorCopy(pev->mins, corner1);
    xreal thickness = 0;
    for (int i = 0; i < 3; i++) thickness += ((xreal)pev->maxs[i] - pev->mins[i]) * normal[i];
    thickness = (thickness < 0 ? -thickness : thickness) / Length(normal);
    /* the opposite corner in the front plane */
    for (int i = 0; i < 3; i++) corner2[i] = forward[i] * thickness + pev->maxs[i];
    for (int i = 0; i < 3; i++) diagonal[i] = (xreal)corner2[i] - corner1[i];
    for (int i = 0; i < 3; i++) side[i] = (xreal)corner1[i] + right[i] - corner1[i];
    float width, height = SplitOffset(diagonal, side, &width);
    VectorCopy(normal, self->m_vecGlassNormal);
    VectorCopy(corner1, self->m_vecGlassCorner1);
    VectorCopy(corner2, self->m_vecGlassCorner2);
    PLAYBACK_EVENT_FULL(FEV_GLOBAL, NULL, self->m_usCreateGlass, 0, corner1, normal, width, height, self->m_iGlassId, 0, FALSE, FALSE);
}

/* one of the two sounds of a breaking material */
static void BreakSound(CBreakable *self, const char *sound1, const char *sound2, float fvol, int pitch)
{
    switch (g_engfuncs.pfnRandomLong(0, 1)) {
    case 0: EMIT_SOUND_DYN(sound1, ENT(self->pev), CHAN_VOICE, fvol, ATTN_NORM, 0, pitch); break;
    case 1: EMIT_SOUND_DYN(sound2, ENT(self->pev), CHAN_VOICE, fvol, ATTN_NORM, 0, pitch); break;
    }
}

/* 164B40: CBreakable_Die */
void CBreakable_Die(CBreakable *self)
{
    char cFlag = 0;
    if (self->m_bBroken) return;
    int pitch = 95 + g_engfuncs.pfnRandomLong(0, 29);
    if (pitch > 97 && pitch < 103) pitch = 100;
    float health = self->pev->health < 0 ? -self->pev->health : self->pev->health;
    /* the more negative pev->health, the louder the sound should be */
    float fvol = g_engfuncs.pfnRandomFloat(0.85f, 1.0f) + health * 0.01;
    if (fvol > 1.0) fvol = 1;

    switch (self->m_Material) {
    case matGlass:
        BreakSound(self, "debris/bustglass1.wav", "debris/bustglass2.wav", fvol, pitch);
        cFlag = BREAK_GLASS;
        V_CBotManager_OnEvent(TheBots, EVENT_BREAK_GLASS, self, NULL);
        break;
    case matWood:
        BreakSound(self, "debris/bustcrate1.wav", "debris/bustcrate2.wav", fvol, pitch);
        cFlag = BREAK_WOOD;
        V_CBotManager_OnEvent(TheBots, EVENT_BREAK_WOOD, self, NULL);
        break;
    case matMetal:
    case matComputer:
        BreakSound(self, "debris/bustmetal1.wav", "debris/bustmetal2.wav", fvol, pitch);
        cFlag = BREAK_METAL;
        V_CBotManager_OnEvent(TheBots, EVENT_BREAK_METAL, self, NULL);
        break;
    case matFlesh:
        BreakSound(self, "debris/bustflesh1.wav", "debris/bustflesh2.wav", fvol, pitch);
        cFlag = BREAK_FLESH;
        V_CBotManager_OnEvent(TheBots, EVENT_BREAK_FLESH, self, NULL);
        break;
    case matCinderBlock:
    case matRocks:
        BreakSound(self, "debris/bustconcrete1.wav", "debris/bustconcrete2.wav", fvol, pitch);
        cFlag = BREAK_CONCRETE;
        V_CBotManager_OnEvent(TheBots, EVENT_BREAK_CONCRETE, self, NULL);
        break;
    case matCeilingTile:
        EMIT_SOUND_DYN("debris/bustceiling.wav", ENT(self->pev), CHAN_VOICE, fvol, ATTN_NORM, 0, pitch);
        break;
    }

    vec3_t vecVelocity;
    for (int i = 0; i < 3; i++) vecVelocity[i] = self->m_Explosion == expDirected ? (xreal)g_vecAttackDir[i] * 200 : 0;
    if (self->pev->spawnflags & SF_BREAK_FANCY_GLASS) {
        if (self->m_Material == matGlass) {
            if (Length(self->m_vecHitNormal) < 0.0000001) {     /* it was not shot: a pane facing each axis */
                CBreakable_CreateGlass(self, 0, 1, 0);
                CBreakable_CreateGlass(self, 1, 0, 0);
            } else
                CBreakable_CreateGlass(self, self->m_vecHitNormal[0], self->m_vecHitNormal[1], self->m_vecHitNormal[2]);
            CBreakable_ShatterGlass(self);
        }
    } else if (self->m_idShard) {
        vec3_t vecSpot;     /* shard origin */
        for (int i = 0; i < 3; i++) vecSpot[i] = ((xreal)self->pev->mins[i] + self->pev->maxs[i]) * 0.5f + self->pev->origin[i];
        MESSAGE_BEGIN(MSG_PVS, SVC_TEMPENTITY, vecSpot, NULL);
        WRITE_BYTE(TE_BREAKMODEL);
        for (int i = 0; i < 3; i++) WRITE_COORD(vecSpot[i]);            /* position */
        for (int i = 0; i < 3; i++) WRITE_COORD(self->pev->size[i]);    /* size */
        for (int i = 0; i < 3; i++) WRITE_COORD(vecVelocity[i]);        /* velocity */
        WRITE_BYTE(10);                 /* randomization */
        WRITE_SHORT(self->m_idShard);   /* model id# */
        WRITE_BYTE(0);                  /* # of shards: let the client decide */
        WRITE_BYTE(25);                 /* duration: 2.5 seconds */
        WRITE_BYTE(cFlag);              /* flags */
        MESSAGE_END();
    }

    /* build a box above the entity that looks like an 8 pixel high sheet; whoever stands in it starts to fall */
    vec3_t mins, maxs;
    CBaseEntity *pList[256];
    VectorCopy(self->pev->absmin, mins);
    VectorCopy(self->pev->absmax, maxs);
    mins[2] = self->pev->absmax[2];
    maxs[2] = (xreal)maxs[2] + 8;
    int count = UTIL_EntitiesInBox(pList, 256, mins, maxs, FL_ONGROUND);
    for (int i = 0; i < count; i++) {
        pList[i]->pev->flags &= ~FL_ONGROUND;
        pList[i]->pev->groundentity = NULL;
    }

    /* don't fire something that could fire myself */
    self->pev->solid = SOLID_NOT;
    CBaseDelay_SUB_UseTargets(self, NULL, USE_TOGGLE, 0);
    self->m_pfnThink = NULL;
    self->pev->nextthink = self->pev->ltime + 0.1;
    if (self->m_iszSpawnObject) {
        vec3_t vecSpot;             /* VecBModelOrigin */
        for (int i = 0; i < 3; i++) vecSpot[i] = (xreal)self->pev->size[i] * 0.5f + self->pev->absmin[i];
        CBaseEntity_Create(STRING(self->m_iszSpawnObject), vecSpot, self->pev->angles, ENT(self->pev));
    }
    if (self->pev->impulse > 0) {   /* ExplosionMagnitude */
        vec3_t center;
        ExplosionCreate(V_CBaseEntity_Center(self, center), self->pev->angles, ENT(self->pev), self->pev->impulse, TRUE, 1.0f);
    }
    self->m_bBroken = TRUE;
}

/* 165230: ObjectCaps_ContinuousUse (CPushable; FCAP_CONTINUOUS_USE) */
int ObjectCaps_ContinuousUse(CBaseEntity *self) { return FCAP_CONTINUOUS_USE; }

/* 165240: CPushable_Save */
int CPushable_Save(CPushable *self, void *save)
{
    if (!CBreakable_Save((CBreakable *)self, save)) return 0;
    return CSave_WriteFields(save, "CPushable", self, CPushable_m_SaveData, 2);
}

/* 165270: CPushable_Restore */
int CPushable_Restore(CPushable *self, void *restore)
{
    if (!CBreakable_Restore((CBreakable *)self, restore)) return 0;
    return CRestore_ReadFields(restore, "CPushable", self, CPushable_m_SaveData, 2);
}

/* 1652C0: func_pushable */
void func_pushable(entvars_t *pev) { GetClassPtr_CPushable(pev); }

/* 1652D0: CPushable_Spawn */
void CPushable_Spawn(CPushable *self)
{
    if (self->pev->spawnflags & SF_PUSH_BREAKABLE) CBreakable_Spawn((CBreakable *)self);
    else V_CBaseEntity_Precache(self);
    self->pev->movetype = MOVETYPE_PUSHSTEP;
    self->pev->solid = SOLID_BBOX;
    SET_MODEL(ENT(self->pev), STRING(self->pev->model));
    if (self->pev->friction > 399) self->pev->friction = 399;
    self->m_maxSpeed = 400 - (xreal)self->pev->friction;
    self->pev->flags |= FL_FLOAT;
    self->pev->friction = 0;
    self->pev->origin[2] = (xreal)self->pev->origin[2] + 1;     /* pick up off of the floor */
    SET_ORIGIN(ENT(self->pev), self->pev->origin);
    /* multiply by area of the box's cross-section (assume 1000 units^3 standard volume) */
    self->pev->skin = (int)(((xreal)self->pev->maxs[0] - self->pev->mins[0]) * ((xreal)self->pev->maxs[1] - self->pev->mins[1]) * self->pev->skin * 0.0005);
    self->m_soundTime = 0;
}

/* 165400: CPushable_Precache */
void CPushable_Precache(CPushable *self)
{
    for (int i = 0; i < 3; i++) PRECACHE_SOUND(pSoundsPush[i]);
    if (self->pev->spawnflags & SF_PUSH_BREAKABLE) CBreakable_Precache((CBreakable *)self);
}

/* 165450: CPushable_KeyValue */
void CPushable_KeyValue(CPushable *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "size")) {
        int bbox = atol(pkvd->szValue);
        pkvd->fHandled = TRUE;
        switch (bbox) {
        case 0: g_engfuncs.pfnSetSize(ENT(self->pev), (vec3_t){ -8, -8, -8 }, (vec3_t){ 8, 8, 8 }); break;            /* point */
        case 2: g_engfuncs.pfnSetSize(ENT(self->pev), (vec3_t){ -32, -32, -36 }, (vec3_t){ 32, 32, 64 }); break;      /* big */
        case 3: g_engfuncs.pfnSetSize(ENT(self->pev), (vec3_t){ -16, -16, -18 }, (vec3_t){ 16, 16, 32 }); break;      /* player duck */
        default: g_engfuncs.pfnSetSize(ENT(self->pev), (vec3_t){ -16, -16, -36 }, (vec3_t){ 16, 16, 36 }); break;     /* player */
        }
    } else if (FStrEq(pkvd->szKeyName, "buoyancy")) {
        self->pev->skin = (int)atof(pkvd->szValue);
        pkvd->fHandled = TRUE;
    } else
        CBreakable_KeyValue((CBreakable *)self, pkvd);
}

/* 165650: CPushable_Use (pull the pushable) */
void CPushable_Use(CPushable *self, CBaseEntity *pActivator, void *pCaller, int useType, float value)
{
    if (!pActivator || !V_CBaseEntity_IsPlayer(pActivator)) {
        if (self->pev->spawnflags & SF_PUSH_BREAKABLE) CBreakable_Use((CBreakable *)self, pActivator, pCaller, useType, value);
        return;
    }
    const float *v = pActivator->pev->velocity;
    if (v[0] != g_vecZero[0] || v[1] != g_vecZero[1] || v[2] != g_vecZero[2]) CPushable_Move(self, pActivator, FALSE);
}

/* 1656C0: CPushable_Touch */
void CPushable_Touch(CPushable *self, CBaseEntity *pOther)
{
    if (FStrEq(STRING(pOther->pev->classname), "worldspawn")) return;
    CPushable_Move(self, pOther, TRUE);
}

/* 165700: CPushable_Move */
void CPushable_Move(CPushable *self, CBaseEntity *pOther, int push)
{
    entvars_t *pevToucher = pOther->pev;
    int playerTouch = FALSE;
    /* is entity standing on this pushable? */
    if (pevToucher->flags & FL_ONGROUND && pevToucher->groundentity && VARS(pevToucher->groundentity) == self->pev) {
        /* only push if floating */
        if (self->pev->waterlevel > 0) self->pev->velocity[2] = pevToucher->velocity[2] * 0.1 + self->pev->velocity[2];
        return;
    }
    float factor;
    if (V_CBaseEntity_IsPlayer(pOther)) {
        if (push && !(pevToucher->button & (IN_FORWARD | IN_USE))) return;      /* don't push unless the player is pushing forward and NOT use (pull) */
        playerTouch = TRUE;
        if (pevToucher->flags & FL_ONGROUND) factor = 1;
        else {                      /* don't push away from jumping/falling players unless in water */
            if (self->pev->waterlevel < 1) return;
            factor = 0.1f;
        }
    } else
        factor = 0.25f;

    self->pev->velocity[0] = (xreal)factor * pevToucher->velocity[0] + self->pev->velocity[0];
    self->pev->velocity[1] = (xreal)factor * pevToucher->velocity[1] + self->pev->velocity[1];
    entvars_t *pev = self->pev;
    xreal length = sqrt((xreal)pev->velocity[0] * pev->velocity[0] + (xreal)pev->velocity[1] * pev->velocity[1]);
    if (push && length > self->m_maxSpeed) {
        pev->velocity[0] = 1 / length * self->m_maxSpeed * pev->velocity[0];
        pev->velocity[1] = 1 / length * self->m_maxSpeed * pev->velocity[1];
    }
    if (!playerTouch) return;
    pevToucher->velocity[0] = self->pev->velocity[0];
    pevToucher->velocity[1] = self->pev->velocity[1];
    if ((xreal)gpGlobals->time - self->m_soundTime > 0.7) {
        self->m_soundTime = gpGlobals->time;
        if (length > 0 && self->pev->flags & FL_ONGROUND) {
            self->m_lastSound = g_engfuncs.pfnRandomLong(0, 2);
            EMIT_SOUND(ENT(self->pev), CHAN_WEAPON, pSoundsPush[self->m_lastSound], 0.5f, ATTN_NORM);
        } else
            EMIT_SOUND_DYN(pSoundsPush[self->m_lastSound], ENT(self->pev), CHAN_WEAPON, 0, 0, SND_STOP, 100);
    }
}

/* 1658F0: CPushable_TakeDamage */
int CPushable_TakeDamage(CPushable *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType)
{
    if (self->pev->spawnflags & SF_PUSH_BREAKABLE) return CBreakable_TakeDamage((CBreakable *)self, pevInflictor, pevAttacker, flDamage, bitsDamageType);
    return 1;
}

/* 1659B0: CPushable_CPushable */
void CPushable_CPushable(CPushable *self) { Construct((CBreakable *)self, CPushable_vtbl); }

/* GetClassPtr<T> of a class with a constructor */
static void *GetClassPtr_Constructed(entvars_t *pev, int size, void (*constructor)(void *))
{
    if (!pev) {
        edict_t *ed = g_engfuncs.pfnCreateEntity();
        if (ed) pev = VARS(ed);
    }
    edict_t *ed = ENT(pev);
    if (ed && ed->pvPrivateData) return ed->pvPrivateData;
    CBaseEntity *entity = g_engfuncs.pfnPvAllocEntPrivateData(ed, size);
    if (entity) constructor(entity);
    entity->pev = pev;
    return entity;
}

/* 165910: GetClassPtr_CBreakable */
void *GetClassPtr_CBreakable(entvars_t *pev) { return GetClassPtr_Constructed(pev, 0x134, (void (*)(void *))CBreakable_CBreakable); }

/* 165960: GetClassPtr_CPushable */
void *GetClassPtr_CPushable(entvars_t *pev) { return GetClassPtr_Constructed(pev, 0x140, (void (*)(void *))CPushable_CPushable); }

/* 1651D0: CBreakable_DamageDecal (agent p4) - glass cracks; bullet-proof glass; else CBaseEntity's (inlined) */
int CBreakable_DamageDecal(CBreakable *self, int bitsDamageType)
{
    if (self->m_Material == 0)                                        /* matGlass */
        return 25 + g_engfuncs.pfnRandomLong(0, 2);                   /* DECAL_GLASSBREAK1..3 */
    if (self->m_Material == 7) return 35;                             /* matUnbreakableGlass: DECAL_BPROOF1 */
    if (self->pev->rendermode == 4) return -1;                        /* kRenderTransAlpha */
    if (self->pev->rendermode != 0) return 35;                        /* DECAL_BPROOF1 */
    return g_engfuncs.pfnRandomLong(3, 4);                            /* DECAL_GUNSHOT4 or 5 */
}
