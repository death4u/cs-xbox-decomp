/* spectator_c2.c - CBaseSpectator, the old free-flying observer (decompiled from default.xbe; ReGameDLL spectator.cpp) */
#include "basedll_c22.h"

GLOBAL(edict_t *, spectator_pGoal);         /* 5BDA58: the spawn spot at which a spectator was put last */

/* 16EF70: CBaseSpectator_SpectatorImpulseCommand (called by SpectatorThink if the spectator entered an impulse) */
void CBaseSpectator_SpectatorImpulseCommand(CBaseEntity *self)
{
    if (self->pev->impulse == 1) {          /* teleport the spectator to the next spawn point */
        edict_t *pPreviousGoal = spectator_pGoal, *pCurrentGoal = spectator_pGoal;
        while (1) {
            pCurrentGoal = g_engfuncs.pfnFindEntityByString(pCurrentGoal, "classname", "info_player_deathmatch");
            if (pCurrentGoal == pPreviousGoal) {        /* looped around, failure */
                g_engfuncs.pfnAlertMessage(at_console, "Could not find a spawn spot.\n");
                break;
            }
            if (!ENT_IS_NULL(pCurrentGoal)) {
                spectator_pGoal = pCurrentGoal;
                SET_ORIGIN(ENT(self->pev), VARS(pCurrentGoal)->origin);
                VectorCopy(VARS(spectator_pGoal)->angles, self->pev->angles);
                self->pev->fixangle = FALSE;
                break;
            }
        }
    } else
        g_engfuncs.pfnAlertMessage(at_console, "Unknown spectator impulse\n");
    self->pev->impulse = 0;
}

/* 16F080: CBaseSpectator_SpectatorThink (called every frame after physics are run) */
void CBaseSpectator_SpectatorThink(CBaseEntity *self)
{
    if (!(self->pev->flags & FL_SPECTATOR)) self->pev->flags = FL_SPECTATOR;
    self->pev->solid = SOLID_NOT;
    self->pev->movetype = MOVETYPE_NOCLIP;
    if (self->pev->impulse) CBaseSpectator_SpectatorImpulseCommand(self);
}
