/* pr_cmds_w6.c - the engine functions the game DLL calls through enginefuncs_t (pr_cmds.c), decompiled from
 * default.xbe 0x076690-.  The table itself is at 379D48 (g_engfuncsExportedToDlls). */
#include "sv_game_w6.h"
#include "plat_svt.h"
#include "filesystem_w4.h"
#ifdef PLATFORM_VITA                 /* the server thread's own copies (src/common/plat_svt_split.h, docs/server_thread.md 10) */
#include "plat_svt_split.h"
SVT_SPLIT_EXTERN(pmove);
#define pmove SVT_SEL(pmove)
#endif

/* 076690: PF_makevectors_I (pfnMakeVectors) */
void PF_makevectors_I(const float *rgflVector)
{
    AngleVectors(rgflVector, gGlobalVariables.v_forward, gGlobalVariables.v_right, gGlobalVariables.v_up);
}

/* 0766C0: PF_setorigin_I (pfnSetOrigin) */
void PF_setorigin_I(edict_t *e, const float *rgflOrigin)
{
    e->v.origin[0] = rgflOrigin[0];
    e->v.origin[1] = rgflOrigin[1];
    e->v.origin[2] = rgflOrigin[2];
    SV_LinkEdict(e, 0);
}

/* 0766F0: SetMinMaxSize (eax = e, edi = max; min on the stack) */
void SetMinMaxSize(edict_t *e, const float *min, const float *max)
{
    for (int i = 0; i < 3; i++)
        if (!(min[i] <= max[i])) Host_Error("backwards mins/maxs");
    e->v.mins[0] = min[0]; e->v.mins[1] = min[1]; e->v.mins[2] = min[2];
    e->v.maxs[0] = max[0]; e->v.maxs[1] = max[1]; e->v.maxs[2] = max[2];
    e->v.size[0] = max[0] - min[0];
    e->v.size[1] = max[1] - min[1];
    e->v.size[2] = max[2] - min[2];
    SV_LinkEdict(e, 0);
}

/* 0767D0: PF_setsize_I (pfnSetSize) */
void PF_setsize_I(edict_t *e, const float *rgflMin, const float *rgflMax)
{
    SetMinMaxSize(e, rgflMin, rgflMax);
}

/* 0767F0: PF_setmodel_I (pfnSetModel): an unknown model is ignored */
void PF_setmodel_I(edict_t *e, const char *m)
{
    const char **check = sv_model_precache;
    int i = 0;
    if (!*check) return;
    for (; *check; i++, check++)
        if (!Q_strcasecmp(*check, m)) break;
    if (!*check) return;
    e->v.model = m - pr_strings;
    e->v.modelindex = i;
    model_t *mod = sv_models[i];
    if (mod) SetMinMaxSize(e, mod->mins, mod->maxs);
    else SetMinMaxSize(e, vec3_origin, vec3_origin);
}

/* 0768F0: PF_modelindex (pfnModelIndex) */
int PF_modelindex(const char *pstr)
{
    return SV_ModelIndex(pstr);
}

/* 076900: ModelFrames (pfnModelFrames): frames of a sprite, body variations of a studio model, else 1 */
int ModelFrames(int modelIndex)
{
    if (modelIndex <= 0 || modelIndex >= 512) return 1;
    model_t *mod = sv_models[modelIndex];
    if (!mod) return 1;
    int n;
    if (mod->type == mod_sprite) n = ((int *)mod->cache_data)[3];   /* msprite_t numframes */
    else if (mod->type == mod_studio) n = R_StudioBodyVariations(mod);
    else return 1;
    if (n < 1) n = 1;
    return n;
}

/* 076950: ServerPrint (pfnServerPrint) */
void ServerPrint(const char *szMsg)
{
    Con_Printf("%s", szMsg);
}

/* 076970: ClientPrintf (pfnClientPrintf): print_console 0, print_center 1, print_chat 2 */
void ClientPrintf(edict_t *pEdict, int ptype, const char *szMsg)
{
    int entnum = NUM_FOR_EDICT(pEdict);
    if (entnum < 1 || entnum > svs_maxclients) {
        Con_Printf("tried to sprint to a non-client\n");
        return;
    }
    client_t *client = &svs_clients[entnum - 1];
    if (client->fakeclient) return;
    switch (ptype) {
    case 1:
        MSG_WriteByte(&client->netchan_message, svc_centerprint);
        MSG_WriteString(&client->netchan_message, szMsg);
        break;
    case 0:
    case 2:
        MSG_WriteByte(&client->netchan_message, svc_print);
        MSG_WriteString(&client->netchan_message, szMsg);
        break;
    default:
        Con_Printf("invalid PRINT_TYPE %i\n", ptype);
        break;
    }
}

/* 076A50: PF_vectoyaw_I (pfnVecToYaw), returns in st0 */
float PF_vectoyaw_I(const float *rgflVector)
{
    if (rgflVector[1] == 0.0f && rgflVector[0] == 0.0f) return 0.0f;
    xreal yaw = Q_ftol(Q_atan2(rgflVector[1], rgflVector[0]) * (180.0 / M_PI));
    if (yaw < 0.0f) yaw += 360.0f;
    return yaw;
}

/* 076AB0: PF_vectoangles_I (pfnVecToAngles) */
void PF_vectoangles_I(const float *rgflVectorIn, float *rgflVectorOut)
{
    VectorAngles(rgflVectorIn, rgflVectorOut);
}

/* 076AC0: PF_particle_I (pfnParticleEffect) */
void PF_particle_I(const float *org, const float *dir, float color, float count)
{
    int c = Q_ftol(count);
    SV_StartParticle(org, dir, Q_ftol(color), c);
}

/* 076AF0: PF_ambientsound_I (pfnEmitAmbientSound): a static sound into the signon (while spawning) or the datagram */
void PF_ambientsound_I(edict_t *entity, const float *pos, const char *samp, float vol, float attenuation, int fFlags,
                       int pitch)
{
    int soundnum;
    if (samp[0] == '!') {
        fFlags |= SND_SENTENCE;
        soundnum = Q_atoi(samp + 1);
        if (soundnum >= CVOXFILESENTENCEMAX) {
            Con_Printf("invalid sentence number: %s", samp + 1);
            return;
        }
    } else {
        const char **check = sv_sound_precache;
        soundnum = 0;
        if (*check) {
            for (; *check; check++, soundnum++)
                if (!Q_strcasecmp(samp, *check)) break;
        }
        if (!*check) {
            Con_Printf("no precache: %s\n", samp);
            return;
        }
    }
    int ent = NUM_FOR_EDICT(entity);
    sizebuf_t *pout = (fFlags & SND_SPAWNING) ? &sv_signon : &sv_datagram;
    MSG_WriteByte(pout, svc_spawnstaticsound);
    for (int i = 0; i < 3; i++) MSG_WriteCoord(pout, pos[i]);
    MSG_WriteShort(pout, soundnum);
    MSG_WriteByte(pout, Q_ftol(vol * 255.0f));
    MSG_WriteByte(pout, Q_ftol(attenuation * 64.0f));
    MSG_WriteShort(pout, ent);
    MSG_WriteByte(pout, pitch);
    MSG_WriteByte(pout, fFlags);
}

/* 076CA0: PF_sound_I (pfnEmitSound) */
void PF_sound_I(edict_t *entity, int channel, const char *sample, float volume, float attenuation, int fFlags, int pitch)
{
    if (volume < 0.0f || volume > 255.0f) Sys_Error("EMIT_SOUND: volume = %i", (double)volume);
    if (attenuation < 0.0f || attenuation > 4.0f) Sys_Error("EMIT_SOUND: attenuation = %f", (double)attenuation);
    if (channel < 0 || channel > 7) Sys_Error("EMIT_SOUND: channel = %i", channel);
    if (pitch < 0 || pitch > 255) Sys_Error("EMIT_SOUND: pitch = %i", pitch);
    SV_StartSound(0, entity, channel, sample, Q_ftol(volume * 255.0f), attenuation, fFlags, pitch);
}

/* 077530: SV_SetGlobalTrace (eax = trace): the trace into the game's globals */
void SV_SetGlobalTrace(trace_t *trace)
{
    gGlobalVariables.trace_allsolid = trace->allsolid;
    gGlobalVariables.trace_startsolid = trace->startsolid;
    gGlobalVariables.trace_fraction = trace->fraction;
    gGlobalVariables.trace_inwater = trace->inwater;
    gGlobalVariables.trace_inopen = trace->inopen;
    gGlobalVariables.trace_endpos[0] = trace->endpos[0];
    gGlobalVariables.trace_endpos[1] = trace->endpos[1];
    gGlobalVariables.trace_endpos[2] = trace->endpos[2];
    gGlobalVariables.trace_plane_normal[0] = trace->plane.normal[0];
    gGlobalVariables.trace_plane_normal[1] = trace->plane.normal[1];
    gGlobalVariables.trace_plane_normal[2] = trace->plane.normal[2];
    gGlobalVariables.trace_plane_dist = trace->plane.dist;
    gGlobalVariables.trace_ent = trace->ent ? (edict_t *)trace->ent : sv_edicts;
    gGlobalVariables.trace_hitgroup = trace->hitgroup;
}

/* 076D90: PF_traceline_Shared (edx = start, ecx = nomonsters, eax = ent; end on the stack) */
#ifdef PLATFORM_VITA
int SV_TracePrefetchLookup(const float *start, const float *end, int type, edict_t *pass, void *out);   /* world_w1.c */
_Static_assert(sizeof(trace_t) == 56, "trace_t as world_w1.c's");
#endif
void PF_traceline_Shared(const float *start, const float *end, int nomonsters, edict_t *ent)
{
    trace_t trace;
#ifdef PLATFORM_VITA
    if (!SV_TracePrefetchLookup(start, end, nomonsters, ent, &trace))   /* computed ahead on the job workers (docs/jobs.md) */
#endif
    trace = SV_Move(start, vec3_origin, vec3_origin, end, nomonsters, ent, 0);
    gGlobalVariables.trace_flags = 0;
    SV_SetGlobalTrace(&trace);
}

/* the global trace as the game's TraceResult */
static inline void GlobalTraceToResult(TraceResult *ptr)
{
    ptr->fAllSolid = Q_ftol(gGlobalVariables.trace_allsolid);
    ptr->fStartSolid = Q_ftol(gGlobalVariables.trace_startsolid);
    ptr->fInOpen = Q_ftol(gGlobalVariables.trace_inopen);
    ptr->fInWater = Q_ftol(gGlobalVariables.trace_inwater);
    ptr->flFraction = gGlobalVariables.trace_fraction;
    ptr->flPlaneDist = gGlobalVariables.trace_plane_dist;
    ptr->pHit = gGlobalVariables.trace_ent;
    ptr->vecEndPos[0] = gGlobalVariables.trace_endpos[0];
    ptr->vecEndPos[1] = gGlobalVariables.trace_endpos[1];
    ptr->vecEndPos[2] = gGlobalVariables.trace_endpos[2];
    ptr->vecPlaneNormal[0] = gGlobalVariables.trace_plane_normal[0];
    ptr->vecPlaneNormal[1] = gGlobalVariables.trace_plane_normal[1];
    ptr->vecPlaneNormal[2] = gGlobalVariables.trace_plane_normal[2];
    ptr->iHitgroup = gGlobalVariables.trace_hitgroup;
}

/* 076DE0: PF_traceline_DLL (pfnTraceLine) */
void PF_traceline_DLL(const float *v1, const float *v2, int fNoMonsters, edict_t *pentToSkip, TraceResult *ptr)
{
    PF_traceline_Shared(v1, v2, fNoMonsters, pentToSkip ? pentToSkip : sv_edicts);
    GlobalTraceToResult(ptr);
}

/* the trace as the game's TraceResult */
static inline void TraceToResult(const trace_t *trace, TraceResult *ptr)
{
    ptr->fAllSolid = trace->allsolid;
    ptr->fStartSolid = trace->startsolid;
    ptr->fInOpen = trace->inopen;
    ptr->fInWater = trace->inwater;
    ptr->flFraction = trace->fraction;
    ptr->flPlaneDist = trace->plane.dist;
    ptr->pHit = trace->ent;
    ptr->iHitgroup = trace->hitgroup;
    ptr->vecEndPos[0] = trace->endpos[0];
    ptr->vecEndPos[1] = trace->endpos[1];
    ptr->vecEndPos[2] = trace->endpos[2];
    ptr->vecPlaneNormal[0] = trace->plane.normal[0];
    ptr->vecPlaneNormal[1] = trace->plane.normal[1];
    ptr->vecPlaneNormal[2] = trace->plane.normal[2];
}

/* 076EA0: TraceHull (pfnTraceHull) */
void TraceHull(const float *v1, const float *v2, int fNoMonsters, int hullNumber, edict_t *pentToSkip, TraceResult *ptr)
{
    if (hullNumber < 0 || hullNumber > 3) hullNumber = 0;
    trace_t trace = SV_Move(v1, gHullMins[hullNumber], gHullMaxs[hullNumber], v2, fNoMonsters, pentToSkip, 0);
    TraceToResult(&trace, ptr);
}

/* 076F70: TraceSphere (pfnTraceSphere) (untested: only calls Sys_Error) */
void TraceSphere(const float *v1, const float *v2, int fNoMonsters, float radius, edict_t *pentToSkip, TraceResult *ptr)
{
    Sys_Error("TraceSphere not yet implemented!\n");
}

/* 076F80: TraceModel (pfnTraceModel): a hull against one entity; brush models are traced as solid pushers */
void TraceModel(const float *v1, const float *v2, int hullNumber, edict_t *pent, TraceResult *ptr)
{
    int oldSolid = 0, oldMovetype = 0;
    trace_t trace;
    if (hullNumber < 0 || hullNumber > 3) hullNumber = 0;
    model_t *pmodel = sv_models[pent->v.modelindex];
    if (pmodel && pmodel->type == mod_brush) {
        oldSolid = pent->v.solid;
        oldMovetype = pent->v.movetype;
        pent->v.solid = SOLID_BSP;
        pent->v.movetype = MOVETYPE_PUSH;
    }
    SV_SingleClipMoveToEntity(pent, v1, gHullMins[hullNumber], gHullMaxs[hullNumber], v2, &trace);
    if (pmodel && pmodel->type == mod_brush) {
        pent->v.solid = oldSolid;
        pent->v.movetype = oldMovetype;
    }
    TraceToResult(&trace, ptr);
}

/* 0770C0: SurfaceAtPoint: the first surface of the node tree that the segment start-end crosses at a point inside
 * the surface's texture extents */
msurface_t *SurfaceAtPoint(model_t *pModel, mnode_t *node, const float *start, const float *end)
{
    if (node->contents < 0) return 0;
    mplane_t *plane = node->plane;
    xreal front = (xreal)start[2] * plane->normal[2] + (xreal)plane->normal[0] * start[0]
                + (xreal)start[1] * plane->normal[1] - plane->dist;
    float back = (xreal)plane->normal[0] * end[0] + (xreal)plane->normal[2] * end[2]
               + (xreal)plane->normal[1] * end[1] - plane->dist;
    int s = front < 0.0f ? 1 : 0;
    int t = back < 0.0f ? 1 : 0;
    if (t == s) return SurfaceAtPoint(pModel, node->children[s], start, end);
    xreal frac = front / (front - back);
    vec3_t mid;
    mid[0] = (end[0] - start[0]) * frac + start[0];
    mid[1] = (end[1] - start[1]) * frac + start[1];
    mid[2] = (end[2] - start[2]) * frac + start[2];
    msurface_t *surf = SurfaceAtPoint(pModel, node->children[s], start, mid);
    if (surf) return surf;
    if ((back < 0.0f ? 1 : 0) == s) return 0;
    surf = pModel->surfaces + node->firstsurface;
    for (int i = 0; i < node->numsurfaces; i++, surf++) {
        mtexinfo_t *tex = surf->texinfo;
        int ds = Q_ftol((xreal)mid[2] * tex->vecs[0][2] + (xreal)mid[1] * tex->vecs[0][1] + (xreal)mid[0] * tex->vecs[0][0]
                        + tex->vecs[0][3]);
        int dt = Q_ftol((xreal)mid[2] * tex->vecs[1][2] + (xreal)mid[1] * tex->vecs[1][1] + (xreal)mid[0] * tex->vecs[1][0]
                        + tex->vecs[1][3]);
        if (ds >= surf->texturemins[0] && dt >= surf->texturemins[1]
            && ds - surf->texturemins[0] <= surf->extents[0] && dt - surf->texturemins[1] <= surf->extents[1])
            return surf;
    }
    return SurfaceAtPoint(pModel, node->children[s ^ 1], mid, end);
}

/* a point into the entity's frame: forward, -right, up components (the Xbox build's summation order) */
static inline void RotatePoint(float *p, const float *forward, const float *right, const float *up)
{
    float p0 = p[0], p1 = p[1];
    p[0] = (xreal)forward[2] * p[2] + (xreal)forward[1] * p[1] + (xreal)forward[0] * p0;
    p[1] = -((xreal)right[0] * p0 + (xreal)right[2] * p[2] + (xreal)right[1] * p[1]);
    p[2] = (xreal)up[1] * p1 + (xreal)up[0] * p0 + (xreal)up[2] * p[2];
}

/* 0772E0: PF_TraceTexture (pfnTraceTexture): the name of the texture hit by v1-v2 on the entity's brush model (the
 * world when no entity), NULL when nothing */
const char *PF_TraceTexture(edict_t *pTextureEntity, const float *v1, const float *v2)
{
    model_t *pmodel;
    int firstnode = 0;
    vec3_t start, end;
    if (pTextureEntity) {
        vec3_t offset, forward, right, up;
        pmodel = sv_models[pTextureEntity->v.modelindex];
        if (!pmodel || pmodel->type != mod_brush) return 0;
        hull_t *pHull = SV_HullForBsp(pTextureEntity, vec3_origin, vec3_origin, offset);
        start[0] = v1[0] - offset[0]; start[1] = v1[1] - offset[1]; start[2] = v1[2] - offset[2];
        end[0] = v2[0] - offset[0]; end[1] = v2[1] - offset[1]; end[2] = v2[2] - offset[2];
        firstnode = pHull->firstclipnode;
        float *angles = pTextureEntity->v.angles;
        if (angles[0] != 0.0f || angles[1] != 0.0f || angles[2] != 0.0f) {
            AngleVectors(angles, forward, right, up);
            RotatePoint(start, forward, right, up);
            RotatePoint(end, forward, right, up);
        }
    } else {
        pmodel = sv_worldmodel;
        start[0] = v1[0]; start[1] = v1[1]; start[2] = v1[2];
        end[0] = v2[0]; end[1] = v2[1]; end[2] = v2[2];
    }
    if (pmodel && pmodel->type == mod_brush && pmodel->nodes) {
        msurface_t *surf = SurfaceAtPoint(pmodel, &pmodel->nodes[firstnode], start, end);
        if (surf) return surf->texinfo->texture->name;
    }
    return 0;
}

/* 0775D0: PF_TraceToss_DLL (pfnTraceToss) */
void PF_TraceToss_DLL(edict_t *pent, edict_t *pentToIgnore, TraceResult *ptr)
{
    trace_t trace = SV_Trace_Toss(pent, pentToIgnore ? pentToIgnore : sv_edicts);
    SV_SetGlobalTrace(&trace);
    GlobalTraceToResult(ptr);
}

/* 0776B0: TraceMonsterHull (pfnTraceMonsterHull): the entity's box from v1 to v2; 1 when blocked */
int TraceMonsterHull(edict_t *pEdict, const float *v1, const float *v2, int fNoMonsters, edict_t *pentToSkip,
                     TraceResult *ptr)
{
    trace_t trace = SV_Move(v1, pEdict->v.mins, pEdict->v.maxs, v2, fNoMonsters, pentToSkip,
                            (pEdict->v.flags & FL_MONSTERCLIP) ? 1 : 0);
    if (ptr) TraceToResult(&trace, ptr);
    if (trace.allsolid || trace.fraction != 1.0f) return 1;
    return 0;
}

/* 0777A0: PF_newcheckclient (ecx = check): the next client after check that is in use and targetable; its PVS into
 * checkpvs */
int PF_newcheckclient(int check)
{
    int i;
    edict_t *ent;
    vec3_t org;
    if (check < 1) check = 1;
    if (check > svs_maxclients) check = svs_maxclients;
    if (check == svs_maxclients) i = 1;
    else i = check + 1;
    for (;; i++) {
        if (i == svs_maxclients + 1) i = 1;
        ent = &sv_edicts[i];
        if (i == check) break;
        if (ent->free) continue;
        if (!ent->pvPrivateData) continue;
        if (ent->v.flags & FL_NOTARGET) continue;
        break;
    }
    org[0] = ent->v.view_ofs[0] + ent->v.origin[0];
    org[1] = ent->v.view_ofs[1] + ent->v.origin[1];
    org[2] = ent->v.view_ofs[2] + ent->v.origin[2];
    mleaf_t *leaf = Mod_PointInLeaf(org, sv_worldmodel);
    byte *pvs = Mod_LeafPVS(leaf, sv_worldmodel);
    Q_memcpy(checkpvs, pvs, (sv_worldmodel->numleafs + 7) >> 3);
    return i;
}

/* 0778D0: PF_checkclient_I (pfnFindClientInPVS): the client picked for this 0.1 s if the entity's eye position is in
 * its PVS, else the world */
edict_t *PF_checkclient_I(edict_t *pEdict)
{
    vec3_t view;
    if (sv_time - sv_lastchecktime >= 0.1) {
        sv_lastcheck = PF_newcheckclient(sv_lastcheck);
        sv_lastchecktime = sv_time;
    }
    edict_t *ent = &sv_edicts[sv_lastcheck];
    if (ent->free || !ent->pvPrivateData) return sv_edicts;
    view[0] = pEdict->v.view_ofs[0] + pEdict->v.origin[0];
    view[1] = pEdict->v.view_ofs[1] + pEdict->v.origin[1];
    view[2] = pEdict->v.view_ofs[2] + pEdict->v.origin[2];
    mleaf_t *leaf = Mod_PointInLeaf(view, sv_worldmodel);
    int l = (leaf - sv_worldmodel->leafs) - 1;
    if (l < 0 || !(checkpvs[l >> 3] & (1 << (l & 7)))) {
        c_notvis++;
        return sv_edicts;
    }
    c_invis++;
    return ent;
}

/* 0779E0: PVSNode: the first visible (this frame) non-solid leaf under node that the box touches */
mnode_t *PVSNode(mnode_t *node, const float *emins, const float *emaxs)
{
    int sides;
    if (node->visframe != r_visframecount) return 0;
    if (node->contents < 0) return node->contents != CONTENTS_SOLID ? node : 0;
    mplane_t *splitplane = node->plane;
    if (splitplane->type < 3) {
        if (splitplane->dist <= emins[splitplane->type]) sides = 1;
        else if (splitplane->dist >= emaxs[splitplane->type]) sides = 2;
        else sides = 3;
    } else {
        sides = BoxOnPlaneSide(emins, emaxs, splitplane);
    }
    mnode_t *splitNode = 0;
    if (sides & 1) {
        splitNode = PVSNode(node->children[0], emins, emaxs);
        if (splitNode) return splitNode;
    }
    if (sides & 2) return PVSNode(node->children[1], emins, emaxs);
    return splitNode;
}

/* 077AA0: PVSMark (edi = pmodel, ebx = ppvs): marks the leaves of the PVS and their parents with a new visframe */
void PVSMark(model_t *pmodel, const byte *ppvs)
{
    r_visframecount++;
    for (int i = 0; i < pmodel->numleafs; i++) {
        if (ppvs[i >> 3] & (1 << (i & 7))) {
            mnode_t *node = (mnode_t *)&pmodel->leafs[i + 1];
            do {
                if (node->visframe == r_visframecount) break;
                node->visframe = r_visframecount;
                node = node->parent;
            } while (node);
        }
    }
}

/* 077B10: PF_EntitiesInPVS (pfnEntitiesInPVS): the entities in the PVS of the player's eyes, chained through
 * v.chain (the world ends the chain) */
edict_t *PF_EntitiesInPVS(edict_t *pplayer)
{
    vec3_t org;
    org[0] = pplayer->v.view_ofs[0] + pplayer->v.origin[0];
    org[1] = pplayer->v.view_ofs[1] + pplayer->v.origin[1];
    org[2] = pplayer->v.view_ofs[2] + pplayer->v.origin[2];
    byte *pvs = Mod_LeafPVS(Mod_PointInLeaf(org, sv_worldmodel), sv_worldmodel);
    PVSMark(sv_worldmodel, pvs);
    edict_t *chain = sv_edicts;
    for (int i = 1; i < sv_num_edicts; i++) {
        edict_t *pent = &sv_edicts[i], *pentPVS;
        if (pent->free) continue;
        if (pent->v.movetype == MOVETYPE_FOLLOW && pent->v.aiment) pentPVS = pent->v.aiment;
        else pentPVS = pent;
        if (PVSNode(sv_worldmodel->nodes, pentPVS->v.absmin, pentPVS->v.absmax)) {
            pent->v.chain = chain;
            chain = pent;
        }
    }
    if (cl_worldmodel) {
        r_oldviewleaf = 0;
        R_MarkLeaves();
    }
    return chain;
}

/* 077C20: ValidCmd (ecx = pCmd): a command must end in a newline or ';' */
int ValidCmd(const char *pCmd)
{
    int len = 0;
    while (pCmd[len]) len++;
    return len && (pCmd[len - 1] == '\n' || pCmd[len - 1] == ';');
}

GLOBAL(char, szOut_stuffcmd[1024]);    /* 49F278 */

/* 077C50: PF_stuffcmd_I (pfnClientCommand).  The Xbox build tests the address of client->fakeclient (never NULL),
 * so the command is formatted but never sent. */
void PF_stuffcmd_I(edict_t *pEdict, const char *szFmt, ...)
{
    __builtin_va_list argptr;
    int entnum = NUM_FOR_EDICT(pEdict);
    __builtin_va_start(argptr, szFmt);
    vsnprintf(szOut_stuffcmd, sizeof(szOut_stuffcmd), szFmt, argptr);
    __builtin_va_end(argptr);
    if (entnum < 1 || entnum > svs_maxclients) {
        Con_Printf("\n!!!\n\nStuffCmd:  Some entity tried to stuff '%s' to console buffer of entity %i when maxclients was set to %i, ignoring\n\n",
                   szOut_stuffcmd, entnum, svs_maxclients);
        return;
    }
    client_t *client = &svs_clients[entnum - 1];
    volatile qboolean *pfake = &client->fakeclient;
    if (pfake) return;
    if (!ValidCmd(szOut_stuffcmd)) {
        Con_Printf("Tried to stuff bad command %s\n", szOut_stuffcmd);
        return;
    }
    client_t *old = host_client;
    host_client = client;
    Host_ClientCommands("%s", szOut_stuffcmd);
    host_client = old;
}

/* 077D40: PF_localcmd_I (pfnServerCommand) */
void PF_localcmd_I(const char *str)
{
    if (ValidCmd(str)) Cbuf_AddText(str);
    else Con_Printf("Error, bad server command %s\n", str);
}

/* 077D80: PF_localexec_I (pfnServerExecute) */
void PF_localexec_I(void)
{
    Cbuf_Execute();
}

/* 077D90: FindEntityInSphere (pfnFindEntityInSphere): the next entity after pEdictStartSearchAfter whose box comes
 * within rad of org (the world when none) */
edict_t *FindEntityInSphere(edict_t *pEdictStartSearchAfter, const float *org, float rad)
{
    int e = 0;
    if (pEdictStartSearchAfter) {
        e = NUM_FOR_EDICT(pEdictStartSearchAfter);
        while (!e) e = NUM_FOR_EDICT(++pEdictStartSearchAfter);
    }
    rad = rad * rad;
    for (int i = e + 1; i < sv_num_edicts; i++) {
        edict_t *ent = &sv_edicts[i];
        if (ent->free) continue;
        if (!ent->v.classname) continue;
        if (i <= svs_maxclients && !svs_clients[i - 1].active) continue;
        xreal distSq = 0.0f;
        for (int j = 0; j < 3 && distSq <= rad; j++) {
            xreal eorg;
            if (org[j] < ent->v.absmin[j]) eorg = org[j] - ent->v.absmin[j];
            else if (org[j] > ent->v.absmax[j]) eorg = org[j] - ent->v.absmax[j];
            else eorg = 0.0f;
            distSq += eorg * eorg;
        }
        if (distSq <= rad) return ent;
    }
    return sv_edicts;
}

/* 077F10: PF_Spawn_I (pfnCreateEntity) */
edict_t *PF_Spawn_I(void)
{
    return ED_Alloc();
}

/* 077F20: CreateNamedEntity (pfnCreateNamedEntity): a new edict run through the game's spawn function for the
 * class; NULL (the edict freed) when the class is unknown */
edict_t *CreateNamedEntity(string_t className)
{
    if (!className) Sys_Error("Spawned a NULL entity!");
    edict_t *pedict = ED_Alloc();
    pedict->v.classname = className;
    const char *pszClassName = pr_strings + className;
    for (int i = 0; i < g_iextdllMac; i++) {
        void (*pEntityInit)(entvars_t *) = GetDispatch(pszClassName);
        if (pEntityInit) {
            pEntityInit(&pedict->v);
            return pedict;
        }
    }
    ED_Free(pedict);
    return 0;
}

/* 077F90: PF_Remove_I (pfnRemoveEntity) */
void PF_Remove_I(edict_t *ed)
{
    ED_Free(ed);
}

/* 077FA0: PF_find_Shared (eax = eStartSearchAfter, ebx = pszValue; iFieldOffset on the stack) */
edict_t *PF_find_Shared(int eStartSearchAfter, int iFieldOffset, const char *pszValue)
{
    /* p2 (docs/server_cpu_p2.md): the first characters are compared before Q_strcmp is called. Q_strcmp returns -1
     * when they differ, so only edicts it would also reject are skipped; the scan order and the result are the same */
    const char c0 = pszValue[0];
    for (int e = eStartSearchAfter + 1; e < sv_num_edicts; e++) {
        edict_t *ed = &sv_edicts[e];
        if (ed->free) continue;
        const char *t = pr_strings + *(string_t *)((char *)&ed->v + iFieldOffset);
        if (!t || t == pr_strings) continue;
        if (t[0] != c0) continue;
        if (!Q_strcmp(t, pszValue)) return ed;
    }
    return sv_edicts;
}

/* 078010: iGetIndex (ecx = pszField): the entvars offset of a string field, -1 when it has none */
int iGetIndex(const char *pszField)
{
    char sz[512];
    Q_strncpy_inl(sz, pszField, sizeof(sz) - 1);
    sz[sizeof(sz) - 1] = 0;
    for (char *p = sz; *p; p++) *p = tolower(*p);
#define IGETINDEX(str, field) if (!Q_strcmp(sz, str)) return __builtin_offsetof(entvars_t, field)
    IGETINDEX("classname", classname);
    IGETINDEX("model", model);
    IGETINDEX("viewmodel", viewmodel);
    IGETINDEX("weaponmodel", weaponmodel);
    IGETINDEX("netname", netname);
    IGETINDEX("target", target);
    IGETINDEX("targetname", targetname);
    IGETINDEX("message", message);
    IGETINDEX("noise", noise);
    IGETINDEX("noise1", noise1);
    IGETINDEX("noise2", noise2);
    IGETINDEX("noise3", noise3);
    IGETINDEX("globalname", globalname);
#undef IGETINDEX
    return -1;
}

/* 078370: FindEntityByString (pfnFindEntityByString) */
edict_t *FindEntityByString(edict_t *pEdictStartSearchAfter, const char *pszField, const char *pszValue)
{
    int iField = iGetIndex(pszField);
    if (iField == -1) return 0;
    if (!pszValue) return 0;
    int e = pEdictStartSearchAfter ? NUM_FOR_EDICT(pEdictStartSearchAfter) : 0;
    return PF_find_Shared(e, iField, pszValue);
}

/* 0783C0: GetEntityIllum (pfnGetEntityIllum): a client's light level, else the floor color the client sees under
 * the entity (128 when not connected) */
int GetEntityIllum(edict_t *pEnt)
{
    if (!pEnt) return -1;
    int index = NUM_FOR_EDICT(pEnt);
    if (index <= svs_maxclients) return pEnt->v.light_level;
    if (cls_state == 3 || cls_state == 4 || cls_state == 5) {
        int *c = (int *)(cl_entities + index * 0x74C + 0x720);   /* cvFloorColor r, g, b, a */
        return (c[0] + c[1] + c[2]) / 3;
    }
    return 128;
}

#define PRECACHE_LIMIT_MSG "failed to precache because the item count is over the %d limit.\nReduce the number of brush models and/or regular models in the map to correct this."

/* 078480: PF_precache_sound_I (pfnPrecacheSound).  Outside of loading, a sound not precached yet is still added. */
int PF_precache_sound_I(const char *s)
{
    int i;
    if (s && s[0] == '!') {
        Host_Error("PF_precache_sound_I: '%s' do not precache sentence names!", s);
        return 0;
    }
    if (sv_state != ss_loading) {
        for (i = 0; i < 512; i++)
            if (sv_sound_precache[i] && !Q_strcasecmp(s, sv_sound_precache[i])) return i;
    }
    if ((signed char)s[0] <= ' ') Host_Error("Bad string: %s", s);
    sv_sound_precache_hashedlookup_built = 0;
    for (i = 0; i < 512; i++) {
        if (!sv_sound_precache[i]) {
            sv_sound_precache[i] = s;
            return i;
        }
        if (!Q_strcasecmp(sv_sound_precache[i], s)) return i;
    }
    Log_Printf("PF_precache_sound_I: Sound '%s' " PRECACHE_LIMIT_MSG, s, 512);
    Host_Error("PF_precache_sound_I: Sound '%s' " PRECACHE_LIMIT_MSG, s, 512);
    return 0;
}

GLOBAL(const char, ev_placeholder_script[]);   /* 32BBFC "// Hi :+)\n" */

/* 0785A0: EV_Precache (pfnPrecacheEvent): the Xbox build does not load event scripts; every event gets the same
 * 12-byte placeholder */
unsigned short EV_Precache(int type, const char *psz)
{
    char szpath[260];
    int i;
    if (sv_state != ss_loading) {
        for (i = 1; i < 256; i++)
            if (sv_event_precache[i].filename && !Q_strcasecmp(psz, sv_event_precache[i].filename)) return i;
        Host_Error("EV_Precache: '%s' Precache can only be done in spawn functions", psz);
    }
    if ((signed char)psz[0] <= ' ') Host_Error("Bad string: %s", psz);
    for (i = 1; i < 256; i++) {
        event_t *ev = &sv_event_precache[i];
        if (!ev->filename) {
            if (type != 1) {
                Host_Error("EV_Precache:  only file type 1 supported currently\n");
                return 0;
            }
            snprintf(szpath, sizeof(szpath), "%s", psz);
            for (char *p = szpath; *p; p++)
                if (*p == '/') *p = '\\';
            ((void (FS_THISCALL *)(IFileSystem *))((void **)g_pFileSystem->vtbl)[0xC0 / 4])(g_pFileSystem);
            ev->filename = psz;
            ev->index = i;
            ev->filesize = 12;
            ev->pszScript = ev_placeholder_script;   /* "// Hi :+)\n" */
            return i;
        }
        if (!Q_strcasecmp(ev->filename, psz)) return i;
    }
    Host_Error("EV_Precache: '%s' overflow", psz);
    return 0;
}

/* 078E70: PF_precache_model_I (pfnPrecacheModel): "!name" is optional (not fatal when missing) */
int PF_precache_model_I(const char *s)
{
    int iOptional = 0, i;
    if (s && *s == '!') {
        s++;
        iOptional = 1;
    }
    if (sv_state != ss_loading) {
        for (i = 0; i < 512; i++)
            if (sv_model_precache[i] && !Q_strcasecmp(s, sv_model_precache[i])) return i;
    }
    if ((signed char)*s <= ' ') Host_Error("Bad string: %s", s);
    for (i = 0; i < 512; i++) {
        if (!sv_model_precache[i]) {
            sv_model_precache[i] = s;
            sv_models[i] = Mod_LoadModel(Mod_FindName(s, 0), 1, 0);
            if (!iOptional) sv_model_precache_flags[i] |= RES_FATALIFMISSING;
            return i;
        }
        if (!Q_strcasecmp(sv_model_precache[i], s)) return i;
    }
    Log_Printf("PF_precache_model_I: Model '%s' " PRECACHE_LIMIT_MSG, s, 512);
    Host_Error("PF_precache_model_I: Model '%s' " PRECACHE_LIMIT_MSG, s, 512);
    return 0;
}

/* 078FC0: PF_precache_generic_I (pfnPrecacheGeneric) */
int PF_precache_generic_I(const char *s)
{
    int i;
    if (sv_state != ss_loading) {
        for (i = 0; i < 512; i++)
            if (sv_generic_precache[i] && !Q_strcmp(sv_generic_precache[i], s)) return i;
        Host_Error("PF_precache_generic_I: '%s' Precache can only be done in spawn functions", s);
    }
    if ((signed char)*s <= ' ') Host_Error("Bad string: %s", s);
    for (i = 0; i < 512; i++) {
        if (!sv_generic_precache[i]) {
            sv_generic_precache[i] = s;
            return i;
        }
        if (!Q_strcasecmp(sv_generic_precache[i], s)) return i;
    }
    Log_Printf("PF_precache_generic_I: Generic item '%s' " PRECACHE_LIMIT_MSG, s, 512);
    Host_Error("PF_precache_generic_I: Generic item '%s' " PRECACHE_LIMIT_MSG, s, 512);
    return 0;
}

/* 0790D0: PF_IsMapValid_I (pfnIsMapValid) */
int PF_IsMapValid_I(const char *mapname)
{
    char cBuf[260];
    snprintf(cBuf, sizeof(cBuf), "maps/%.32s.bsp", mapname);
    void **vt = (void **)g_pFileSystem->vtbl;
    int r = ((int (FS_THISCALL *)(IFileSystem *, const char *))vt[0x24 / 4])(g_pFileSystem, cBuf);   /* FileExists */
    if (!r && !((char (FS_THISCALL *)(IFileSystem *, const char *))vt[0x20 / 4])(g_pFileSystem, cBuf)) r = -1;
    return r > -1;
}

/* 079150: PF_NumberOfEntities_I (pfnNumberOfEntities) */
int PF_NumberOfEntities_I(void)
{
    int ent_count = 0;
    for (int i = 0; i < sv_num_edicts; i++)
        if (!sv_edicts[i].free) ent_count++;
    return ent_count;
}

/* 079180: PF_GetInfoKeyBuffer_I (pfnGetInfoKeyBuffer): localinfo for NULL, serverinfo for the world */
char *PF_GetInfoKeyBuffer_I(edict_t *e)
{
    if (!e) return localinfo;
    int e1 = NUM_FOR_EDICT(e);
    if (!e1) return serverinfo;
    if (e1 > 17) return (char *)g_szEmpty;
    return svs_clients[e1 - 1].userinfo;
}

/* 0791F0: PF_InfoKeyValue_I (pfnInfoKeyValue) */
const char *PF_InfoKeyValue_I(char *infobuffer, const char *key)
{
    return Info_ValueForKey(infobuffer, key);
}

/* 079200: PF_SetKeyValue_I (pfnSetKeyValue): only localinfo and serverinfo (Info_SetValueForKey inlined) */
void PF_SetKeyValue_I(char *infobuffer, const char *key, const char *value)
{
    if (infobuffer != localinfo && infobuffer != serverinfo) {
        Sys_Error("Can't set client keys with SetKeyValue");
        return;
    }
    if (key[0] == '*') {
        Con_Printf("Can't set * keys\n");
        return;
    }
    Info_SetValueForStarKey(infobuffer, key, value, 512);
}

/* 079260: PF_RemoveKey_I (pfnInfo_RemoveKey) */
void PF_RemoveKey_I(char *s, const char *key)
{
    Info_RemoveKey(s, key);
}

/* 079270: PF_SetClientKeyValue_I (pfnSetClientKeyValue): a changed value is sent to the clients */
void PF_SetClientKeyValue_I(int clientIndex, char *infobuffer, const char *key, const char *value)
{
    if (infobuffer == localinfo || infobuffer == serverinfo) return;
    if (clientIndex < 1 || clientIndex > svs_maxclients) return;
    if (Q_strcmp(Info_ValueForKey(infobuffer, key), value)) {
        Info_SetValueForKey(infobuffer, key, value, 256);
        client_t *pClient = &svs_clients[clientIndex - 1];
        pClient->sendinfo = 1;
        pClient->sendinfo_time = 0.0f;
    }
}

/* 079300: PF_walkmove_I (pfnWalkMove): WALKMOVE_NORMAL 0, WALKMOVE_WORLDONLY 1, WALKMOVE_CHECKONLY 2 */
int PF_walkmove_I(edict_t *ent, float yaw, float dist, int iMode)
{
    vec3_t move;
    if (!(ent->v.flags & (FL_FLY | FL_SWIM | FL_ONGROUND))) return 0;
    xreal y = yaw * (M_PI * 2 / 360);
    move[0] = Q_fcos(y) * dist;
    move[1] = Q_fsin(y) * dist;
    move[2] = 0;
    switch (iMode) {
    case 1: return SV_movetest(ent, move, 1);
    case 2: return SV_movestep(ent, move, 0);
    default: return SV_movestep(ent, move, 1);
    }
}

/* 079390: PF_droptofloor_I (pfnDropToFloor): -1 when stuck, 0 when nothing within 256 units below, else 1 */
int PF_droptofloor_I(edict_t *ent)
{
    vec3_t end;
    end[0] = ent->v.origin[0];
    end[1] = ent->v.origin[1];
    end[2] = ent->v.origin[2] - 256.0f;
    trace_t trace = SV_Move(ent->v.origin, ent->v.mins, ent->v.maxs, end, 0, ent, (ent->v.flags & FL_MONSTERCLIP) ? 1 : 0);
    if (trace.allsolid) return -1;
    if (trace.fraction == 1.0f) return 0;
    ent->v.origin[0] = trace.endpos[0];
    ent->v.origin[1] = trace.endpos[1];
    ent->v.origin[2] = trace.endpos[2];
    SV_LinkEdict(ent, 0);
    ent->v.flags |= FL_ONGROUND;
    ent->v.groundentity = trace.ent;
    return 1;
}

/* 079490: PF_DecalIndex (pfnDecalIndex) */
int PF_DecalIndex(const char *name)
{
    for (int i = 0; i < sv_decalnamecount; i++)
        if (!Q_strcasecmp(sv_decalnames[i], name)) return i;
    return -1;
}

/* 079540: PF_lightstyle_I (pfnLightStyle): sent to the clients when the server is active */
void PF_lightstyle_I(int style, const char *val)
{
    sv_lightstyles[style] = val;
    if (sv_state != 2) return;
    client_t *client = svs_clients;
    for (int j = 0; j < svs_maxclients; j++, client++) {
        if ((client->active || client->spawned) && !client->fakeclient) {
            MSG_WriteChar(&client->netchan_message, svc_lightstyle);
            MSG_WriteChar(&client->netchan_message, style);
            MSG_WriteString(&client->netchan_message, val);
        }
    }
}

/* 0795D0: PF_checkbottom_I (pfnEntIsOnFloor) */
int PF_checkbottom_I(edict_t *pEdict)
{
    return SV_CheckBottom(pEdict);
}

/* 0795E0: PF_pointcontents_I (pfnPointContents) */
int PF_pointcontents_I(const float *rgflVector)
{
    return SV_PointContents(rgflVector);
}

/* anglemod, inlined: the angle on a 16-bit circle */
#define ANGLEMOD(a) ((xreal)(Q_ftol((a) * (65536.0 / 360.0)) & 0xFFFF) * (360.0 / 65536.0))

/* turns *angle toward ideal by at most speed */
static inline void ChangeAngle(float *angle, float ideal, float speed)
{
    xreal current = ANGLEMOD(*angle);
    if (current == ideal) return;
    xreal move = ideal - current;
    if (ideal > current) {
        if (move >= 180.0f) move -= 360.0f;
    } else {
        if (move <= -180.0f) move += 360.0f;
    }
    if (move > 0.0f) {
        if (move > speed) move = speed;
    } else {
        float negspeed = -speed;
        if (move < negspeed) move = negspeed;
    }
    *angle = ANGLEMOD(current + move);
}

/* 079970: PF_changeyaw_I (pfnChangeYaw) */
void PF_changeyaw_I(edict_t *ent)
{
    ChangeAngle(&ent->v.angles[1], ent->v.ideal_yaw, ent->v.yaw_speed);
}

/* 079A70: PF_changepitch_I (pfnChangePitch) */
void PF_changepitch_I(edict_t *ent)
{
    ChangeAngle(&ent->v.angles[0], ent->v.idealpitch, ent->v.pitch_speed);
}

/* 079B70: PF_setview_I (pfnSetView) */
void PF_setview_I(const edict_t *clientent, const edict_t *viewent)
{
    int clientnum = NUM_FOR_EDICT(clientent);
    if (clientnum < 1 || clientnum > svs_maxclients) Host_Error("PF_setview_I: not a client");
    client_t *client = &svs_clients[clientnum - 1];
    if (!client->fakeclient) {
        client->pViewEntity = (edict_t *)viewent;
        MSG_WriteByte(&client->netchan_message, svc_setview);
        MSG_WriteShort(&client->netchan_message, NUM_FOR_EDICT(viewent));
    }
}

/* 079C40: PF_crosshairangle_I (pfnCrosshairAngle) */
void PF_crosshairangle_I(const edict_t *clientent, float pitch, float yaw)
{
    int clientnum = NUM_FOR_EDICT(clientent);
    if (clientnum < 1 || clientnum > svs_maxclients) return;
    client_t *client = &svs_clients[clientnum - 1];
    if (client->fakeclient) return;
    if (pitch > 180.0f) pitch -= 360.0f;
    if (pitch < -180.0f) pitch += 360.0f;
    if (yaw > 180.0f) yaw -= 360.0f;
    if (yaw < -180.0f) yaw += 360.0f;
    MSG_WriteByte(&client->netchan_message, svc_crosshairangle);
    MSG_WriteChar(&client->netchan_message, Q_ftol(pitch * 5.0f));
    MSG_WriteChar(&client->netchan_message, Q_ftol(yaw * 5.0f));
}

/* 079D70: PF_CreateFakeClient_I (pfnCreateFakeClient): a bot in the first free client slot, NULL when full */
edict_t *PF_CreateFakeClient_I(const char *netname)
{
    client_t *fakeclient = svs_clients;
    int i;
    for (i = 0; i < svs_maxclients; i++, fakeclient++)
        if (!fakeclient->active && !fakeclient->spawned && !fakeclient->connected) break;
    if (i == svs_maxclients) return 0;
    edict_t *ent = EDICT_NUM(i + 1);
    if (fakeclient->frames) SV_ClearFrames(&fakeclient->frames);
    Q_memset(fakeclient, 0, sizeof(client_t));
    fakeclient->resourcesneeded.pPrev = fakeclient->resourcesneeded.pNext = &fakeclient->resourcesneeded;
    fakeclient->resourcesonhand.pPrev = fakeclient->resourcesonhand.pNext = &fakeclient->resourcesonhand;
    Q_strncpy_inl(fakeclient->name, netname, sizeof(fakeclient->name));
    fakeclient->userid = g_userid++;
    fakeclient->name[sizeof(fakeclient->name) - 1] = 0;
    fakeclient->active = 1;
    fakeclient->spawned = 1;
    fakeclient->fully_connected = 1;
    fakeclient->connected = 1;
    fakeclient->uploading = 0;
    fakeclient->edict = ent;
    fakeclient->fakeclient = 1;
    ent->v.netname = fakeclient->name - pr_strings;
    ent->v.pContainingEntity = ent;
    ent->v.flags = FL_FAKECLIENT | FL_CLIENT;
    Info_SetValueForKey(fakeclient->userinfo, "name", netname, 256);
    Info_SetValueForKey(fakeclient->userinfo, "model", "gordon", 256);
    Info_SetValueForKey(fakeclient->userinfo, "topcolor", "1", 256);
    Info_SetValueForKey(fakeclient->userinfo, "bottomcolor", "1", 256);
    fakeclient->sendinfo = 1;
    SV_ExtractFromUserinfo(fakeclient);
    return ent;
}

/* 079FB0: PF_RunPlayerMove_I (pfnRunPlayerMove): runs a bot's usercmd */
void PF_RunPlayerMove_I(edict_t *fakeclient, const float *viewangles, float forwardmove, float sidemove,
                        float upmove, unsigned short buttons, byte impulse, byte msec)
{
    usercmd_t cmd;
    edict_t *oldplayer = sv_player;
    client_t *oldclient = host_client;
    int entnum = NUM_FOR_EDICT(fakeclient);
    host_client = &svs_clients[entnum - 1];
    sv_player = fakeclient;
    host_client->svtimebase = (host_frametime + sv_time) - (xreal)msec * 0.001;
    Q_memset(&cmd, 0, sizeof(cmd));
    cmd.lightlevel = 0;
    cmd.viewangles[0] = viewangles[0];
    cmd.viewangles[1] = viewangles[1];
    cmd.viewangles[2] = viewangles[2];
    cmd.forwardmove = forwardmove;
    cmd.sidemove = sidemove;
    cmd.upmove = upmove;
    cmd.buttons = buttons;
    cmd.impulse = impulse;
    cmd.msec = msec;
    pmove = g_svmove;
    SV_RunCmd(&cmd, 0);
    host_client->lastcmd = cmd;
    host_client = oldclient;
    sv_player = oldplayer;
}

/* 07A120: WriteDest_Parm (edi = dest): the buffer a message to dest goes into.  MSG_PVS_R and MSG_PAS_R are not
 * accepted by the Xbox build. */
sizebuf_t *WriteDest_Parm(int dest)
{
    int entnum;
    switch (dest) {
    case MSG_BROADCAST: return &sv_datagram;
    case MSG_ONE:
    case MSG_ONE_UNRELIABLE:
        entnum = NUM_FOR_EDICT(gMsgEntity);
        if (entnum < 1 || entnum > svs_maxclients) Host_Error("WriteDest_Parm: not a client");
        if (dest == MSG_ONE) return &svs_clients[entnum - 1].netchan_message;
        return &svs_clients[entnum - 1].datagram;
    case MSG_ALL: return &sv_reliable_datagram;
    case MSG_INIT: return &sv_signon;
    case MSG_PVS:
    case MSG_PAS: return &sv_multicast;
    case MSG_SPEC: return &sv_spectator;
    default:
        Host_Error("WriteDest_Parm: bad destination=%d", dest);
        return 0;
    }
}

/* 07A1E0: PF_MessageBegin_I (pfnMessageBegin) */
void PF_MessageBegin_I(int msg_dest, int msg_type, const float *pOrigin, edict_t *ed)
{
    if (msg_dest == MSG_ONE || msg_dest == MSG_ONE_UNRELIABLE) {
        if (!ed) Sys_Error("MSG_ONE or MSG_ONE_UNRELIABLE with no target entity\n");
    } else if (ed) {
        Sys_Error("Invalid message;  cannot use broadcast message with a target entity");
    }
    if (gMsgStarted) Sys_Error("New message started when msg '%d' has not been sent yet", gMsgType);
    if (msg_type == 0) Sys_Error("Tried to create a message with a bogus message type ( 0 )");
    gMsgStarted = 1;
    gMsgType = msg_type;
    gMsgEntity = ed;
    gMsgDest = msg_dest;
    if ((msg_dest == MSG_PVS || msg_dest == MSG_PAS) && pOrigin) {
        gMsgOrigin[0] = pOrigin[0];
        gMsgOrigin[1] = pOrigin[1];
        gMsgOrigin[2] = pOrigin[2];
    }
    gMsgBuffer.flags = FSB_ALLOWOVERFLOW;
    gMsgBuffer.cursize = 0;
}

/* 07A2B0: PF_MessageEnd_I (pfnMessageEnd): the finished message into its destination buffer.  The Xbox build sends
 * MSG_PVS_R as a reliable PAS multicast. */
void PF_MessageEnd_I(void)
{
    qboolean MsgIsVarLength = 0;
    if (!gMsgStarted) Sys_Error("MESSAGE_END called with no active message\n");
    gMsgStarted = 0;
    if (gMsgEntity && (gMsgEntity->v.flags & FL_FAKECLIENT)) return;
    if (gMsgBuffer.flags & FSB_OVERFLOWED) {
        Sys_Error("MESSAGE_END called, but message buffer from .dll had overflowed\n");
        return;
    }
    if (gMsgType > svc_startofusermessages) {
        UserMsg *pUserMsg = sv_gpUserMsgs;
        while (pUserMsg && pUserMsg->iMsg != gMsgType) pUserMsg = pUserMsg->next;
        if (!pUserMsg) return;
        if (pUserMsg->iSize == -1) {
            MsgIsVarLength = 1;
            if (gMsgBuffer.cursize > MAX_USER_MSG_DATA) {
                Host_Error("PF_MessageEnd_I:  Refusing to send user message %s of %i bytes to client, user message size limit is %i bytes\n",
                           pUserMsg->szName, gMsgBuffer.cursize, MAX_USER_MSG_DATA);
                return;
            }
        } else if (pUserMsg->iSize != gMsgBuffer.cursize) {
            Sys_Error("User Msg '%s': %d bytes written, expected %d\n", pUserMsg->szName, gMsgBuffer.cursize, pUserMsg->iSize);
            return;
        }
    }
    sizebuf_t *pBuffer = WriteDest_Parm(gMsgDest);
    if (gMsgDest == MSG_BROADCAST && gMsgBuffer.cursize + pBuffer->cursize > pBuffer->maxsize) return;
    if (!pBuffer->data) return;
    if (gMsgType > svc_startofusermessages && (gMsgDest == MSG_ONE || gMsgDest == MSG_ONE_UNRELIABLE)) {
        int entnum = NUM_FOR_EDICT(gMsgEntity);
        if (entnum < 1 || entnum > svs_maxclients) Host_Error("WriteDest_Parm: not a client");
        client_t *client = &svs_clients[entnum - 1];
        if (!client->hasusrmsgs) return;
        if (!client->active && !client->spawned) return;
        if (client->fakeclient) return;
    }
    MSG_WriteByte(pBuffer, gMsgType);
    if (MsgIsVarLength) MSG_WriteByte(pBuffer, gMsgBuffer.cursize);
    if (gMsgBuffer.data) SZ_Write(pBuffer, gMsgBuffer.data, gMsgBuffer.cursize);
    switch (gMsgDest) {
    case MSG_PVS: SV_Multicast(gMsgEntity, gMsgOrigin, MSG_FL_PVS, 0); break;
    case MSG_PAS: SV_Multicast(gMsgEntity, gMsgOrigin, MSG_FL_PAS, 0); break;
    case MSG_PVS_R: SV_Multicast(gMsgEntity, gMsgOrigin, MSG_FL_PAS, 1); break;
    case MSG_PAS_R: SV_Multicast(gMsgEntity, gMsgOrigin, MSG_FL_PAS, 1); break;
    }
}

/* 07A510: PF_WriteByte_I (pfnWriteByte) */
void PF_WriteByte_I(int iValue)
{
    if (!gMsgStarted) Sys_Error("WRITE_BYTE called with no active message\n");
    MSG_WriteByte(&gMsgBuffer, iValue);
}

/* 07A540: PF_WriteChar_I (pfnWriteChar) */
void PF_WriteChar_I(int iValue)
{
    if (!gMsgStarted) Sys_Error("WRITE_CHAR called with no active message\n");
    MSG_WriteChar(&gMsgBuffer, iValue);
}

/* 07A570: PF_WriteShort_I (pfnWriteShort) */
void PF_WriteShort_I(int iValue)
{
    if (!gMsgStarted) Sys_Error("WRITE_SHORT called with no active message\n");
    MSG_WriteShort(&gMsgBuffer, iValue);
}

/* 07A5B0: PF_WriteLong_I (pfnWriteLong) */
void PF_WriteLong_I(int iValue)
{
    if (!gMsgStarted) Sys_Error("PF_WriteLong_I called with no active message\n");
    byte *buf = SZ_GetSpace(&gMsgBuffer, 4);
    buf[0] = iValue & 0xFF;
    buf[1] = (iValue >> 8) & 0xFF;
    buf[2] = (iValue >> 16) & 0xFF;
    buf[3] = iValue >> 24;
}

/* 07A600: PF_WriteAngle_I (pfnWriteAngle) */
void PF_WriteAngle_I(float flValue)
{
    if (!gMsgStarted) Sys_Error("PF_WriteAngle_I called with no active message\n");
    byte *buf = SZ_GetSpace(&gMsgBuffer, 1);
    buf[0] = Q_ftol(flValue * (256.0f / 360.0f));
}

/* 07A640: PF_WriteCoord_I (pfnWriteCoord) */
void PF_WriteCoord_I(float flValue)
{
    if (!gMsgStarted) Sys_Error("PF_WriteCoord_I called with no active message\n");
    MSG_WriteCoord(&gMsgBuffer, flValue);
}

/* 07A690: PF_WriteString_I (pfnWriteString) */
void PF_WriteString_I(const char *sz)
{
    if (!gMsgStarted) Sys_Error("PF_WriteString_I called with no active message\n");
    MSG_WriteString(&gMsgBuffer, sz);
}

/* 07A6C0: PF_WriteEntity_I (pfnWriteEntity) */
void PF_WriteEntity_I(int iValue)
{
    if (!gMsgStarted) Sys_Error("PF_WriteEntity_I called with no active message\n");
    MSG_WriteShort(&gMsgBuffer, iValue);
}

/* 07A700: PF_makestatic_I (pfnMakeStatic): the entity becomes a static entity of the signon, and is freed */
void PF_makestatic_I(edict_t *ent)
{
    MSG_WriteByte(&sv_signon, svc_spawnstatic);
    MSG_WriteShort(&sv_signon, SV_ModelIndex(pr_strings + ent->v.model));
    MSG_WriteByte(&sv_signon, ent->v.sequence);
    MSG_WriteByte(&sv_signon, Q_ftol(ent->v.frame));
    MSG_WriteShort(&sv_signon, ent->v.colormap);
    MSG_WriteByte(&sv_signon, ent->v.skin);
    for (int i = 0; i < 3; i++) {
        MSG_WriteCoord(&sv_signon, ent->v.origin[i]);
        MSG_WriteAngle(&sv_signon, ent->v.angles[i]);
    }
    MSG_WriteByte(&sv_signon, ent->v.rendermode);
    if (ent->v.rendermode) {
        MSG_WriteByte(&sv_signon, Q_ftol(ent->v.renderamt));
        MSG_WriteByte(&sv_signon, Q_ftol(ent->v.rendercolor[0]));
        MSG_WriteByte(&sv_signon, Q_ftol(ent->v.rendercolor[1]));
        MSG_WriteByte(&sv_signon, Q_ftol(ent->v.rendercolor[2]));
        MSG_WriteByte(&sv_signon, ent->v.renderfx);
    }
    ED_Free(ent);
}

/* 07A8C0: PF_StaticDecal (pfnStaticDecal) */
void PF_StaticDecal(const float *origin, int decalIndex, int entityIndex, int modelIndex)
{
    MSG_WriteByte(&sv_signon, svc_temp_entity);
    MSG_WriteByte(&sv_signon, TE_BSPDECAL);
    MSG_WriteCoord(&sv_signon, origin[0]);
    MSG_WriteCoord(&sv_signon, origin[1]);
    MSG_WriteCoord(&sv_signon, origin[2]);
    MSG_WriteShort(&sv_signon, decalIndex);
    MSG_WriteShort(&sv_signon, entityIndex);
    if (entityIndex) MSG_WriteShort(&sv_signon, modelIndex);
}

GLOBAL(int, last_spawncount);               /* 49F678 */

/* 07A9B0: PF_changelevel_I (pfnChangeLevel): once per spawn */
void PF_changelevel_I(char *s1, char *s2)
{
    ResolveRandomMapName(s1);
    if (svs_spawncount == last_spawncount) return;
    last_spawncount = svs_spawncount;
    SV_SkipUpdates();
    if (!s2) Cbuf_AddText(va("changelevel %s\n", s1));
    else Cbuf_AddText(va("changelevel2 %s %s\n", s1, s2));
}

/* ran1 (Numerical Recipes "minimal standard" generator with a shuffle table) */
#define IA 16807
#define IM 2147483647
#define IQ 127773
#define IR 2836
#define NTAB 32
#define NDIV (1 + (IM - 1) / NTAB)
#define MAX_RANDOM_RANGE 0x7FFFFFFFUL
#define AM (1.0 / IM)
#define EPS 1.2e-7
#define RNMX (1.0 - EPS)

/* 07AA20: ran1 */
int ran1(void)
{
    int j, k;
    if (idum <= 0 || !ran1_iy) {
        if (-idum < 1) idum = 1;
        else idum = -idum;
        for (j = NTAB + 7; j >= 0; j--) {
            k = idum / IQ;
            idum = IA * (idum - k * IQ) - IR * k;
            if (idum < 0) idum += IM;
            if (j < NTAB) ran1_iv[j] = idum;
        }
        ran1_iy = ran1_iv[0];
    }
    k = idum / IQ;
    idum = IA * (idum - k * IQ) - IR * k;
    if (idum < 0) idum += IM;
    j = ran1_iy / NDIV;
    ran1_iy = ran1_iv[j];
    ran1_iv[j] = idum;
    return ran1_iy;
}

/* 07AAF0: RandomFloat (pfnRandomFloat), returns in st0 */
float RandomFloat(float flLow, float flHigh)
{
    PLAT_SVT_CLIENT_GATE();          /* screen: meets the server thread at a fixed point (docs/server_thread.md) */
    g_pfnRandomFloatHook(&flLow, &flHigh);
    xreal fl = AM * ran1();
    if (fl > RNMX) fl = (float)RNMX;
    return fl * (flHigh - flLow) + flLow;
}

/* p4: n % x for n <= 2^31 and 1 <= x <= 2^31, through a double quotient: the Vita's CPU has no integer divide, and
 * libgcc's __aeabi_uidivmod takes ~150 instructions for a small x. The double quotient is within 1 of the true one,
 * and the remainder is corrected once, so the result is exactly n % x (tools/bench: same sequence) */
static inline unsigned long Mod31(unsigned long n, unsigned long x)
{
    unsigned long q = (unsigned long)((double)n / (double)x);
    long long r = (long long)n - (long long)q * (long long)x;
    if (r < 0) r += x;
    else if (r >= (long long)x) r -= x;
    return (unsigned long)r;
}

/* 07AB40: RandomLong (pfnRandomLong) */
int RandomLong(int lLow, int lHigh)
{
    PLAT_SVT_CLIENT_GATE();          /* screen: meets the server thread at a fixed point (docs/server_thread.md) */
    g_pfnRandomLongHook(&lLow, &lHigh);
    unsigned long x = lHigh - lLow + 1;
    if (x == 0 || x - 1 > MAX_RANDOM_RANGE) return lLow;
    unsigned long n;
    if (!(x & (x - 1))) {
        /* p4: a power of two (2^31 is a multiple of it): the same numbers without the two divisions, which the Vita's
         * CPU does in software (__aeabi_uidivmod) */
        do {
            n = ran1();
        } while (n > MAX_RANDOM_RANGE);
        return lLow + (n & (x - 1));
    }
    unsigned long maxAcceptable = MAX_RANDOM_RANGE - Mod31(MAX_RANDOM_RANGE + 1, x);
    do {
        n = ran1();
    } while (n > maxAcceptable);
    return lLow + Mod31(n, x);
}

/* 07ABA0: PF_FadeVolume (pfnFadeClientVolume) */
void PF_FadeVolume(const edict_t *clientent, int fadePercent, int fadeOutSeconds, int holdTime, int fadeInSeconds)
{
    int entnum = NUM_FOR_EDICT(clientent);
    if (entnum < 1 || entnum > svs_maxclients) {
        Con_Printf("tried to PF_FadeVolume a non-client\n");
        return;
    }
    client_t *client = &svs_clients[entnum - 1];
    if (client->fakeclient) return;
    MSG_WriteByte(&client->netchan_message, svc_soundfade);
    MSG_WriteByte(&client->netchan_message, fadePercent);
    MSG_WriteByte(&client->netchan_message, holdTime);
    MSG_WriteByte(&client->netchan_message, fadeOutSeconds);
    MSG_WriteByte(&client->netchan_message, fadeInSeconds);
}

/* 07AC60: PF_SetClientMaxspeed (pfnSetClientMaxspeed) */
void PF_SetClientMaxspeed(edict_t *clientent, float fNewMaxspeed)
{
    int entnum = NUM_FOR_EDICT(clientent);
    if (entnum < 1 || entnum > svs_maxclients) {
        Con_Printf("tried to PF_SetClientMaxspeed a non-client\n");
        return;
    }
    clientent->v.maxspeed = fNewMaxspeed;
}

/* 07ACC0: PF_GetPlayerUserId (pfnGetPlayerUserId) */
int PF_GetPlayerUserId(edict_t *e)
{
    if (!sv_active || !e) return -1;
    client_t *cl = svs_clients;
    for (int i = 0; i < svs_maxclients; i++, cl++)
        if (cl->edict == e) return cl->userid;
    return -1;
}

/* 07AD10: PF_GetPlayerEdictByUserID (esi = userid) */
edict_t *PF_GetPlayerEdictByUserID(int userid)
{
    if (!sv_active) return 0;
    client_t *cl = svs_clients;
    for (int i = 0; i < svs_maxclients; i++, cl++)
        if (cl->userid == userid) return cl->edict;
    return 0;
}

/* 07AD50: PF_GetPlayerWONId (pfnGetPlayerWONId) */
unsigned int PF_GetPlayerWONId(edict_t *e)
{
    if (!sv_active || !e) return -1;
    client_t *cl = svs_clients;
    for (int i = 0; i < svs_maxclients; i++, cl++)
        if (cl->edict == e && cl->network_userid_idtype == 0) return cl->network_userid_id;
    return -1;
}

/* 07ADB0: PF_GetPlayerAuthId (pfnGetPlayerAuthId): "BOT", the WON id or the id string, in one of 5 rotating buffers */
const char *PF_GetPlayerAuthId(edict_t *e)
{
    szAuthID_count = (szAuthID_count + 1) % 5;
    szAuthID[szAuthID_count][0] = 0;
    if (!sv_active || !e) return szAuthID[szAuthID_count];
    client_t *cl = svs_clients;
    for (int i = 0; i < svs_maxclients; i++, cl++) {
        if (cl->edict != e) continue;
        if (cl->fakeclient) snprintf(szAuthID[szAuthID_count], 63, "%s", "BOT");
        else if (cl->network_userid_idtype == 0) snprintf(szAuthID[szAuthID_count], 63, "%u", cl->network_userid_id);
        else if (cl->network_userid_idtype == 1) snprintf(szAuthID[szAuthID_count], 63, "%s", SV_GetClientIDString(cl));
    }
    szAuthID[szAuthID_count][63] = 0;
    return szAuthID[szAuthID_count];
}

/* 07AEA0: PF_BuildSoundMsg_I (pfnBuildSoundMsg) */
void PF_BuildSoundMsg_I(edict_t *entity, int channel, const char *sample, float volume, float attenuation, int fFlags,
                        int pitch, int msg_dest, int msg_type, const float *pOrigin, edict_t *ed)
{
    PF_MessageBegin_I(msg_dest, msg_type, pOrigin, ed);
    SV_BuildSoundMsg(entity, channel, sample, Q_ftol(volume), attenuation, fFlags, pitch, pOrigin, &gMsgBuffer);
    PF_MessageEnd_I();
}

/* 07AF00: PF_IsDedicatedServer (pfnIsDedicatedServer) */
int PF_IsDedicatedServer(void)
{
    return isDedicated;
}

/* 07AF10: PF_GetPhysicsInfoString (pfnGetPhysicsInfoString) */
const char *PF_GetPhysicsInfoString(const edict_t *pClient)
{
    int entnum = NUM_FOR_EDICT(pClient);
    if (entnum < 1 || entnum > svs_maxclients) {
        Con_Printf("tried to PF_GetPhysicsInfoString a non-client\n");
        return (char *)g_szEmpty;
    }
    return svs_clients[entnum - 1].physinfo;
}

/* 07AF80: PF_GetPhysicsKeyValue (pfnGetPhysicsKeyValue) */
const char *PF_GetPhysicsKeyValue(const edict_t *pClient, const char *key)
{
    int entnum = NUM_FOR_EDICT(pClient);
    if (entnum < 1 || entnum > svs_maxclients) {
        Con_Printf("tried to PF_GetPhysicsKeyValue a non-client\n");
        return (char *)g_szEmpty;
    }
    return Info_ValueForKey(svs_clients[entnum - 1].physinfo, key);
}

/* 07B000: PF_SetPhysicsKeyValue (pfnSetPhysicsKeyValue) (Info_SetValueForKey inlined) */
void PF_SetPhysicsKeyValue(const edict_t *pClient, const char *key, const char *value)
{
    int entnum = NUM_FOR_EDICT(pClient);
    if (entnum < 1 || entnum > svs_maxclients) {
        Con_Printf("tried to PF_SetPhysicsKeyValue a non-client\n");
        return;
    }
    if (key[0] == '*') {
        Con_Printf("Can't set * keys\n");
        return;
    }
    Info_SetValueForStarKey(svs_clients[entnum - 1].physinfo, key, value, 256);
}

/* 07B0A0: PF_GetCurrentPlayer (pfnGetCurrentPlayer) */
int PF_GetCurrentPlayer(void)
{
    int idx = host_client - svs_clients;
    if (idx < 0 || idx >= svs_maxclients) return -1;
    return idx;
}

/* 07B0D0: PF_CanSkipPlayer (pfnCanSkipPlayer): the client predicts its own weapons */
int PF_CanSkipPlayer(const edict_t *player)
{
    int entnum = NUM_FOR_EDICT(player);
    if (entnum < 1 || entnum > svs_maxclients) {
        Con_Printf("tried to PF_CanSkipPlayer a non-client\n");
        return 0;
    }
    return svs_clients[entnum - 1].lw != 0;
}

/* 07B140: PF_SetGroupMask (pfnSetGroupMask) */
void PF_SetGroupMask(int mask, int op)
{
    sv_groupmask = mask;
    sv_groupop = op;
}

/* 07B160: PF_CreateInstancedBaseline (pfnCreateInstancedBaseline): the new number of instanced baselines, 0 when
 * full */
int PF_CreateInstancedBaseline(int classname, const void *baseline)
{
    int *number = (int *)sv_instance_baselines;
    if (*number >= 63) return 0;
    number[1 + *number] = classname;
    byte *dst = sv_instance_baselines + 0x104 + *number * 251;
    for (int i = 0; i < 251; i++) dst[i] = ((const byte *)baseline)[i];
    ++*(int *)sv_instance_baselines;
    return *(int *)sv_instance_baselines;
}

/* 07B1B0: PF_Cvar_DirectSet (pfnCvar_DirectSet) */
void PF_Cvar_DirectSet(cvar_t *var, const char *value)
{
    Cvar_DirectSet(var, value);
}

/* 07B1C0: PF_ForceUnmodified (pfnForceUnmodified): a file the clients must have unmodified */
void PF_ForceUnmodified(int type, const float *mins, const float *maxs, const char *filename)
{
    consistency_t *cnode;
    int i;
    if (sv_state != ss_loading) {
        for (i = 0, cnode = sv_consistency_list; i < 512; i++, cnode++)
            if (cnode->filename && !Q_strcasecmp(filename, cnode->filename)) return;
        Host_Error("ForceUnmodified: '%s' Precache can only be done in spawn functions", filename);
    }
    if ((signed char)filename[0] <= ' ') Host_Error("Bad string: %s", filename);
    for (i = 0, cnode = sv_consistency_list; i < 512; i++, cnode++) {
        if (!cnode->filename) {
            cnode->check_type = type;
            cnode->filename = filename;
            if (mins) { cnode->mins[0] = mins[0]; cnode->mins[1] = mins[1]; cnode->mins[2] = mins[2]; }
            if (maxs) { cnode->maxs[0] = maxs[0]; cnode->maxs[1] = maxs[1]; cnode->maxs[2] = maxs[2]; }
            return;
        }
        if (!Q_strcasecmp(cnode->filename, filename)) return;
    }
    Host_Error("ForceUnmodified: '%s' overflow", filename);
}

/* 07B310: PF_GetPlayerStats (pfnGetPlayerStats): ping in ms and packet loss */
void PF_GetPlayerStats(const edict_t *pClient, int *ping, int *packet_loss)
{
    *ping = 0;
    *packet_loss = 0;
    int c = NUM_FOR_EDICT(pClient);
    if (c < 1 || c > svs_maxclients) {
        Con_Printf("tried to PF_GetPlayerStats a non-client\n");
        return;
    }
    client_t *client = &svs_clients[c - 1];
    *ping = Q_ftol(client->latency * 1000.0);
    *packet_loss = Q_ftol(client->packet_loss);
}
