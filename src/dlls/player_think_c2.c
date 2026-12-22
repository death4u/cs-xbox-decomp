/* player_think_c2.c - CBasePlayer: per-frame thinking (decompiled from default.xbe; ReGameDLL player.cpp) */
#include "player_c2.h"

GLOBAL(int, g_bScoreboardOpen);                  /* 563F90 */
GLOBAL(int, g_fDebugOverlay);                    /* 554E64: developer overlay of the Xbox build, shows the state of client 1 */
GLOBAL(int, g_iDebugOverlayDeadflag);            /* 554E94 */
GLOBAL(char, gszallsentencenames[][16]);         /* 539D20 */

/* kick players who do nothing for mp_... idle seconds */
static void CheckIdleKick(CBasePlayer *self)
{
    entvars_t *pev = self->pev;
    if (!(self->m_flIdleCheckTime <= gpGlobals->time || self->m_flIdleCheckTime == 0)) return;
    if (V_CBasePlayer_IsBot(self) || IsIdleKickExempt(STRING(pev->netname))) return;
    self->m_flIdleCheckTime = gpGlobals->time + 5.0f;
    if (!((xreal)gpGlobals->time - self->m_fLastMovement > g_pGameRules->m_fMaxIdlePeriod)) return;
    if (g_engfuncs.pfnCVarGetFloat("mp_autokick") == 0) return;
    ClientPrintAll(HUD_PRINTCONSOLE, "#Game_idle_kick", STRING(pev->netname));
    g_engfuncs.pfnServerCommand(UTIL_VarArgs("kick %s%s%s\n", "\"", STRING(pev->netname), "\""));
    self->m_fLastMovement = gpGlobals->time;
}

/* driving a func_tracktrain or func_vehicle; FALSE: the player is no longer on it */
static int ControlTrain(CBasePlayer *self)
{
    entvars_t *pev = self->pev;
    CBaseEntity *pTrain = CBaseEntity_InstanceEdict(pev->groundentity);
    int lost;
    if (pTrain) lost = !(pev->flags & FL_ONGROUND) || (pTrain->pev->spawnflags & SF_TRACKTRAIN_NOCONTROL);
    else {      /* perhaps a small gap: look below the feet */
        TraceResult trace;
        float end[3] = { pev->origin[0], pev->origin[1], pev->origin[2] - 38.0f };
        UTIL_TraceLineIgnoring(pev->origin, end, TRUE, ENT(pev), &trace);
        if (trace.flFraction != 1 && trace.pHit) pTrain = CBaseEntity_InstanceEdict(trace.pHit);
        lost = !pTrain || !(V_CBaseEntity_ObjectCaps(pTrain) & FCAP_DIRECTIONAL_USE) || !V_CBaseEntity_OnControls(pTrain, pev);
    }
    if (lost) {
        self->m_afPhysicsFlags &= ~PFLAG_ONTRAIN;
        self->m_iTrain = TRAIN_NEW | TRAIN_OFF;
        if (pTrain) ((CFuncVehicle *)pTrain)->m_pDriver = NULL;      /* the original writes through NULL here */
        return FALSE;
    }

    for (int i = 0; i < 3; i++) pev->velocity[i] = g_vecZero[i];
    float vel = 0;
    if (V_CBaseEntity_Classify(pTrain) == CLASS_VEHICLE) {
        if (pev->button & IN_FORWARD) V_CBaseEntity_Use(pTrain, self, self, USE_SET, vel = 1);
        if (pev->button & IN_BACK) V_CBaseEntity_Use(pTrain, self, self, USE_SET, vel = -1);
        if (pev->button & IN_MOVELEFT) V_CBaseEntity_Use(pTrain, self, self, USE_SET, vel = 20);
        if (pev->button & IN_MOVERIGHT) V_CBaseEntity_Use(pTrain, self, self, USE_SET, vel = 30);
    } else {
        if (self->m_afButtonPressed & IN_FORWARD) V_CBaseEntity_Use(pTrain, self, self, USE_SET, vel = 1);
        else if (self->m_afButtonPressed & IN_BACK) V_CBaseEntity_Use(pTrain, self, self, USE_SET, vel = -1);
    }
    if (vel != 0) self->m_iTrain = TrainSpeed((int)pTrain->pev->speed, pTrain->pev->impulse) | TRAIN_ACTIVE | TRAIN_NEW;
    return TRUE;
}

/* 11D930: CBasePlayer_PreThink */
void CBasePlayer_PreThink(CBasePlayer *self)
{
    entvars_t *pev = self->pev;
    if (g_bClientDllCall) return;
    if (g_fDebugOverlay && g_engfuncs.pfnGetPlayerUserId(ENT(pev)) == 1) g_iDebugOverlayDeadflag = pev->deadflag;

    /* which buttons have changed */
    int buttonsChanged = self->m_afButtonLast ^ pev->button;
    if (buttonsChanged && ((buttonsChanged & ~IN_SCORE) || (pev->health > 0 && !g_bScoreboardOpen))) self->m_fLastMovement = gpGlobals->time;
    self->m_afButtonPressed = buttonsChanged & pev->button;
    self->m_afButtonReleased = buttonsChanged & ~pev->button;

    CHintMessageQueue_Update(&self->m_hintMessageQueue, self);
    V_CHalfLifeMultiplay_PlayerThink(g_pGameRules, self);
    if (g_fGameOver) return;      /* intermission or finale */
    if (self->m_iJoiningState != JOINED) CBasePlayer_JoiningThink(self);
    if (self->m_bMissionBriefing == TRUE && (self->m_afButtonPressed & (IN_ATTACK | IN_ATTACK2))) {
        self->m_afButtonPressed &= ~(IN_ATTACK | IN_ATTACK2);
        ResetMenu(self);
        self->m_bMissionBriefing = FALSE;
    }

    UTIL_MakeVectors(pev->v_angle);
    if (!g_bClientDllCall && self->m_flNextAttack <= 0 && self->m_pActiveItem) V_CBasePlayerItem_ItemPreFrame(self->m_pActiveItem);
    CBasePlayer_WaterMove(self);

    if ((pev->flags & FL_ONGROUND)) {      /* slowed down by a hit */
        if (self->m_flVelocityModifier < 1.0) {
            float modifier = self->m_flVelocityModifier + 0.01;
            self->m_flVelocityModifier = modifier;
            for (int i = 0; i < 3; i++) pev->velocity[i] = modifier * pev->velocity[i];
        }
        if (self->m_flVelocityModifier > 1.0) self->m_flVelocityModifier = 1;
    }
    CheckIdleKick(self);

    if (g_pGameRules && V_CHalfLifeMultiplay_FAllowFlashlight(g_pGameRules)) self->m_iHideHUD &= ~HIDEHUD_FLASHLIGHT;
    else self->m_iHideHUD |= HIDEHUD_FLASHLIGHT;
    V_CBasePlayer_UpdateClientData(self);
    CBasePlayer_CheckTimeBasedDamage(self);
    CBasePlayer_CheckSuitUpdate(self);
    if (self->m_afPhysicsFlags & PFLAG_ONTRAIN) pev->flags |= FL_ONTRAIN;
    else pev->flags &= ~FL_ONTRAIN;

    if (pev->iuser1 && (self->m_afPhysicsFlags & PFLAG_OBSERVER)) {
        CBasePlayer_Observer_HandleButtons(self);
        CBasePlayer_Observer_CheckTarget(self);
        CBasePlayer_Observer_CheckProperties(self);
        return;
    }
    if (pev->deadflag >= DEAD_DYING && pev->deadflag != DEAD_RESPAWNABLE) {
        CBasePlayer_PlayerDeathThink(self);
        return;
    }

    if (self->m_afPhysicsFlags & PFLAG_ONTRAIN) {
        if (!ControlTrain(self)) return;
    } else if (self->m_iTrain & TRAIN_ACTIVE) self->m_iTrain = TRAIN_NEW;      /* turn off train */

    if (pev->button & IN_JUMP) V_CBasePlayer_Jump(self);
    if ((pev->button & IN_DUCK) || (pev->flags & FL_DUCKING) || (self->m_afPhysicsFlags & PFLAG_DUCKING)) V_CBasePlayer_Duck(self);
    if (!(pev->flags & FL_ONGROUND)) self->m_flFallVelocity = -pev->velocity[2];
    self->m_hEnemy.m_pent = NULL;
    self->m_hEnemy.m_serialnumber = 0;
    if (self->m_afPhysicsFlags & PFLAG_ONBARNACLE)
        for (int i = 0; i < 3; i++) pev->velocity[i] = g_vecZero[i];

    if (!(self->m_flDisplayHistory & DHF_ROUND_STARTED) && CBasePlayer_CanPlayerBuy(self, FALSE)) {
        CBasePlayer_HintMessage(self, "#Hint_press_buy_to_purchase", FALSE);
        self->m_flDisplayHistory |= DHF_ROUND_STARTED;
    }
}

/* 11E090: CBasePlayer_CheckTimeBasedDamage */
void CBasePlayer_CheckTimeBasedDamage(CBasePlayer *self)
{
    if (g_bClientDllCall || !(self->m_bitsDamageType & DMG_TIMEBASED)) return;
    /* only check for time based damage approx. every 2 seconds */
    xreal elapsed = (xreal)gpGlobals->time - self->m_tbdPrev;
    if ((elapsed < 0 ? -elapsed : elapsed) < 2.0) return;
    self->m_tbdPrev = gpGlobals->time;

    for (int i = 0; i < 8; i++) {
        unsigned char *countdown = &self->m_rgbTimeBasedDamage[i], duration = 2;
        if (!(self->m_bitsDamageType & (DMG_PARALYZE << i))) continue;
        switch (i) {
        case itbd_Poison:
            V_CBaseEntity_TakeDamage(self, self->pev, self->pev, 2, 0);
            duration = 5;
            break;
        case itbd_DrownRecover:      /* this hack counts up until the drowning damage has been restored */
            if (self->m_idrowndmg > self->m_idrownrestored) {
                int health = self->m_idrowndmg - self->m_idrownrestored;
                if (health > 10) health = 10;
                V_CBaseEntity_TakeHealth(self, health, 0);
                self->m_idrownrestored += health;
            }
            duration = 4;
            break;
        }
        if (!*countdown) {      /* first time taking this damage type */
            *countdown = duration;
            continue;
        }
        /* use up an antidote on poison or nerve gas after a few seconds of damage */
        if (((i == itbd_NerveGas && *countdown < 2) || (i == itbd_Poison && *countdown < 5)) && self->m_rgItems[ITEM_ANTIDOTE]) {
            *countdown = 0;
            self->m_rgItems[ITEM_ANTIDOTE]--;
        }
        if (!*countdown || --*countdown == 0) {
            *countdown = 0;
            self->m_bitsDamageType &= ~(DMG_PARALYZE << i);
        }
    }
}

/* 11E210: CBasePlayer_UpdateGeigerCounter */
void CBasePlayer_UpdateGeigerCounter(CBasePlayer *self)
{
    if (g_bClientDllCall || gpGlobals->time < self->m_flgeigerDelay) return;
    self->m_flgeigerDelay = gpGlobals->time + 0.25;
    int range = (unsigned char)(int)(self->m_flgeigerRange * 0.25f);      /* sent as a byte */
    if (range != self->m_igeigerRangePrev) {
        self->m_igeigerRangePrev = range;
        MESSAGE_BEGIN(MSG_ONE, gmsgGeiger, NULL, ENT(self->pev));
        WRITE_BYTE(range);
        MESSAGE_END();
    }
    if (!g_engfuncs.pfnRandomLong(0, 3)) self->m_flgeigerRange = 1000;     /* reset counter and semaphore */
}

/* 11E2B0: CBasePlayer_CheckSuitUpdate */
void CBasePlayer_CheckSuitUpdate(CBasePlayer *self)
{
    if (g_bClientDllCall || !(self->pev->weapons & WEAPON_ALLWEAPONS_MASK)) return;     /* no suit */
    int isearch = self->m_iSuitPlayNext;
    CBasePlayer_UpdateGeigerCounter(self);
    if (V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules)) return;
    if (!(gpGlobals->time >= self->m_flSuitUpdate) || !(self->m_flSuitUpdate > 0)) return;

    for (int i = 0; i < 4; i++) {
        int isentence = self->m_rgSuitPlayList[isearch];
        if (!isentence) {
            if (++isearch == 4) isearch = 0;
            continue;
        }
        self->m_rgSuitPlayList[isearch] = 0;
        if (isentence > 0) {       /* a sentence */
            char sentence[17];
            strcpy_(sentence, "!");
            strcpy_(sentence + 1, gszallsentencenames[isentence]);
            EMIT_SOUND_SUIT(ENT(self->pev), sentence);
        } else EMIT_GROUPID_SUIT(ENT(self->pev), -isentence);      /* a sentence group */
        self->m_flSuitUpdate = gpGlobals->time + 3.5;
        return;
    }
    self->m_flSuitUpdate = 0;      /* queue is empty, don't check */
}

/* 11E3F0: CBasePlayer_UpdatePlayerSound */
void CBasePlayer_UpdatePlayerSound(CBasePlayer *self)
{
    entvars_t *pev = self->pev;
    if (g_bClientDllCall) return;
    CSound *pSound = CSoundEnt_SoundPointerForIndex(g_engfuncs.pfnIndexOfEdict(ENT(pev)) - 1);
    if (!pSound) {
        g_engfuncs.pfnAlertMessage(at_console, "Client lost reserved sound!\n");
        return;
    }
    pSound->m_iType = bits_SOUND_NONE;

    int iBodyVolume = 0;      /* footsteps */
    if (pev->flags & FL_ONGROUND) {
        iBodyVolume = (int)Vector_Length(pev->velocity);
        if (iBodyVolume > 512) iBodyVolume = 512;
    }
    if (pev->button & IN_JUMP) iBodyVolume += 100;
    if (self->m_iWeaponVolume > iBodyVolume) {      /* the weapon is louder */
        self->m_iTargetVolume = self->m_iWeaponVolume;
        pSound->m_iType |= bits_SOUND_COMBAT;
    } else self->m_iTargetVolume = iBodyVolume;
    self->m_iWeaponVolume = (int)(self->m_iWeaponVolume - (xreal)gpGlobals->frametime * 250.0f);

    int iVolume = pSound->m_iVolume;      /* rises at once, falls slowly */
    if (self->m_iTargetVolume > iVolume) iVolume = self->m_iTargetVolume;
    else if (iVolume > self->m_iTargetVolume) {
        iVolume = (int)(iVolume - (xreal)gpGlobals->frametime * 250.0f);
        if (iVolume < self->m_iTargetVolume) iVolume = 0;
    }
    if (self->m_fNoPlayerSound) iVolume = 0;
    if (gpGlobals->time > self->m_flStopExtraSoundTime) self->m_iExtraSoundTypes = 0;

    for (int i = 0; i < 3; i++) pSound->m_vecOrigin[i] = pev->origin[i];
    pSound->m_iType |= bits_SOUND_PLAYER | self->m_iExtraSoundTypes;
    pSound->m_iVolume = iVolume;

    self->m_iWeaponFlash = (int)(self->m_iWeaponFlash - (xreal)gpGlobals->frametime * 256.0f);
    if (self->m_iWeaponFlash < 0) self->m_iWeaponFlash = 0;
    UTIL_MakeVectors(pev->angles);
    gpGlobals->v_forward[2] = 0;
}

/* a timer counting down, but not below limit */
static float CountDown(float timer, double limit)
{
    xreal left = (xreal)timer - gpGlobals->frametime;
    return left > limit ? left : limit;
}

/* 11E5C0: CBasePlayer_PostThink */
void CBasePlayer_PostThink(CBasePlayer *self)
{
    entvars_t *pev = self->pev;
    if (g_bClientDllCall) return;
    if (!g_fGameOver && V_CBaseEntity_IsAlive(self)) {
        /* handle tank controlling: the gun follows as long as the player is close and has no weapon out */
        if (EHANDLE_IsValid(&self->m_pTank)) {
            if (V_CBaseEntity_OnControls(EHANDLE_Get(&self->m_pTank), pev) && !pev->weaponmodel)
                V_CBaseEntity_Use(EHANDLE_Get(&self->m_pTank), self, self, USE_SET, 2);
            else {      /* they've moved off the platform */
                V_CBaseEntity_Use(EHANDLE_Get(&self->m_pTank), self, self, USE_OFF, 0);
                self->m_pTank.m_pent = NULL;
                self->m_pTank.m_serialnumber = 0;
            }
        }
        CBasePlayer_ItemPostFrame(self);

        /* check to see if player landed hard enough to make a sound */
        if ((pev->flags & FL_ONGROUND) && pev->health > 0 && self->m_flFallVelocity >= 250.0f) {
            if (pev->watertype != CONTENTS_WATER && self->m_flFallVelocity > 500.0f) {
                float flFallDamage = V_CHalfLifeMultiplay_FlPlayerFallDamage(g_pGameRules, self);
                if (flFallDamage > pev->health) EMIT_SOUND_DYN("common/bodysplat.wav", ENT(pev), CHAN_ITEM, 1.0f, ATTN_NORM, 0, PITCH_NORM);
                if (flFallDamage > 0) {
                    entvars_t *attacker = VARS_EntOffset(0), *inflictor = VARS_EntOffset(0);
                    V_CBaseEntity_TakeDamage(self, inflictor, attacker, flFallDamage, DMG_FALL);
                    pev->punchangle[0] = 0;
                }
            }
            if (V_CBaseEntity_IsAlive(self)) CBasePlayer_SetAnimation(self, PLAYER_WALK);
        }
        if (pev->flags & FL_ONGROUND) {
            if (self->m_flFallVelocity > 64.0f && !V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules)) {
                CSoundEnt_InsertSound(bits_SOUND_PLAYER, pev->origin, (int)self->m_flFallVelocity, 0.2f);
                V_CBotManager_OnEvent(TheBots, EVENT_PLAYER_LANDED_HARD, self, NULL);
            }
            self->m_flFallVelocity = 0;
        }

        /* select the proper animation for the player character */
        if (V_CBaseEntity_IsAlive(self)) {
            int isMoving = pev->velocity[0] != 0 || pev->velocity[1] != 0;
            if (!isMoving) {
                if (pev->gaitsequence != ACT_FLY) CBasePlayer_SetAnimation(self, PLAYER_IDLE);
            } else if ((pev->flags & FL_ONGROUND) || pev->waterlevel > 1) CBasePlayer_SetAnimation(self, PLAYER_WALK);
        }
        CBaseAnimating_StudioFrameAdvance(self, 0);
        if (pev->health > 0) pev->modelindex = g_ulModelIndexPlayer;
        CBasePlayer_UpdatePlayerSound(self);
    }

    /* weapon timers count down with the frame time */
    for (int i = 0; i < 6; i++) {
        for (CBasePlayerItem *pItem = self->m_rgpPlayerItems[i]; pItem; pItem = pItem->m_pNext) {
            CBasePlayerWeapon *gun = V_CBasePlayerItem_GetWeaponPtr(pItem);
            if (!gun || !V_CBasePlayerWeapon_UseDecrement(gun)) continue;
            gun->m_flNextPrimaryAttack = CountDown(gun->m_flNextPrimaryAttack, -1.0);
            gun->m_flNextSecondaryAttack = CountDown(gun->m_flNextSecondaryAttack, -0.001);
            if (gun->m_flTimeWeaponIdle != 1000.0f) gun->m_flTimeWeaponIdle = CountDown(gun->m_flTimeWeaponIdle, -0.001);
        }
    }
    self->m_flNextAttack -= gpGlobals->frametime;
    if (self->m_flNextAttack < -0.001) self->m_flNextAttack = -0.001f;

    self->m_afButtonLast = pev->button;
    self->m_iGaitsequence = pev->gaitsequence;
    CBasePlayer_StudioProcessGait(self);
}
