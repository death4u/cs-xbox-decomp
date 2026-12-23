/* player_spray_c2.c - spray can, blood splat, flashlight (decompiled from default.xbe; ReGameDLL player.cpp) */
#include "player_c2.h"

/* 120300: CSprayCan_Spawn */
void CSprayCan_Spawn(CBaseEntity *self, entvars_t *pevOwner)
{
    entvars_t *pev = self->pev;
    pev->origin[0] = pevOwner->origin[0];
    pev->origin[1] = pevOwner->origin[1];
    pev->origin[2] = pevOwner->origin[2] + 32.0f;
    for (int i = 0; i < 3; i++) pev->angles[i] = pevOwner->v_angle[i];
    pev->owner = ENT(pevOwner);
    pev->frame = 0;
    pev->nextthink = gpGlobals->time + 0.1;
    EMIT_SOUND_DYN("player/sprayer.wav", ENT(pev), CHAN_VOICE, 1.0f, ATTN_NORM, 0, PITCH_NORM);
}

/* 128 units ahead of the entity */
static void TraceAhead(entvars_t *pev, TraceResult *trace)
{
    float end[3];
    UTIL_MakeVectors(pev->angles);
    for (int i = 0; i < 3; i++) end[i] = (xreal)gpGlobals->v_forward[i] * 128.0f + pev->origin[i];
    UTIL_TraceLineIgnoring(pev->origin, end, TRUE, pev->owner, trace);
}

/* 1203C0: CSprayCan_Think */
void CSprayCan_Think(CBaseEntity *self)
{
    entvars_t *pev = self->pev;
    TraceResult trace;
    int nFrames = -1;      /* no custom logo */
    if (pev->owner && PRIVATE(pev->owner) && !g_bClientDllCall) nFrames = ((CBasePlayer *)PRIVATE(pev->owner))->m_nCustomSprayFrames;
    int playernum = g_engfuncs.pfnIndexOfEdict(pev->owner);
    TraceAhead(pev, &trace);

    if (nFrames == -1) {      /* no customization present */
        UTIL_DecalTrace(&trace, DECAL_LAMBDA6);
        UTIL_RemoveInline(self);
    } else {
        UTIL_PlayerDecalTrace(&trace, playernum, (int)pev->frame, TRUE);
        if (pev->frame++ >= nFrames - 1) UTIL_RemoveInline(self);      /* just painted the last custom frame */
    }
    pev->nextthink = gpGlobals->time + 0.1;
}

/* 120570: CBloodSplat_Spawn */
void CBloodSplat_Spawn(CBaseEntity *self, entvars_t *pevOwner)
{
    entvars_t *pev = self->pev;
    pev->origin[0] = pevOwner->origin[0];
    pev->origin[1] = pevOwner->origin[1];
    pev->origin[2] = pevOwner->origin[2] + 32.0f;
    for (int i = 0; i < 3; i++) pev->angles[i] = pevOwner->v_angle[i];
    pev->owner = ENT(pevOwner);
    self->m_pfnThink = CBloodSplat_Spray;
    pev->nextthink = gpGlobals->time + 0.1;
}

/* 120600: CBloodSplat_Spray */
void CBloodSplat_Spray(CBaseEntity *self)
{
    if (g_Language != LANGUAGE_GERMAN) {
        TraceResult trace;
        TraceAhead(self->pev, &trace);
        if (g_engfuncs.pfnCVarGetFloat("violence_hblood") != 0) UTIL_DecalTrace(&trace, DECAL_BLOOD1 + g_engfuncs.pfnRandomLong(0, 5));
    }
    self->m_pfnThink = CBaseEntity_SUB_Remove;
    self->pev->nextthink = gpGlobals->time + 0.1;
}

/* 1207A0: FindEntityForward */
CBaseEntity *FindEntityForward(CBaseEntity *pMe)
{
    entvars_t *pev = pMe->pev;
    TraceResult trace;
    float start[3], end[3];
    UTIL_MakeVectors(pev->v_angle);
    for (int i = 0; i < 3; i++) {
        start[i] = (xreal)pev->view_ofs[i] + pev->origin[i];
        end[i] = (xreal)pev->view_ofs[i] + pev->origin[i] + (xreal)gpGlobals->v_forward[i] * 8192.0f;
    }
    UTIL_TraceLineIgnoring(start, end, FALSE, ENT(pev), &trace);
    if (trace.flFraction == 1 || FNullEnt(trace.pHit)) return NULL;
    return CBaseEntity_InstanceEdict(trace.pHit);
}

/* 1208F0: CBasePlayer_FlashlightIsOn */
int CBasePlayer_FlashlightIsOn(CBasePlayer *self) { return g_bClientDllCall ? FALSE : self->pev->effects & EF_DIMLIGHT; }

static void FlashlightMessage(CBasePlayer *self, int on)
{
    MESSAGE_BEGIN(MSG_ONE, gmsgFlashlight, NULL, ENT(self->pev));
    WRITE_BYTE(on);
    WRITE_BYTE(self->m_iFlashBattery);
    MESSAGE_END();
}

/* 120920: CBasePlayer_FlashlightTurnOn */
void CBasePlayer_FlashlightTurnOn(CBasePlayer *self)
{
    if (g_bClientDllCall || !V_CHalfLifeMultiplay_FAllowFlashlight(g_pGameRules)) return;
    if (!(self->pev->weapons & WEAPON_ALLWEAPONS_MASK)) return;     /* needs the suit */
    EMIT_SOUND_DYN("items/flashlight1.wav", ENT(self->pev), CHAN_WEAPON, 1.0f, ATTN_NORM, 0, PITCH_NORM);
    self->pev->effects |= EF_DIMLIGHT;
    FlashlightMessage(self, 1);
    self->m_flFlashLightTime = gpGlobals->time + 1.2;
}

/* 1209F0: CBasePlayer_FlashlightTurnOff */
void CBasePlayer_FlashlightTurnOff(CBasePlayer *self)
{
    if (g_bClientDllCall) return;
    EMIT_SOUND_DYN("items/flashlight1.wav", ENT(self->pev), CHAN_WEAPON, 1.0f, ATTN_NORM, 0, PITCH_NORM);
    self->pev->effects &= ~EF_DIMLIGHT;
    FlashlightMessage(self, 0);
    self->m_flFlashLightTime = gpGlobals->time + 0.2;
}
