/* view_c2.c: the view of the player and of the spectator (hlsdk cl_dll/view.cpp) */
#include "ref_params_c2.h"
#include "xmath_c2.h"
#define DRC_FLAG_SIDE (1 << 4)
#define DRC_FLAG_DRAMATIC (1 << 5)
#define DRC_FLAG_FACEPLAYER (1 << 7)
#define DRC_FLAG_FINAL (1 << 9)
#define PM_TRACELINE_PHYSENTSONLY 0
#define ORIGIN_BACKUP 64
#define ORIGIN_MASK (ORIGIN_BACKUP - 1)
typedef struct {
    vec3_t Origins[ORIGIN_BACKUP]; float OriginTime[ORIGIN_BACKUP];
    vec3_t Angles[ORIGIN_BACKUP]; float AngleTime[ORIGIN_BACKUP];
    int CurrentOrigin, CurrentAngle;
} viewinterp_t;
GLOBAL(vec3_t, v_origin);                    /* 56D69C */
GLOBAL(vec3_t, v_angles);                    /* 56D690 */
GLOBAL(vec3_t, v_cl_angles);                 /* 56D6CC */
GLOBAL(vec3_t, v_lastAngles);                /* 56D6A8 */
GLOBAL(float, v_frametime);                  /* 543A88 */
GLOBAL(float, v_lastDistance);               /* 543AAC */
GLOBAL(int, v_resetCamera);                  /* 380958 */
GLOBAL(float, v_idlescale);                  /* 543A78 */
GLOBAL(cvar_t, v_iyaw_cycle); GLOBAL(cvar_t, v_iroll_cycle); GLOBAL(cvar_t, v_ipitch_cycle);     /* 38095C: 2, 0.5, 1; not registered */
GLOBAL(cvar_t, v_iyaw_level); GLOBAL(cvar_t, v_iroll_level); GLOBAL(cvar_t, v_ipitch_level);     /* 380998: 0.3, 0.1, 0.3 */
GLOBAL(cvar_t *, scr_ofsx); GLOBAL(cvar_t *, scr_ofsy); GLOBAL(cvar_t *, scr_ofsz);
GLOBAL(cvar_t *, cl_bobcycle); GLOBAL(cvar_t *, cl_bob); GLOBAL(cvar_t *, cl_bobup); GLOBAL(cvar_t *, cl_waterdist); GLOBAL(cvar_t *, cl_vsmoothing);
GLOBAL(vec3_t, cam_ofs); GLOBAL(int, cam_thirdperson);
GLOBAL(playermove_t *, pmove);               /* 552C34 */
/* statics of V_CalcBob and V_CalcNormalRefdef */
GLOBAL(double, s_bobtime); GLOBAL(float, s_bob); GLOBAL(float, s_bob_lasttime);
GLOBAL(float, s_oldz); GLOBAL(float, s_view_lasttime); GLOBAL(viewinterp_t, ViewInterp); GLOBAL(vec3_t, s_lastorg);

/* CL_IsThirdPerson */
static inline int CL_IsThirdPerson(void) { return cam_thirdperson || (g_iUser1 && g_iUser2 == gEngfuncs.GetLocalPlayer()->index); }

/* Distance */
static inline xreal Distance(const float *v1, const float *v2)
{
    xreal x = (xreal)v1[0] - v2[0], y = (xreal)v1[1] - v2[1], z = (xreal)v1[2] - v2[2];
    return xsqrt(x * x + y * y + z * z);
}

/* PM_GetPhysEntInfo: the number of the entity in the list of solid entities */
static inline int PM_GetPhysEntInfo(int ent) { return ent >= 0 && ent <= pmove->numphysent ? pmove->physents[ent].info : -1; }

/* 19EBA0: V_CalcBob */
float V_CalcBob(ref_params_t *pparams)
{
    if (pparams->onground == -1 || pparams->time == s_bob_lasttime)
        return s_bob;                        /* just use the old value */
    s_bob_lasttime = pparams->time;
    s_bobtime += pparams->frametime;
    xreal cycle = s_bobtime - (xreal)(int)((xreal)s_bobtime / cl_bobcycle->value) * cl_bobcycle->value;
    cycle /= cl_bobcycle->value;
    if (cycle < cl_bobup->value)
        cycle = M_PI * cycle / cl_bobup->value;
    else
        cycle = M_PI + M_PI * (cycle - cl_bobup->value) / ((xreal)1.0 - cl_bobup->value);

    /* bob is proportional to the simulated velocity in the xy plane (don't count Z, or jumping messes it up) */
    xreal bob = xsqrt((xreal)pparams->simvel[0] * pparams->simvel[0] + (xreal)pparams->simvel[1] * pparams->simvel[1]) * cl_bob->value;
    bob = bob * (0.3 + 0.7 * xsin(cycle));
    s_bob = bob;
    if (bob >= 4.0f)
        s_bob = 4.0f;
    else if (s_bob <= -7.0f)
        s_bob = -7.0f;
    return s_bob;
}

/* 19ECC0: V_CalcRoll (angles and velocity by value) */
float V_CalcRoll(float pitch, float yaw, float roll, float vx, float vy, float vz, float rollangle, float rollspeed)
{
    vec3_t angles = { pitch, yaw, roll }, forward, right, up;
    gEngfuncs.pfnAngleVectors(angles, forward, right, up);
    xreal side = (xreal)right[2] * vz + (xreal)right[1] * vy + (xreal)right[0] * vx;
    float sign = side < 0 ? -1 : 1;
    if (side <= 0)
        side = -side;
    if (side < rollspeed)
        return side / rollspeed * rollangle * sign;
    return (xreal)rollangle * sign;
}

/* 19ED60: V_CalcGunAngle */
void V_CalcGunAngle(ref_params_t *pparams)
{
    cl_entity_t *viewent = gEngfuncs.GetViewModel();
    if (!viewent)
        return;
    viewent->angles[YAW] = (xreal)pparams->crosshairangle[YAW] + pparams->viewangles[YAW];
    viewent->angles[PITCH] = (xreal)pparams->crosshairangle[PITCH] * 0.25 - pparams->viewangles[PITCH];
    viewent->angles[ROLL] = viewent->angles[ROLL] - xsin((xreal)v_iroll_cycle.value * pparams->time) * v_iroll_level.value * v_idlescale;
    /* don't apply all of the pitch, to prevent normally unseen parts of the view model from coming into view */
    viewent->angles[PITCH] = viewent->angles[PITCH] - xsin((xreal)v_ipitch_cycle.value * pparams->time) * v_idlescale * ((xreal)v_ipitch_level.value * 0.5);
    viewent->angles[YAW] = viewent->angles[YAW] - xsin((xreal)v_iyaw_cycle.value * pparams->time) * v_iyaw_level.value * v_idlescale;
    VectorCopy(viewent->angles, viewent->curstate.angles);
    VectorCopy(viewent->angles, viewent->latched.prevangles);
}

/* 19EE60: V_AddIdle (idle swaying) */
void V_AddIdle(ref_params_t *pparams)
{
    pparams->viewangles[ROLL] = xsin((xreal)v_iroll_cycle.value * pparams->time) * v_iroll_level.value * v_idlescale + pparams->viewangles[ROLL];
    pparams->viewangles[PITCH] = xsin((xreal)v_ipitch_cycle.value * pparams->time) * v_ipitch_level.value * v_idlescale + pparams->viewangles[PITCH];
    pparams->viewangles[YAW] = xsin((xreal)v_iyaw_cycle.value * pparams->time) * v_iyaw_level.value * v_idlescale + pparams->viewangles[YAW];
}

/* 19EEC0: V_CalcViewRoll (roll is induced by movement and damage) */
void V_CalcViewRoll(ref_params_t *pparams)
{
    cl_entity_t *viewentity = gEngfuncs.GetEntityByIndex(pparams->viewentity);
    if (!viewentity)
        return;
    pparams->viewangles[ROLL] = V_CalcRoll(viewentity->angles[0], viewentity->angles[1], viewentity->angles[2], pparams->simvel[0], pparams->simvel[1], pparams->simvel[2], pparams->movevars->rollangle, pparams->movevars->rollspeed) + pparams->viewangles[ROLL];
    if (pparams->health <= 0 && pparams->viewheight[2] != 0)
        pparams->viewangles[ROLL] = 80;      /* dead view angle */
}

/* 19EF50: V_CalcIntermissionRefdef */
void V_CalcIntermissionRefdef(ref_params_t *pparams)
{
    gEngfuncs.GetLocalPlayer();              /* the player model (visible when out of body): not used */
    cl_entity_t *view = gEngfuncs.GetViewModel();
    VectorCopy(pparams->simorg, pparams->vieworg);
    VectorCopy(pparams->cl_viewangles, pparams->viewangles);
    view->model = NULL;

    float old = v_idlescale;                 /* always idle in the intermission */
    v_idlescale = 1;
    V_AddIdle(pparams);
    if (gEngfuncs.IsSpectateOnly()) {        /* in HLTV we must go to the intermission position by ourselves */
        VectorCopy(gHUD.m_Spectator.m_cameraOrigin, pparams->vieworg);
        VectorCopy(gHUD.m_Spectator.m_cameraAngles, pparams->viewangles);
    }
    v_idlescale = old;

    VectorCopy(pparams->cl_viewangles, v_cl_angles);
    VectorCopy(pparams->vieworg, v_origin);
    VectorCopy(pparams->viewangles, v_angles);
}

/* the eyes are moved away from the waves of the water surface; returns the change of the height */
static inline float V_CalcWaterOffset(ref_params_t *pparams)
{
    vec3_t point;
    int i, waterDist = (int)cl_waterdist->value;
    if (pparams->hardware) {
        int waterEntity = gEngfuncs.PM_WaterEntity(pparams->simorg);
        if (waterEntity >= 0 && waterEntity < pparams->max_entities) {
            cl_entity_t *pwater = gEngfuncs.GetEntityByIndex(waterEntity);
            if (pwater && pwater->model)
                waterDist = (int)((xreal)pwater->curstate.scale * 16 + waterDist);       /* add in the wave height */
        }
    }
    VectorCopy(pparams->vieworg, point);
    if (pparams->waterlevel == 2) {          /* eyes are above the water: make sure we're above the waves */
        point[2] -= waterDist;
        for (i = 0; i < waterDist; i++) {
            if (gEngfuncs.PM_PointContents(point, NULL) > CONTENTS_WATER)
                break;
            point[2] += 1;
        }
        return (xreal)waterDist + point[2] - pparams->vieworg[2];
    }
    point[2] += waterDist;                   /* eyes are under water: make sure we're far enough under */
    for (i = 0; i < waterDist; i++) {
        if (gEngfuncs.PM_PointContents(point, NULL) <= CONTENTS_WATER)
            break;
        point[2] -= 1;
    }
    return (xreal)point[2] - waterDist - pparams->vieworg[2];
}

/* going up stairs: the view follows with at most 150 units per second */
static inline void V_SmoothSteps(ref_params_t *pparams, cl_entity_t *view)
{
    if (pparams->smoothing || !pparams->onground || !((xreal)pparams->simorg[2] - s_oldz > 0)) {
        s_oldz = pparams->simorg[2];
        return;
    }
    xreal steptime = (xreal)pparams->time - s_view_lasttime;
    if (steptime < 0)
        steptime = 0;
    xreal z = steptime * 150 + s_oldz;
    s_oldz = z;
    if (z > pparams->simorg[2])
        s_oldz = pparams->simorg[2];
    if ((xreal)pparams->simorg[2] - s_oldz > 18)
        s_oldz = pparams->simorg[2] - 18;
    xreal delta = (xreal)s_oldz - pparams->simorg[2];
    pparams->vieworg[2] = delta + pparams->vieworg[2];
    view->origin[2] = delta + view->origin[2];
}

/* smooth out the whole view in multiplayer when on trains and lifts: use the origin of cl_vsmoothing seconds ago */
static inline void V_SmoothOrigin(ref_params_t *pparams, cl_entity_t *view)
{
    int i, foundidx = 0;
    vec3_t delta;
    if (!cl_vsmoothing || cl_vsmoothing->value == 0 || !pparams->smoothing || pparams->maxclients <= 1)
        return;
    if (cl_vsmoothing->value < 0)
        gEngfuncs.Cvar_SetValue("cl_vsmoothing", 0);
    float t = pparams->time - cl_vsmoothing->value;
    for (i = 1; i < ORIGIN_MASK; i++) {
        foundidx = ViewInterp.CurrentOrigin - 1 - i;
        if (ViewInterp.OriginTime[foundidx & ORIGIN_MASK] <= t)
            break;
    }
    if (i >= ORIGIN_MASK || ViewInterp.OriginTime[foundidx & ORIGIN_MASK] == 0)
        return;
    int from = foundidx & ORIGIN_MASK, to = (foundidx + 1) & ORIGIN_MASK;
    xreal dt = (xreal)ViewInterp.OriginTime[to] - ViewInterp.OriginTime[from];
    if (!(dt > 0))
        return;
    xreal frac = ((xreal)t - ViewInterp.OriginTime[from]) / dt;
    if (frac > 1)
        frac = 1;
    for (i = 0; i < 3; i++)
        delta[i] = ViewInterp.Origins[to][i] - ViewInterp.Origins[from][i];
    if (!(xsqrt((xreal)delta[0] * delta[0] + (xreal)delta[1] * delta[1] + (xreal)delta[2] * delta[2]) < 64))
        return;                              /* don't interpolate large changes */
    for (i = 0; i < 3; i++) {
        float neworg = frac * delta[i] + ViewInterp.Origins[from][i];
        xreal d = (xreal)neworg - pparams->simorg[i];
        pparams->simorg[i] = d + pparams->simorg[i];
        pparams->vieworg[i] = d + pparams->vieworg[i];
        view->origin[i] = d + view->origin[i];
    }
}

/* 19F080: V_CalcNormalRefdef */
void V_CalcNormalRefdef(ref_params_t *pparams)
{
    vec3_t angles, camAngles = { 0, 0, 0 };
    float waterOffset = 0;
    int i;
    if (gEngfuncs.IsSpectateOnly())          /* the player model (visible when out of body): not used */
        gEngfuncs.GetEntityByIndex(g_iUser2);
    else
        gEngfuncs.GetLocalPlayer();
    cl_entity_t *view = gEngfuncs.GetViewModel();        /* the weapon model (only visible from inside the body) */
    float bob = V_CalcBob(pparams);

    pparams->vieworg[0] = pparams->simorg[0] + pparams->viewheight[0];
    pparams->vieworg[1] = pparams->simorg[1] + pparams->viewheight[1];
    pparams->vieworg[2] = pparams->viewheight[2] + pparams->simorg[2] + bob;
    VectorCopy(pparams->cl_viewangles, pparams->viewangles);
    gEngfuncs.V_CalcShake();
    gEngfuncs.V_ApplyShake(pparams->vieworg, pparams->viewangles, 1.0f);

    /* never let the view origin sit exactly on a node line, because a water plane can disappear when viewed with the eye exactly on it */
    pparams->vieworg[0] += 1.0 / 32;
    pparams->vieworg[1] += 1.0 / 32;
    pparams->vieworg[2] += 1.0 / 32;
    if (pparams->waterlevel >= 2)
        waterOffset = V_CalcWaterOffset(pparams);
    pparams->vieworg[2] += waterOffset;

    V_CalcViewRoll(pparams);
    V_AddIdle(pparams);
    VectorCopy(pparams->cl_viewangles, angles);
    gEngfuncs.pfnAngleVectors(angles, pparams->forward, pparams->right, pparams->up);
    if (pparams->maxclients <= 1)            /* don't allow cheats in multiplayer */
        for (i = 0; i < 3; i++)
            pparams->vieworg[i] = (xreal)pparams->right[i] * scr_ofsy->value + (xreal)pparams->up[i] * scr_ofsz->value + (xreal)pparams->forward[i] * scr_ofsx->value + pparams->vieworg[i];

    if (CL_IsThirdPerson()) {                /* cam_ofs[2] is the distance */
        vec3_t camForward, camRight, camUp;
        camAngles[PITCH] = cam_ofs[0];
        camAngles[YAW] = cam_ofs[1];
        camAngles[ROLL] = 0;
        float distance = cam_ofs[2];
        gEngfuncs.pfnAngleVectors(camAngles, camForward, camRight, camUp);
        for (i = 0; i < 3; i++)
            pparams->vieworg[i] = pparams->vieworg[i] - (xreal)camForward[i] * distance;
    }

    /* give the gun our view angles and set up its position */
    VectorCopy(pparams->cl_viewangles, view->angles);
    V_CalcGunAngle(pparams);
    VectorCopy(pparams->simorg, view->origin);
    view->origin[2] += waterOffset;
    for (i = 0; i < 3; i++)
        view->origin[i] += pparams->viewheight[i];
    gEngfuncs.V_ApplyShake(view->origin, view->angles, 0.9f);      /* let the view model shake at about 10% of the amplitude */
    for (i = 0; i < 3; i++)
        view->origin[i] = (xreal)pparams->forward[i] * bob * 0.4 + view->origin[i];
    view->origin[2] += bob;
    /* throw in a little tilt */
    view->angles[YAW] = view->angles[YAW] - (xreal)bob * 0.5;
    view->angles[ROLL] = view->angles[ROLL] - bob;
    view->angles[PITCH] = view->angles[PITCH] - (xreal)bob * 0.3;
    /* off the X/Z plane of the entity's origin: gives the gun a nice shifting effect when the player looks up and down */
    view->origin[2] -= 1;
    /* keep the amount of weapon visible roughly equal with different FOV */
    if (pparams->viewsize == 110)
        view->origin[2] += 1;
    else if (pparams->viewsize == 100)
        view->origin[2] += 2;
    else if (pparams->viewsize == 90)
        view->origin[2] += 1;
    else if (pparams->viewsize == 80)
        view->origin[2] += 0.5;
    for (i = 0; i < 3; i++)
        pparams->viewangles[i] += pparams->punchangle[i];

    V_SmoothSteps(pparams, view);
    if (Distance(pparams->simorg, s_lastorg) != 0) {
        VectorCopy(pparams->simorg, ViewInterp.Origins[ViewInterp.CurrentOrigin & ORIGIN_MASK]);
        ViewInterp.OriginTime[ViewInterp.CurrentOrigin & ORIGIN_MASK] = pparams->time;
        ViewInterp.CurrentOrigin++;
        VectorCopy(pparams->simorg, s_lastorg);
    }
    V_SmoothOrigin(pparams, view);

    /* store off the angles before munging for third person */
    VectorCopy(pparams->viewangles, v_angles);
    VectorCopy(pparams->viewangles, v_lastAngles);
    if (CL_IsThirdPerson())
        VectorCopy(camAngles, pparams->viewangles);
    if (pparams->viewentity > pparams->maxclients) {     /* override all previous settings if the view entity isn't the client */
        cl_entity_t *viewentity = gEngfuncs.GetEntityByIndex(pparams->viewentity);
        if (viewentity) {
            VectorCopy(viewentity->origin, pparams->vieworg);
            VectorCopy(viewentity->angles, pparams->viewangles);
            VectorCopy(pparams->viewangles, v_angles);
        }
    }
    s_view_lasttime = pparams->time;
    VectorCopy(pparams->vieworg, v_origin);
}

/* 19FA90: V_SmoothInterpolateAngles */
void V_SmoothInterpolateAngles(float *startAngle, float *endAngle, float *finalAngle, float degreesPerSec)
{
    NormalizeAngles(startAngle);
    NormalizeAngles(endAngle);
    for (int i = 0; i < 3; i++) {
        xreal d = (xreal)endAngle[i] - startAngle[i];
        if (d > 180)
            d -= 360;
        else if (d < -180)
            d += 360;
        xreal absd = d > 0 ? d : -d;
        if (absd > 0.01f) {
            xreal frac = (xreal)v_frametime * degreesPerSec, threshold = (xreal)degreesPerSec * 0.25f;
            if (absd < threshold) {
                xreal h = absd / threshold;
                frac = h * h * frac;         /* slow down the last degrees */
            }
            if (frac > absd)
                finalAngle[i] = endAngle[i];
            else if (d > 0)
                finalAngle[i] = startAngle[i] + (float)frac;
            else
                finalAngle[i] = startAngle[i] - (float)frac;
        } else
            finalAngle[i] = endAngle[i];
    }
    NormalizeAngles(finalAngle);
}

/* 19FB90: V_GetChaseOrigin (the origin of the observer, based around the target's position and angles) */
void V_GetChaseOrigin(float *angles, float *origin, float distance, float *returnvec)
{
    vec3_t vecEnd, forward, vecStart;
    pmtrace_t *trace = NULL;
    int ignoreent = -1;                      /* first, ignore no entity */
    gEngfuncs.pfnAngleVectors(angles, forward, NULL, NULL);
    for (int i = 0; i < 3; i++) {
        forward[i] *= -1;
        vecStart[i] = origin[i];
        vecEnd[i] = (xreal)forward[i] * distance + vecStart[i];
    }
    for (int maxLoops = 8; maxLoops > 0; maxLoops--) {
        trace = gEngfuncs.PM_TraceLine(vecStart, vecEnd, PM_TRACELINE_PHYSENTSONLY, 2, ignoreent);
        if (trace->ent <= 0)                 /* a number in the physent list, not the normal entity number */
            break;                           /* we hit the world or nothing: stop the trace */
        cl_entity_t *ent = gEngfuncs.GetEntityByIndex(PM_GetPhysEntInfo(trace->ent));
        if (!ent)
            break;
        if (ent->curstate.solid == SOLID_BSP && !ent->player)
            break;                           /* hit a non-player solid BSP: stop here */
        if (Distance(vecEnd, trace->endpos) < 1)
            break;                           /* close enough to the end */
        ignoreent = trace->ent;              /* ignore the last hit entity */
        VectorCopy(trace->endpos, vecStart);
    }
    for (int i = 0; i < 3; i++)
        returnvec[i] = (xreal)trace->plane.normal[i] * 4 + trace->endpos[i];
    v_lastDistance = Distance(origin, trace->endpos);    /* real distance without offset */
}

/* 19FD50: V_GetDeathCam (looks from the dead player to the killer; commented out in the released SDK) */
void V_GetDeathCam(cl_entity_t *ent1, cl_entity_t *ent2, float *angle, float *origin)
{
    vec3_t newAngle, newOrigin;
    float distance = 168;
    v_lastDistance = (xreal)v_frametime * 96 + v_lastDistance;     /* move units per second back */
    if (v_resetCamera)
        v_lastDistance = 64;
    if (distance > v_lastDistance)
        distance = v_lastDistance;
    VectorCopy(ent1->origin, newOrigin);
    if (ent1->player)
        newOrigin[2] += 17;                  /* head level of a living player */
    if (ent2) {                              /* get the new angle towards the second target */
        for (int i = 0; i < 3; i++)
            newAngle[i] = ent2->origin[i] - ent1->origin[i];
        VectorAngles(newAngle, newAngle);
        newAngle[0] = -newAngle[0];
    } else {                                 /* if no second target is given, look down to the dead player */
        newAngle[0] = 90;
        newAngle[1] = 0;
        newAngle[2] = 0;
    }
    V_SmoothInterpolateAngles(v_lastAngles, newAngle, angle, 120);
    V_GetChaseOrigin(angle, newOrigin, distance, origin);
    VectorCopy(angle, v_lastAngles);
}

/* 19FE90: V_GetSingleTargetCam */
void V_GetSingleTargetCam(cl_entity_t *ent1, float *angle, float *origin)
{
    vec3_t newAngle, newOrigin;
    int flags = gHUD.m_Spectator.m_iObserverFlags;
    int deadPlayer = ent1->player && ent1->curstate.solid == SOLID_NOT;
    float dfactor = flags & DRC_FLAG_DRAMATIC ? -1 : 1;
    float distance = 112 + 16 * dfactor;     /* get close if dramatic */
    if (flags & DRC_FLAG_FINAL)              /* go away in final scenes or if the player just died */
        distance *= 2;
    else if (deadPlayer)
        distance *= 1.5f;
    v_lastDistance = (xreal)v_frametime * 32 + v_lastDistance;     /* move units per second back */
    if (distance > v_lastDistance)
        distance = v_lastDistance;

    VectorCopy(ent1->origin, newOrigin);
    if (ent1->player)
        newOrigin[2] += deadPlayer ? 2 : 17;   /* laying on the ground, or the head level of a living player */
    else
        newOrigin[2] += 8;                   /* an object: must be above the bomb */

    /* no second target: choose the view direction by the primary one */
    VectorCopy(ent1->angles, newAngle);
    xreal yaw = newAngle[YAW];
    if (flags & DRC_FLAG_FACEPLAYER)         /* show dead players from the front, normal players from the back */
        yaw += 180;
    newAngle[PITCH] += 12.5f * dfactor;      /* lower angle if dramatic */
    if (flags & DRC_FLAG_FINAL)              /* a final scene (bomb): show it from a really high position */
        newAngle[PITCH] = 22.5f;
    newAngle[YAW] = flags & DRC_FLAG_SIDE ? yaw + 22.5f : yaw - 22.5f;     /* the side of the object or player */
    V_SmoothInterpolateAngles(v_lastAngles, newAngle, angle, 120);
    V_GetChaseOrigin(angle, newOrigin, distance, origin);
}
