/* entity_c2.c: entity callbacks of the client DLL (hlsdk cl_dll/entity.cpp; CL_IsThirdPerson and CL_CameraOffset from in_camera.cpp) */
#include "cl_dll_c2.h"
GLOBAL(int, cam_thirdperson);
GLOBAL(vec3_t, cam_ofs);
GLOBAL(void *, g_pParticleMan);              /* 552B8C */
GLOBAL(int, gTempEntFrame);                  /* 5BDA5C */
GLOBAL(char, g_ClientVoiceMgr[]);              /* 56D6E8 */
byte CHudSpectator_AddOverviewEntity(CHudSpectator *self, int type, cl_entity_t *ent, const char *modelname);
void CVoiceStatus_CreateEntities(void *self);
xreal VectorNormalize(float *v); xreal Length(const float *v);   /* the result in st0, unrounded (as their C: xreal) */
void VectorMA(const float *veca, float scale, const float *vecb, float *vecc);
long atol(const char *s);
#define INSET_IN_EYE 2

/* 18C4F0: CL_IsThirdPerson */
int CL_IsThirdPerson(void) { return cam_thirdperson || (g_iUser1 && g_iUser2 == gEngfuncs.GetLocalPlayer()->index); }

/* 18C520: CL_CameraOffset */
void CL_CameraOffset(float *ofs) { VectorCopy(cam_ofs, ofs); }

/* 18C540: HUD_AddEntity (return 0 to filter an entity from the visible list) */
int HUD_AddEntity(int type, cl_entity_t *ent, const char *modelname)
{
    if (g_iUser1) {
        CHudSpectator_AddOverviewEntity(&gHUD.m_Spectator, type, ent, modelname);
        if ((g_iUser1 == OBS_IN_EYE || gHUD.m_Spectator.m_pip->value == INSET_IN_EYE) && ent->index == g_iUser2)
            return 0;                        /* do not draw the player we are following in eye */
    }
    return 1;
}

/* 18C5A0: HUD_TxferLocalOverrides (the clientdata carries the local player's origin with extra precision) */
void HUD_TxferLocalOverrides(entity_state_t *state, const clientdata_t *client)
{
    VectorCopy(client->origin, state->origin);
    state->iuser1 = client->iuser1;
    state->iuser2 = client->iuser2;
    state->iuser3 = client->iuser3;
}

/* 18C5E0: HUD_ProcessPlayerState (copy the fields received over the network to the player state) */
void HUD_ProcessPlayerState(entity_state_t *dst, const entity_state_t *src)
{
    VectorCopy(src->origin, dst->origin);
    VectorCopy(src->angles, dst->angles);
    VectorCopy(src->velocity, dst->velocity);
    dst->frame = src->frame;
    dst->modelindex = src->modelindex;
    dst->skin = src->skin;
    dst->effects = src->effects;
    dst->weaponmodel = src->weaponmodel;
    dst->movetype = src->movetype;
    dst->sequence = src->sequence;
    dst->animtime = src->animtime;
    dst->solid = src->solid;
    dst->rendermode = src->rendermode;
    dst->renderamt = src->renderamt;
    dst->rendercolor[0] = src->rendercolor[0];
    dst->rendercolor[1] = src->rendercolor[1];
    dst->rendercolor[2] = src->rendercolor[2];
    dst->renderfx = src->renderfx;
    dst->framerate = src->framerate;
    dst->body = src->body;
    memcpy(dst->controller, src->controller, 4);
    memcpy(dst->blending, src->blending, 2);
    VectorCopy(src->basevelocity, dst->basevelocity);
    dst->friction = src->friction;
    dst->gravity = src->gravity;
    dst->gaitsequence = src->gaitsequence;
    dst->spectator = src->spectator;
    dst->usehull = src->usehull;
    dst->playerclass = src->playerclass;
    dst->team = src->team;
    dst->colormap = src->colormap;
    int index = gEngfuncs.GetLocalPlayer()->index;
    if (dst->number == index) {              /* keep the local player's data for other parts of the client DLL */
        g_iTeamNumber = g_PlayerExtraInfo[index].teamnumber;
        g_iUser1 = src->iuser1;
        g_iUser2 = src->iuser2;
        g_iUser3 = src->iuser3;
    }
    dst->fuser1 = src->fuser1;
}

/* 18C780: HUD_TxferPredictionData (carry the client-side state over from the frame the server acknowledged) */
void HUD_TxferPredictionData(entity_state_t *ps, const entity_state_t *pps, clientdata_t *pcd, const clientdata_t *ppcd, weapon_data_t *wd, const weapon_data_t *pwd)
{
    ps->oldbuttons = pps->oldbuttons;
    ps->flFallVelocity = pps->flFallVelocity;
    ps->iStepLeft = pps->iStepLeft;
    ps->playerclass = pps->playerclass;
    pcd->viewmodel = ppcd->viewmodel;
    pcd->m_iId = ppcd->m_iId;
    pcd->ammo_shells = ppcd->ammo_shells;
    pcd->ammo_nails = ppcd->ammo_nails;
    pcd->ammo_cells = ppcd->ammo_cells;
    pcd->ammo_rockets = ppcd->ammo_rockets;
    pcd->m_flNextAttack = ppcd->m_flNextAttack;
    pcd->fov = ppcd->fov;
    pcd->weaponanim = ppcd->weaponanim;
    pcd->tfstate = ppcd->tfstate;
    pcd->maxspeed = ppcd->maxspeed;
    pcd->deadflag = ppcd->deadflag;
    pcd->iuser1 = ppcd->iuser1;
    pcd->iuser2 = ppcd->iuser2;
    pcd->iuser3 = ppcd->iuser3;
    if (gEngfuncs.IsSpectateOnly()) {        /* tell the engine whom we want to spectate and how */
        pcd->iuser1 = g_iUser1;
        pcd->iuser2 = g_iUser2;
        pcd->iuser3 = g_iUser3;
    }
    VectorCopy(ppcd->vuser2, pcd->vuser2);
    VectorCopy(ppcd->vuser3, pcd->vuser3);
    VectorCopy(ppcd->vuser4, pcd->vuser4);
    memcpy(wd, pwd, 32 * sizeof(weapon_data_t));
}

/* 18C8F0: HUD_CreateEntities */
void HUD_CreateEntities(void) { CVoiceStatus_CreateEntities(g_ClientVoiceMgr); }

typedef struct { int frame, event, type; char options[64]; } mstudioevent_t;
/* 18C900: HUD_StudioEvent (muzzle flashes and sounds of the animations) */
void HUD_StudioEvent(const mstudioevent_t *event, cl_entity_t *entity)
{
    switch (event->event) {
    case 5001: gEngfuncs.pEfxAPI->R_MuzzleFlash(entity->attachment[0], atol(event->options)); break;
    case 5011: gEngfuncs.pEfxAPI->R_MuzzleFlash(entity->attachment[1], atol(event->options)); break;
    case 5021: gEngfuncs.pEfxAPI->R_MuzzleFlash(entity->attachment[2], atol(event->options)); break;
    case 5031: gEngfuncs.pEfxAPI->R_MuzzleFlash(entity->attachment[3], atol(event->options)); break;
    case 5002: gEngfuncs.pEfxAPI->R_SparkEffect(entity->attachment[0], atol(event->options), -100, 100); break;
    case 5004: gEngfuncs.pfnPlaySoundByNameAtLocation(event->options, 1.0f, entity->attachment[0]); break;
    }
}

enum {
    FTENT_SINEWAVE = 1, FTENT_GRAVITY = 2, FTENT_ROTATE = 4, FTENT_SLOWGRAVITY = 8, FTENT_SMOKETRAIL = 0x10, FTENT_COLLIDEWORLD = 0x20,
    FTENT_FLICKER = 0x40, FTENT_FADEOUT = 0x80, FTENT_SPRANIMATE = 0x100, FTENT_HITSOUND = 0x200, FTENT_SPIRAL = 0x400, FTENT_SPRCYCLE = 0x800,
    FTENT_COLLIDEALL = 0x1000, FTENT_PERSIST = 0x2000, FTENT_COLLIDEKILL = 0x4000, FTENT_PLYRATTACHMENT = 0x8000, FTENT_SPRANIMATELOOP = 0x10000,
    FTENT_SPARKSHOWER = 0x20000, FTENT_NOMODEL = 0x40000, FTENT_CLIENTCUSTOM = 0x80000,
    FTENT_LOOKAHEAD = 0x100000,              /* names guessed: collide 36 units ahead, keep the entity when its animation ends */
    FTENT_NOPHYSICS = 0x200000,              /* no collision and gravity */
};
enum { PM_STUDIO_BOX = 2, PM_WORLD_ONLY = 8 };
#define TRICKLE_FRAMES 32

/* p4 (round 6, docs/cpu_p4.md): the world-only collision traces of the temp entities (shells, debris, sparks),
 * prefetched on the job workers as the rain drops' (particleman_c2.c, cl_events_w40.c): the segment each will trace
 * this frame is predicted with the loop's own expressions (plain and spiral motion, spark showers, the look-ahead);
 * EV_PlayerTrace uses a prefetched result only for bit-identical inputs and context, so a wrong prediction (or a temp
 * entity that dies or changes first) only costs its trace */
extern int g_evPrefetch;
void EV_TracePrefetchWorldHull(int n, const float (*starts)[3], const float (*ends)[3], int traceFlags, int ignore_pe, int hull);
static float s_tentFrom[512][3], s_tentTo[512][3];
void TempEntPrefetch(TEMPENTITY *pTemp, double frametime, double client_time)   /* (not static: test_prefetch_hits_p4) */
{
    int n = 0;
    if (!g_evPrefetch) return;
    for (; pTemp && n < 512; pTemp = pTemp->next) {
        const int flags = pTemp->flags;
        cl_entity_t *ent = &pTemp->entity;
        const float *vel = ent->baseline.origin;
        float o[3];
        if (!(flags & FTENT_COLLIDEWORLD) || (flags & (FTENT_COLLIDEALL | FTENT_NOPHYSICS | FTENT_PLYRATTACHMENT | FTENT_SINEWAVE)))
            continue;
        if (flags & FTENT_SPARKSHOWER) {
            o[0] = ent->origin[0]; o[1] = ent->origin[1]; o[2] = ent->origin[2];
        } else if (flags & FTENT_SPIRAL) {
            o[0] = sinl(client_time * 20.0 + (int)pTemp) * 8.0 + vel[0] * frametime + ent->origin[0];
            o[1] = sinl(client_time * 30.0 + (int)pTemp) * 4.0 + vel[1] * frametime + ent->origin[1];
            o[2] = vel[2] * frametime + ent->origin[2];
        } else {
            o[0] = vel[0] * frametime + ent->origin[0];
            o[1] = vel[1] * frametime + ent->origin[1];
            o[2] = vel[2] * frametime + ent->origin[2];
        }
        VectorCopy(ent->origin, s_tentFrom[n]);
        if (flags & FTENT_LOOKAHEAD) {
            vec3_t dir;
            const float *prev = ent->origin;
            VectorCopy(vel, dir);
            VectorNormalize(dir);
            float dz = dir[2] * 36.0f;
            s_tentTo[n][0] = (xreal)dir[0] * 36.0f + prev[0];
            s_tentTo[n][1] = (xreal)dir[1] * 36.0f + prev[1];
            s_tentTo[n][2] = dz + prev[2];
        } else
            VectorCopy(o, s_tentTo[n]);
        n++;
    }
    if (n >= 8) EV_TracePrefetchWorldHull(n, (const float (*)[3])s_tentFrom, (const float (*)[3])s_tentTo, PM_STUDIO_BOX | PM_WORLD_ONLY, -1, 2);
}

/* 18CA50: HUD_TempEntUpdate (simulation and cleanup of temporary entities) */
void HUD_TempEntUpdate(double frametime, double client_time, double cl_gravity, TEMPENTITY **ppTempEntFree, TEMPENTITY **ppTempEntActive,
                       int (*Callback_AddVisibleEntity)(cl_entity_t *pEntity), void (*Callback_TempEntPlaySound)(TEMPENTITY *pTemp, float damp))
{
    TEMPENTITY *pTemp, *pnext, *pprev = NULL;
    if (g_pParticleMan)
        V_ParticleManApi_SetVariables(g_pParticleMan, cl_gravity, gHUD.m_vecAngles[0], gHUD.m_vecAngles[1], gHUD.m_vecAngles[2]);
    if (!*ppTempEntActive)
        return;
    /* run the player prediction code so that the client has the player list for entities that collide with players */
    gEngfuncs.pEventAPI->EV_SetUpPlayerPrediction(FALSE, TRUE);
    gEngfuncs.pEventAPI->EV_PushPMStates();
    gEngfuncs.pEventAPI->EV_SetSolidPlayers(-1);
    gTempEntFrame = (gTempEntFrame + 1) & (TRICKLE_FRAMES - 1);
    pTemp = *ppTempEntActive;
    if (frametime > 0) TempEntPrefetch(pTemp, frametime, client_time);   /* p4: their world traces, ahead on the job workers */
    if (frametime <= 0) {                    /* paused: only draw */
        for (; pTemp; pTemp = pTemp->next)
            if (!(pTemp->flags & FTENT_NOMODEL))
                Callback_AddVisibleEntity(&pTemp->entity);
        gEngfuncs.pEventAPI->EV_PopPMStates();
        return;
    }
    float fastFreq = client_time * 5.5;
    xreal fall = -((xreal)frametime * cl_gravity);
    float gravity = fall, gravitySlow = fall * 0.5;
    for (; pTemp; pTemp = pnext) {
        cl_entity_t *ent = &pTemp->entity;
        /* Vita: baseline / prevstate sit at odd offsets in the packed entity states (gTempEnts): unaligned-safe pointers,
         * and the engine calls get aligned copies (round 20: p2's checker, long matches) */
        typedef float __attribute__((aligned(1))) te_uf;
        te_uf *vel = ent->baseline.origin, *angvel = ent->baseline.angles, *prev = ent->prevstate.origin;
        vec3_t prevA_, velA_;
        float life = pTemp->die - client_time;
        int active = 1;
        pnext = pTemp->next;
        if (life < 0) {
            active = 0;
            if (pTemp->flags & FTENT_FADEOUT) {
                if (!ent->curstate.rendermode)
                    ent->curstate.rendermode = 2;   /* kRenderTransTexture */
                int renderamt = (int)(((xreal)life * pTemp->fadeSpeed + 1.0f) * (int)ent->baseline.renderamt);
                ent->curstate.renderamt = renderamt;
                active = renderamt > 0;
            }
        }
        if (!active) {                       /* kill it */
            pTemp->next = *ppTempEntFree;
            *ppTempEntFree = pTemp;
            if (!pprev)
                *ppTempEntActive = pnext;
            else
                pprev->next = pnext;
            continue;
        }
        pprev = pTemp;
        VectorCopy(ent->origin, prev);
        if (pTemp->flags & FTENT_SPARKSHOWER) {
            if (ent->baseline.scale < client_time) {   /* scale is the time of the next spark */
                gEngfuncs.pEfxAPI->R_SparkEffect(ent->origin, 8, -200, 200);
                xreal left = ent->baseline.framerate - 0.1;   /* framerate is the time left */
                ent->baseline.framerate = left;
                if (left <= 0)
                    pTemp->die = client_time;
                else {
                    pTemp->die = client_time + 0.5;
                    ent->baseline.scale = client_time + 0.1;
                }
            }
        } else if (pTemp->flags & FTENT_PLYRATTACHMENT) {
            cl_entity_t *pClient = gEngfuncs.GetEntityByIndex(pTemp->clientIndex);
            ent->origin[0] = pClient->origin[0] + pTemp->tentOffset[0];
            ent->origin[1] = pClient->origin[1] + pTemp->tentOffset[1];
            ent->origin[2] = pClient->origin[2] + pTemp->tentOffset[2];
        } else if (pTemp->flags & FTENT_SINEWAVE) {
            xreal x = vel[0] * frametime + pTemp->x;
            pTemp->x = x;
            pTemp->y = vel[1] * frametime + pTemp->y;
            ent->origin[0] = x + sinl(ent->prevstate.frame * client_time + vel[2]) * ((xreal)ent->curstate.framerate * 10.0f);
            ent->origin[1] = sinl((xreal)fastFreq + vel[2] + 0.7) * ((xreal)ent->curstate.framerate * 8.0f) + pTemp->y;
            ent->origin[2] = vel[2] * frametime + ent->origin[2];
        } else if (pTemp->flags & FTENT_SPIRAL) {
            ent->origin[0] = sinl(client_time * 20.0 + (int)pTemp) * 8.0 + vel[0] * frametime + ent->origin[0];
            ent->origin[1] = sinl(client_time * 30.0 + (int)pTemp) * 4.0 + vel[1] * frametime + ent->origin[1];
            ent->origin[2] = vel[2] * frametime + ent->origin[2];
        } else {
            ent->origin[0] = vel[0] * frametime + ent->origin[0];
            ent->origin[1] = vel[1] * frametime + ent->origin[1];
            ent->origin[2] = vel[2] * frametime + ent->origin[2];
        }
        if (pTemp->flags & FTENT_SPRANIMATE) {
            xreal frame = ent->curstate.framerate * frametime + ent->curstate.frame;
            ent->curstate.frame = frame;
            if (frame >= pTemp->frameMax) {
                ent->curstate.frame = frame - (int)frame;
                if (pTemp->flags & FTENT_LOOKAHEAD)
                    continue;
                if (!(pTemp->flags & FTENT_SPRANIMATELOOP)) {
                    pTemp->die = client_time;   /* this animating sprite does not loop, so kill it */
                    continue;
                }
            }
        } else if (pTemp->flags & FTENT_SPRCYCLE) {
            xreal frame = frametime * 10.0 + ent->curstate.frame;
            ent->curstate.frame = frame;
            if (frame >= pTemp->frameMax)
                ent->curstate.frame = frame - (int)frame;
        }
        if (pTemp->flags & FTENT_ROTATE) {
            ent->angles[0] = angvel[0] * frametime + ent->angles[0];
            ent->angles[1] = angvel[1] * frametime + ent->angles[1];
            ent->angles[2] = angvel[2] * frametime + ent->angles[2];
            VectorCopy(ent->angles, ent->latched.prevangles);
        }
        if (pTemp->flags & (FTENT_COLLIDEALL | FTENT_COLLIDEWORLD) && !(pTemp->flags & FTENT_NOPHYSICS)) {
            vec3_t traceNormal;
            float traceFraction = 1;
            pmtrace_t pmtrace;
            if (pTemp->flags & FTENT_COLLIDEALL) {
                gEngfuncs.pEventAPI->EV_SetTraceHull(2);
                VectorCopy(prev, prevA_); gEngfuncs.pEventAPI->EV_PlayerTrace(prevA_, ent->origin, PM_STUDIO_BOX, -1, &pmtrace);
                if (pmtrace.fraction != 1) {
                    physent_t *pe = gEngfuncs.pEventAPI->EV_GetPhysent(pmtrace.ent);
                    if (!pmtrace.ent || pe->info != pTemp->clientIndex) {
                        traceFraction = pmtrace.fraction;
                        VectorCopy(pmtrace.plane.normal, traceNormal);
                        if (pTemp->hitcallback)
                            pTemp->hitcallback(pTemp, &pmtrace);
                    }
                }
            } else {
                gEngfuncs.pEventAPI->EV_SetTraceHull(2);
                if (pTemp->flags & FTENT_LOOKAHEAD) {
                    vec3_t dir, ahead;
                    VectorCopy(vel, dir);
                    VectorNormalize(dir);
                    float dz = dir[2] * 36.0f;
                    ahead[0] = (xreal)dir[0] * 36.0f + prev[0];
                    ahead[1] = (xreal)dir[1] * 36.0f + prev[1];
                    ahead[2] = dz + prev[2];
                    VectorCopy(prev, prevA_); gEngfuncs.pEventAPI->EV_PlayerTrace(prevA_, ahead, PM_STUDIO_BOX | PM_WORLD_ONLY, -1, &pmtrace);
                } else {
                    VectorCopy(prev, prevA_); gEngfuncs.pEventAPI->EV_PlayerTrace(prevA_, ent->origin, PM_STUDIO_BOX | PM_WORLD_ONLY, -1, &pmtrace);
                }
                if (pmtrace.fraction != 1) {
                    traceFraction = pmtrace.fraction;
                    VectorCopy(pmtrace.plane.normal, traceNormal);
                    if (pTemp->flags & FTENT_SPARKSHOWER) {   /* chop the speed a bit more */
                        vel[0] *= 0.6f;
                        vel[1] *= 0.6f;
                        vel[2] *= 0.6f;
                        if ((VectorCopy(vel, velA_), Length(velA_)) < 10)
                            ent->baseline.framerate = 0;
                    }
                    if (pTemp->hitcallback)
                        pTemp->hitcallback(pTemp, &pmtrace);
                }
            }
            if (traceFraction != 1) {        /* reflect */
                xreal dt = (xreal)traceFraction * frametime;
                ent->origin[0] = dt * vel[0] + prev[0];   /* the point of contact */
                ent->origin[1] = dt * vel[1] + prev[1];
                ent->origin[2] = dt * vel[2] + prev[2];
                float damp = pTemp->bounceFactor;
                if (pTemp->flags & (FTENT_GRAVITY | FTENT_SLOWGRAVITY)) {
                    damp = damp * 0.5;
                    if (traceNormal[2] > 0.9 && vel[2] <= 0 && vel[2] >= (xreal)gravity * 3.0f) {   /* hit the floor and stay there */
                        damp = 0;
                        pTemp->flags &= ~(FTENT_ROTATE | FTENT_GRAVITY | FTENT_SLOWGRAVITY | FTENT_COLLIDEWORLD | FTENT_SMOKETRAIL);
                        ent->angles[0] = 0;
                        ent->angles[2] = 0;
                    }
                }
                if (pTemp->hitSound)
                    Callback_TempEntPlaySound(pTemp, damp);
                if (pTemp->flags & FTENT_COLLIDEKILL) {   /* die on impact */
                    pTemp->flags &= ~FTENT_FADEOUT;
                    pTemp->die = client_time;
                } else {
                    if (damp != 0) {
                        VectorCopy(vel, velA_); VectorMA(velA_, ((xreal)traceNormal[2] * vel[2] + (xreal)traceNormal[1] * vel[1] + (xreal)traceNormal[0] * vel[0]) * -2.0f, traceNormal, velA_); VectorCopy(velA_, vel);
                        ent->angles[1] = -ent->angles[1];   /* rough: reflect the rotation in the horizontal plane */
                    }
                    if (damp != 1) {
                        vel[0] = damp * vel[0];
                        vel[1] = damp * vel[1];
                        vel[2] = damp * vel[2];
                        ent->angles[0] *= 0.9f;
                        ent->angles[1] *= 0.9f;
                        ent->angles[2] *= 0.9f;
                    }
                }
            }
        }
        if (pTemp->flags & FTENT_FLICKER && gTempEntFrame == ent->curstate.effects) {
            dlight_t *dl = gEngfuncs.pEfxAPI->CL_AllocDlight(0);
            VectorCopy(ent->origin, dl->origin);
            dl->radius = 60;
            dl->r = 255;
            dl->g = 120;
            dl->b = 0;
            dl->die = client_time + 0.01;
        }
        if (pTemp->flags & FTENT_SMOKETRAIL) {
            VectorCopy(prev, prevA_); gEngfuncs.pEfxAPI->R_RocketTrail(prevA_, ent->origin, 1); VectorCopy(prevA_, prev);   /* (it moves its start) */
        }
        if (!(pTemp->flags & FTENT_NOPHYSICS)) {
            if (pTemp->flags & FTENT_GRAVITY)
                vel[2] += gravity;
            else if (pTemp->flags & FTENT_SLOWGRAVITY)
                vel[2] += gravitySlow;
        }
        if (pTemp->flags & FTENT_CLIENTCUSTOM && pTemp->callback)
            pTemp->callback(pTemp, frametime, client_time);
        if (!(pTemp->flags & FTENT_NOMODEL) && !Callback_AddVisibleEntity(ent) && !(pTemp->flags & FTENT_PERSIST)) {   /* not visible: kill it */
            pTemp->flags &= ~FTENT_FADEOUT;
            pTemp->die = client_time;
        }
    }
    gEngfuncs.pEventAPI->EV_PopPMStates();
}
