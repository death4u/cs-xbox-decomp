/* player_death_c2.c - CBasePlayer::Killed and the body animations (decompiled from default.xbe; ReGameDLL player.cpp) */
#include "player_c2.h"

GLOBAL(cvar_c2_t, cv_mp_fadetoblack);            /* 37D704 */

static void WriteByteMessage(entvars_t *pev, int type, int value)
{
    MESSAGE_BEGIN(MSG_ONE, type, NULL, ENT(pev));
    WRITE_BYTE(value);
    MESSAGE_END();
}

/* a grenade with the pin already pulled falls from the hand */
static void DropPulledGrenade(CBasePlayer *self)
{
    entvars_t *pev = self->pev;
    CBasePlayerWeapon *pItem = self->m_pActiveItem;
    if (!pItem || !pItem->m_pPlayer) return;
    if (pItem->m_iId != WEAPON_HEGRENADE && pItem->m_iId != WEAPON_FLASHBANG && pItem->m_iId != WEAPON_SMOKEGRENADE) return;
    if (!(pev->button & IN_ATTACK) || !self->m_rgAmmo[pItem->m_iPrimaryAmmoType]) return;
    float start[3];
    const float *vel = pev->angles;      /* sic: the view angles are the velocity */
    for (int i = 0; i < 3; i++) start[i] = pev->view_ofs[i] + pev->origin[i];
    switch (pItem->m_iId) {
    case WEAPON_HEGRENADE:
        CGrenade_ShootTimed2(pev, start[0], start[1], start[2], vel[0], vel[1], vel[2], 1.5f, self->m_iTeam, ((CHEGrenade *)pItem)->m_usCreateExplosion);
        break;
    case WEAPON_FLASHBANG:
        CGrenade_ShootTimed(pev, start[0], start[1], start[2], vel[0], vel[1], vel[2], 1.5f);
        break;
    case WEAPON_SMOKEGRENADE:
        CGrenade_ShootSmokeGrenade(pev, start[0], start[1], start[2], vel[0], vel[1], vel[2], 1.5f, ((CSmokeGrenade *)pItem)->m_usCreateSmoke);
        break;
    }
}

static void ThrowForward(entvars_t *pev, float minSpeed, float maxSpeed)
{
    xreal speed = g_engfuncs.pfnRandomFloat(minSpeed, maxSpeed);
    for (int i = 0; i < 3; i++) pev->velocity[i] = speed * gpGlobals->v_forward[i];
}

/* the body flies in the direction SetAnimation(PLAYER_DIE) chose */
static void ThrowBody(CBasePlayer *self, entvars_t *pevAttacker)
{
    entvars_t *pev = self->pev;
    float *blast = self->m_vBlastVector, direction[3], push[3], dist;
    switch (self->m_iThrowDirection) {
    case THROW_FORWARD:
        UTIL_MakeVectors(pev->angles);
        ThrowForward(pev, 100, 200);
        pev->velocity[2] = g_engfuncs.pfnRandomFloat(50, 100);
        break;
    case THROW_BACKWARD:
        UTIL_MakeVectors(pev->angles);
        ThrowForward(pev, -100, -200);
        pev->velocity[2] = g_engfuncs.pfnRandomFloat(50, 100);
        break;
    case THROW_HITVEL:
        if (!FStrEq(STRING(pevAttacker->classname), "player")) break;
        UTIL_MakeVectors(pevAttacker->angles);
        ThrowForward(pev, 200, 300);
        pev->velocity[2] = g_engfuncs.pfnRandomFloat(200, 300);
        break;
    case THROW_BOMB:
        dist = 2300.0f - Vector_Length(blast);
        Vector_Divide(blast, direction, Vector_Length(blast));
        for (int i = 0; i < 3; i++) push[i] = dist * direction[i];
        Vector_Divide(push, pev->velocity, 4.0f);
        pev->velocity[2] = (2300.0f - Vector_Length(blast)) * (1 / 2.75);
        break;
    case THROW_GRENADE:
        dist = 500.0f - Vector_Length(blast);
        Vector_Divide(blast, direction, Vector_Length(blast));
        for (int i = 0; i < 3; i++) pev->velocity[i] = dist * direction[i];
        pev->velocity[2] = (350.0f - Vector_Length(blast)) * 1.5;
        break;
    case THROW_HITVEL_MINUS_AIRVEL:
        if (!FStrEq(STRING(pevAttacker->classname), "player")) break;
        UTIL_MakeVectors(pevAttacker->angles);
        ThrowForward(pev, 200, 300);
        break;
    }
    self->m_iThrowDirection = THROW_NONE;
}

/* 1198F0: CBasePlayer_Killed */
void CBasePlayer_Killed(CBasePlayer *self, entvars_t *pevAttacker, int iGib)
{
    entvars_t *pev = self->pev;
    if (g_bClientDllCall) {
        V_CBasePlayer_ClientKilled(self, pevAttacker, iGib);
        return;
    }
    V_CBotManager_OnEvent(TheBots, EVENT_PLAYER_DIED, self, CBaseEntity_InstanceVars(pevAttacker));

    /* tasks of the single-player career mode */
    if (UTIL_GetLocalPlayer() && ENT(pev) == ENT(UTIL_GetLocalPlayer()->pev)) {
        if (TheCareerTasks) CCareerTaskManager_HandleEvent(TheCareerTasks, CAREER_EVENT_DIE);
    } else if (self->m_iTeam == TERRORIST && !self->m_bKilledByBomb) {
        int bKilledByHuman = UTIL_GetLocalPlayer() && UTIL_GetLocalPlayer()->pev == pevAttacker;
        int bWasBlind = V_CBasePlayer_IsBot(self) && CCSBot_IsBlind((CCSBot *)self);
        CareerTasks_HandleEnemyKill(bKilledByHuman, bWasBlind, GetWeaponName(g_pevLastInflictor, pevAttacker));
    }

    if (self->m_LastHitGroup == HITGROUP_HEAD) self->m_bHeadshotKilled = TRUE;
    if (!self->m_bKilledByBomb) V_CHalfLifeMultiplay_PlayerKilled(g_pGameRules, self, pevAttacker, g_pevLastInflictor);
    WriteByteMessage(pev, gmsgNVGToggle, 0);
    self->m_bNightVisionOn = FALSE;

    edict_t *tank = self->m_pTank.m_pent;
    if (tank && tank->serialnumber == self->m_pTank.m_serialnumber) {    /* let go of a mounted gun */
        V_CBaseEntity_Use(PRIVATE(tank), self, self, USE_OFF, 0);
        self->m_pTank.m_pent = NULL;
        self->m_pTank.m_serialnumber = 0;
    }

    CSound *pSound = CSoundEnt_SoundPointerForIndex(g_engfuncs.pfnIndexOfEdict(ENT(pev)) - 1);
    if (pSound) {
        for (int i = 0; i < 3; i++) pSound->m_vecOrigin[i] = g_vecZero[i];
        pSound->m_iType = 0;
        pSound->m_iVolume = 0;
        pSound->m_iNext = -1;
    }

    CBasePlayer_SetAnimation(PLAYER_DIE, self);
    DropPulledGrenade(self);

    pev->modelindex = g_ulModelIndexPlayer;
    pev->deadflag = DEAD_DYING;
    pev->movetype = MOVETYPE_TOSS;
    pev->takedamage = 0;
    pev->gamestate = HITGROUP_SHIELD_DISABLED;
    self->m_bShieldDrawn = FALSE;
    pev->flags &= ~FL_ONGROUND;

    if (cv_mp_fadetoblack.value != 0) {
        static const float black[3] = { 0, 0, 0 };
        ScreenFade fade;
        UTIL_ScreenFadeBuild(&fade, black, 3, 3, 255, FFADE_OUT | FFADE_STAYOUT);
        UTIL_ScreenFadeWrite(&fade, self);
    } else {
        pev->iuser1 = OBS_CHASE_FREE;
        pev->iuser2 = g_engfuncs.pfnIndexOfEdict(ENT(pev));
        pev->iuser3 = g_engfuncs.pfnIndexOfEdict(ENT(pevAttacker));
        CBasePlayer *pTarget = UTIL_PlayerByIndex(pev->iuser3);
        if (pTarget) {
            self->m_hObserverTarget.m_pent = ENT(pTarget->pev);
            if (ENT(pTarget->pev)) self->m_hObserverTarget.m_serialnumber = ENT(pTarget->pev)->serialnumber;
        } else {
            self->m_hObserverTarget.m_pent = NULL;
            self->m_hObserverTarget.m_serialnumber = 0;
        }
    }
    CBasePlayer_SetScoreboardAttributes(self, NULL);
    if (self->m_iThrowDirection != THROW_NONE) ThrowBody(self, pevAttacker);

    self->m_iClientHealth = 0;
    WriteByteMessage(pev, gmsgHealth, self->m_iClientHealth);
    MESSAGE_BEGIN(MSG_ONE, gmsgCurWeapon, NULL, ENT(pev));
    WRITE_BYTE(0);
    WRITE_BYTE(0xFF);
    WRITE_BYTE(0xFF);
    MESSAGE_END();
    CBasePlayer_SendFOV(self, 0);

    V_CHalfLifeMultiplay_CheckWinConditions(g_pGameRules);
    self->m_bNotKilled = FALSE;
    if (self->m_bHasC4 == TRUE) {
        if (g_pGameRules->m_iBombsExplode == 0) {
            CBasePlayer_DropPlayerItem("weapon_c4", self, TRUE);
            CBasePlayer_SetProgressBarTime(self, 0);
        } else {     /* Xbox rule: the bomb goes off with its carrier */
            ExplosionCreate(pev->origin, pev->angles, NULL, g_pGameRules->m_iBombMagnitude, TRUE, 1.0f);
            iGib = GIB_ALWAYS;
        }
    } else if (self->m_bHasDefuser == TRUE) {
        self->m_bHasDefuser = FALSE;
        pev->body = 0;
        CBasePlayer_GiveNamedItem(self, "item_thighpack");
        MESSAGE_BEGIN(MSG_ONE, gmsgStatusIcon, NULL, ENT(pev));
        WRITE_BYTE(STATUSICON_HIDE);
        WRITE_STRING("defuser");
        MESSAGE_END();
        CBasePlayer_SetProgressBarTime(self, 0);
    }
    self->m_bIsDefusing = FALSE;
    BuyZoneIcon_Clear(self);

    self->m_pfnThink = CBasePlayer_PlayerDeathThink;
    pev->nextthink = gpGlobals->time + 0.1;
    pev->solid = SOLID_NOT;
    if (self->m_bPunishedForTK) {
        self->m_bPunishedForTK = FALSE;
        CBasePlayer_HintMessageOverride(self, "#Hint_cannot_play_because_tk");
    }

    if ((pev->health < -9000.0f && iGib != GIB_NEVER) || iGib == GIB_ALWAYS) {
        pev->solid = SOLID_NOT;
        V_CBaseMonster_GibMonster(self);
        pev->effects |= EF_NODRAW;
        V_CHalfLifeMultiplay_CheckWinConditions(g_pGameRules);
        return;
    }
    CBasePlayer_DeathSound(self);
    pev->angles[0] = 0;
    pev->angles[2] = 0;
}

/* 11A320: IsBombCarrier */
int IsBombCarrier(CBasePlayer *player) { return V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules) ? player->m_bHasC4 : 0; }

/* sequence "<prefix><weapon>" of the player model, e.g. ref_aim_ak47 */
static int LookupWeaponSequence(CBasePlayer *self, const char *prefix)
{
    char name[64];
    strcpy_(name, prefix);
    strcpy_(name + strlen_(name), self->m_szAnimExtention);
    return CBaseAnimating_LookupSequence(self, name);
}

static int IsDucking(CBasePlayer *self) { return self->pev->flags & FL_DUCKING; }

/* swimming, dying and floating are not interrupted by other actions; tells whether the new activity was accepted */
static int RequestActivity(CBasePlayer *self, int activity)
{
    if (self->m_Activity == ACT_SWIM || self->m_Activity == ACT_DIESIMPLE || self->m_Activity == ACT_HOVER) {
        self->m_IdealActivity = self->m_Activity;
        return FALSE;
    }
    self->m_IdealActivity = activity;
    return TRUE;
}

/* the death sequence for the hit that killed, and where the body is thrown */
static int ChooseDeathSequence(CBasePlayer *self)
{
    int random, sequence;
    self->m_flDeathThrowTime = 0;
    self->m_iThrowDirection = THROW_NONE;
    switch (self->m_LastHitGroup) {
    case HITGROUP_GENERIC:
        switch (g_engfuncs.pfnRandomLong(0, 8)) {
        case 0:
            sequence = CBaseAnimating_LookupActivity(self, ACT_DIE_HEADSHOT);
            self->m_iThrowDirection = THROW_BACKWARD;
            break;
        case 2:
            sequence = CBaseAnimating_LookupActivity(self, ACT_DIE_BACKSHOT);
            self->m_iThrowDirection = THROW_HITVEL;
            break;
        case 4:
            sequence = CBaseAnimating_LookupActivity(self, ACT_DIEBACKWARD);
            self->m_iThrowDirection = THROW_HITVEL;
            break;
        case 5:
            sequence = CBaseAnimating_LookupActivity(self, ACT_DIEFORWARD);
            self->m_iThrowDirection = THROW_FORWARD;
            break;
        case 1:
        case 7: sequence = CBaseAnimating_LookupActivity(self, ACT_DIE_GUTSHOT); break;
        case 6: sequence = CBaseAnimating_LookupActivity(self, ACT_DIE_CHESTSHOT); break;
        case 8: sequence = CBaseAnimating_LookupActivity(self, ACT_DIE_HEADSHOT); break;
        default: sequence = CBaseAnimating_LookupActivity(self, ACT_DIESIMPLE); break;
        }
        break;
    case HITGROUP_HEAD:
        random = g_engfuncs.pfnRandomLong(0, 8);
        self->m_bHeadshotKilled = TRUE;
        if (self->m_bHighDamage == TRUE) random++;
        if (random == 1 || random == 2) self->m_iThrowDirection = THROW_BACKWARD;
        else if (random == 3 || random == 4) self->m_iThrowDirection = THROW_FORWARD;
        else if (random == 5 || random == 6) self->m_iThrowDirection = THROW_HITVEL;
        else self->m_iThrowDirection = THROW_NONE;
        sequence = CBaseAnimating_LookupActivity(self, ACT_DIE_HEADSHOT);
        break;
    case HITGROUP_CHEST: sequence = CBaseAnimating_LookupActivity(self, ACT_DIE_CHESTSHOT); break;
    case HITGROUP_STOMACH: sequence = CBaseAnimating_LookupActivity(self, ACT_DIE_GUTSHOT); break;
    case HITGROUP_LEFTARM: sequence = CBaseAnimating_LookupSequence(self, "left"); break;
    case HITGROUP_RIGHTARM:
        self->m_iThrowDirection = g_engfuncs.pfnRandomLong(0, 1) ? THROW_HITVEL : THROW_HITVEL_MINUS_AIRVEL;
        sequence = CBaseAnimating_LookupSequence(self, "right");
        break;
    default: sequence = CBaseAnimating_LookupActivity(self, ACT_DIESIMPLE); break;
    }

    if (IsDucking(self)) {
        sequence = CBaseAnimating_LookupSequence(self, "crouch_die");
        self->m_iThrowDirection = THROW_BACKWARD;
    } else if (self->m_bKilledByBomb == TRUE || self->m_bKilledByGrenade == TRUE) {
        const float *forward = gpGlobals->v_forward, *blast = self->m_vBlastVector;
        UTIL_MakeVectors(self->pev->angles);
        if ((xreal)forward[2] * blast[2] + (xreal)forward[1] * blast[1] + (xreal)forward[0] * blast[0] > 0)
            sequence = CBaseAnimating_LookupSequence(self, "left");
        else if (g_engfuncs.pfnRandomLong(0, 1)) sequence = CBaseAnimating_LookupSequence(self, "crouch_die");
        else sequence = CBaseAnimating_LookupActivity(self, ACT_DIE_HEADSHOT);
        if (self->m_bKilledByBomb == TRUE) self->m_iThrowDirection = THROW_BOMB;
        else if (self->m_bKilledByGrenade == TRUE) self->m_iThrowDirection = THROW_GRENADE;
    }
    return sequence == -1 ? 0 : sequence;
}

/* whole-body sequence without a separate gait (death and unusual activities) */
static void SetBodySequence(CBasePlayer *self, int sequence)
{
    if (self->pev->sequence == sequence) return;
    self->pev->gaitsequence = 0;
    self->pev->sequence = sequence;
    self->pev->frame = 0;
    CBaseAnimating_ResetSequenceInfo(self);
}

/* restart a sequence that does not loop */
static void RestartSequence(CBasePlayer *self, int sequence)
{
    if (self->pev->sequence != sequence || !self->m_fSequenceLoops) self->pev->frame = 0;
    if (!self->m_fSequenceLoops) self->pev->effects |= EF_NOINTERP;
}

/* 11A340: CBasePlayer_SetAnimation */
void CBasePlayer_SetAnimation(int playerAnim, CBasePlayer *self)
{
    entvars_t *pev = self->pev;
    const char *prefix;
    int animDesired, isFlinch = playerAnim == PLAYER_FLINCH || playerAnim == PLAYER_LARGE_FLINCH;
    if (g_bClientDllCall || !pev->modelindex) return;
    if (isFlinch && (pev->weapons & (1 << WEAPON_SHIELDGUN))) return;
    if (!isFlinch && self->m_flFlinchTime >= gpGlobals->time && pev->health > 0) return;

    float speed = sqrt((xreal)pev->velocity[0] * pev->velocity[0] + (xreal)pev->velocity[1] * pev->velocity[1]);
    if (pev->flags & FL_FROZEN) {
        speed = 0;
        playerAnim = PLAYER_IDLE;
    }
    int hopSeq = CBaseAnimating_LookupActivity(self, ACT_HOP);
    int leapSeq = CBaseAnimating_LookupActivity(self, ACT_LEAP);

    switch (playerAnim) {
    case PLAYER_IDLE:
    case PLAYER_WALK:
        if (!(pev->flags & FL_ONGROUND) && (self->m_Activity == ACT_HOP || self->m_Activity == ACT_LEAP)) self->m_IdealActivity = self->m_Activity;
        else if (pev->waterlevel <= 1) self->m_IdealActivity = ACT_WALK;
        else if (speed == 0) self->m_IdealActivity = ACT_HOVER;
        else self->m_IdealActivity = ACT_SWIM;
        break;
    case PLAYER_JUMP:
        if (RequestActivity(self, ACT_HOP)) V_CBotManager_OnEvent(TheBots, EVENT_PLAYER_JUMPED, self, NULL);
        break;
    case PLAYER_SUPERJUMP: RequestActivity(self, ACT_LEAP); break;
    case PLAYER_DIE:
        self->m_IdealActivity = ACT_DIESIMPLE;
        CBasePlayer_DeathSound(self);
        break;
    case PLAYER_ATTACK1:
        if (RequestActivity(self, ACT_RANGE_ATTACK1)) V_CBotManager_OnEvent(TheBots, EVENT_WEAPON_FIRED, self, NULL);
        break;
    case PLAYER_ATTACK2:
        if (RequestActivity(self, ACT_RANGE_ATTACK2)) V_CBotManager_OnEvent(TheBots, EVENT_WEAPON_FIRED, self, NULL);
        break;
    case PLAYER_FLINCH: self->m_IdealActivity = ACT_FLINCH; break;
    case PLAYER_LARGE_FLINCH: self->m_IdealActivity = ACT_LARGE_FLINCH; break;
    case PLAYER_RELOAD:
        if (RequestActivity(self, ACT_RELOAD)) V_CBotManager_OnEvent(TheBots, EVENT_WEAPON_RELOADED, self, NULL);
        break;
    case PLAYER_HOLDBOMB: self->m_IdealActivity = ACT_HOLDBOMB; break;
    }

    switch (self->m_IdealActivity) {
    case ACT_WALK:
        if (!self->m_fSequenceFinished && (self->m_Activity == ACT_RANGE_ATTACK1 || self->m_Activity == ACT_RANGE_ATTACK2 ||
                self->m_Activity == ACT_FLINCH || self->m_Activity == ACT_LARGE_FLINCH || self->m_Activity == ACT_RELOAD)) {
            animDesired = pev->sequence;     /* let it finish */
        } else {
            if (speed <= 135.0f || self->m_flLastFired + (xreal)4.0f >= gpGlobals->time) {
                animDesired = LookupWeaponSequence(self, IsDucking(self) ? "crouch_aim_" : "ref_aim_");
                if (animDesired == -1) animDesired = 0;
                self->m_Activity = ACT_WALK;
            } else {
                animDesired = LookupWeaponSequence(self, "run_");
                if (animDesired == -1) {
                    animDesired = LookupWeaponSequence(self, IsDucking(self) ? "crouch_aim_" : "ref_aim_");
                    if (animDesired == -1) animDesired = 0;
                    self->m_Activity = ACT_RUN;
                    pev->gaitsequence = CBaseAnimating_LookupActivity(self, ACT_RUN);
                } else {
                    self->m_Activity = ACT_RUN;
                    pev->gaitsequence = animDesired;
                }
            }
            if (self->m_Activity == ACT_RUN && Vector_Length(pev->velocity) > 150.0f)
                V_CBotManager_OnEvent(TheBots, EVENT_PLAYER_FOOTSTEP, self, NULL);
        }
        pev->gaitsequence = CBaseAnimating_LookupActivity(self, speed > 135.0f ? ACT_RUN : ACT_WALK);
        break;

    case ACT_HOP:
    case ACT_LEAP:
        if (self->m_Activity == self->m_IdealActivity) return;
        switch (self->m_Activity) {
        case ACT_RANGE_ATTACK1: prefix = "ref_shoot_"; break;
        case ACT_RANGE_ATTACK2: prefix = "ref_shoot2_"; break;
        case ACT_RELOAD: prefix = "ref_reload_"; break;
        default: prefix = "ref_aim_"; break;
        }
        animDesired = LookupWeaponSequence(self, prefix);
        if (animDesired == -1) animDesired = 0;
        RestartSequence(self, animDesired);
        pev->gaitsequence = CBaseAnimating_LookupActivity(self, self->m_IdealActivity == ACT_LEAP ? ACT_LEAP : ACT_HOP);
        self->m_Activity = self->m_IdealActivity;
        break;

    case ACT_RANGE_ATTACK1:
    case ACT_RANGE_ATTACK2:
        self->m_flLastFired = gpGlobals->time;
        if (self->m_IdealActivity == ACT_RANGE_ATTACK1) prefix = IsDucking(self) ? "crouch_shoot_" : "ref_shoot_";
        else prefix = IsDucking(self) ? "crouch_shoot2_" : "ref_shoot2_";
        animDesired = LookupWeaponSequence(self, prefix);
        if (animDesired == -1) animDesired = 0;
        pev->sequence = animDesired;
        pev->frame = 0;
        CBaseAnimating_ResetSequenceInfo(self);
        self->m_Activity = self->m_IdealActivity;
        break;

    case ACT_RELOAD:
        animDesired = LookupWeaponSequence(self, IsDucking(self) ? "crouch_reload_" : "ref_reload_");
        if (animDesired == -1) animDesired = 0;
        RestartSequence(self, animDesired);
        self->m_Activity = self->m_IdealActivity;
        break;

    case ACT_HOLDBOMB:
        animDesired = LookupWeaponSequence(self, IsDucking(self) ? "crouch_aim_" : "ref_aim_");
        if (animDesired == -1) animDesired = 0;
        self->m_Activity = self->m_IdealActivity;
        break;

    case ACT_FLINCH:
    case ACT_LARGE_FLINCH:
        self->m_Activity = self->m_IdealActivity;
        if ((playerAnim == PLAYER_FLINCH || playerAnim == PLAYER_LARGE_FLINCH) && (pev->weapons & (1 << WEAPON_SHIELDGUN)) && self->m_bShieldDrawn) return;
        switch (self->m_LastHitGroup) {
        case HITGROUP_GENERIC: animDesired = CBaseAnimating_LookupSequence(self, g_engfuncs.pfnRandomLong(0, 1) ? "head_flinch" : "gut_flinch"); break;
        case HITGROUP_HEAD:
        case HITGROUP_CHEST: animDesired = CBaseAnimating_LookupSequence(self, "head_flinch"); break;
        case HITGROUP_SHIELD: animDesired = 0; break;
        default: animDesired = CBaseAnimating_LookupSequence(self, "gut_flinch"); break;
        }
        if (animDesired == -1) animDesired = 0;
        break;

    case ACT_DIESIMPLE:
        if (self->m_Activity == self->m_IdealActivity) return;
        self->m_Activity = self->m_IdealActivity;
        SetBodySequence(self, ChooseDeathSequence(self));
        return;

    default:
        if (self->m_Activity == self->m_IdealActivity) return;
        self->m_Activity = self->m_IdealActivity;
        SetBodySequence(self, CBaseAnimating_LookupActivity(self, self->m_IdealActivity));
        return;
    }

    /* the legs, unless jumping */
    if (pev->gaitsequence != hopSeq && pev->gaitsequence != leapSeq) {
        if (IsDucking(self)) pev->gaitsequence = CBaseAnimating_LookupActivity(self, speed == 0 ? ACT_CROUCHIDLE : ACT_CROUCH);
        else if (speed > 135.0f) {
            int runSequence = -1;
            if (self->m_flLastFired + (xreal)4.0f < gpGlobals->time && self->m_Activity != ACT_FLINCH && self->m_Activity != ACT_LARGE_FLINCH) {
                animDesired = runSequence = LookupWeaponSequence(self, "run_");
                if (runSequence == -1) animDesired = LookupWeaponSequence(self, IsDucking(self) ? "crouch_aim_" : "ref_aim_");
                self->m_Activity = ACT_RUN;
            }
            pev->gaitsequence = runSequence != -1 ? runSequence : CBaseAnimating_LookupActivity(self, ACT_RUN);
        } else pev->gaitsequence = CBaseAnimating_LookupActivity(self, speed > 0 ? ACT_WALK : ACT_IDLE);
    }
    if (pev->sequence != animDesired) {
        pev->sequence = animDesired;
        pev->frame = 0;
        CBaseAnimating_ResetSequenceInfo(self);
    }
}
