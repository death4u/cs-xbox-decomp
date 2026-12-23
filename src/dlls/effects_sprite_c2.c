/* effects_sprite_c2.c - lasers, glows and sprites (decompiled from default.xbe; ReGameDLL effects.cpp) */
#include "effects_c2.h"

/* --- env_laser --- */
void CLaser_StrikeThink(CLaser *self);
GLOBAL(TYPEDESCRIPTION, CLaser_m_SaveData[3]);

/* 12D9E0: CLaser_Save */
int CLaser_Save(CLaser *self, void *save)
{
    if (!CBaseEntity_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CLaser", self, CLaser_m_SaveData, 3);
}

/* 12DA40: CLaser_Restore */
int CLaser_Restore(CLaser *self, void *restore)
{
    if (!CBaseEntity_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CLaser", self, CLaser_m_SaveData, 3);
}

/* 12DA70: CLaser_Spawn */
void CLaser_Spawn(CLaser *self)
{
    if (!self->pev->model) {
        self->m_pfnThink = CBaseEntity_SUB_Remove;
        return;
    }
    self->pev->solid = SOLID_NOT;
    V_CBaseEntity_Precache(self);
    self->m_pfnThink = CLaser_StrikeThink;
    self->pev->flags |= FL_CUSTOMENTITY;
    CBeam_PointsInit((CBeam *)self, self->pev->origin, self->pev->origin);

    if (!self->m_pSprite && self->m_iszSpriteName) self->m_pSprite = CSprite_SpriteCreate(STRING(self->m_iszSpriteName), self->pev->origin, TRUE);
    else self->m_pSprite = NULL;
    if (self->m_pSprite)
        CBaseEntity_SetTransparency(self->m_pSprite, kRenderGlow, (int)self->pev->rendercolor[0], (int)self->pev->rendercolor[1],
                                    (int)self->pev->rendercolor[2], (int)self->pev->renderamt, self->pev->renderfx);

    if (self->pev->targetname && !(self->pev->spawnflags & SF_BEAM_STARTON)) CLaser_TurnOff(self);
    else CLaser_TurnOn(self);
}

/* 12DBB0: CLaser_Precache */
void CLaser_Precache(CLaser *self)
{
    self->pev->modelindex = PRECACHE_MODEL(STRING(self->pev->model));
    if (self->m_iszSpriteName) PRECACHE_MODEL(STRING(self->m_iszSpriteName));
}

/* 12DC10: CLaser_KeyValue */
void CLaser_KeyValue(CLaser *self, KeyValueData *pkvd)
{
    pkvd->fHandled = TRUE;
    if (FStrEq(pkvd->szKeyName, "LaserTarget")) self->pev->message = ALLOC_STRING(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "width")) self->pev->scale = (int)atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "NoiseAmplitude")) self->pev->body = atoi(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "TextureScroll")) self->pev->animtime = atoi(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "texture")) self->pev->model = ALLOC_STRING(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "EndSprite")) self->m_iszSpriteName = ALLOC_STRING(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "framestart")) self->pev->frame = atoi(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "damage")) self->pev->dmg = atof(pkvd->szValue);
    else pkvd->fHandled = FALSE;
}

/* 12DDF0: CLaser_TurnOff */
void CLaser_TurnOff(CLaser *self)
{
    self->pev->effects |= EF_NODRAW;
    self->pev->nextthink = 0;
    if (self->m_pSprite) SpriteTurnOff(self->m_pSprite);
}

/* 12DE30: CLaser_TurnOn */
void CLaser_TurnOn(CLaser *self)
{
    self->pev->effects &= ~EF_NODRAW;
    if (self->m_pSprite) CSprite_TurnOn(self->m_pSprite);
    self->pev->dmgtime = gpGlobals->time;
    self->pev->nextthink = gpGlobals->time;
}

/* 12DE70: CLaser_Use */
void CLaser_Use(CLaser *self, void *activator, void *caller, int useType, float value)
{
    int active = !(self->pev->effects & EF_NODRAW);
    if (!ShouldToggle(useType, active)) return;
    if (active) CLaser_TurnOff(self);
    else CLaser_TurnOn(self);
}

/* 12DEC0: CLaser_FireAtPoint */
void CLaser_FireAtPoint(CLaser *self, TraceResult *tr)
{
    VectorCopy(tr->vecEndPos, self->pev->angles);       /* the end position */
    if (self->m_pSprite) SET_ORIGIN(ENT(((CBaseEntity *)self->m_pSprite)->pev), tr->vecEndPos);
    CBeam_BeamDamage((CBeam *)self, tr);
    CBeam_DoSparks((CBeam *)self, GetStartPos((CBeam *)self), tr->vecEndPos);
}

/* 12DF80: CLaser_StrikeThink */
void CLaser_StrikeThink(CLaser *self)
{
    TraceResult tr;
    CBaseEntity *end = RandomTargetname(STRING(self->pev->message));
    if (end) VectorCopy(end->pev->origin, self->m_firePosition);
    UTIL_TraceLine(self->pev->origin, self->m_firePosition, 0, NULL, &tr);
    CLaser_FireAtPoint(self, &tr);
    self->pev->nextthink = gpGlobals->time + 0.1;
}

/* --- env_glow --- */
GLOBAL(TYPEDESCRIPTION, CGlow_m_SaveData[2]);

/* 12E030: CGlow_Save */
int CGlow_Save(CGlow *self, void *save)
{
    if (!CBaseEntity_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CGlow", self, CGlow_m_SaveData, 2);
}

/* 12E090: CGlow_Restore */
int CGlow_Restore(CGlow *self, void *restore)
{
    if (!CBaseEntity_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CGlow", self, CGlow_m_SaveData, 2);
}

/* a point entity: no collision, no movement, first frame */
static inline void InitPointEntity(void *entity)
{
    CBaseEntity *self = entity;
    self->pev->solid = SOLID_NOT;
    self->pev->movetype = MOVETYPE_NONE;
    self->pev->effects = 0;
    self->pev->frame = 0;
}

/* 12E0C0: CGlow_Spawn */
void CGlow_Spawn(CGlow *self)
{
    InitPointEntity(self);
    PRECACHE_MODEL(STRING(self->pev->model));
    SET_MODEL(ENT(self->pev), STRING(self->pev->model));
    self->m_maxFrame = (xreal)g_engfuncs.pfnModelFrames(self->pev->modelindex) - 1;
    if (self->m_maxFrame > 1.0 && self->pev->framerate != 0) self->pev->nextthink = gpGlobals->time + 0.1;
    self->m_lastTime = gpGlobals->time;
}

/* 12E1D0: CGlow_Think */
void CGlow_Think(CGlow *self)
{
    if (self->m_maxFrame > 0)
        self->pev->frame = fmod(((xreal)gpGlobals->time - self->m_lastTime) * self->pev->framerate + self->pev->frame, self->m_maxFrame);
    self->pev->nextthink = gpGlobals->time + 0.1;
    self->m_lastTime = gpGlobals->time;
}

/* --- env_bombglow: the blinking light of a planted C4, beeping faster and faster --- */

/* 12E250: CBombGlow_Spawn */
void CBombGlow_Spawn(CBombGlow *self)
{
    InitPointEntity(self);
    self->pev->nextthink = gpGlobals->time + 0.05;
    self->pev->rendermode = kRenderGlow;
    VectorSet(self->pev->rendercolor, 255, 15, 15);
    self->pev->renderamt = 100;
    self->pev->renderfx = 0;
    self->m_flLastBeep = gpGlobals->time;
    self->m_tmBeepPeriod = 2;
    self->m_bSetModel = FALSE;
}

/* 12E300: CBombGlow_Think */
void CBombGlow_Think(CBombGlow *self)
{
    if (!self->m_bSetModel) {
        self->m_bSetModel = TRUE;
        PRECACHE_MODEL("sprites/flare1.spr");
        SET_MODEL(ENT(self->pev), "sprites/flare1.spr");
    }
    self->pev->effects |= EF_NODRAW;
    if ((xreal)self->m_tmBeepPeriod + self->m_flLastBeep < gpGlobals->time) {
        xreal period = self->m_tmBeepPeriod * 0.95;
        self->m_flLastBeep = gpGlobals->time;
        self->m_tmBeepPeriod = period;
        if (period < 0.1) self->m_tmBeepPeriod = 0.1f;
        self->pev->effects = 0;
        EMIT_SOUND(ENT(self->pev), CHAN_VOICE, "weapons/c4_beep1.wav", 1.0f, 1.0f);
    }
    self->pev->nextthink = gpGlobals->time + 0.05;
}

/* --- env_sprite --- */
GLOBAL(TYPEDESCRIPTION, CSprite_m_SaveData[2]);

/* 12E420: CSprite_Save */
int CSprite_Save(CSprite *self, void *save)
{
    if (!CBaseEntity_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CSprite", self, CSprite_m_SaveData, 2);
}

/* 12E480: CSprite_Restore */
int CSprite_Restore(CSprite *self, void *restore)
{
    if (!CBaseEntity_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CSprite", self, CSprite_m_SaveData, 2);
}

/* 12E4B0: CSprite_Spawn */
void CSprite_Spawn(CSprite *self)
{
    InitPointEntity(self);
    V_CBaseEntity_Precache(self);
    SET_MODEL(ENT(self->pev), STRING(self->pev->model));
    self->m_maxFrame = (xreal)g_engfuncs.pfnModelFrames(self->pev->modelindex) - 1;
    if (self->pev->targetname && !(self->pev->spawnflags & SF_SPRITE_STARTON)) SpriteTurnOff(self);
    else CSprite_TurnOn(self);

    /* Worldcraft only sets y rotation: copy it to z */
    if (self->pev->angles[1] != 0 && self->pev->angles[2] == 0) {
        self->pev->angles[2] = self->pev->angles[1];
        self->pev->angles[1] = 0;
    }
}

/* 12E5A0: CSprite_Restart */
void CSprite_Restart(CSprite *self)
{
    InitPointEntity(self);
    if (self->pev->targetname && !(self->pev->spawnflags & SF_SPRITE_STARTON)) SpriteTurnOff(self);
    else CSprite_TurnOn(self);
}

/* 12E600: CSprite_Precache */
void CSprite_Precache(CSprite *self)
{
    PRECACHE_MODEL(STRING(self->pev->model));
    if (self->pev->aiment) {            /* reset the attachment after a save/restore */
        edict_t *entity = self->pev->aiment;
        int attachment = self->pev->body;
        self->pev->skin = g_engfuncs.pfnIndexOfEdict(entity);
        self->pev->body = attachment;
        self->pev->aiment = entity;
        self->pev->movetype = MOVETYPE_FOLLOW;
    } else {
        self->pev->skin = 0;
        self->pev->body = 0;
    }
}

/* 12E6A0: CSprite_SpriteCreate */
CSprite *CSprite_SpriteCreate(const char *spriteName, const float *origin, int animate)
{
    CSprite *sprite = GetClassPtr_CSprite(NULL);
    sprite->pev->model = MAKE_STRING(spriteName);
    VectorCopy(origin, sprite->pev->origin);
    V_CBaseEntity_Spawn(sprite);
    sprite->pev->classname = MAKE_STRING("env_sprite");
    sprite->pev->solid = SOLID_NOT;
    sprite->pev->movetype = MOVETYPE_NOCLIP;
    if (animate) CSprite_TurnOn(sprite);
    return sprite;
}

/* 12E720: CSprite_AnimateThink */
void CSprite_AnimateThink(CSprite *self)
{
    CSprite_Animate(self, ((xreal)gpGlobals->time - self->m_lastTime) * self->pev->framerate);
    self->pev->nextthink = gpGlobals->time + 0.1;
    self->m_lastTime = gpGlobals->time;
}

/* 12E760: CSprite_Animate */
void CSprite_Animate(CSprite *self, float frames)
{
    self->pev->frame += frames;
    if (self->pev->frame > self->m_maxFrame) {
        if (self->pev->spawnflags & SF_SPRITE_ONCE) SpriteTurnOff(self);
        else if (self->m_maxFrame > 0) self->pev->frame = fmod(self->pev->frame, self->m_maxFrame);
    }
}

/* 12E7F0: CSprite_TurnOn */
void CSprite_TurnOn(void *sprite)
{
    CSprite *self = sprite;
    self->pev->effects = 0;
    if ((self->pev->framerate != 0 && self->m_maxFrame > 1.0) || self->pev->spawnflags & SF_SPRITE_ONCE) {
        self->m_pfnThink = CSprite_AnimateThink;
        self->pev->nextthink = gpGlobals->time;
        self->m_lastTime = gpGlobals->time;
    }
    self->pev->frame = 0;
}

/* 12E870: CSprite_Use */
void CSprite_Use(CSprite *self, void *activator, void *caller, int useType, float value)
{
    int on = self->pev->effects != EF_NODRAW;
    if (!ShouldToggle(useType, on)) return;
    if (on) SpriteTurnOff(self);
    else CSprite_TurnOn(self);
}
