/* observer_c2.c - spectator control of the player (decompiled from default.xbe; ReGameDLL observer.cpp) */
#include "gamerules_c2.h"

GLOBAL(cvar_c2_t, cv_mp_fadetoblack);   /* 37D704 */
enum { OBS_NONE, OBS_CHASE_LOCKED, OBS_CHASE_FREE, OBS_ROAMING, OBS_IN_EYE, OBS_MAP_FREE, OBS_MAP_CHASE };
enum { CAMERA_MODE_SPEC_ANYONE, CAMERA_MODE_SPEC_ONLY_TEAM, CAMERA_MODE_SPEC_ONLY_FRIST_PERSON };
enum { HUD_PRINTCENTER_ = 4 };
int sprintf(char *, const char *, ...);
void CBasePlayer_SetProgressBarTime(CBasePlayer *self, int time);

/* 15B7F0: GetForceCamera (which cameras the dead players may use) */
int GetForceCamera(void)
{
    if (cv_mp_fadetoblack.value != 0) return CAMERA_MODE_SPEC_ONLY_FRIST_PERSON;
    int retVal = (int)g_engfuncs.pfnCVarGetFloat("mp_forcechasecam");
    if (!retVal) retVal = (int)g_engfuncs.pfnCVarGetFloat("mp_forcecamera");
    return retVal;
}

static CBasePlayer *Target(CBasePlayer *self) { return (CBasePlayer *)EHANDLE_Get(&self->m_hObserverTarget); }

/* a player that can be watched; bForceSameTeam: a team mate only */
static BOOL IsValidTarget(CBasePlayer *self, CBasePlayer *pPlayer, BOOL bForceSameTeam)
{
    /* don't spec observers or invisible players or players who haven't picked a team yet */
    return pPlayer && pPlayer != self && !pPlayer->m_bHasDisconnected && !pPlayer->pev->iuser1 && !(pPlayer->pev->effects & EF_NODRAW) && (!bForceSameTeam || pPlayer->m_iTeam == self->m_iTeam);
}

static void MoveToTarget(CBasePlayer *self, CBasePlayer *pTarget)
{
    if (!g_fClientSide) g_engfuncs.pfnSetOrigin(ENT(self->pev), pTarget->pev->origin);
}

/* 15B840: CBasePlayer_Observer_FindNextPlayer (find the next client in the game for this player to spectate) */
void CBasePlayer_Observer_FindNextPlayer(CBasePlayer *self, int bReverse)
{
    /* MOD AUTHORS: modify the logic of this function if you want to restrict the observer to watching only certain players, e.g. team mates */
    CBasePlayer *pTarget = Target(self);
    int iStart = g_engfuncs.pfnIndexOfEdict(ENT(self->m_hObserverTarget.m_pent && pTarget ? pTarget->pev : self->pev)), iCurrent = iStart;
    int iDir = bReverse & 0xFF ? -1 : 1;
    EHANDLE_Set(&self->m_hObserverTarget, NULL);
    BOOL bForceSameTeam = GetForceCamera() != CAMERA_MODE_SPEC_ANYONE && self->m_iTeam != SPECTATOR;
    do {
        iCurrent += iDir;
        /* loop through the clients */
        if (iCurrent > gpGlobals->maxClients) iCurrent = 1;
        else if (iCurrent < 1) iCurrent = gpGlobals->maxClients;
        CBasePlayer *pPlayer = NULL;
        if (iCurrent > 0 && iCurrent <= gpGlobals->maxClients) {
            edict_t *ed = g_engfuncs.pfnPEntityOfEntIndex(iCurrent);
            if (ed && !EDICT_FREE(ed)) pPlayer = ed->pvPrivateData;
        }
        EHANDLE_Set(&self->m_hObserverTarget, IsValidTarget(self, pPlayer, bForceSameTeam) ? (CBaseEntity *)pPlayer : NULL);
    } while (!Target(self) && iCurrent != iStart);
    /* did we find a target? */
    if ((pTarget = Target(self))) {
        MoveToTarget(self, pTarget);   /* move to the target */
        /* store the target in pev so the physics DLL can get to it */
        if (self->pev->iuser1 != OBS_ROAMING) self->pev->iuser2 = g_engfuncs.pfnIndexOfEdict(ENT(pTarget->pev));
        if (self->pev->iuser1 == OBS_IN_EYE) CBasePlayer_SetProgressBarTime(self, 0);
    }
}

/* 15BAB0: CBasePlayer_Observer_HandleButtons (handle buttons in observer mode) */
void CBasePlayer_Observer_HandleButtons(CBasePlayer *self)
{
    /* slow down mouse clicks */
    if (self->m_flNextObserverInput > gpGlobals->time) return;
    if (self->m_afButtonPressed & IN_JUMP) {   /* jump changes from modes: chase to in-eye */
        CBasePlayer_Observer_SetMode(self, self->pev->iuser1 == OBS_CHASE_FREE ? OBS_IN_EYE : OBS_CHASE_FREE);
        self->m_flNextObserverInput = gpGlobals->time + 0.2;
    }
    if (self->m_afButtonPressed & IN_ATTACK) {   /* attack moves to the next player */
        CBasePlayer_Observer_FindNextPlayer(self, FALSE);
        self->m_flNextObserverInput = gpGlobals->time + 0.2;
    }
    if (self->m_afButtonPressed & IN_ATTACK2) {   /* attack2 moves to the prev player */
        CBasePlayer_Observer_FindNextPlayer(self, TRUE);
        self->m_flNextObserverInput = gpGlobals->time + 0.2;
    }
}

/* 15BB50: CBasePlayer_Observer_CheckTarget */
void CBasePlayer_Observer_CheckTarget(CBasePlayer *self)
{
    if (self->pev->iuser1 == OBS_ROAMING) return;
    /* try to find a traget if we have no current one */
    if (!Target(self)) {
        CBasePlayer_Observer_FindNextPlayer(self, FALSE);
        /* no target found at all: watch yourself */
        if (!Target(self)) EHANDLE_Set(&self->m_hObserverTarget, (CBaseEntity *)self);
    }
    int iPlayerIndex = g_engfuncs.pfnIndexOfEdict(ENT(Target(self)->pev));
    CBasePlayer *target = NULL;
    if (gpGlobals && iPlayerIndex > 0 && iPlayerIndex <= gpGlobals->maxClients) {   /* UTIL_PlayerByIndex */
        edict_t *ed = g_engfuncs.pfnPEntityOfEntIndex(iPlayerIndex);
        if (ed && !EDICT_FREE(ed)) target = (CBasePlayer *)CBaseEntity_InstanceEdict(ed);
    }
    /* check taget; keep watching a player that died for two seconds */
    if (!target || target->pev->deadflag == DEAD_RESPAWNABLE || (target->pev->effects & EF_NODRAW) || (target->pev->deadflag == DEAD_DEAD && (xreal)target->m_fDeadTime + 2 < gpGlobals->time))
        CBasePlayer_Observer_FindNextPlayer(self, FALSE);
}

static void ObserverIcon(CBasePlayer *self, int state, const char *name)
{
    MESSAGE_BEGIN(MSG_ONE, gmsgStatusIcon, NULL, ENT(self->pev));
    WRITE_BYTE(state);
    WRITE_STRING(name);
    if (state) {
        WRITE_BYTE(0);
        WRITE_BYTE(160);
        WRITE_BYTE(0);
    }
    MESSAGE_END();
}

static void ObserverWeapon(CBasePlayer *self, int weapon)
{
    self->m_iObserverWeapon = weapon;
    MESSAGE_BEGIN(MSG_ONE, gmsgCurWeapon, NULL, ENT(self->pev));
    WRITE_BYTE(1);
    WRITE_BYTE(self->m_iObserverWeapon);
    WRITE_BYTE(0);
    MESSAGE_END();
}

/* 15BC40: CBasePlayer_Observer_CheckProperties (in the first person view the HUD shows the state of the player that is watched) */
void CBasePlayer_Observer_CheckProperties(CBasePlayer *self)
{
    if (self->pev->iuser1 == OBS_IN_EYE && Target(self)) {
        CBasePlayer *target = (CBasePlayer *)UTIL_PlayerByIndex(g_engfuncs.pfnIndexOfEdict(ENT(Target(self)->pev)));
        if (!target) return;
        int weapon = target->m_pActiveItem ? ((CBasePlayerItem *)target->m_pActiveItem)->m_iId : 0;
        /* use fov of tracked client */
        if (self->m_iFOV != target->m_iFOV || self->m_iObserverWeapon != weapon) {
            self->m_iFOV = target->m_iFOV;
            self->m_iClientFOV = target->m_iFOV;
            /* write fov before wepon data, so zoomed crosshair is set correctly */
            MESSAGE_BEGIN(MSG_ONE, gmsgSetFOV, NULL, ENT(self->pev));
            WRITE_BYTE(self->m_iFOV);
            MESSAGE_END();
            ObserverWeapon(self, weapon);   /* send weapon update to client */
        }
        int targetC4state = target->m_bHasC4 ? target->m_signals.m_flState & 2 /* SIGNAL_BOMB */ ? 2 : 1 : 0;
        if (self->m_iObserverC4State != targetC4state) {
            self->m_iObserverC4State = targetC4state;
            ObserverIcon(self, self->m_iObserverC4State, "c4");
        }
        if (self->m_bObserverHasDefuser != target->m_bHasDefuser) {
            self->m_bObserverHasDefuser = target->m_bHasDefuser;
            ObserverIcon(self, self->m_bObserverHasDefuser ? 1 : 0, "defuser");
        }
    } else {
        self->m_iFOV = 90;
        if (self->m_iObserverWeapon) ObserverWeapon(self, 0);
        if (self->m_iObserverC4State) {
            self->m_iObserverC4State = 0;
            ObserverIcon(self, 0, "c4");
        }
        if (self->m_bObserverHasDefuser) {
            self->m_bObserverHasDefuser = FALSE;
            ObserverIcon(self, 0, "defuser");
        }
    }
}

/* 15BFA0: CBasePlayer_Observer_SetMode (attempt to change the observer mode) */
void CBasePlayer_Observer_SetMode(CBasePlayer *self, int iMode)
{
    char modemsg[16];
    /* just abort if we're changing to the mode we're already in */
    if (iMode == self->pev->iuser1) return;
    int forcecamera = GetForceCamera();
    /* is valid mode ? */
    if (iMode < OBS_CHASE_LOCKED || iMode > OBS_MAP_CHASE) iMode = OBS_IN_EYE;   /* now it is */
    if (self->m_iTeam != SPECTATOR) {   /* if we are not a spectator */
        if (forcecamera == CAMERA_MODE_SPEC_ONLY_TEAM) {
            if (iMode == OBS_ROAMING) iMode = OBS_MAP_FREE;
        } else if (forcecamera == CAMERA_MODE_SPEC_ONLY_FRIST_PERSON) iMode = OBS_IN_EYE;
    }
    /* verify observer target again */
    if (Target(self) && !IsValidTarget(self, Target(self), forcecamera != CAMERA_MODE_SPEC_ANYONE)) EHANDLE_Set(&self->m_hObserverTarget, NULL);
    /* set spectator mode */
    self->pev->iuser1 = iMode;
    /* if we are not roaming, we need a valid target to track */
    if (iMode != OBS_ROAMING && !Target(self)) {
        CBasePlayer_Observer_FindNextPlayer(self, FALSE);
        if (!Target(self)) EHANDLE_Set(&self->m_hObserverTarget, (CBaseEntity *)self);   /* if we didn't find a valid target switch to roaming; here: watch yourself */
    }
    /* set target if not roaming */
    if (self->pev->iuser1 == OBS_ROAMING) self->pev->iuser2 = 0;
    else self->pev->iuser2 = g_engfuncs.pfnIndexOfEdict(ENT(Target(self)->pev));
    self->pev->iuser3 = 0;   /* clear second target from death cam */
    if (Target(self)) MoveToTarget(self, Target(self));
    MESSAGE_BEGIN(MSG_ONE, gmsgCrosshair, NULL, ENT(self->pev));
    WRITE_BYTE(iMode == OBS_ROAMING ? 1 : 0);
    MESSAGE_END();
    CBasePlayer_SetProgressBarTime(self, 0);
    /* print spepctaor mode on client screen */
    sprintf(modemsg, "#Spec_Mode%i", self->pev->iuser1);
    ClientPrint(self->pev, HUD_PRINTCENTER_, modemsg, NULL, NULL);
    self->m_iObserverLastMode = iMode;
}
