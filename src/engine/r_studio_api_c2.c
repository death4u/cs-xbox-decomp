/* r_studio_api_c2.c: the engine_studio_api_t functions the client DLL's model renderer uses (0x092310, 0x092B50-0x09317F), the
 * latched animation state and the bounds of a studio model */
#include "r_studio_c2.h"

/* 092310: studioapi_StudioDrawPoints */
void studioapi_StudioDrawPoints(void)
{
    if (atismoothing && ati_npatch.value && r_currententity && !r_currententity->player) return;    /* sic: the PC drew TRUFORM patches here */
    R_StudioDrawPoints();
}

/* 092350: R_UpdateLatchedVars: the previous state of an entity that has just got a new one */
void R_UpdateLatchedVars(cl_entity_t *ent)
{
    VectorCopy(ent->prevstate.origin, ent->latched.prevorigin);
    VectorCopy(ent->prevstate.angles, ent->latched.prevangles);
    ent->latched.prevanimtime = ent->prevstate.animtime;
    if (ent->curstate.sequence != ent->prevstate.sequence) {
        ent->latched.sequencetime = ent->curstate.animtime;
        ent->latched.prevsequence = ent->prevstate.sequence;
        memcpy(ent->latched.prevseqblending, ent->prevstate.blending, 2);
    }
    memcpy(ent->latched.prevcontroller, ent->prevstate.controller, 4);
    memcpy(ent->latched.prevblending, ent->prevstate.blending, 2);
}

/* 092430: R_ResetLatched: no interpolation from what the entity was before */
void R_ResetLatched(cl_entity_t *ent, int full_reset)
{
    if (full_reset) {
        Q_memcpy(ent->latched.prevblending, ent->curstate.blending, 2);
        Q_memcpy(ent->latched.prevcontroller, ent->curstate.controller, 4);
        ent->latched.sequencetime = ent->curstate.animtime;
        ent->latched.prevframe = CL_StudioEstimateFrame(ent);
        ent->prevstate = ent->curstate;
    }
    ent->latched.prevanimtime = ent->curstate.animtime = cl_mtime0;
    ent->latched.prevsequence = ent->curstate.sequence;
    VectorCopy(ent->curstate.origin, ent->latched.prevorigin);
    VectorCopy(ent->curstate.angles, ent->latched.prevangles);
}

/* 092500: R_StudioBoundVertex: extends the bounds of the first *numVerts points by one more */
void R_StudioBoundVertex(float *mins, float *maxs, int *numVerts, const float *vertex)
{
    int i;
    if (*numVerts == 0) {
        VectorCopy(vertex, mins);
        VectorCopy(vertex, maxs);
    } else {
        for (i = 0; i < 3; i++) {
            if (vertex[i] < mins[i]) mins[i] = vertex[i];
            if (maxs[i] < vertex[i]) maxs[i] = vertex[i];
        }
    }
    (*numVerts)++;
}

/* 0925A0: R_StudioAccumulateBoundVerts: extends the bounds by the size of the box around the bones of one sequence, and empties the box */
void R_StudioAccumulateBoundVerts(float *mins, float *maxs, int *numVerts, float *boneMins, float *boneMaxs, int *numBoneVerts)
{
    vec3_t delta, point;
    int i;
    if (*numBoneVerts <= 0) return;
    for (i = 0; i < 3; i++) delta[i] = boneMaxs[i] - boneMins[i];
    for (i = 0; i < 3; i++) point[i] = delta[i] * 0.5f;
    R_StudioBoundVertex(mins, maxs, numVerts, point);
    for (i = 0; i < 3; i++) point[i] = delta[i] * -0.5f;
    R_StudioBoundVertex(mins, maxs, numVerts, point);
    boneMins[0] = boneMins[1] = boneMins[2] = 0.0f;
    boneMaxs[0] = boneMaxs[1] = boneMaxs[2] = 0.0f;
    *numBoneVerts = 0;
}

/* 092670: R_StudioComputeBounds: the bounds of the vertices of all body parts and of the bone positions of all sequences */
int R_StudioComputeBounds(const studiohdr_t *hdr, float *mins, float *maxs)
{
    const byte *base = (const byte *)hdr;
    const mstudiobodyparts_t *part = (const mstudiobodyparts_t *)(base + hdr->bodypartindex);
    const mstudiomodel_t *model;
    int i, j, k, numModels = 0, numVerts = 0, numBoneVerts = 0;
    vec3_t boneMins = {0, 0, 0}, boneMaxs = {0, 0, 0}, vertMins = {0, 0, 0}, vertMaxs = {0, 0, 0}, pos;
    for (i = 0; i < hdr->numbodyparts; i++) numModels += part[i].nummodels;
    model = (const mstudiomodel_t *)(part + hdr->numbodyparts);     /* the compiler puts the models behind the body parts */
    for (i = 0; i < numModels; i++, model++) {
        const vec3_t *vertex = (const vec3_t *)(base + model->vertindex);
        for (j = model->numverts; j > 0; j--, vertex++) R_StudioBoundVertex(vertMins, vertMaxs, &numVerts, *vertex);
    }
    for (i = 0; i < hdr->numseq; i++) {
        const mstudioseqdesc_t *seq = SequenceDesc(hdr, i);
        const mstudiobone_t *bone = (const mstudiobone_t *)(base + hdr->boneindex);
        const mstudioanim_t *anim = (const mstudioanim_t *)(base + seq->animindex);
        for (j = 0; j < hdr->numbones; j++, bone++)
            for (k = 0; k < seq->numframes; k++) {
                StudioCalcBonePosition(k, 0.0f, bone, anim, NULL, pos);      /* sic: anim stays that of the first bone */
                R_StudioBoundVertex(boneMins, boneMaxs, &numBoneVerts, pos);
            }
        R_StudioAccumulateBoundVerts(vertMins, vertMaxs, &numVerts, boneMins, boneMaxs, &numBoneVerts);
    }
    VectorCopy(vertMins, mins);
    VectorCopy(vertMaxs, maxs);
    return 1;
}

/* two methods that classes_c2.h does not have: the file's contents, if they are in memory anyway */
typedef void *(FSCALL *getreadbuffer_t)(void *self, void *file, int *size, int failIfNotInCache);
typedef void (FSCALL *releasereadbuffer_t)(void *self, void *file, void *buffer);
#define V_IFileSystem_GetReadBuffer(fs, file, size, fail) ((getreadbuffer_t)(*(void ***)(fs))[25])(fs, file, size, fail)
#define V_IFileSystem_ReleaseReadBuffer(fs, file, buffer) ((releasereadbuffer_t)(*(void ***)(fs))[26])(fs, file, buffer)
typedef void *FileHandle_t;
typedef struct xboxfilesystem_s xboxfilesystem_t;
struct xboxfilesystem_s { const struct { void *_x00[9]; void (FSCALL *ReleaseFile)(xboxfilesystem_t *self, FileHandle_t file); } *vtbl; };
GLOBAL(IFileSystem *, g_pFileSystem); GLOBAL(xboxfilesystem_t *, g_pFileSystemXbox);     /* 438C28, 438C2C */
typedef void (*loadfilehook_t)(const char **path, int *usehunk, int **length);
GLOBAL(loadfilehook_t, g_pfnLoadFileHook);   /* 3785FC: an empty function */
GLOBAL(cache_user_t *, loadcache); GLOBAL(byte *, loadbuf); GLOBAL(int, loadsize);       /* 747DA0, 748520, 74852C */
void COM_FileBase(const char *in, char *out);
void *Z_Malloc(int size); void *Hunk_Alloc(int size); void *Hunk_TempAlloc(int size); void *Cache_Alloc(cache_user_t *c, int size); void COM_FreeFile(void *buffer);

/* COM_LoadFile (03F540), inlined: usehunk says which allocator: 0 zone, 1 hunk, 2 temporary, 3 cache, 4 loadbuf, 5 malloc */
static inline byte *LoadFile_Inline(const char *path, int usehunk, int *pLength)
{
    FileHandle_t file;
    byte *buf = NULL;
    char base[20];
    int len;
    g_pfnLoadFileHook(&path, &usehunk, &pLength);
    if (pLength) *pLength = 0;
    file = V_IFileSystem_Open(g_pFileSystem, path, "rb", NULL);
    if (!file) return NULL;
    len = V_IFileSystem_Size(g_pFileSystem, file);
    COM_FileBase(path, base);
    if (usehunk == 1) buf = Hunk_Alloc(len + 1);
    else if (usehunk == 2) buf = Hunk_TempAlloc(len + 1);
    else if (usehunk == 0) buf = Z_Malloc(len + 1);
    else if (usehunk == 3) buf = Cache_Alloc(loadcache, len + 1);
    else if (usehunk == 4) buf = len + 1 > loadsize ? Hunk_TempAlloc(len + 1) : loadbuf;
    else if (usehunk == 5) buf = malloc(len + 1);
    else Sys_Error("COM_LoadFile: bad usehunk");
    if (!buf) {
        Sys_Error("COM_LoadFile: not enough space for %s", path);
        V_IFileSystem_Close(g_pFileSystem, file);
        return NULL;
    }
    buf[len] = 0;
    V_IFileSystem_Read(g_pFileSystem, buf, len, file);
    V_IFileSystem_Close(g_pFileSystem, file);
    if (pLength) *pLength = len;
    return buf;
}

#define IDSTUDIOHEADER 0x54534449            /* "IDST" */
/* 092880: R_GetStudioBounds: the bounds of the model file; 0: not a studio model */
int R_GetStudioBounds(const char *filename, float *mins, float *maxs)
{
    FileHandle_t file;
    byte *buffer;
    int size, result = 0, inCache = 0;
    VectorCopy(vec3_origin, mins);
    VectorCopy(vec3_origin, maxs);
    if (!strstr(filename, "models") || !strstr(filename, ".mdl")) return 0;
    file = V_IFileSystem_Open(g_pFileSystem, filename, "rb", NULL);
    if (!file) return 0;
    buffer = V_IFileSystem_GetReadBuffer(g_pFileSystem, file, &size, 1);
    if (buffer) inCache = 1;
    else buffer = LoadFile_Inline(filename, 5, NULL);
    if (buffer) {
        if (*(int *)buffer == IDSTUDIOHEADER) result = R_StudioComputeBounds((studiohdr_t *)buffer, mins, maxs);
        else COM_FreeFile(buffer);           /* sic: freed again below, or given to ReleaseReadBuffer */
    }
    if (inCache) V_IFileSystem_ReleaseReadBuffer(g_pFileSystem, file, buffer);
    else {
        COM_FreeFile(buffer);
        g_pFileSystemXbox->vtbl->ReleaseFile(g_pFileSystemXbox, file);
    }
    V_IFileSystem_Close(g_pFileSystem, file);
    return result;
}

/* 092B50: studioapi_GetModelByIndex */
model_t *studioapi_GetModelByIndex(int index) { return CL_GetModelByIndex(index); }

/* 092B60: studioapi_GetCurrentEntity */
cl_entity_t *studioapi_GetCurrentEntity(void) { return r_currententity; }

/* 092B70: studioapi_PlayerInfo */
clplayer_t *studioapi_PlayerInfo(int index) { return index >= 0 && index < cl_maxclients ? &cl_playerinfo[index] : NULL; }

/* 092B90: studioapi_GetPlayerState */
entity_state_t *studioapi_GetPlayerState(int index)
{
    if (index < 0 || index >= cl_maxclients) return NULL;
    return (entity_state_t *)cl_playerstates[cl_parsecountmod] + index;
}

/* 092BC0: studioapi_GetViewEntity */
cl_entity_t *studioapi_GetViewEntity(void) { return &cl_viewent; }

/* 092BD0: studioapi_GetTimes */
void studioapi_GetTimes(int *framecount, double *current, double *old)
{
    *framecount = r_framecount;
    *current = cl_time;
    *old = cl_oldtime;
}

/* 092C00: studioapi_StudioSetupModel */
void studioapi_StudioSetupModel(int bodypart, void **ppbodypart, void **ppsubmodel)
{
    R_StudioSetupModel(bodypart);
    *ppbodypart = &r_pbodypart;
    *ppsubmodel = &r_psubmodel;
}

/* 092C20: studioapi_StudioSetCullState */
void studioapi_StudioSetCullState(int cull) { g_studioCullState = cull; }

/* 092C30: studioapi_SetupRenderer */
void studioapi_SetupRenderer(int rendermode)
{
    R_StudioBeginRender();
    r_savedRenderMode = rendermode;
}

/* 092D00: studioapi_RestoreRenderer */
void studioapi_RestoreRenderer(void) { R_StudioEndRender(r_savedRenderMode); }

/* 092D60: studioapi_SetChromeOrigin */
void studioapi_SetChromeOrigin(void) { VectorCopy(r_origin, g_ChromeOrigin); }

static inline void Q_strncpy_inl(char *dest, const char *src, int count)
{
    while (count-- && (*dest = *src)) dest++, src++;
    if (count > 0) *dest = 0;
}

/* 092D90: R_SetupPlayerModel: the model that a player has chosen; the entity's own model in a single player game (without developer) */
model_t *R_SetupPlayerModel(int index)
{
    player_model_t *state = &DM_PlayerState[index];
    const char *name = cl_playerinfo[index].model;
    if ((!developer.value && (sv_active ? svs_maxclients : cl_maxclients) == 1) || !name[0]) {
        state->name[0] = 0;
        if (state->model != r_currententity->model) state->model = r_currententity->model;
    } else if (strcmp_(state->name, name)) {
        Q_strncpy_inl(state->name, name, sizeof(state->name) - 1);
        state->name[sizeof(state->name) - 1] = 0;
        _snprintf(state->modelname, sizeof(state->modelname), "models/player/%s/%s.mdl", name, name);
        state->model = Mod_LoadModel(Mod_FindName(state->modelname, 1), 0, 1);
        if (!state->model) state->model = r_currententity->model;
    }
    return state->model;
}

/* 092ED0: studioapi_StudioGetBoneTransform */
matrix3x4_t *studioapi_StudioGetBoneTransform(void) { return bonetransform; }

/* 092EE0: studioapi_StudioGetLightTransform */
matrix3x4_t *studioapi_StudioGetLightTransform(void) { return lighttransform; }

/* 092EF0: studioapi_StudioGetRotationMatrix */
matrix3x4_t *studioapi_StudioGetRotationMatrix(void) { return &rotationmatrix; }

/* 092F00: studioapi_GetViewInfo */
void studioapi_GetViewInfo(float *origin, float *upv, float *rightv, float *vpnv)
{
    VectorCopy(r_origin, origin);
    VectorCopy(r_vup, upv);
    VectorCopy(r_vright, rightv);
    VectorCopy(r_vpn, vpnv);
}

/* 092F80: studioapi_GetCvar */
cvar_t *studioapi_GetCvar(const char *name) { return Cvar_FindVar(name); }

/* 092F90: studioapi_GetChromeSprite */
model_t *studioapi_GetChromeSprite(void) { return cl_sprite_shell; }

/* 092FA0: studioapi_GetModelCounters */
void studioapi_GetModelCounters(int **s, int **a)
{
    *s = &r_smodels_total;
    *a = &r_amodels_drawn;
}

/* 092FC0: studioapi_GetAliasScale */
void studioapi_GetAliasScale(float *x, float *y) { *x = *y = 1.0f; }

/* 092FE0: studioapi_SetRemapColors */
void studioapi_SetRemapColors(int top, int bottom)
{
    r_topcolor = top;
    r_bottomcolor = bottom;
}

/* 093000: studioapi_StudioSetRenderamt */
void studioapi_StudioSetRenderamt(int renderamt)
{
    r_currententity->curstate.renderamt = renderamt;
    r_blend = CL_FxBlend(r_currententity) * (1.0 / 255.0);
}

/* 093030: studioapi_GetForceFaceFlags */
int studioapi_GetForceFaceFlags(void) { return g_ForcedFaceFlags; }

/* 093040: studioapi_SetForceFaceFlags */
void studioapi_SetForceFaceFlags(int flags) { g_ForcedFaceFlags = flags; }

/* 093050: studioapi_StudioSetHeader */
void studioapi_StudioSetHeader(void *header) { pstudiohdr = header; }

/* 093060: studioapi_SetRenderModel */
void studioapi_SetRenderModel(model_t *model) { r_model = model; }

/* 093070: studioapi_IsHardware: 1 OpenGL, 2 Direct3D (on the PC); here 2 once the video mode is set */
int studioapi_IsHardware(void) { return 1 + (g_bVideoMode != 0); }

/* 093080: GL_StudioSetRenderMode */
void GL_StudioSetRenderMode(int rendermode) { GL_StudioSetRenderMode_inl(rendermode); }

/* 093160: Mod_ForName */
model_t *Mod_ForName(const char *name, int crash) { return Mod_LoadModel(Mod_FindName(name, 0), crash, 0); }
