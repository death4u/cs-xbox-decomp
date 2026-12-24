/* round floats on assignment like the original's x87 code (gcc's default "fast" keeps them in registers) */
#pragma GCC optimize ("excess-precision=standard")
/* pm_trace_w2.c - the engine's player-movement tracing (decompiled from default.xbe, 074000-076700) */
#include "pm_defs_w2.h"
#include "plat_svt.h"

GLOBAL(playermove_t *, pmove);                 /* 552C34 */
GLOBAL(dclipnode_t, pm_boxclipnodes[6]);       /* 6A9400 */
GLOBAL(hull_t, pm_boxhull);                    /* 6A9440 */
GLOBAL(mplane_t, pm_boxplanes[6]);             /* 6A9480 */
GLOBAL(movevars_t, movevars);             /* 6A9500 */
GLOBAL(vec3_t, player_mins[4]);                /* 378890 host.player_mins */
GLOBAL(vec3_t, player_maxs[4]);                /* 3788C0 host.player_maxs */
GLOBAL(int, sv_max_edicts);                    /* 62B41C sv.max_edicts */
GLOBAL(int, pm_lastcontents);                  /* 49EEA4: contents of the last hull PM_TestPlayerPosition checked */
GLOBAL(pmtrace_t, pm_traceline_result);        /* 49EE60: PM_TraceLine's static result */
GLOBAL(pmtrace_t, pm_tracelineex_result);      /* 49EE18: PM_TraceLineEx's */
GLOBAL(int, studio_hull_hitgroup[]);           /* 4C7148 */

void Sys_Error(const char *fmt, ...);
int PM_HullPointContents(hull_t *hull, int num, const float *p);
int PM_RecursiveHullCheck(hull_t *hull, int num, float p1f, float p2f, const float *p1, const float *p2, trace_t *trace);
int SV_RecursiveHullCheck(hull_t *hull, int num, float p1f, float p2f, const float *p1, const float *p2, trace_t *trace);
int PM_AddToTouched(pmtrace_t tr, float *impactvelocity);
#ifdef DECOMP_TEST
#define Mod_HullForStudio w2o_Mod_HullForStudio   /* w2's tests stub the original (w16 decompiled it) */
#endif
hull_t *Mod_HullForStudio(model_t *mod, float frame, int sequence, float *angles, float *origin, const float *size,
                          byte *pcontroller, byte *pblending, int *pNumHulls, void *pEdict, int bSkipShield);
void AngleVectorsTranspose(const float *angles, float *forward, float *right, float *up);
/* engine services the init hands to the game */
#ifdef DECOMP_TEST
#define Info_ValueForKey w2o_Info_ValueForKey   /* PM_Init's test expects the original's address (w26 decompiled it) */
#endif
const char *Info_ValueForKey(const char *s, const char *key);
void PM_Particle(float *origin, int color, float life, int zpos, int zvel);
#ifdef DECOMP_TEST
void Con_NPrintf(int idx, char *fmt, ...) __asm__("w2o_Con_NPrintf");   /* likewise (w47 decompiled it) */
#else
void Con_NPrintf(int idx, char *fmt, ...);
#endif
void Con_DPrintf(char *fmt, ...);
void Con_Printf(char *fmt, ...);
double Sys_FloatTime(void);
int RandomLong(int lLow, int lHigh);
float RandomFloat(float flLow, float flHigh);
int COM_FileSize(char *filename);
byte *COM_LoadFile(char *path, int usehunk, int *pLength);
void COM_FreeFile(void *buffer);
char *memfgets(byte *pMemFile, int fileSize, int *pFilePos, char *pBuffer, int bufferSize);

int PM_TestPlayerPosition(float *pos, pmtrace_t *ptrace);
int PM_PointContents(float *p, int *truecontents);
int PM_TruePointContents(float *p);
PMRET pmtrace_t PM_PlayerTrace(float *start, float *end, int traceFlags, int ignore_pe);
pmtrace_t *PM_TraceLine(float *start, float *end, int flags, int usehull, int ignore_pe);
int PM_GetModelType(model_t *mod);
void PM_GetModelBounds(model_t *mod, float *mins, float *maxs);
hull_t *PM_HullForBsp(physent_t *pe, float *offset);
float PM_TraceModel(physent_t *pe, float *start, float *end, trace_t *trace);
PMRET pmtrace_t PM_PlayerTraceEx(float *start, float *end, int traceFlags, pfnIgnore pmFilter);
int PM_TestPlayerPositionEx(float *pos, pmtrace_t *ptrace, pfnIgnore pmFilter);
pmtrace_t *PM_TraceLineEx(float *start, float *end, int flags, int usehull, pfnIgnore pmFilter);
void PM_StuckTouch(int hitent, pmtrace_t *tr);
void PM_InitBoxHull(void);

/* 0747D0: PM_StuckTouch.  Server side only: the touched entity goes to the touch list with the player's velocity
 * (the entity number check is EDICT_NUM's, inlined). */
void PM_StuckTouch(int hitent, pmtrace_t *tr)
{
    if (!pmove->server) return;
    int n = pmove->physents[hitent].info;
    if (n < 0 || n >= sv_max_edicts) Sys_Error("EDICT_NUM: bad number %i", n);
    PM_AddToTouched(*tr, pmove->velocity);
}

/* 074830: PM_Init (ppm): box hull, hull sizes and the engine callbacks of a playermove_t */
void PM_Init(playermove_t *ppm)
{
    PM_InitBoxHull();
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 3; j++) { ppm->player_mins[i][j] = player_mins[i][j]; ppm->player_maxs[i][j] = player_maxs[i][j]; }
    ppm->movevars = &movevars;
    ppm->PM_Info_ValueForKey = Info_ValueForKey;
    ppm->PM_Particle = PM_Particle;
    ppm->PM_TestPlayerPosition = PM_TestPlayerPosition;
    ppm->Con_NPrintf = Con_NPrintf;
    ppm->Con_DPrintf = Con_DPrintf;
    ppm->Con_Printf = Con_Printf;
    ppm->Sys_FloatTime = Sys_FloatTime;
    ppm->PM_StuckTouch = PM_StuckTouch;
    ppm->PM_PointContents = PM_PointContents;
    ppm->PM_TruePointContents = PM_TruePointContents;
    ppm->PM_HullPointContents = (int (*)(hull_t *, int, float *))PM_HullPointContents;
    ppm->PM_PlayerTrace = PM_PlayerTrace;
    ppm->PM_TraceLine = PM_TraceLine;
    ppm->PM_TraceModel = PM_TraceModel;
    ppm->RandomLong = RandomLong;
    ppm->RandomFloat = RandomFloat;
    ppm->PM_GetModelType = PM_GetModelType;
    ppm->PM_HullForBsp = PM_HullForBsp;
    ppm->PM_GetModelBounds = PM_GetModelBounds;
    ppm->COM_FileSize = COM_FileSize;
    ppm->COM_LoadFile = COM_LoadFile;
    ppm->COM_FreeFile = COM_FreeFile;
    ppm->memfgets = memfgets;
    ppm->PM_PlayerTraceEx = PM_PlayerTraceEx;
    ppm->PM_TestPlayerPositionEx = PM_TestPlayerPositionEx;
    ppm->PM_TraceLineEx = PM_TraceLineEx;
}

/* 074DA0: PM_TraceModel: a point trace (hull 0 of the bsp, via the server's hull check) against one entity */
float PM_TraceModel(physent_t *pe, float *start, float *end, trace_t *trace)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    float offset[3], start_l[3], end_l[3];
    int old = pmove->usehull;
    pmove->usehull = 2;
    hull_t *hull = PM_HullForBsp(pe, offset);
    pmove->usehull = old;
    for (int i = 0; i < 3; i++) start_l[i] = start[i] - offset[i];
    for (int i = 0; i < 3; i++) end_l[i] = end[i] - offset[i];
    SV_RecursiveHullCheck(hull, hull->firstclipnode, 0.0f, 1.0f, start_l, end_l, trace);
    trace->ent = 0;
    return trace->fraction;
}

/* 074E50: PM_GetModelBounds */
void PM_GetModelBounds(model_t *mod, float *mins, float *maxs)
{
    mins[0] = mod->mins[0]; mins[1] = mod->mins[1]; mins[2] = mod->mins[2];
    maxs[0] = mod->maxs[0]; maxs[1] = mod->maxs[1]; maxs[2] = mod->maxs[2];
}

/* 074E80: PM_GetModelType */
int PM_GetModelType(model_t *mod)
{
    return mod->type;
}

/* 074E90: PM_InitBoxHull */
void PM_InitBoxHull(void)
{
    pm_boxhull.clipnodes = pm_boxclipnodes;
    pm_boxhull.planes = pm_boxplanes;
    pm_boxhull.firstclipnode = 0;
    pm_boxhull.lastclipnode = 5;
    for (int i = 0; i < 6; i++) {
        int side = i & 1;
        pm_boxclipnodes[i].planenum = i;
        pm_boxclipnodes[i].children[side] = CONTENTS_EMPTY;
        pm_boxclipnodes[i].children[side ^ 1] = i != 5 ? i + 1 : CONTENTS_SOLID;
        pm_boxplanes[i].type = i >> 1;
        pm_boxplanes[i].normal[i >> 1] = 1.0f;
    }
}

/* 074F30: PM_HullForBox (eax = maxs, ecx = mins) */
hull_t *PM_HullForBox(const float *maxs, const float *mins)
{
    pm_boxplanes[0].dist = maxs[0];
    pm_boxplanes[1].dist = mins[0];
    pm_boxplanes[2].dist = maxs[1];
    pm_boxplanes[3].dist = mins[1];
    pm_boxplanes[4].dist = maxs[2];
    pm_boxplanes[5].dist = mins[2];
    return &pm_boxhull;
}

/* 075000: PM_LinkContents (edi = p): contents of the first non-solid brush entity (func_water and the like) that
 * holds the point, CONTENTS_EMPTY if none; its info goes to *pinfo */
int PM_LinkContents(int *pinfo, const float *p)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    for (int i = 1; i < pmove->numphysent; i++) {
        physent_t *pe = &pmove->physents[i];
        model_t *model = pe->model;
        if (pe->solid != SOLID_NOT || !model) continue;
        float test[3];
        test[0] = p[0] - pe->origin[0];
        test[1] = p[1] - pe->origin[1];
        test[2] = p[2] - pe->origin[2];
        if (PM_HullPointContents(&model->hulls[0], model->hulls[0].firstclipnode, test) != CONTENTS_EMPTY) {
            if (pinfo) *pinfo = pe->info;
            return pe->skin;
        }
    }
    return CONTENTS_EMPTY;
}

/* 0750B0: PM_PointContents.  Current contents count as water.  (The original first calls an empty hook.) */
int PM_PointContents(float *p, int *truecontents)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    hull_t *hull = &pmove->physents[0].model->hulls[0];
    if (!hull) {
        if (truecontents) *truecontents = CONTENTS_EMPTY;
        return CONTENTS_SOLID;
    }
    int cont = PM_HullPointContents(hull, hull->firstclipnode, p);
    if (truecontents) *truecontents = cont;
    if (cont <= -9 && cont >= -14) cont = -3;   /* CONTENTS_CURRENT_* -> CONTENTS_WATER */
    else if (cont == CONTENTS_SOLID) return CONTENTS_SOLID;
    int entcont = PM_LinkContents(0, p);
    if (entcont != CONTENTS_EMPTY) return entcont;
    return cont;
}

/* 075140: PM_WaterEntity: the info of the water entity at p, 0 for world water, -1 for none or inside solid.
 * (The original first calls an empty hook.) */
int PM_WaterEntity(float *p)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    model_t *world = pmove->physents[0].model;
    int entity = -1;
    int cont = PM_HullPointContents(&world->hulls[0], world->hulls[0].firstclipnode, p);
    if (cont < CONTENTS_SOLID) entity = 0;
    if (cont == CONTENTS_SOLID) return -1;
    PM_LinkContents(&entity, p);
    return entity;
}

/* 0751B0: PM_TruePointContents: world hull contents only */
int PM_TruePointContents(float *p)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    hull_t *hull = &pmove->physents[0].model->hulls[0];
    if (!hull) return 0;
    return PM_HullPointContents(hull, hull->firstclipnode, p);
}

/* 0751E0: PM_HullForStudio (untested: needs a loaded studio model) (edx = b78, ecx = offset): hitbox hulls of a studio model, sized by half the player's
 * hull.  The Xbox passes the physent's bytes at 78 as the controllers and those at 74 as the blendings. */
hull_t *PM_HullForStudio(model_t *mod, float frame, int sequence, float *angles, float *origin, byte *b74,
                         int *numhitboxes, byte *b78, float *offset)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    int u = pmove->usehull;
    float size[3];
    size[0] = (player_maxs[u][0] - player_mins[u][0]) * 0.5f;
    size[1] = (player_maxs[u][1] - player_mins[u][1]) * 0.5f;
    size[2] = (player_maxs[u][2] - player_mins[u][2]) * 0.5f;
    offset[0] = 0; offset[1] = 0; offset[2] = 0;
    return Mod_HullForStudio(mod, frame, sequence, angles, origin, size, b78, b74, numhitboxes, 0, 0);
}

/* 075290: PM_HullForBsp: the bsp hull for the current player hull; offset centers the player's box on it */
hull_t *PM_HullForBsp(physent_t *pe, float *offset)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    hull_t *hull;
    switch (pmove->usehull) {
    case 1: hull = &pe->model->hulls[3]; break;
    case 2: hull = &pe->model->hulls[0]; break;
    case 3: hull = &pe->model->hulls[2]; break;
    default: hull = &pe->model->hulls[1]; break;
    }
    offset[0] = hull->clip_mins[0] - player_mins[pmove->usehull][0];
    offset[1] = hull->clip_mins[1] - player_mins[pmove->usehull][1];
    offset[2] = hull->clip_mins[2] - player_mins[pmove->usehull][2];
    offset[0] = pe->origin[0] + offset[0];
    offset[1] = pe->origin[1] + offset[1];
    offset[2] = pe->origin[2] + offset[2];
    return hull;
}

hull_t *PM_HullForStudio(model_t *mod, float frame, int sequence, float *angles, float *origin, byte *b74,
                         int *numhitboxes, byte *b78, float *offset);
PMRET pmtrace_t PM_PlayerTraceExt(float *start, float *end, int flags, int numents, physent_t *ents, int ignore_pe, pfnIgnore pmFilter);

/* rotate v into the frame of a rotated brush entity (forward, -right, up), x87 order of the original */
static void PM_RotateInto(float *v, const float *f, const float *r, const float *u)
{
    float t0 = v[0], t1 = v[1], t2 = v[2];
    v[0] = (float)(((xreal)f[2] * t2 + (xreal)f[1] * t1) + (xreal)f[0] * t0);
    v[1] = (float)-(((xreal)r[0] * t0 + (xreal)r[2] * t2) + (xreal)r[1] * t1);
    v[2] = (float)(((xreal)u[1] * t1 + (xreal)u[0] * t0) + (xreal)u[2] * t2);
}

/* 075330: PM_TestPlayerPositionExt (eax = ptrace): the index of the first entity whose hull holds pos, -1 if the
 * position is free.  ptrace gets a zero-length trace at the player's origin (not pos, as in GoldSrc). */
int PM_TestPlayerPositionExt(float *pos, pfnIgnore pmFilter, pmtrace_t *ptrace)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    pmtrace_t tr = PM_PlayerTraceExt(pmove->origin, pmove->origin, PM_NORMAL, pmove->numphysent, pmove->physents, -1, 0);
    if (ptrace) *ptrace = tr;
    for (int i = 0; i < pmove->numphysent; i++) {
        physent_t *pe = &pmove->physents[i];
        if (pmFilter && pmFilter(pe)) continue;
        if (pe->model && pe->solid == SOLID_NOT && pe->skin != 0) continue;
        float offset[3], test[3], mins[3], maxs[3];
        offset[0] = pe->origin[0]; offset[1] = pe->origin[1]; offset[2] = pe->origin[2];
        int numhulls = 1;
        hull_t *hull;
        if (pe->model) hull = PM_HullForBsp(pe, offset);
        else if (pe->studiomodel && pe->studiomodel->type == MOD_STUDIO &&
                 ((pe->studiomodel->flags & STUDIO_TRACE_HITBOX) || pmove->usehull == 2))
            hull = PM_HullForStudio(pe->studiomodel, pe->frame, pe->sequence, pe->angles, pe->origin, pe->controller,
                                    &numhulls, pe->blending, offset);
        else {
            int u = pmove->usehull;
            for (int j = 0; j < 3; j++) { mins[j] = pe->mins[j] - player_maxs[u][j]; maxs[j] = pe->maxs[j] - player_mins[u][j]; }
            hull = PM_HullForBox(maxs, mins);
        }
        test[0] = pos[0] - offset[0];
        test[1] = pos[1] - offset[1];
        test[2] = pos[2] - offset[2];
        if (pe->solid == SOLID_BSP && (pe->angles[0] != 0.0f || pe->angles[1] != 0.0f || pe->angles[2] != 0.0f)) {
            float forward[3], right[3], up[3];
            AngleVectors(pe->angles, forward, right, up);
            PM_RotateInto(test, forward, right, up);
        }
        if (numhulls == 1) {
            pm_lastcontents = PM_HullPointContents(hull, hull->firstclipnode, test);
            if (pm_lastcontents == CONTENTS_SOLID) return i;
        } else {
            for (int j = 0; j < numhulls; j++) {
                pm_lastcontents = PM_HullPointContents(&hull[j], hull[j].firstclipnode, test);
                if (pm_lastcontents == CONTENTS_SOLID) return i;
            }
        }
    }
    return -1;
}

/* 075690: PM_TestPlayerPosition */
int PM_TestPlayerPosition(float *pos, pmtrace_t *ptrace)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    return PM_TestPlayerPositionExt(pos, 0, ptrace);
}

/* 0756B0: PM_TestPlayerPositionEx */
int PM_TestPlayerPositionEx(float *pos, pmtrace_t *ptrace, pfnIgnore pmFilter)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    return PM_TestPlayerPositionExt(pos, pmFilter, ptrace);
}

static void PM_InitTrace(pmtrace_t *tr, const float *end)
{
    tr->allsolid = 0; tr->startsolid = 0; tr->inopen = 0; tr->inwater = 0;
    tr->plane.normal[0] = 0; tr->plane.normal[1] = 0; tr->plane.normal[2] = 0; tr->plane.dist = 0;
    tr->ent = 0; tr->deltavelocity[0] = 0; tr->deltavelocity[1] = 0; tr->deltavelocity[2] = 0; tr->hitgroup = 0;
    tr->endpos[0] = end[0]; tr->endpos[1] = end[1]; tr->endpos[2] = end[2];
    tr->fraction = 1.0f;
}

/* 0756D0: PM_PlayerTraceExt: sweeps the player's hull from start to end through the given entities.  Unlike
 * GoldSrc's, a hit on a rotated entity turns the plane normal back to world space but leaves plane.dist local, and
 * plane.dist of unrotated hits is not recomputed. */
PMRET pmtrace_t PM_PlayerTraceExt(float *start, float *end, int flags, int numents, physent_t *ents, int ignore_pe, pfnIgnore pmFilter)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    pmtrace_t total;
    PM_InitTrace(&total, end);
    total.ent = -1;
    for (int i = 0; i < numents; i++) {
        physent_t *pe = &ents[i];
        if (i != 0 && (flags & PM_WORLD_ONLY)) break;
        if (pmFilter) { if (pmFilter(pe)) continue; }
        else if (ignore_pe != -1 && i == ignore_pe) continue;
        if (pe->model && pe->solid == SOLID_NOT && pe->skin != 0) continue;
        if ((flags & PM_GLASS_IGNORE) && pe->rendermode != 0) continue;
        float offset[3], start_l[3], end_l[3], mins[3], maxs[3];
        offset[0] = pe->origin[0]; offset[1] = pe->origin[1]; offset[2] = pe->origin[2];
        int hullcount = 1;
        hull_t *hull;
        if (pe->model) {
            int u = pmove->usehull;
            switch (u) {
            case 1: hull = &pe->model->hulls[3]; break;
            case 2: hull = &pe->model->hulls[0]; break;
            case 3: hull = &pe->model->hulls[2]; break;
            default: hull = &pe->model->hulls[1]; break;
            }
            xreal d0 = (xreal)hull->clip_mins[0] - player_mins[u][0];
            xreal d1 = (xreal)hull->clip_mins[1] - player_mins[u][1];
            offset[2] = hull->clip_mins[2] - player_mins[u][2];
            offset[0] = (float)(d0 + pe->origin[0]);
            offset[1] = (float)(d1 + pe->origin[1]);
            offset[2] = offset[2] + pe->origin[2];
        } else if (pe->studiomodel) {
            if (flags & PM_STUDIO_IGNORE) continue;
            model_t *m = pe->studiomodel;
            if (m->type == MOD_STUDIO && ((m->flags & STUDIO_TRACE_HITBOX) || (pmove->usehull == 2 && !(flags & PM_STUDIO_BOX))))
                hull = PM_HullForStudio(m, pe->frame, pe->sequence, pe->angles, pe->origin, pe->controller, &hullcount,
                                        pe->blending, offset);
            else {
                int u = pmove->usehull;
                for (int j = 0; j < 3; j++) mins[j] = pe->mins[j] - player_maxs[u][j];
                for (int j = 0; j < 3; j++) maxs[j] = pe->maxs[j] - player_mins[u][j];
                hull = PM_HullForBox(maxs, mins);
            }
        } else {
            int u = pmove->usehull;
            for (int j = 0; j < 3; j++) { mins[j] = pe->mins[j] - player_maxs[u][j]; maxs[j] = pe->maxs[j] - player_mins[u][j]; }
            hull = PM_HullForBox(maxs, mins);
        }
        for (int j = 0; j < 3; j++) start_l[j] = start[j] - offset[j];
        for (int j = 0; j < 3; j++) end_l[j] = end[j] - offset[j];
        int rotated = 0;
        if (pe->solid == SOLID_BSP && (pe->angles[0] != 0.0f || pe->angles[1] != 0.0f || pe->angles[2] != 0.0f)) {
            float forward[3], right[3], up[3];
            rotated = 1;
            AngleVectors(pe->angles, forward, right, up);
            PM_RotateInto(start_l, forward, right, up);
            PM_RotateInto(end_l, forward, right, up);
        }
        pmtrace_t tr;
        PM_InitTrace(&tr, end);
        tr.allsolid = 1;
        if (hullcount < 1) tr.allsolid = 0;
        else {
            if (hullcount == 1)
                PM_RecursiveHullCheck(hull, hull->firstclipnode, 0.0f, 1.0f, start_l, end_l, (trace_t *)&tr);
            else {
                int last = 0;
                for (int j = 0; j < hullcount; j++) {
                    pmtrace_t testtrace;
                    PM_InitTrace(&testtrace, end);
                    testtrace.allsolid = 1;
                    PM_RecursiveHullCheck(&hull[j], hull[j].firstclipnode, 0.0f, 1.0f, start_l, end_l, (trace_t *)&testtrace);
                    if (j == 0 || testtrace.allsolid || testtrace.startsolid || testtrace.fraction < tr.fraction) {
                        int wasstartsolid = tr.startsolid;
                        tr = testtrace;
                        if (wasstartsolid) tr.startsolid = 1;
                        last = j;
                    }
                    tr.hitgroup = studio_hull_hitgroup[last];
                }
            }
            if (tr.allsolid) tr.startsolid = 1;
        }
        if (tr.startsolid) tr.fraction = 0.0f;
        if (tr.fraction != 1.0) {
            if (rotated) {
                float forward[3], right[3], up[3];
                AngleVectorsTranspose(pe->angles, forward, right, up);
                float n0 = tr.plane.normal[0], n1 = tr.plane.normal[1], n2 = tr.plane.normal[2];
                tr.plane.normal[0] = (float)(((xreal)forward[2] * n2 + (xreal)forward[1] * n1) + (xreal)forward[0] * n0);
                tr.plane.normal[1] = (float)(((xreal)right[2] * n2 + (xreal)right[1] * n1) + (xreal)right[0] * n0);
                tr.plane.normal[2] = (float)(((xreal)up[2] * n2 + (xreal)up[1] * n1) + (xreal)up[0] * n0);
            }
            for (int j = 0; j < 3; j++) tr.endpos[j] = (end[j] - start[j]) * tr.fraction + start[j];
        }
        if (tr.fraction < total.fraction) {
            total = tr;
            total.ent = i;
        }
    }
    return total;
}

/* 076030: PM_PlayerTrace */
PMRET pmtrace_t PM_PlayerTrace(float *start, float *end, int traceFlags, int ignore_pe)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    return PM_PlayerTraceExt(start, end, traceFlags, pmove->numphysent, pmove->physents, ignore_pe, 0);
}

/* 076080: PM_PlayerTraceEx */
PMRET pmtrace_t PM_PlayerTraceEx(float *start, float *end, int traceFlags, pfnIgnore pmFilter)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    return PM_PlayerTraceExt(start, end, traceFlags, pmove->numphysent, pmove->physents, -1, pmFilter);
}

/* 0760D0: PM_TraceLine: flags 0 traces the physents, 1 the visents, anything else returns the last result.
 * (The original first calls an empty hook.) */
pmtrace_t *PM_TraceLine(float *start, float *end, int flags, int usehull, int ignore_pe)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    int oldhull = pmove->usehull;
    pmove->usehull = usehull;
    if (flags == 0)
        pm_traceline_result = PM_PlayerTraceExt(start, end, 0, pmove->numphysent, pmove->physents, ignore_pe, 0);
    else if (flags == 1)
        pm_traceline_result = PM_PlayerTraceExt(start, end, 0, pmove->numvisent, pmove->visents, ignore_pe, 0);
    pmove->usehull = oldhull;
    return &pm_traceline_result;
}

/* 0761F0: PM_TraceLineEx: flags 0 traces the physents, any other value the visents */
pmtrace_t *PM_TraceLineEx(float *start, float *end, int flags, int usehull, pfnIgnore pmFilter)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    int oldhull = pmove->usehull;
    pmove->usehull = usehull;
    if (flags == 0) pm_tracelineex_result = PM_PlayerTraceEx(start, end, 0, pmFilter);
    else pm_tracelineex_result = PM_PlayerTraceExt(start, end, 0, pmove->numvisent, pmove->visents, -1, pmFilter);
    pmove->usehull = oldhull;
    return &pm_tracelineex_result;
}
