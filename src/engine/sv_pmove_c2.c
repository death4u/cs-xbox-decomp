/* sv_pmove_c2.c: runs the clients' movement commands on the server, with lag compensation (sv_user.c, decompiled from default.xbe) */
#include "sv_user_c2.h"
#ifdef PLATFORM_VITA
#include <arm_neon.h>
#endif
#ifdef PLATFORM_VITA                 /* the server thread's own copies (src/common/plat_svt_split.h, docs/server_thread.md 10) */
#include "plat_svt_split.h"
SVT_SPLIT_EXTERN(pmove);
#define pmove SVT_SEL(pmove)
#endif

/* what SV_SetupMove changed for one client */
typedef struct {
    int active, needrelink;
    vec3_t neworg, oldorg, initial_correction_org;   /* 08 14 20 */
    vec3_t oldabsmin, oldabsmax;                     /* 2C 38 */
    int deadflag;                                    /* 44 */
    vec3_t temp_org;                                 /* 48 */
    int temp_org_setflag;                            /* 54 */
} sv_adjusted_positions_t;
GLOBAL(sv_adjusted_positions_t, truepositions[17]);  /* 4E46C0 */
GLOBAL(int, nofind);                                 /* 551F8C: SV_SetupMove did nothing to restore */
#define MAX_LAG 1.5

/* ---- callbacks of pm_shared */
/* 0A6910: PM_SV_PlaybackEventFull */
void PM_SV_PlaybackEventFull(int flags, int clientindex, unsigned short eventindex, float delay, float *origin, float *angles, float fparam1, float fparam2,
    int iparam1, int iparam2, int bparam1, int bparam2)
{
    EV_SV_Playback(flags | 1, clientindex, eventindex, delay, origin, angles, fparam1, fparam2, iparam1, iparam2, bparam1, bparam2);   /* FEV_NOTHOST */
}

/* 0A6960: PM_SV_PlaySound (not to the client itself: it predicts the sound) */
void PM_SV_PlaySound(int channel, const char *sample, float volume, float attenuation, int fFlags, int pitch)
{
    SV_StartSound(1, host_client->edict, channel, sample, (int)(volume * 255.0f), attenuation, fFlags, pitch);
}

/* 0A69B0: PM_SV_TraceTexture */
const char *PM_SV_TraceTexture(int ground, float *vstart, float *vend)
{
    physent_t *pe;
    edict_t *ent;
    if (ground < 0 || ground >= pmove->numphysent) return NULL;
    pe = &pmove->physents[ground];
    if (!pe->model || pe->info < 0 || pe->info >= sv.max_edicts) return NULL;
    ent = &sv.edicts[pe->info];
    if (!ent) return NULL;
    return PF_TraceTexture(ent, vstart, vend);
}

/* ---- lag compensation */
/* the client compensates for its lag itself and the server lets it */
static inline int LagCompensated(const client_t *cl) { return cl->lw && cl->lc && sv_unlag.value != 0 && svs.maxclients > 1 && cl->active; }

/* 0AA960: SV_UnlagCheckTeleport (the player jumped more than 128 units between two frames) */
qboolean SV_UnlagCheckTeleport(const float *v1, const float *v2)
{
    for (int i = 0; i < 3; i++)
        if (fabs_x((xreal)v2[i] - v1[i]) > 128.0) return TRUE;
    return FALSE;
}

/* 0AA990: SV_GetTrueOrigin (where the player really is while the players are moved back in time) */
void SV_GetTrueOrigin(int player, float *origin)
{
    if (!LagCompensated(host_client) || player < 0 || player >= svs.maxclients) return;
    if (truepositions[player].active && truepositions[player].needrelink) VectorCopy(truepositions[player].oldorg, origin);
}

/* 0AAA10: SV_GetTrueMinMax */
void SV_GetTrueMinMax(int player, float **fmin, float **fmax)
{
    if (!LagCompensated(host_client) || player < 0 || player >= svs.maxclients) return;
    if (truepositions[player].active && truepositions[player].needrelink) {
        *fmin = truepositions[player].oldabsmin;
        *fmax = truepositions[player].oldabsmax;
    }
}

/* 0AAA90: SV_FindEntInPack */
entity_state_t *SV_FindEntInPack(int index, packet_entities_t *pack)
{
    for (int i = 0; i < pack->num_entities; i++)
        if (pack->entities[i]->state.number == index) return &pack->entities[i]->state;
    return NULL;
}

/* 0AAAC0: SV_SetupMove (moves the other players back to where the client saw them when it sent the command) */
void SV_SetupMove(client_t *cl)
{
    client_frame_t *frame = NULL, *nextFrame = NULL;
    double targettime;
    float clientLatency, frac;
    int i;
    memset(truepositions, 0, sizeof(truepositions));
    nofind = TRUE;
    if (!gEntityInterface.pfnAllowLagCompensation() || !LagCompensated(cl)) return;
    nofind = FALSE;
    for (i = 0; i < svs.maxclients; i++) {
        client_t *other = &svs.clients[i];
        if (other == cl || !other->active) continue;
        VectorCopy(other->edict->v.origin, truepositions[i].oldorg);
        VectorCopy(other->edict->v.absmin, truepositions[i].oldabsmin);
        VectorCopy(other->edict->v.absmax, truepositions[i].oldabsmax);
        truepositions[i].active = TRUE;
    }

    clientLatency = cl->latency > MAX_LAG ? MAX_LAG : cl->latency;
    if (sv_maxunlag.value != 0) {
        if (sv_maxunlag.value < 0.0) Cvar_SetValue("sv_maxunlag", 0);
        if (clientLatency >= sv_maxunlag.value) clientLatency = sv_maxunlag.value;
    }
    {
        xreal interp = cl->lastcmd.lerp_msec * 0.001f, target;
        if (interp > 0.1f) interp = 0.1f;
        if (interp < cl->next_messageinterval) interp = cl->next_messageinterval;
        target = realtime - clientLatency - interp + sv_unlagpush.value;
        if (target > realtime) target = realtime;
        targettime = target;
    }

    /* the newest frame that is older than that time, and the one behind it */
    for (i = 0; i < SV_UPDATE_BACKUP; i++) {
        frame = &cl->frames[(cl->netchan.outgoing_sequence + SV_UPDATE_BACKUP * 64 - i - 1) % SV_UPDATE_BACKUP];
        for (int j = 0; j < frame->entities.num_entities; j++) {
            const entity_state_t *state = &frame->entities.entities[j]->state;
            sv_adjusted_positions_t *pos;
            if (state->number < 1 || state->number >= svs.maxclients) continue;   /* sic: not the last client */
            pos = &truepositions[state->number - 1];
            if (pos->deadflag) continue;
            if ((short)state->health <= 0) pos->deadflag = TRUE;
            if (state->effects & EF_NOINTERP) pos->deadflag = TRUE;
            if (!pos->temp_org_setflag) pos->temp_org_setflag = TRUE;
            else if (SV_UnlagCheckTeleport(pos->temp_org, state->origin)) pos->deadflag = TRUE;
            VectorCopy(state->origin, pos->temp_org);
        }
        if (frame->senttime < targettime) break;
        nextFrame = frame;
    }
    if (i >= SV_UPDATE_BACKUP || targettime - (xreal)frame->senttime > 1.0) {
        memset(truepositions, 0, sizeof(truepositions));
        nofind = TRUE;
        return;
    }
    frac = 0;
    if (!nextFrame) {
        nextFrame = frame;
    } else {
        xreal time = (xreal)nextFrame->senttime - frame->senttime;
        if (time != 0) {
            xreal f = (targettime - (xreal)frame->senttime) / time;
            if (f > 1.0) f = 1.0;
            if (f < 0.0) f = 0.0;
            frac = f;
        }
    }
    for (i = 0; i < frame->entities.num_entities; i++) {
        const entity_state_t *state = &frame->entities.entities[i]->state, *next;
        sv_adjusted_positions_t *pos;
        client_t *other;
        vec3_t origin;
        if (state->number < 1 || state->number >= svs.maxclients) continue;
        other = &svs.clients[state->number - 1];
        pos = &truepositions[state->number - 1];
        if (other == cl || !other->active || pos->deadflag || !pos->active) continue;
        next = SV_FindEntInPack(state->number, &nextFrame->entities);
        if (next) {
            xreal dx = (xreal)next->origin[0] - state->origin[0], dy = (xreal)next->origin[1] - state->origin[1];
            float dz = next->origin[2] - state->origin[2];
            origin[0] = dx * frac + state->origin[0];
            origin[1] = dy * frac + state->origin[1];
            origin[2] = (xreal)dz * frac + state->origin[2];
        } else {
            VectorCopy(state->origin, origin);
        }
        VectorCopy(origin, pos->neworg);
        VectorCopy(origin, pos->initial_correction_org);
        if (!VectorCompare(other->edict->v.origin, origin)) {
            VectorCopy(origin, other->edict->v.origin);
            SV_LinkEdict(other->edict, FALSE);
            pos->needrelink = TRUE;
        }
    }
}

/* 0AB3A0: SV_RestoreMove (puts the players back, unless the command moved them) */
void SV_RestoreMove(client_t *cl)
{
    if (nofind) {
        nofind = FALSE;
        return;
    }
    if (!gEntityInterface.pfnAllowLagCompensation() || !LagCompensated(cl)) return;
    for (int i = 0; i < svs.maxclients; i++) {
        sv_adjusted_positions_t *pos = &truepositions[i];
        client_t *other = &svs.clients[i];
        if (other == cl || !other->active) continue;
        if (VectorCompare(pos->oldorg, pos->neworg) || !pos->needrelink || !pos->active) continue;
        if (VectorCompare(other->edict->v.origin, pos->initial_correction_org)) {
            VectorCopy(pos->oldorg, other->edict->v.origin);
            SV_LinkEdict(other->edict, FALSE);
        }
    }
}

/* ---- the world as pm_shared sees it */
/* 0A89F0: SV_CopyEdictToPhysent */
void SV_CopyEdictToPhysent(physent_t *pe, int e, edict_t *check)
{
    struct model_s *model;
    pe->info = e;
    VectorCopy(check->v.origin, pe->origin);
    if (e >= 1 && e <= svs.maxclients) {
        SV_GetTrueOrigin(e - 1, pe->origin);
        pe->player = pe->info;
    } else {
        pe->player = 0;
    }
    VectorCopy(check->v.angles, pe->angles);
    pe->studiomodel = NULL;
    pe->rendermode = check->v.rendermode;
    pe->model = NULL;
    if (check->v.solid == SOLID_BSP || (check->v.solid == SOLID_NOT && check->v.modelindex)) {
        model = sv.models[check->v.modelindex];
        pe->model = (pm_model_t *)model;
        Q_strncpy_inl(pe->name, model->name, 32);
        pe->name[31] = 0;
    } else if (check->v.solid == SOLID_BBOX) {
        if (check->v.modelindex && (model = sv.models[check->v.modelindex])) {
            if (model->flags & STUDIO_TRACE_HITBOX) pe->studiomodel = (pm_model_t *)model;
            Q_strncpy_inl(pe->name, model->name, 32);
            pe->name[31] = 0;
        }
        VectorCopy(check->v.mins, pe->mins);
        VectorCopy(check->v.maxs, pe->maxs);
    } else if (check->v.solid != SOLID_NOT) {
        VectorCopy(check->v.mins, pe->mins);
        VectorCopy(check->v.maxs, pe->maxs);
        if (check->v.classname) Q_strncpy_inl(pe->name, pr_strings + check->v.classname, 32);
        else sprintf(pe->name, "?");
        pe->name[31] = 0;
    }
    pe->solid = check->v.solid;
    pe->skin = check->v.skin;
    pe->frame = check->v.frame;
    pe->sequence = check->v.sequence;
    memcpy(pe->controller, check->v.controller, 4);
    memcpy(pe->blending, check->v.blending, 2);
    pe->movetype = check->v.movetype;
    pe->takedamage = 0;
    pe->blooddecal = 0;
#ifdef PLATFORM_VITA
    /* p2 (docs/server_cpu_p2.md): iuser1..4, fuser1..4, vuser1..3 are 17 consecutive words in both entvars_t and
     * physent_t (checked below): four NEON 16-byte moves and a word, the same bytes as the 17 field copies */
    _Static_assert(__builtin_offsetof(physent_t, vuser3) + 12 - __builtin_offsetof(physent_t, iuser1) == 68, "physent user fields");
    _Static_assert(__builtin_offsetof(entvars_t, vuser3) + 12 - __builtin_offsetof(entvars_t, iuser1) == 68, "entvars user fields");
    {
        const uint32_t *sw = (const uint32_t *)&check->v.iuser1;
        uint32_t *dw = (uint32_t *)&pe->iuser1;
        vst1q_u32(dw, vld1q_u32(sw)); vst1q_u32(dw + 4, vld1q_u32(sw + 4));
        vst1q_u32(dw + 8, vld1q_u32(sw + 8)); vst1q_u32(dw + 12, vld1q_u32(sw + 12));
        dw[16] = sw[16];
    }
#else
    pe->iuser1 = check->v.iuser1; pe->iuser2 = check->v.iuser2; pe->iuser3 = check->v.iuser3; pe->iuser4 = check->v.iuser4;
    pe->fuser1 = check->v.fuser1; pe->fuser2 = check->v.fuser2; pe->fuser3 = check->v.fuser3; pe->fuser4 = check->v.fuser4;
    VectorCopy(check->v.vuser1, pe->vuser1);
    VectorCopy(check->v.vuser2, pe->vuser2);
    VectorCopy(check->v.vuser3, pe->vuser3);
#endif
}

/* p2 (docs/server_cpu_p2.md): a physent copied into physents / moveents. On the Vita: 13 NEON 16-byte moves and one
 * word (sizeof 0xD4), the same bytes as the struct assignment, which gcc sends to newlib's memcpy (~200 instructions
 * per copy); the test build keeps the assignment. */
#ifdef PLATFORM_VITA
_Static_assert(sizeof(physent_t) == 13 * 16 + 4, "physent_t size");
static inline void CopyPhysent(physent_t *d, const physent_t *s)
{
    uint32_t *dw = (uint32_t *)d;
    const uint32_t *sw = (const uint32_t *)s;
    for (int i = 0; i < 13; i++) vst1q_u32(dw + 4 * i, vld1q_u32(sw + 4 * i));
    dw[52] = sw[52];
}
#else
#define CopyPhysent(d, s) (*(d) = *(s))
#endif

/* 0A8D90: SV_AddLinksToPM_ (the solid entities of an area node and its children that touch the box) */
void SV_AddLinksToPM_(areanode_t *node, float *pmove_mins, float *pmove_maxs)
{
    /* p2: the move state and the player read once (on the Vita pmove is the thread's copy, chosen by a thread-pointer
     * test at every use); neither changes during the call: SV_CopyEdictToPhysent and SV_GetTrueMinMax write neither */
    playermove_t *const pm = pmove;
    edict_t *const player = sv_player;
    for (;;) {
        link_t *l, *next;
        for (l = node->solid_edicts.next; l != &node->solid_edicts; l = next) {
            edict_t *check = (edict_t *)((byte *)l - __builtin_offsetof(edict_t, area));
            float *fmin, *fmax;
            physent_t *ve;
            int e, i;
            next = l->next;
            if (check->v.groupinfo) {
                if (sv_groupop == 0) {           /* GROUP_OP_AND */
                    if (!(check->v.groupinfo & player->v.groupinfo)) continue;
                } else if (sv_groupop == 1) {    /* GROUP_OP_NAND */
                    if (check->v.groupinfo & player->v.groupinfo) continue;
                }
            }
            if (check->v.owner == player) continue;
            if (check->v.solid != SOLID_BSP && check->v.solid != SOLID_BBOX && check->v.solid != SOLID_SLIDEBOX && check->v.solid != SOLID_NOT) continue;
            e = NUM_FOR_EDICT_inl(check);
            ve = &pm->visents[pm->numvisent++];
            SV_CopyEdictToPhysent(ve, e, check);
            if (check->v.solid == SOLID_NOT && (!check->v.skin || !check->v.modelindex)) continue;
            if ((check->v.flags & FL_MONSTERCLIP) && check->v.solid == SOLID_BSP) continue;
            if (check == player) continue;
            if ((check->v.flags & FL_CLIENT) && check->v.health <= 0) continue;   /* dead bodies */
            if (check->v.mins[2] == 0.0 && check->v.maxs[2] == 1.0) continue;
            /* p2: Length_x(size) == 0 without the square root: sqrt(q) == 0 exactly when q == 0 (q is a sum of squares,
             * so it is >= 0 or NaN, and sqrt(NaN) is NaN); q is the same expression in the same order */
            if ((xreal)check->v.size[0] * check->v.size[0] + (xreal)check->v.size[1] * check->v.size[1] + (xreal)check->v.size[2] * check->v.size[2] == 0.0) continue;
            fmin = check->v.absmin;
            fmax = check->v.absmax;
            if (check->v.flags & FL_CLIENT) SV_GetTrueMinMax(e - 1, &fmin, &fmax);
            for (i = 0; i < 3; i++)
                if (fmin[i] > pmove_maxs[i] || fmax[i] < pmove_mins[i]) break;
            if (i != 3) continue;
            if (check->v.solid == SOLID_NOT && check->v.skin == CONTENTS_LADDER) {
                if (pm->nummoveent < MAX_MOVEENTS) CopyPhysent(&pm->moveents[pm->nummoveent++], ve);
            } else {
                if (pm->numphysent >= MAX_PHYSENTS) return;
                CopyPhysent(&pm->physents[pm->numphysent++], ve);
            }
        }
        if (node->axis == -1) return;
        if (pmove_maxs[node->axis] > node->dist) SV_AddLinksToPM_(node->children[0], pmove_mins, pmove_maxs);
        if (!(pmove_mins[node->axis] < node->dist)) return;
        node = node->children[1];
    }
}

/* 0A90C0: SV_AddLinksToPM (the world and everything within 256 units) */
void SV_AddLinksToPM(areanode_t *node, const float *origin)
{
    vec3_t pmove_mins, pmove_maxs;
    int i;
    memset(&pmove->physents[0], 0, sizeof(physent_t));
    memset(&pmove->visents[0], 0, sizeof(physent_t));
    pmove->physents[0].model = (pm_model_t *)sv.worldmodel;
    if (sv.worldmodel) {
        Q_strncpy_inl(pmove->physents[0].name, sv.worldmodel->name, 32);
        pmove->physents[0].name[31] = 0;
    }
    VectorCopy(vec3_origin, pmove->physents[0].origin);
    pmove->physents[0].info = 0;
    pmove->physents[0].solid = SOLID_BSP;
    pmove->physents[0].movetype = 0;
    pmove->physents[0].takedamage = 1;
    pmove->physents[0].blooddecal = 0;
    pmove->numphysent = 1;
    pmove->numvisent = 1;
    pmove->nummoveent = 0;
    pmove->visents[0] = pmove->physents[0];
    for (i = 0; i < 3; i++) {
        pmove_mins[i] = origin[i] - 256.0f;
        pmove_maxs[i] = origin[i] + 256.0f;
    }
    SV_AddLinksToPM_(node, pmove_mins, pmove_maxs);
}

/* ---- one command */
/* 0A9210: SV_PlayerRunPreThink */
void SV_PlayerRunPreThink(edict_t *player, float time)
{
    gGlobalVariables.time = time;
    gEntityInterface.pfnPlayerPreThink(player);
}

/* 0A9230: SV_PlayerRunThink (false: the entity is gone) */
qboolean SV_PlayerRunThink(edict_t *ent, float frametime, double clienttimebase)
{
    if (!(ent->v.flags & (FL_KILLME | FL_DORMANT))) {
        xreal thinktime = ent->v.nextthink;
        if (thinktime <= 0 || (xreal)frametime + clienttimebase < thinktime) return TRUE;
        if (thinktime < clienttimebase) thinktime = clienttimebase;   /* don't let things stay in the past */
        ent->v.nextthink = 0;
        gGlobalVariables.time = thinktime;
        gEntityInterface.pfnThink(ent);
    }
    if (ent->v.flags & FL_KILLME) ED_Free(ent);
    return !ent->free;
}

/* 0A92C0: SV_CheckMovingGround (conveyor belts) */
void SV_CheckMovingGround(edict_t *player, float frametime)
{
    edict_t *ground = player->v.groundentity;
    int i;
    if ((player->v.flags & FL_ONGROUND) && ground && (ground->v.flags & FL_CONVEYOR)) {
        for (i = 0; i < 3; i++) {
            xreal speed = (xreal)ground->v.speed * ground->v.movedir[i];
            if (player->v.flags & FL_BASEVELOCITY) speed += player->v.basevelocity[i];
            player->v.basevelocity[i] = speed;
        }
        player->v.flags |= FL_BASEVELOCITY;
    }
    if (!(player->v.flags & FL_BASEVELOCITY)) {  /* apply momentum (add in half of the previous frame of velocity first) */
        xreal scale = frametime * 0.5 + 1.0;
        for (i = 0; i < 3; i++) player->v.velocity[i] = scale * player->v.basevelocity[i] + player->v.velocity[i];
        VectorClear(player->v.basevelocity);
    }
    player->v.flags &= ~FL_BASEVELOCITY;
}

/* 0A93E0: SV_ConvertPMTrace */
void SV_ConvertPMTrace(trace_t *dest, pmtrace_t *src, edict_t *ent)
{
    dest->allsolid = src->allsolid;
    dest->startsolid = src->startsolid;
    dest->inopen = src->inopen;
    dest->inwater = src->inwater;
    dest->fraction = src->fraction;
    VectorCopy(src->endpos, dest->endpos);
    VectorCopy(src->plane.normal, dest->plane.normal);
    dest->plane.dist = src->plane.dist;
    dest->hitgroup = src->hitgroup;
    dest->ent = ent;
}

/* what the player's entity and pm_shared have in common, both ways */
typedef struct { int m[17]; } userfields_t;      /* iuser1 .. vuser3 */
#define USERFIELDS(p) (*(userfields_t *)&(p)->iuser1)

/* 0A9550: SV_RunCmd */
void SV_RunCmd(usercmd_t *ucmd, int random_seed)
{
    usercmd_t cmd = *ucmd;
    edict_t *ent;
    float frametime;
    int i;
    if (host_client->ignorecmdtime > realtime) {
        host_client->cmdtime += ucmd->msec / 1000.0;
        return;
    }
    host_client->ignorecmdtime = 0;
    if (cmd.msec > 50) {                         /* chop up very long commands */
        float oldmsec = ucmd->msec;
        cmd.msec = (int)(oldmsec / 2.0);
        SV_RunCmd(&cmd, random_seed);
        cmd.msec = (int)(oldmsec / 2.0);
        cmd.impulse = 0;
        SV_RunCmd(&cmd, random_seed);
        return;
    }
    if (!host_client->fakeclient) SV_SetupMove(host_client);
    gEntityInterface.pfnCmdStart(sv_player, ucmd, random_seed);
    {
        xreal seconds = ucmd->msec * 0.001;
        frametime = seconds;
        host_client->svtimebase = seconds + host_client->svtimebase;
    }
    host_client->cmdtime += ucmd->msec / 1000.0;
    if (ucmd->impulse) {
        sv_player->v.impulse = ucmd->impulse;
        if (ucmd->impulse == 204) SV_ForceFullClientsUpdate();
    }
    VectorClear(sv_player->v.clbasevelocity);
    sv_player->v.button = ucmd->buttons;
    SV_CheckMovingGround(sv_player, frametime);
    VectorCopy(sv_player->v.v_angle, pmove->oldangles);
    if (!sv_player->v.fixangle) VectorCopy(ucmd->viewangles, sv_player->v.v_angle);
    SV_PlayerRunPreThink(sv_player, host_client->svtimebase);
    SV_PlayerRunThink(sv_player, frametime, host_client->svtimebase);
    if (Length_x(sv_player->v.basevelocity) > 0.0) VectorCopy(sv_player->v.basevelocity, sv_player->v.clbasevelocity);

    /* set up the player move */
    ent = sv_player;
    pmove->server = TRUE;
    pmove->multiplayer = svs.maxclients > 1;
    pmove->time = 1000.0 * host_client->svtimebase;
    pmove->usehull = (ent->v.flags & FL_DUCKING) != 0;
    pmove->maxspeed = sv_maxspeed.value;
    pmove->clientmaxspeed = ent->v.maxspeed;
    pmove->flDuckTime = ent->v.flDuckTime;
    pmove->bInDuck = ent->v.bInDuck;
    pmove->flTimeStepSound = ent->v.flTimeStepSound;
    pmove->iStepLeft = ent->v.iStepLeft;
    pmove->flFallVelocity = ent->v.flFallVelocity;
    pmove->flSwimTime = ent->v.flSwimTime;
    pmove->oldbuttons = ent->v.oldbuttons;
    eng_Q_strncpy(pmove->physinfo, host_client->physinfo, sizeof(pmove->physinfo) - 1);
    pmove->physinfo[sizeof(pmove->physinfo) - 1] = 0;
    VectorCopy(ent->v.velocity, pmove->velocity);
    VectorCopy(ent->v.movedir, pmove->movedir);
    VectorCopy(ent->v.v_angle, pmove->angles);
    VectorCopy(ent->v.basevelocity, pmove->basevelocity);
    VectorCopy(ent->v.view_ofs, pmove->view_ofs);
    VectorCopy(ent->v.punchangle, pmove->punchangle);
    pmove->deadflag = ent->v.deadflag;
    pmove->effects = ent->v.effects;
    pmove->gravity = ent->v.gravity;
    pmove->friction = ent->v.friction;
    pmove->spectator = FALSE;
    pmove->waterjumptime = ent->v.teleport_time;
    memcpy(&pmove->cmd, &cmd, sizeof(cmd));
    pmove->dead = ent->v.health <= 0;
    pmove->movetype = ent->v.movetype;
    pmove->flags = ent->v.flags;
    pmove->player_index = NUM_FOR_EDICT(ent) - 1;
    USERFIELDS(pmove) = USERFIELDS(&ent->v);
    VectorCopy(ent->v.origin, pmove->origin);
    SV_AddLinksToPM(sv_areanodes, pmove->origin);
    pmove->frametime = frametime;
    pmove->runfuncs = TRUE;
    pmove->PM_PlaySound = PM_SV_PlaySound;
    pmove->PM_PlaySoundAlt = PM_SV_PlaySound;
    pmove->PM_TraceTexture = PM_SV_TraceTexture;
    pmove->PM_PlaybackEventFull = PM_SV_PlaybackEventFull;
    gEntityInterface.pfnPM_Move(pmove, TRUE);

    /* and copy the results back */
    ent = sv_player;
    ent->v.deadflag = pmove->deadflag;
    ent->v.effects = pmove->effects;
    ent->v.teleport_time = pmove->waterjumptime;
    ent->v.waterlevel = pmove->waterlevel;
    ent->v.watertype = pmove->watertype;
    ent->v.flags = pmove->flags;
    ent->v.friction = pmove->friction;
    ent->v.movetype = pmove->movetype;
    ent->v.maxspeed = pmove->clientmaxspeed;
    ent->v.iStepLeft = pmove->iStepLeft;
    VectorCopy(pmove->view_ofs, ent->v.view_ofs);
    VectorCopy(pmove->movedir, ent->v.movedir);
    VectorCopy(pmove->punchangle, ent->v.punchangle);
    if (pmove->onground != -1) {
        ent->v.flags |= FL_ONGROUND;
        ent->v.groundentity = EDICT_NUM(pmove->physents[pmove->onground].info);
    } else {
        ent->v.flags &= ~FL_ONGROUND;
    }
    VectorCopy(pmove->origin, ent->v.origin);
    VectorCopy(pmove->velocity, ent->v.velocity);
    VectorCopy(pmove->basevelocity, ent->v.basevelocity);
    if (!ent->v.fixangle) {
        VectorCopy(pmove->angles, ent->v.v_angle);
        VectorCopy(pmove->angles, ent->v.angles);
        ent->v.angles[0] = -pmove->angles[0] / 3.0f;
    }
    ent->v.bInDuck = pmove->bInDuck;
    ent->v.flDuckTime = (int)pmove->flDuckTime;
    ent->v.flTimeStepSound = pmove->flTimeStepSound;
    ent->v.flFallVelocity = pmove->flFallVelocity;
    ent->v.flSwimTime = (int)pmove->flSwimTime;
    ent->v.oldbuttons = pmove->cmd.buttons;
    USERFIELDS(&ent->v) = USERFIELDS(pmove);
    SetMinMaxSize(ent, player_mins[pmove->usehull], player_maxs[pmove->usehull]);

    if (host_client->edict->v.solid) {
        vec3_t velocity;
        SV_LinkEdict(sv_player, TRUE);           /* touches triggers */
        VectorCopy(sv_player->v.velocity, velocity);
        for (i = 0; i < pmove->numtouch; i++) {  /* touch the other objects */
            pmtrace_t *touch = &pmove->touchindex[i];
            edict_t *other = EDICT_NUM(pmove->physents[touch->ent].info);
            trace_t trace;
            SV_ConvertPMTrace(&trace, touch, other);
            VectorCopy(touch->deltavelocity, sv_player->v.velocity);
            SV_Impact(other, sv_player, &trace);
        }
        VectorCopy(velocity, sv_player->v.velocity);
    }
    gGlobalVariables.time = host_client->svtimebase;
    gGlobalVariables.frametime = frametime;
    gEntityInterface.pfnPlayerPostThink(sv_player);
    gEntityInterface.pfnCmdEnd(sv_player);
    if (!host_client->fakeclient) SV_RestoreMove(host_client);
}
