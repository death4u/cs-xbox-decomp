/* player_gait_c2.c - CBasePlayer: the leg animation the server keeps for hit boxes, corpses, user preferences, armour checks (decompiled
 * from default.xbe; ReGameDLL player.cpp) */
#include "player_c2.h"
typedef struct { char id[0xA4]; int numseq, seqindex; } studiohdr_gait_t;                /* the part of studiohdr_t used here */
typedef struct { char label[32]; float fps; char skip[0x14]; int numframes; char skip2[0x10]; float linearmovement[3]; char rest[0x58]; } mstudioseqdesc_gait_t;
_Static_assert(sizeof(mstudioseqdesc_gait_t) == 0xB0 && __builtin_offsetof(mstudioseqdesc_gait_t, linearmovement) == 0x4C, "mstudioseqdesc_t");
#define M_1_PI_D 0.31830988618379067
int atol(const char *s);
double fmod(double x, double y);
double atan2(double y, double x);

static xreal FrameTime01(void)
{
    xreal dt = gpGlobals->frametime;
    if (dt < 0) dt = 0;
    if (dt > 1) dt = 1;
    return dt;
}

/* 125060: CBasePlayer_StudioEstimateGait: speed and direction of the legs from the way the player moved */
void CBasePlayer_StudioEstimateGait(CBasePlayer *self)
{
    float dt = FrameTime01();
    if (dt == 0) {
        self->m_flGaitMovement = 0;
        return;
    }
    entvars_t *pev = self->pev;
    float est_velocity[3];
    for (int i = 0; i < 3; i++) est_velocity[i] = pev->origin[i] - self->m_prevgaitorigin[i];
    for (int i = 0; i < 3; i++) self->m_prevgaitorigin[i] = pev->origin[i];
    xreal length = __builtin_sqrtl((xreal)est_velocity[2] * est_velocity[2] + (xreal)est_velocity[1] * est_velocity[1] + (xreal)est_velocity[0] * est_velocity[0]);
    self->m_flGaitMovement = length;
    if (dt <= 0 || length / dt < 5) {
        self->m_flGaitMovement = 0;
    } else if (est_velocity[1] != 0 || est_velocity[0] != 0) {
        xreal yaw = (xreal)atan2(est_velocity[1], est_velocity[0]) * 180 * M_1_PI_D;
        self->m_flGaityaw = yaw;
        if (yaw > 180) self->m_flGaityaw = 180;
        if (self->m_flGaityaw < -180) self->m_flGaityaw = -180;
        return;
    }

    /* standing: the legs turn after the view */
    xreal flYawDiff = (xreal)pev->angles[1] - self->m_flGaityaw;
    flYawDiff -= (int)(flYawDiff * (float)(1 / 360.0)) * 360;
    if (flYawDiff > 180) flYawDiff -= 360;
    if (flYawDiff < -180) flYawDiff += 360;
    flYawDiff *= dt;
    if (dt < 0.25) flYawDiff *= 4;
    flYawDiff += self->m_flGaityaw;
    self->m_flGaityaw = flYawDiff - (int)(flYawDiff * (float)(1 / 360.0)) * 360;
    self->m_flGaitMovement = 0;
}

/* 125290: CBasePlayer_StudioPlayerBlend: pitch -> blend between the "up" and "down" sequences */
void CBasePlayer_StudioPlayerBlend(int *pBlend, float *pPitch)
{
    *pBlend = (int)((xreal)*pPitch * 3);
    float pitch = *pBlend;
    if (pitch <= -45) *pBlend = 255;
    else if (pitch >= 45) *pBlend = 0;
    else *pBlend = (int)((45 - (xreal)pitch) * (float)(255 / 90.0));
    *pPitch = 0;
}

/* 125300: CBasePlayer_CalculateYawBlend */
void CBasePlayer_CalculateYawBlend(CBasePlayer *self)
{
    CBasePlayer_StudioEstimateGait(self);
    entvars_t *pev = self->pev;
    xreal flYaw = fmod((xreal)pev->angles[1] - self->m_flGaityaw, 360);      /* view direction relative to movement */
    if (flYaw < -180) flYaw += 360;
    else if (flYaw > 180) flYaw -= 360;
    if (flYaw > 120) {           /* walking backwards */
        self->m_flGaityaw -= 180;
        self->m_flGaitMovement = -self->m_flGaitMovement;
        flYaw -= 180;
    } else if (flYaw < -120) {
        self->m_flGaityaw += 180;
        self->m_flGaitMovement = -self->m_flGaitMovement;
        flYaw += 180;
    }
    flYaw = flYaw * (1 / 90.0) * 128 + 127;
    if (flYaw > 255) flYaw = 255;
    if (flYaw < 0) flYaw = 0;
    flYaw = 255 - flYaw;
    pev->blending[0] = (int)flYaw;
    self->m_flYaw = flYaw;
}

/* 125410: CBasePlayer_StudioProcessGait */
void CBasePlayer_StudioProcessGait(CBasePlayer *self)
{
    double dt = FrameTime01();
    CBasePlayer_CalculateYawBlend(self);
    entvars_t *pev = self->pev;
    float flPitch = pev->angles[0];
    int iBlend;
    CBasePlayer_StudioPlayerBlend(&iBlend, &flPitch);
    pev->blending[1] = iBlend;
    self->m_flPitch = iBlend;

    char *model = g_engfuncs.pfnGetModelPtr(ENT(pev));
    if (!model) return;
    mstudioseqdesc_gait_t *pseqdesc = (mstudioseqdesc_gait_t *)(model + ((studiohdr_gait_t *)model)->seqindex) + pev->gaitsequence;
    if (pseqdesc->linearmovement[0] > 0) self->m_flGaitframe += (xreal)self->m_flGaitMovement / pseqdesc->linearmovement[0] * pseqdesc->numframes;
    else self->m_flGaitframe += (xreal)pev->framerate * pseqdesc->fps * dt;
    /* do modulo */
    xreal frame = (xreal)self->m_flGaitframe - (int)((xreal)self->m_flGaitframe / pseqdesc->numframes) * pseqdesc->numframes;
    self->m_flGaitframe = frame;
    if (frame < 0) self->m_flGaitframe = frame + pseqdesc->numframes;
}

/* 125550: SendClientCorpse: every client keeps the corpse itself */
void SendClientCorpse(CBasePlayer *self)
{
    entvars_t *pev = self->pev;
    const char *mdl = g_engfuncs.pfnInfoKeyValue(g_engfuncs.pfnGetInfoKeyBuffer(ENT(pev)), "model");
    MESSAGE_BEGIN(MSG_ALL, gmsgClCorpse, NULL, NULL);
    WRITE_STRING(mdl);
    WRITE_LONG((int)(pev->origin[0] * 128.0));
    WRITE_LONG((int)(pev->origin[1] * 128.0));
    WRITE_LONG((int)(pev->origin[2] * 128.0));
    WRITE_COORD(pev->angles[0]);
    WRITE_COORD(pev->angles[1]);
    WRITE_COORD(pev->angles[2]);
    WRITE_LONG((int)(((xreal)pev->animtime - gpGlobals->time) * 100));
    WRITE_BYTE(pev->sequence);
    WRITE_BYTE(pev->body);
    WRITE_BYTE(self->m_iTeam);
    MESSAGE_END();
}

/* 125660: CBasePlayer_SetPrefsFromUserinfo: weapon switching, menus and hints are on unless switched off */
void CBasePlayer_SetPrefsFromUserinfo(CBasePlayer *self, char *infobuffer)
{
    const char *value = g_engfuncs.pfnInfoKeyValue(infobuffer, "_cl_autowepswitch");
    self->m_iAutoWepSwitch = *value ? atol(value) : 1;
    value = g_engfuncs.pfnInfoKeyValue(infobuffer, "_vgui_menus");
    self->m_bVGUIMenus = *value ? atol(value) != 0 : TRUE;
    value = g_engfuncs.pfnInfoKeyValue(infobuffer, "_ah");
    self->m_bShowHints = *value ? atol(value) != 0 : TRUE;
}

/* 125730: CBasePlayer_IsArmored */
int CBasePlayer_IsArmored(CBasePlayer *self, int nHitGroup)
{
    if (self->m_iKevlar == ARMOR_NONE) return FALSE;
    switch (nHitGroup) {
    case HITGROUP_HEAD: return self->m_iKevlar == ARMOR_VESTHELM;
    case HITGROUP_GENERIC: case HITGROUP_CHEST: case HITGROUP_STOMACH: case HITGROUP_LEFTARM: case HITGROUP_RIGHTARM: return TRUE;
    }
    return FALSE;
}

/* 125770: CBasePlayer_ShouldDoLargeFlinch */
int CBasePlayer_ShouldDoLargeFlinch(CBasePlayer *self, int nHitGroup, int nGunType)
{
    if (self->pev->flags & FL_DUCKING) return FALSE;
    if (nHitGroup == HITGROUP_LEFTLEG || nHitGroup == HITGROUP_RIGHTLEG) return FALSE;
    switch (nGunType) {
    case WEAPON_SCOUT: case WEAPON_AUG: case WEAPON_SG550: case WEAPON_GALIL: case WEAPON_FAMAS: case WEAPON_AWP: case WEAPON_M3:
    case WEAPON_M4A1: case WEAPON_G3SG1: case WEAPON_DEAGLE: case WEAPON_SG552: case WEAPON_AK47: return TRUE;
    }
    return FALSE;
}
