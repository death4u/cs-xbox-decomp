/* effects_beam_c2.c - bubbles, beams and lightning (decompiled from default.xbe; ReGameDLL effects.cpp) */
#include "effects_c2.h"

/* --- env_bubbles --- */
#define SF_BUBBLES_STARTOFF 0x0001
void CBubbling_FizzThink(CBubbling *self);
GLOBAL(TYPEDESCRIPTION, CBubbling_m_SaveData[3]);

/* 12BB60: CBubbling_Save */
int CBubbling_Save(CBubbling *self, void *save)
{
    if (!CBaseEntity_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CBubbling", self, CBubbling_m_SaveData, 3);
}

/* 12BBC0: CBubbling_Restore */
int CBubbling_Restore(CBubbling *self, void *restore)
{
    if (!CBaseEntity_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CBubbling", self, CBubbling_m_SaveData, 3);
}

/* 12BBF0: CBubbling_Spawn */
void CBubbling_Spawn(CBubbling *self)
{
    V_CBaseEntity_Precache(self);
    SET_MODEL(ENT(self->pev), STRING(self->pev->model));
    self->pev->solid = SOLID_NOT;
    self->pev->renderamt = 0;
    self->pev->rendermode = kRenderTransTexture;

    /* the client reads the current's speed from the render colour */
    int speed = (int)(self->pev->speed > 0 ? (xreal)self->pev->speed : -(xreal)self->pev->speed);
    self->pev->rendercolor[0] = speed >> 8;
    self->pev->rendercolor[1] = speed & 255;
    self->pev->rendercolor[2] = self->pev->speed < 0 ? 1 : 0;

    if (!(self->pev->spawnflags & SF_BUBBLES_STARTOFF)) {
        self->m_pfnThink = CBubbling_FizzThink;
        self->pev->nextthink = gpGlobals->time + 2.0;
        self->m_state = 1;
    } else
        self->m_state = 0;
}

/* 12BD00: CBubbling_Precache */
void CBubbling_Precache(CBubbling *self) { self->m_bubbleModel = PRECACHE_MODEL("sprites/bubble.spr"); }

/* 12BD30: CBubbling_Use */
void CBubbling_Use(CBubbling *self, void *activator, void *caller, int useType, float value)
{
    if (ShouldToggle(useType, self->m_state)) self->m_state = !self->m_state;
    if (self->m_state) {
        self->m_pfnThink = CBubbling_FizzThink;
        self->pev->nextthink = gpGlobals->time + 0.1;
    } else {
        self->m_pfnThink = NULL;
        self->pev->nextthink = 0;
    }
}

/* 12BDA0: CBubbling_KeyValue */
void CBubbling_KeyValue(CBubbling *self, KeyValueData *pkvd)
{
    pkvd->fHandled = TRUE;
    if (FStrEq(pkvd->szKeyName, "density")) self->m_density = atoi(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "frequency")) self->m_frequency = atoi(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "current")) self->pev->speed = atoi(pkvd->szValue);
    else pkvd->fHandled = FALSE;
}

/* 12BE60: CBubbling_FizzThink */
void CBubbling_FizzThink(CBubbling *self)
{
    vec3_t center;
    MESSAGE_BEGIN(MSG_PAS, SVC_TEMPENTITY, VecBModelOrigin(self->pev, center), NULL);
    WRITE_BYTE(TE_FIZZ);
    WRITE_SHORT((short)g_engfuncs.pfnIndexOfEdict(ENT(self->pev)));
    WRITE_SHORT((short)self->m_bubbleModel);
    WRITE_BYTE(self->m_density);
    MESSAGE_END();
    if (self->m_frequency > 19) self->pev->nextthink = gpGlobals->time + 0.5;
    else self->pev->nextthink = gpGlobals->time + 2.5 - self->m_frequency * (xreal)0.1;
}

/* --- CBeam: type and flags are packed into rendermode, the two entities into sequence and skin --- */

/* 12B9E0: CBeam_ObjectCaps */
int CBeam_ObjectCaps(CBeam *self) { return self->pev->spawnflags & SF_BEAM_TEMPORARY ? FCAP_DONT_SAVE : 0; }

/* CBeam::GetStartPos */
static inline float *GetStartPos(CBeam *self)
{
    if (BeamType(self) == BEAM_ENTS) return g_engfuncs.pfnPEntityOfEntIndex(self->pev->sequence & 0xFFF)->v.origin;
    return self->pev->origin;
}

/* 12C0C0: CBeam_GetEndPos */
float *CBeam_GetEndPos(CBeam *self)
{
    if (BeamType(self) != BEAM_POINTS && BeamType(self) != BEAM_HOSE) {
        edict_t *ed = g_engfuncs.pfnPEntityOfEntIndex(self->pev->skin & 0xFFF);
        if (ed) return ed->v.origin;
    }
    return self->pev->angles;
}

/* 12BA50: CBeam_Center */
float *CBeam_Center(CBeam *self, float *result)
{
    float *end = CBeam_GetEndPos(self), *start = GetStartPos(self);
    for (int i = 0; i < 3; i++) result[i] = ((xreal)start[i] + end[i]) * 0.5;
    return result;
}

/* 12BB10: CBeam_BeamDamageInstant */
void CBeam_BeamDamageInstant(CBeam *self, TraceResult *ptr, float damage)
{
    self->pev->dmg = damage;
    self->pev->dmgtime = gpGlobals->time - 1;
    CBeam_BeamDamage(self, ptr);
}

/* 12BA00: CBaseEntity_SetTransparency (also CSprite, CGlow) */
void CBaseEntity_SetTransparency(void *entity, int rendermode, int r, int g, int b, int a, int fx)
{
    CBaseEntity *self = entity;
    self->pev->rendermode = rendermode;
    self->pev->rendercolor[0] = r;
    self->pev->rendercolor[1] = g;
    self->pev->rendercolor[2] = b;
    self->pev->renderamt = a;
    self->pev->renderfx = fx;
}

/* 12BF80: CBeam_Spawn */
void CBeam_Spawn(CBeam *self)
{
    self->pev->solid = SOLID_NOT;       /* remove the model and collisions */
    V_CBaseEntity_Precache(self);
}

/* 12BFA0: CBeam_Precache */
void CBeam_Precache(CBeam *self)
{
    if (self->pev->owner) CBeam_SetStartEntity(self, g_engfuncs.pfnIndexOfEdict(self->pev->owner));
    if (self->pev->aiment) CBeam_SetEndEntity(self, g_engfuncs.pfnIndexOfEdict(self->pev->aiment));
}

/* 12C040: CBeam_SetStartEntity */
void CBeam_SetStartEntity(CBeam *self, int entityIndex)
{
    self->pev->sequence = (entityIndex & 0xFFF) | (self->pev->sequence & 0xF000) << 12;
    self->pev->owner = g_engfuncs.pfnPEntityOfEntIndex(entityIndex);
}

/* 12C080: CBeam_SetEndEntity */
void CBeam_SetEndEntity(CBeam *self, int entityIndex)
{
    self->pev->skin = (entityIndex & 0xFFF) | (self->pev->skin & 0xF000) << 12;
    self->pev->aiment = g_engfuncs.pfnPEntityOfEntIndex(entityIndex);
}

/* 12C100: CBeam_BeamInit */
void CBeam_BeamInit(CBeam *self, const char *spriteName, int width)
{
    self->pev->flags |= FL_CUSTOMENTITY;
    VectorSet(self->pev->rendercolor, 255, 255, 255);
    self->pev->renderamt = 255;         /* brightness */
    self->pev->body = 0;                /* noise */
    self->pev->frame = 0;
    self->pev->animtime = 0;            /* scroll rate */
    self->pev->model = MAKE_STRING(spriteName);
    self->pev->modelindex = PRECACHE_MODEL(spriteName);
    self->pev->scale = width;
    self->pev->skin = 0;
    self->pev->sequence = 0;
    self->pev->rendermode = 0;
}

/* 12C1C0: CBeam_PointsInit */
void CBeam_PointsInit(CBeam *self, const float *start, const float *end)
{
    SetBeamType(self, BEAM_POINTS);
    VectorCopy(start, self->pev->origin);
    VectorCopy(end, self->pev->angles);
    self->pev->sequence &= 0xFFF;       /* no attachments */
    self->pev->skin &= 0xFFF;
    CBeam_RelinkBeam(self);
}

/* 12C230: CBeam_RelinkBeam (give the beam the box around its end points) */
void CBeam_RelinkBeam(CBeam *self)
{
    const float *start = GetStartPos(self), *end = CBeam_GetEndPos(self);
    entvars_t *pev = self->pev;
    for (int i = 0; i < 3; i++) pev->mins[i] = start[i] < end[i] ? start[i] : end[i];
    for (int i = 0; i < 3; i++) pev->maxs[i] = start[i] > end[i] ? start[i] : end[i];
    for (int i = 0; i < 3; i++) pev->mins[i] -= pev->origin[i];
    for (int i = 0; i < 3; i++) pev->maxs[i] -= pev->origin[i];
    g_engfuncs.pfnSetSize(ENT(pev), pev->mins, pev->maxs);
    SET_ORIGIN(ENT(pev), pev->origin);
}

/* 12C430: RandomTargetname (one of the entities with this name) */
CBaseEntity *RandomTargetname(const char *name)
{
    CBaseEntity *entity = NULL, *newEntity = NULL;
    int total = 0;
    for (;;) {
        edict_t *ed = g_engfuncs.pfnFindEntityByString(newEntity ? ENT(newEntity->pev) : NULL, "targetname", name);
        newEntity = ENT_IS_NULL(ed) ? NULL : ed->pvPrivateData;
        if (!newEntity) return entity;
        if (g_engfuncs.pfnRandomLong(0, total++) < 1) entity = newEntity;
    }
}

/* 12C4A0: CBeam_DoSparks */
void CBeam_DoSparks(CBeam *self, const float *start, const float *end)
{
    if (self->pev->spawnflags & SF_BEAM_SPARKSTART) UTIL_Sparks(start);
    if (self->pev->spawnflags & SF_BEAM_SPARKEND) UTIL_Sparks(end);
}

/* 12CEE0: CBeam_BeamDamage */
void CBeam_BeamDamage(CBeam *self, TraceResult *ptr)
{
    CBeam_RelinkBeam(self);
    if (ptr->flFraction != 1.0 && ptr->pHit) {
        CBaseEntity *hit = ptr->pHit->pvPrivateData;
        if (hit) {
            vec3_t diff, dir;
            ClearMultiDamage();
            for (int i = 0; i < 3; i++) diff[i] = ptr->vecEndPos[i] - self->pev->origin[i];
            Vector_Normalize(diff, dir);
            V_CBaseEntity_TraceAttack(hit, self->pev, ((xreal)gpGlobals->time - self->pev->dmgtime) * self->pev->dmg, dir[0], dir[1], dir[2], ptr, DMG_ENERGYBEAM);
            ApplyMultiDamage(self->pev, self->pev);
            if (self->pev->spawnflags & SF_BEAM_DECALS && V_CBaseEntity_IsBSPModel(hit))
                UTIL_DecalTrace(ptr, 28 + g_engfuncs.pfnRandomLong(0, 4));      /* DECAL_BIGSHOT1 */
        }
    }
    self->pev->dmgtime = gpGlobals->time;
}

/* --- env_beam, env_lightning --- */
GLOBAL(TYPEDESCRIPTION, CLightning_m_SaveData[13]);

/* 12C4F0: CLightning_Save */
int CLightning_Save(CLightning *self, void *save)
{
    if (!CBaseEntity_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CLightning", self, CLightning_m_SaveData, 13);
}

/* 12C550: CLightning_Restore */
int CLightning_Restore(CLightning *self, void *restore)
{
    if (!CBaseEntity_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CLightning", self, CLightning_m_SaveData, 13);
}

/* 12C580: CLightning_Spawn */
void CLightning_Spawn(CLightning *self)
{
    if (!self->m_iszSpriteName) {
        self->m_pfnThink = CBaseEntity_SUB_Remove;
        return;
    }
    self->pev->solid = SOLID_NOT;
    V_CBaseEntity_Precache(self);
    self->pev->dmgtime = gpGlobals->time;

    if (self->m_life == 0 && !(self->pev->spawnflags & SF_BEAM_RING)) {     /* server side beam */
        self->m_pfnThink = NULL;
        if (self->pev->dmg > 0) {
            self->m_pfnThink = CLightning_DamageThink;
            self->pev->nextthink = gpGlobals->time + 0.1;
        }
        if (self->pev->targetname) {
            if (!(self->pev->spawnflags & SF_BEAM_STARTON)) {
                self->pev->effects = EF_NODRAW;
                self->m_active = 0;
                self->pev->nextthink = 0;
            } else
                self->m_active = 1;
            self->m_pfnUse = CLightning_ToggleUse;
        }
    } else {
        self->m_active = 0;
        if (self->pev->targetname) self->m_pfnUse = CLightning_StrikeUse;
        if (!self->pev->targetname || self->pev->spawnflags & SF_BEAM_STARTON) {
            self->m_pfnThink = CLightning_StrikeThink;
            self->pev->nextthink = gpGlobals->time + 1.0;
        }
    }
}

/* 12C6A0: CLightning_Precache */
void CLightning_Precache(CLightning *self)
{
    self->m_spriteTexture = PRECACHE_MODEL(STRING(self->m_iszSpriteName));
    CBeam_Precache((CBeam *)self);
}

/* 12C6F0: CLightning_Activate */
void CLightning_Activate(CLightning *self)
{
    if (self->m_life == 0 && !(self->pev->spawnflags & SF_BEAM_RING)) CLightning_BeamUpdateVars(self);
}

/* 12C720: CLightning_KeyValue */
void CLightning_KeyValue(CLightning *self, KeyValueData *pkvd)
{
    pkvd->fHandled = TRUE;
    if (FStrEq(pkvd->szKeyName, "LightningStart")) self->m_iszStartEntity = ALLOC_STRING(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "LightningEnd")) self->m_iszEndEntity = ALLOC_STRING(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "life")) self->m_life = atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "BoltWidth")) self->m_boltWidth = atoi(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "NoiseAmplitude")) self->m_noiseAmplitude = atoi(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "TextureScroll")) self->m_speed = atoi(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "StrikeTime")) self->m_restrike = atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "texture")) self->m_iszSpriteName = ALLOC_STRING(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "framestart")) self->m_frameStart = atoi(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "Radius")) self->m_radius = atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "damage")) self->pev->dmg = atof(pkvd->szValue);
    else pkvd->fHandled = FALSE;
}

/* 12C960: CLightning_ToggleUse */
void CLightning_ToggleUse(CLightning *self, void *activator, void *caller, int useType, float value)
{
    if (!ShouldToggle(useType, self->m_active)) return;
    if (self->m_active) {
        self->m_active = 0;
        self->pev->effects |= EF_NODRAW;
        self->pev->nextthink = 0;
    } else {
        self->m_active = 1;
        self->pev->effects &= ~EF_NODRAW;
        const float *start = GetStartPos((CBeam *)self);
        CBeam_DoSparks((CBeam *)self, start, CBeam_GetEndPos((CBeam *)self));
        if (self->pev->dmg > 0) {
            self->pev->nextthink = gpGlobals->time;
            self->pev->dmgtime = gpGlobals->time;
        }
    }
}

/* 12CA70: CLightning_StrikeUse */
void CLightning_StrikeUse(CLightning *self, void *activator, void *caller, int useType, float value)
{
    if (!ShouldToggle(useType, self->m_active)) return;
    if (self->m_active) {
        self->m_active = 0;
        self->m_pfnThink = NULL;
    } else {
        self->m_pfnThink = CLightning_StrikeThink;
        self->pev->nextthink = gpGlobals->time + 0.1;
    }
    if (!(self->pev->spawnflags & SF_BEAM_TOGGLE)) self->m_pfnUse = NULL;
}

/* 12CAE0: IsPointEntity */
int IsPointEntity(CBaseEntity *entity)
{
    if (!entity->pev->modelindex) return 1;
    const char *name = STRING(entity->pev->classname);
    return FStrEq(name, "info_target") || FStrEq(name, "info_landmark") || FStrEq(name, "path_corner");
}

static void WriteOrigin(const float *origin)
{
    for (int i = 0; i < 3; i++) WRITE_COORD(origin[i]);
}

/* the look of the beam, common to all beam messages */
static void WriteBeamStyle(CLightning *self)
{
    WRITE_SHORT(self->m_spriteTexture);
    WRITE_BYTE(self->m_frameStart);
    WRITE_BYTE((int)self->pev->framerate);
    WRITE_BYTE((int)(self->m_life * 10.0));
    WRITE_BYTE(self->m_boltWidth);
    WRITE_BYTE(self->m_noiseAmplitude);
    WRITE_BYTE((int)self->pev->rendercolor[0]);
    WRITE_BYTE((int)self->pev->rendercolor[1]);
    WRITE_BYTE((int)self->pev->rendercolor[2]);
    WRITE_BYTE((int)self->pev->renderamt);
    WRITE_BYTE(self->m_speed);
}

/* 12CB30: CLightning_StrikeThink */
void CLightning_StrikeThink(CLightning *self)
{
    if (self->m_life != 0) {
        if (self->pev->spawnflags & SF_BEAM_RANDOM)
            self->pev->nextthink = (xreal)g_engfuncs.pfnRandomFloat(0, self->m_restrike) + self->m_life + gpGlobals->time;
        else
            self->pev->nextthink = (xreal)self->m_restrike + self->m_life + gpGlobals->time;
    }
    self->m_active = 1;

    if (!self->m_iszEndEntity) {
        if (!self->m_iszStartEntity) {
            CLightning_RandomArea(self);
            return;
        }
        CBaseEntity *start = RandomTargetname(STRING(self->m_iszStartEntity));
        if (start) CLightning_RandomPoint(self, start->pev->origin);
        else g_engfuncs.pfnAlertMessage(at_console, "env_beam: unknown entity \"%s\"\n", STRING(self->m_iszStartEntity));
        return;
    }

    CBaseEntity *start = RandomTargetname(STRING(self->m_iszStartEntity));
    CBaseEntity *end = RandomTargetname(STRING(self->m_iszEndEntity));
    if (!start || !end) return;
    if ((IsPointEntity(start) || IsPointEntity(end)) && self->pev->spawnflags & SF_BEAM_RING) return;   /* rings need two real entities */

    MESSAGE_BEGIN(MSG_BROADCAST, SVC_TEMPENTITY, NULL, NULL);
    if (IsPointEntity(start) || IsPointEntity(end)) {
        if (!IsPointEntity(end)) {      /* the point goes last */
            CBaseEntity *swap = start;
            start = end;
            end = swap;
        }
        if (!IsPointEntity(start)) {
            WRITE_BYTE(TE_BEAMENTPOINT);
            WRITE_SHORT(ENTINDEX_short(start));
            WriteOrigin(end->pev->origin);
        } else {
            WRITE_BYTE(TE_BEAMPOINTS);
            WriteOrigin(start->pev->origin);
            WriteOrigin(end->pev->origin);
        }
    } else {
        WRITE_BYTE(self->pev->spawnflags & SF_BEAM_RING ? TE_BEAMRING : TE_BEAMENTS);
        WRITE_SHORT(ENTINDEX_short(start));
        WRITE_SHORT(ENTINDEX_short(end));
    }
    WriteBeamStyle(self);
    MESSAGE_END();

    CBeam_DoSparks((CBeam *)self, start->pev->origin, end->pev->origin);
    if (self->pev->dmg > 0) {
        TraceResult tr;
        UTIL_TraceLine(start->pev->origin, end->pev->origin, 0, NULL, &tr);
        CBeam_BeamDamageInstant((CBeam *)self, &tr, self->pev->dmg);
    }
}

/* 12CFF0: CLightning_DamageThink */
void CLightning_DamageThink(CLightning *self)
{
    TraceResult tr;
    self->pev->nextthink = gpGlobals->time + 0.1;
    const float *end = CBeam_GetEndPos((CBeam *)self), *start = GetStartPos((CBeam *)self);
    UTIL_TraceLine(start, end, 0, NULL, &tr);
    CBeam_BeamDamage((CBeam *)self, &tr);
}

/* 12D0D0: CLightning_Zap */
void CLightning_Zap(CLightning *self, const float *src, const float *dest)
{
    MESSAGE_BEGIN(MSG_BROADCAST, SVC_TEMPENTITY, NULL, NULL);
    WRITE_BYTE(TE_BEAMPOINTS);
    WriteOrigin(src);
    WriteOrigin(dest);
    WriteBeamStyle(self);
    MESSAGE_END();
    CBeam_DoSparks((CBeam *)self, src, dest);
}

static void RandomVector(float *v)
{
    for (int i = 2; i >= 0; i--) v[i] = RandomFloat(-1, 1);     /* z first, as the original's compiler did */
}
static void PointAlong(const float *src, const float *dir, float radius, float *result)
{
    float y = dir[1] * radius, z = dir[2] * radius;
    result[0] = (xreal)dir[0] * radius + src[0];
    result[1] = src[1] + y;
    result[2] = src[2] + z;
}
static xreal Distance(const float *a, const float *b)
{
    xreal d[3];
    for (int i = 0; i < 3; i++) d[i] = (xreal)a[i] - b[i];
    return sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
}

/* 12D220: CLightning_RandomArea (a bolt between two walls near the entity) */
void CLightning_RandomArea(CLightning *self)
{
    for (int i = 0; i < 10; i++) {
        vec3_t src, dir1, dir2, random, end;
        TraceResult tr1, tr2;
        VectorCopy(self->pev->origin, src);
        RandomVector(random);
        Vector_Normalize(random, dir1);
        PointAlong(src, dir1, self->m_radius, end);
        UTIL_TraceLine(src, end, 1, ENT(self->pev), &tr1);
        if (tr1.flFraction == 1.0) continue;

        do RandomVector(random);
        while ((xreal)dir1[0] * random[0] + (xreal)dir1[1] * random[1] + (xreal)dir1[2] * random[2] > 0);
        Vector_Normalize(random, dir2);
        PointAlong(src, dir2, self->m_radius, end);
        UTIL_TraceLine(src, end, 1, ENT(self->pev), &tr2);
        if (tr2.flFraction == 1.0) continue;

        if (Distance(tr1.vecEndPos, tr2.vecEndPos) < self->m_radius * 0.1) continue;
        UTIL_TraceLine(tr1.vecEndPos, tr2.vecEndPos, 1, ENT(self->pev), &tr2);
        if (tr2.flFraction != 1.0) continue;
        CLightning_Zap(self, tr1.vecEndPos, tr2.vecEndPos);
        return;
    }
}

/* 12D5B0: CLightning_RandomPoint (a bolt from a point to a wall near it) */
void CLightning_RandomPoint(CLightning *self, const float *src)
{
    for (int i = 0; i < 10; i++) {
        vec3_t random, dir, end;
        TraceResult tr;
        RandomVector(random);
        Vector_Normalize(random, dir);
        PointAlong(src, dir, self->m_radius, end);
        UTIL_TraceLine(src, end, 1, ENT(self->pev), &tr);
        if (Distance(tr.vecEndPos, src) < self->m_radius * 0.1 || tr.flFraction == 1.0) continue;
        CLightning_Zap(self, src, tr.vecEndPos);
        return;
    }
}

/* 12D720: CLightning_BeamUpdateVars */
void CLightning_BeamUpdateVars(CLightning *self)
{
    edict_t *start = g_engfuncs.pfnFindEntityByString(NULL, "targetname", STRING(self->m_iszStartEntity));
    edict_t *end = g_engfuncs.pfnFindEntityByString(NULL, "targetname", STRING(self->m_iszEndEntity));
    int pointStart = IsPointEntity(Instance(start)), pointEnd = IsPointEntity(Instance(end));

    self->pev->skin = 0;
    self->pev->sequence = 0;
    self->pev->rendermode = 0;
    self->pev->flags |= FL_CUSTOMENTITY;
    self->pev->model = self->m_iszSpriteName;
    self->pev->modelindex = self->m_spriteTexture;

    int beamType = BEAM_ENTS;
    if (pointStart || pointEnd) {
        if (!pointStart) {              /* one point entity must be the start */
            edict_t *swap = start;
            start = end;
            end = swap;
            pointEnd = FALSE;
        }
        beamType = pointEnd ? BEAM_POINTS : BEAM_ENTPOINT;
    }
    SetBeamType((CBeam *)self, beamType);
    if (beamType == BEAM_POINTS || beamType == BEAM_ENTPOINT || beamType == BEAM_HOSE) {
        VectorCopy(start->v.origin, self->pev->origin);
        if (beamType == BEAM_POINTS || beamType == BEAM_HOSE) VectorCopy(end->v.origin, self->pev->angles);
        else CBeam_SetEndEntity((CBeam *)self, g_engfuncs.pfnIndexOfEdict(end));
    } else {
        CBeam_SetStartEntity((CBeam *)self, g_engfuncs.pfnIndexOfEdict(start));
        CBeam_SetEndEntity((CBeam *)self, g_engfuncs.pfnIndexOfEdict(end));
    }
    CBeam_RelinkBeam((CBeam *)self);

    self->pev->scale = self->m_boltWidth;
    self->pev->body = self->m_noiseAmplitude;
    self->pev->frame = self->m_frameStart;
    self->pev->animtime = self->m_speed;
    if (self->pev->spawnflags & SF_BEAM_SHADEIN) SetBeamFlags((CBeam *)self, BEAM_FSHADEIN);
    else if (self->pev->spawnflags & SF_BEAM_SHADEOUT) SetBeamFlags((CBeam *)self, BEAM_FSHADEOUT);
}
