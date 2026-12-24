/* round floats on assignment like the original's x87 code (gcc's default "fast" keeps them in registers) */
#pragma GCC optimize ("excess-precision=standard")
/* pm_shared_w2.c - the game's shared player movement (hlsdk pm_shared.c; decompiled from default.xbe) */
#include "pm_defs_w2.h"

extern playermove_t *pmove;   /* 552C34, defined in pm_trace_w2.c */
#ifdef PLATFORM_VITA                 /* the server thread's own copies (src/common/plat_svt_split.h, docs/server_thread.md 10) */
#include "plat_svt_split.h"
SVT_SPLIT_EXTERN(pmove);
#define pmove SVT_SEL(pmove)
#endif

/* 1A1D90: PM_AddToTouched (eax = impactvelocity): adds the trace to the touch list unless its entity is there */
int PM_AddToTouched(pmtrace_t tr, float *impactvelocity)
{
    int i;
    for (i = 0; i < pmove->numtouch; i++)
        if (pmove->touchindex[i].ent == tr.ent) break;
    if (i != pmove->numtouch) return 0;
    tr.deltavelocity[0] = impactvelocity[0];
    tr.deltavelocity[1] = impactvelocity[1];
    tr.deltavelocity[2] = impactvelocity[2];
    if (pmove->numtouch >= MAX_PHYSENTS) pmove->Con_DPrintf("Too many entities were touched!\n");
    pmove->touchindex[pmove->numtouch++] = tr;
    return 1;
}

#define MAX_TEXTURES 512
#define CBTEXTURENAMEMAX 13
#define CHAR_TEX_CONCRETE 'C'
GLOBAL(int, pm_gcTextures);                                          /* 552C38 */
GLOBAL(char, pm_grgszTextureName[MAX_TEXTURES][CBTEXTURENAMEMAX]);   /* 543AD0 */
GLOBAL(char, pm_grgchTextureType[MAX_TEXTURES]);                     /* 5454D0 */
GLOBAL(int, pm_bTextureTypeInit);                                    /* 552C40 */
int stricmp(const char *a, const char *b);
int strnicmp(const char *a, const char *b, unsigned n);
int isspace(int c);
int isalpha(int c);
int toupper(int c);

static void pm_strcpy(char *d, const char *s) { while ((*d++ = *s++)) ; }

/* 1A1040: PM_SwapTextures (edi = i) */
void PM_SwapTextures(int j, int i)
{
    char szTemp[16];
    pm_strcpy(szTemp, pm_grgszTextureName[i]);
    char chTemp = pm_grgchTextureType[i];
    pm_strcpy(pm_grgszTextureName[i], pm_grgszTextureName[j]);
    pm_grgchTextureType[i] = pm_grgchTextureType[j];
    pm_strcpy(pm_grgszTextureName[j], szTemp);
    pm_grgchTextureType[j] = chTemp;
}

/* 1A10D0: PM_SortTextures (bubble sort by name) */
void PM_SortTextures(void)
{
    for (int i = 0; i < pm_gcTextures; i++)
        for (int j = i + 1; j < pm_gcTextures; j++)
            if (stricmp(pm_grgszTextureName[i], pm_grgszTextureName[j]) > 0) PM_SwapTextures(j, i);
}

/* 1A1140: PM_InitTextureTypes: reads sound/materials.txt ("<type letter> <texture name>" per line) once */
void PM_InitTextureTypes(void)
{
    char buffer[512];
    int filePos;
    if (pm_bTextureTypeInit) return;
    for (int k = 0; k < MAX_TEXTURES * CBTEXTURENAMEMAX; k++) (&pm_grgszTextureName[0][0])[k] = 0;
    for (int k = 0; k < MAX_TEXTURES; k++) pm_grgchTextureType[k] = 0;
    for (int k = 0; k < 512; k++) buffer[k] = 0;
    pm_gcTextures = 0;
    int fileSize = pmove->COM_FileSize("sound/materials.txt");
    byte *pMemFile = pmove->COM_LoadFile("sound/materials.txt", 5, 0);
    if (!pMemFile) return;
    filePos = 0;
    while (pmove->memfgets(pMemFile, fileSize, &filePos, buffer, 511) && pm_gcTextures < MAX_TEXTURES) {
        int i = 0;
        while (buffer[i] && isspace(buffer[i])) i++;
        if (!buffer[i] || buffer[i] == '/' || !isalpha(buffer[i])) continue;
        pm_grgchTextureType[pm_gcTextures] = toupper(buffer[i++]);
        while (buffer[i] && isspace(buffer[i])) i++;
        if (!buffer[i]) continue;
        int j = i;
        while (buffer[j] && !isspace(buffer[j])) j++;
        if (!buffer[j]) continue;
        if (j > CBTEXTURENAMEMAX - 1 + i) j = CBTEXTURENAMEMAX - 1 + i;
        buffer[j] = 0;
        pm_strcpy(pm_grgszTextureName[pm_gcTextures++], &buffer[i]);
    }
    pmove->COM_FreeFile(pMemFile);
    PM_SortTextures();
    pm_bTextureTypeInit = 1;
}

/* 1A1380: PM_FindTextureType: binary search of the sorted table, concrete when unknown */
char PM_FindTextureType(char *name)
{
    int left = 0, right = pm_gcTextures - 1;
    while (left <= right) {
        int pivot = (left + right) / 2;
        int val = strnicmp(name, pm_grgszTextureName[pivot], CBTEXTURENAMEMAX - 1);
        if (val == 0) return pm_grgchTextureType[pivot];
        if (val > 0) left = pivot + 1;
        else if (val < 0) right = pivot - 1;
    }
    return CHAR_TEX_CONCRETE;
}

#define STEP_CONCRETE 0
#define STEP_METAL 1
#define STEP_DIRT 2
#define STEP_VENT 3
#define STEP_GRATE 4
#define STEP_TILE 5
#define STEP_SLOSH 6
#define STEP_WADE 7
#define STEP_LADDER 8
#define STEP_SNOW 9
#define CHAN_BODY 4
#define FL_FROZEN 0x1000
#define FL_DUCKING 0x4000
#define MOVETYPE_FLY 5
#define CONTENTS_WATER -3
#define CBTEXTURENAMEMAX 13
GLOBAL(int, pm_iSkipStep);          /* 552C44: wading plays every other step */
GLOBAL(float, pm_localorigin[3]);   /* 56D69C: steps within 50 units of this use the second sound callback */
char *strncpy(char *d, const char *s, unsigned n);

/* 1A13E0: PM_GetStepSoundName (edi = buffer, esi = size): the sample for a step type, left/right alternating */
void PM_GetStepSoundName(int step, char *buf, unsigned size)
{
    static const char *const names[10][4] = {
        {"player/pl_step1.wav", "player/pl_step3.wav", "player/pl_step2.wav", "player/pl_step4.wav"},
        {"player/pl_metal1.wav", "player/pl_metal3.wav", "player/pl_metal2.wav", "player/pl_metal4.wav"},
        {"player/pl_dirt1.wav", "player/pl_dirt3.wav", "player/pl_dirt2.wav", "player/pl_dirt4.wav"},
        {"player/pl_duct1.wav", "player/pl_duct3.wav", "player/pl_duct2.wav", "player/pl_duct4.wav"},
        {"player/pl_grate1.wav", "player/pl_grate3.wav", "player/pl_grate2.wav", "player/pl_grate4.wav"},
        {"player/pl_tile1.wav", "player/pl_tile3.wav", "player/pl_tile2.wav", "player/pl_tile4.wav"},
        {"player/pl_slosh1.wav", "player/pl_slosh3.wav", "player/pl_slosh2.wav", "player/pl_slosh4.wav"},
        {"player/pl_wade1.wav", "player/pl_wade2.wav", "player/pl_wade3.wav", "player/pl_wade4.wav"},
        {"player/pl_ladder1.wav", "player/pl_ladder3.wav", "player/pl_ladder2.wav", "player/pl_ladder4.wav"},
        {"player/pl_snow1.wav", "player/pl_snow3.wav", "player/pl_snow2.wav", "player/pl_snow4.wav"},
    };
    unsigned irand = pmove->RandomLong(0, 1) + pmove->iStepLeft * 2;
    if (step < 1 || step > 9) step = STEP_CONCRETE;
    if (step == STEP_TILE) {
        if (!pmove->RandomLong(0, 4)) irand = 4;
        if (irand == 4) { strncpy(buf, "player/pl_tile5.wav", size); return; }
    } else if (step == STEP_WADE) {
        if (pm_iSkipStep == 0) { pm_iSkipStep = 1; return; }
        if (pm_iSkipStep++ == 3) pm_iSkipStep = 0;
    }
    if (irand > 3) return;
    strncpy(buf, names[step][irand], size);
}

/* 1A1880: PM_PlayStepSound: toggles the foot and plays the sample (not in multiplayer without footsteps) */
void PM_PlayStepSound(float fvol, const char *sample)
{
    pmove->iStepLeft = !pmove->iStepLeft;
    if (!pmove->runfuncs) return;
    if (pmove->multiplayer && !pmove->movevars->footsteps) return;
    pmove->PM_PlaySound(CHAN_BODY, sample, fvol, 0.8f, 0, 100);
}

/* 1A18E0: PM_MapTextureTypeStepType (al = texture type) */
int PM_MapTextureTypeStepType(char chTextureType)
{
    switch (chTextureType) {
    case 'M': return STEP_METAL;
    case 'D': return STEP_DIRT;
    case 'V': return STEP_VENT;
    case 'G': return STEP_GRATE;
    case 'T': return STEP_TILE;
    case 'S': return STEP_SLOSH;
    case 'N': return STEP_SNOW;
    default: return STEP_CONCRETE;
    }
}

/* 1A1960: PM_CatagorizeTextureType: the texture 64 units under the player and its material */
void PM_CatagorizeTextureType(void)
{
    float start[3], end[3];
    start[0] = pmove->origin[0]; start[1] = pmove->origin[1]; start[2] = pmove->origin[2];
    end[0] = pmove->origin[0]; end[1] = pmove->origin[1]; end[2] = pmove->origin[2] - 64.0f;
    pmove->sztexturename[0] = 0;
    pmove->chtexturetype = 'C';
    const char *pTextureName = pmove->PM_TraceTexture(pmove->onground, start, end);
    if (!pTextureName) return;
    if (*pTextureName == '-' || *pTextureName == '+') pTextureName += 2;
    if (*pTextureName == '{' || *pTextureName == '!' || *pTextureName == '~' || *pTextureName == ' ') pTextureName++;
    pm_strcpy(pmove->sztexturename, pTextureName);
    pmove->sztexturename[CBTEXTURENAMEMAX - 1] = 0;
    pmove->chtexturetype = PM_FindTextureType(pmove->sztexturename);
}

/* 1A1A30: PM_PlayStepSoundAlt: PM_PlayStepSound through the second sound callback */
void PM_PlayStepSoundAlt(float fvol, const char *sample)
{
    pmove->iStepLeft = !pmove->iStepLeft;
    if (!pmove->runfuncs) return;
    if (pmove->multiplayer && !pmove->movevars->footsteps) return;
    pmove->PM_PlaySoundAlt(CHAN_BODY, sample, fvol, 0.8f, 0, 100);
}

/* 1A1A90: PM_UpdateStepSound.  Ducking always quiets the step (no flDuckTime check), and steps near
 * pm_localorigin go through the second sound callback. */
void PM_UpdateStepSound(void)
{
    float fvol, knee[3], feet[3];
    char sample[256];
    int step;
    if (pmove->flTimeStepSound > 0) return;
    if (pmove->flags & FL_FROZEN) return;
    xreal speed = xsqrt(((xreal)pmove->velocity[0] * pmove->velocity[0] + (xreal)pmove->velocity[1] * pmove->velocity[1]) + (xreal)pmove->velocity[2] * pmove->velocity[2]);
    if (speed <= 150.0f) { pmove->flTimeStepSound = 400; return; }
    int fLadder = pmove->movetype == MOVETYPE_FLY;
    if (!fLadder && pmove->onground == -1) return;
    PM_CatagorizeTextureType();
    knee[0] = pmove->origin[0]; knee[1] = pmove->origin[1]; knee[2] = pmove->origin[2];
    feet[0] = pmove->origin[0]; feet[1] = pmove->origin[1]; feet[2] = pmove->origin[2];
    xreal height = (xreal)pmove->player_maxs[pmove->usehull][2] - pmove->player_mins[pmove->usehull][2];
    knee[2] = (float)(pmove->origin[2] - height * D(0.3));
    feet[2] = (float)(pmove->origin[2] - height * 0.5);
    if (fLadder) { step = STEP_LADDER; fvol = 0.35f; pmove->flTimeStepSound = 350; }
    else if (pmove->PM_PointContents(knee, 0) == CONTENTS_WATER) { step = STEP_WADE; fvol = 0.65f; pmove->flTimeStepSound = 600; }
    else if (pmove->PM_PointContents(feet, 0) == CONTENTS_WATER) { step = STEP_SLOSH; fvol = 0.5f; pmove->flTimeStepSound = 300; }
    else {
        step = PM_MapTextureTypeStepType(pmove->chtexturetype);
        switch (pmove->chtexturetype) {
        case 'D': fvol = 0.55f; break;
        case 'V': fvol = 0.7f; break;
        default: fvol = 0.5f; break;
        }
        pmove->flTimeStepSound = 300;
    }
    if ((pmove->flags & FL_DUCKING) || fLadder) {
        pmove->flTimeStepSound += 100;
        if (pmove->flags & FL_DUCKING) fvol = (float)(fvol * D(0.35));
    }
    sample[0] = 0;
    PM_GetStepSoundName(step, sample, sizeof(sample));
    int dx = (int)((xreal)pm_localorigin[0] - pmove->origin[0]); if (dx < 0) dx = -dx;
    if (dx < 50) {
        int dy = (int)((xreal)pm_localorigin[1] - pmove->origin[1]); if (dy < 0) dy = -dy;
        if (dy < 50) {
            int dz = (int)((xreal)pm_localorigin[2] - pmove->origin[2]); if (dz < 0) dz = -dz;
            if (dz < 50) { PM_PlayStepSoundAlt(fvol, sample); return; }
        }
    }
    PM_PlayStepSound(fvol, sample);
}

GLOBAL(int, nanmask);               /* 3784B8: 255 << 23 */
#define IS_NAN(x) (((*(int *)&(x)) & nanmask) == nanmask)
#define STOP_EPSILON D(0.1)

/* 1A1E30: PM_CheckVelocity: clears NaNs and clamps the velocity to sv_maxvelocity */
void PM_CheckVelocity(void)
{
    for (int i = 0; i < 3; i++) {
        if (IS_NAN(pmove->velocity[i])) {
            pmove->Con_Printf("PM  Got a NaN velocity %i\n", i);
            pmove->velocity[i] = 0;
        }
        if (IS_NAN(pmove->origin[i])) {
            pmove->Con_Printf("PM  Got a NaN origin on %i\n", i);
            pmove->origin[i] = 0;
        }
        if (pmove->velocity[i] > pmove->movevars->maxvelocity) {
            pmove->Con_DPrintf("PM  Got a velocity too high on %i\n", i);
            pmove->velocity[i] = pmove->movevars->maxvelocity;
        } else if (pmove->velocity[i] < -pmove->movevars->maxvelocity) {
            pmove->Con_DPrintf("PM  Got a velocity too low on %i\n", i);
            pmove->velocity[i] = -pmove->movevars->maxvelocity;
        }
    }
}

/* 1A1F10: PM_AddCorrectGravity: half a frame of gravity plus the base velocity's z */
void PM_AddCorrectGravity(void)
{
    if (pmove->waterjumptime != 0.0f) return;
    float ent_gravity = pmove->gravity != 0.0f ? pmove->gravity : 1.0f;
    xreal bz = (xreal)pmove->frametime * pmove->basevelocity[2];
    pmove->basevelocity[2] = 0;
    pmove->velocity[2] = (float)((pmove->velocity[2] - (xreal)ent_gravity * pmove->movevars->gravity * pmove->frametime * 0.5) + bz);
    PM_CheckVelocity();
}

/* 1A1F80: PM_FixupGravityVelocity: the other half of the frame's gravity */
void PM_FixupGravityVelocity(void)
{
    if (pmove->waterjumptime != 0.0f) return;
    float ent_gravity = pmove->gravity != 0.0f ? pmove->gravity : 1.0f;
    pmove->velocity[2] = (float)(pmove->velocity[2] - (xreal)pmove->movevars->gravity * pmove->frametime * ent_gravity * 0.5);
    PM_CheckVelocity();
}

/* 0A3CD0: PM_ClipVelocity (esi = in, ecx = normal, edx = out): slides the velocity along the plane; bit 1 floor,
 * bit 2 wall.  (The same code as the engine's SV_ClipVelocity: the linker folded them into one.) */
int PM_ClipVelocity(float *in, float *normal, float *out, float overbounce)
{
    int blocked = 0;
    if (normal[2] > 0) blocked |= 1;
    if (normal[2] == 0) blocked |= 2;
    xreal backoff = (((xreal)in[2] * normal[2] + (xreal)in[1] * normal[1]) + (xreal)in[0] * normal[0]) * overbounce;
    for (int i = 0; i < 3; i++) {
        xreal v = in[i] - normal[i] * backoff;
        out[i] = (float)v;
        if (v > -STOP_EPSILON && v < STOP_EPSILON) out[i] = 0;
    }
    return blocked;
}

#define MOVETYPE_WALK 3
extern float vec3_origin[3];   /* 551DFC */
int PM_AddToTouched(pmtrace_t tr, float *impactvelocity);

/* 1A1FF0: PM_FlyMove: moves the player along the velocity for the frame, sliding along up to five planes.
 * Returns bit 1 floor, bit 2 wall/step, 4 trapped. */
int PM_FlyMove(void)
{
    int numbumps = 4, blocked = 0, numplanes = 0, i, j;
    float planes[MAX_CLIP_PLANES][3], primal_velocity[3], original_velocity[3], new_velocity[3], end[3];
    pmtrace_t trace;
    for (i = 0; i < 3; i++) { original_velocity[i] = pmove->velocity[i]; primal_velocity[i] = pmove->velocity[i]; }
    float allFraction = 0, time_left = pmove->frametime;
    for (int bumpcount = 0; bumpcount < numbumps; bumpcount++) {
        if (pmove->velocity[0] == 0.0f && pmove->velocity[1] == 0.0f && pmove->velocity[2] == 0.0f) break;
        for (i = 0; i < 3; i++) end[i] = time_left * pmove->velocity[i] + pmove->origin[i];
        trace = pmove->PM_PlayerTrace(pmove->origin, end, PM_NORMAL, -1);
        allFraction += trace.fraction;
        if (trace.allsolid) {
            pmove->velocity[0] = vec3_origin[0]; pmove->velocity[1] = vec3_origin[1]; pmove->velocity[2] = vec3_origin[2];
            return 4;
        }
        if (trace.fraction > 0.0f) {
            pmove->origin[0] = trace.endpos[0]; pmove->origin[1] = trace.endpos[1]; pmove->origin[2] = trace.endpos[2];
            for (i = 0; i < 3; i++) original_velocity[i] = pmove->velocity[i];
            numplanes = 0;
        }
        if (trace.fraction == 1.0f) break;
        PM_AddToTouched(trace, pmove->velocity);
        if (trace.plane.normal[2] > D(0.7)) blocked |= 1;
        if (trace.plane.normal[2] == 0.0f) blocked |= 2;
        time_left = time_left - trace.fraction * time_left;
        if (numplanes >= MAX_CLIP_PLANES) {
            pmove->velocity[0] = vec3_origin[0]; pmove->velocity[1] = vec3_origin[1]; pmove->velocity[2] = vec3_origin[2];
            break;
        }
        planes[numplanes][0] = trace.plane.normal[0];
        planes[numplanes][1] = trace.plane.normal[1];
        planes[numplanes][2] = trace.plane.normal[2];
        numplanes++;
        if (numplanes == 1 && pmove->movetype == MOVETYPE_WALK && (pmove->onground == -1 || pmove->friction != 1.0f)) {
            float overbounce = planes[0][2] > D(0.7) ? 1.0f
                : (float)((1.0f - pmove->friction) * (xreal)pmove->movevars->bounce + 1.0);
            PM_ClipVelocity(original_velocity, planes[0], new_velocity, overbounce);
            for (i = 0; i < 3; i++) { pmove->velocity[i] = new_velocity[i]; original_velocity[i] = new_velocity[i]; }
            continue;
        }
        for (i = 0; i < numplanes; i++) {
            PM_ClipVelocity(original_velocity, planes[i], pmove->velocity, 1.0f);
            for (j = 0; j < numplanes; j++)
                if (j != i && ((xreal)planes[j][2] * pmove->velocity[2] + (xreal)planes[j][0] * pmove->velocity[0]) + (xreal)pmove->velocity[1] * planes[j][1] < 0.0f)
                    break;
            if (j == numplanes) break;
        }
        if (i == numplanes) {
            if (numplanes != 2) {
                pmove->velocity[0] = vec3_origin[0]; pmove->velocity[1] = vec3_origin[1]; pmove->velocity[2] = vec3_origin[2];
                break;
            }
            xreal dir0 = (xreal)planes[1][2] * planes[0][1] - (xreal)planes[1][1] * planes[0][2];
            xreal dir1 = (xreal)planes[1][0] * planes[0][2] - (xreal)planes[1][2] * planes[0][0];
            float dir2 = (float)((xreal)planes[1][1] * planes[0][0] - (xreal)planes[1][0] * planes[0][1]);
            xreal dir2x = (xreal)planes[1][1] * planes[0][0] - (xreal)planes[1][0] * planes[0][1];
            float d = (float)((dir2x * pmove->velocity[2] + dir1 * pmove->velocity[1]) + dir0 * pmove->velocity[0]);
            pmove->velocity[0] = (float)(dir0 * d);
            pmove->velocity[1] = (float)(dir1 * d);
            pmove->velocity[2] = dir2 * d;
        }
        if (((xreal)primal_velocity[1] * pmove->velocity[1] + (xreal)primal_velocity[2] * pmove->velocity[2]) + (xreal)primal_velocity[0] * pmove->velocity[0] <= 0.0f) {
            pmove->velocity[0] = vec3_origin[0]; pmove->velocity[1] = vec3_origin[1]; pmove->velocity[2] = vec3_origin[2];
            break;
        }
    }
    if (allFraction == 0.0f) {
        pmove->velocity[0] = vec3_origin[0]; pmove->velocity[1] = vec3_origin[1]; pmove->velocity[2] = vec3_origin[2];
    }
    return blocked;
}

/* 1A2570: PM_Accelerate (edx = wishdir) */
void PM_Accelerate(float wishspeed, float accel, float *wishdir)
{
    if (pmove->dead) return;
    if (pmove->waterjumptime != 0.0f) return;
    xreal currentspeed = ((xreal)pmove->velocity[1] * wishdir[1] + (xreal)wishdir[2] * pmove->velocity[2]) + (xreal)pmove->velocity[0] * wishdir[0];
    float addspeed = (float)(wishspeed - currentspeed);
    if (addspeed <= 0.0f) return;
    xreal accelspeed = (xreal)pmove->friction * pmove->frametime * wishspeed * accel;
    if (accelspeed > addspeed) accelspeed = addspeed;
    for (int i = 0; i < 3; i++) pmove->velocity[i] = (float)(accelspeed * wishdir[i] + pmove->velocity[i]);
}

xreal VectorNormalize(float *v);

/* 1A2600: PM_WalkMove: ground movement with stepping up and down stairs.  Stamina (fuser2) slows the
 * horizontal velocity first. */
void PM_WalkMove(void)
{
    float wishvel[3], wishdir[3], dest[3], original[3], originalvel[3], down[3], downvel[3];
    pmtrace_t trace;
    if (pmove->fuser2 > 0.0f) {
        xreal flRatio = (100.0 - pmove->fuser2 * D(0.001) * 19.0) * D(0.01);
        pmove->velocity[0] = (float)(flRatio * pmove->velocity[0]);
        pmove->velocity[1] = (float)(flRatio * pmove->velocity[1]);
    }
    float fmove = pmove->cmd.forwardmove, smove = pmove->cmd.sidemove;
    pmove->forward[2] = 0;
    pmove->right[2] = 0;
    VectorNormalize(pmove->forward);
    VectorNormalize(pmove->right);
    wishvel[0] = fmove * pmove->forward[0] + smove * pmove->right[0];
    wishvel[1] = smove * pmove->right[1] + fmove * pmove->forward[1];
    wishdir[0] = wishvel[0]; wishdir[1] = wishvel[1]; wishdir[2] = 0;
    xreal len = xsqrt((xreal)wishvel[1] * wishvel[1] + (xreal)wishvel[0] * wishvel[0]);
    if (len != 0.0f) {
        xreal il = 1.0f / len;
        wishdir[0] = (float)(wishvel[0] * il);
        wishdir[1] = (float)(wishvel[1] * il);
        wishdir[2] = (float)(il * 0.0f);
    }
    float wishspeed = (float)len;
    if (!(len <= pmove->maxspeed)) wishspeed = pmove->maxspeed;
    pmove->velocity[2] = 0;
    PM_Accelerate(wishspeed, pmove->movevars->accelerate, wishdir);
    xreal v0 = (xreal)pmove->basevelocity[0] + pmove->velocity[0];
    pmove->velocity[2] = pmove->basevelocity[2];
    pmove->velocity[0] = (float)v0;
    pmove->velocity[1] = pmove->basevelocity[1] + pmove->velocity[1];
    xreal spd = xsqrt(((xreal)pmove->velocity[0] * pmove->velocity[0] + (xreal)pmove->velocity[1] * pmove->velocity[1]) + (xreal)pmove->velocity[2] * pmove->velocity[2]);
    if (!(spd >= 1.0f)) {
        pmove->velocity[0] = 0; pmove->velocity[1] = 0; pmove->velocity[2] = 0;
        return;
    }
    int oldonground = pmove->onground;
    dest[0] = (float)(v0 * pmove->frametime + pmove->origin[0]);
    dest[1] = pmove->frametime * pmove->velocity[1] + pmove->origin[1];
    dest[2] = pmove->origin[2];
    trace = pmove->PM_PlayerTrace(pmove->origin, dest, PM_NORMAL, -1);
    if (trace.fraction == 1.0f) {
        pmove->origin[0] = trace.endpos[0]; pmove->origin[1] = trace.endpos[1]; pmove->origin[2] = trace.endpos[2];
        return;
    }
    if (oldonground == -1 && pmove->waterlevel == 0) return;
    if (pmove->waterjumptime != 0.0f) return;
    for (int i = 0; i < 3; i++) { original[i] = pmove->origin[i]; originalvel[i] = pmove->velocity[i]; }
    PM_FlyMove();
    for (int i = 0; i < 3; i++) { down[i] = pmove->origin[i]; downvel[i] = pmove->velocity[i]; }
    for (int i = 0; i < 3; i++) { pmove->origin[i] = original[i]; pmove->velocity[i] = originalvel[i]; }
    dest[0] = original[0]; dest[1] = pmove->origin[1]; dest[2] = pmove->origin[2];
    dest[2] = dest[2] + pmove->movevars->stepsize;
    trace = pmove->PM_PlayerTrace(pmove->origin, dest, PM_NORMAL, -1);
    if (!trace.startsolid && !trace.allsolid) {
        pmove->origin[0] = trace.endpos[0]; pmove->origin[1] = trace.endpos[1]; pmove->origin[2] = trace.endpos[2];
    }
    PM_FlyMove();
    dest[0] = pmove->origin[0]; dest[1] = pmove->origin[1]; dest[2] = pmove->origin[2];
    dest[2] = dest[2] - pmove->movevars->stepsize;
    trace = pmove->PM_PlayerTrace(pmove->origin, dest, PM_NORMAL, -1);
    if (!(trace.plane.normal[2] < D(0.7))) {
        if (!trace.startsolid && !trace.allsolid) {
            pmove->origin[0] = trace.endpos[0]; pmove->origin[1] = trace.endpos[1]; pmove->origin[2] = trace.endpos[2];
        }
        pmove->up[0] = pmove->origin[0]; pmove->up[2] = pmove->origin[2]; pmove->up[1] = pmove->origin[1];
        float d1 = down[1] - original[1], d0 = down[0] - original[0];
        xreal u1 = (xreal)pmove->origin[1] - original[1], u0 = (xreal)pmove->origin[0] - original[0];
        xreal downdist = (xreal)d0 * d0 + (xreal)d1 * d1;
        xreal updist = u0 * u0 + u1 * u1;
        if (updist >= downdist) { pmove->velocity[2] = downvel[2]; return; }
    }
    for (int i = 0; i < 3; i++) { pmove->origin[i] = down[i]; pmove->velocity[i] = downvel[i]; }
}

/* 1A2A90: PM_Friction: ground friction, stronger at ledges (edgefriction when nothing is 34 units below the
 * point 16 units ahead) */
void PM_Friction(void)
{
    float *vel = pmove->velocity, start[3], stop[3];
    pmtrace_t trace;
    if (pmove->waterjumptime != 0.0f) return;
    float speed = (float)xsqrt(((xreal)vel[0] * vel[0] + (xreal)vel[1] * vel[1]) + (xreal)vel[2] * vel[2]);
    if (speed < F(0.1)) return;
    xreal drop = 0;
    if (pmove->onground != -1) {
        xreal il = 1.0f / (xreal)speed;
        start[0] = stop[0] = (float)(il * vel[0] * 16.0f + pmove->origin[0]);
        start[1] = stop[1] = (float)(il * vel[1] * 16.0f + pmove->origin[1]);
        xreal z = (xreal)pmove->player_mins[pmove->usehull][2] + pmove->origin[2];
        start[2] = (float)z;
        stop[2] = (float)(z - 34.0f);
        trace = pmove->PM_PlayerTrace(start, stop, PM_NORMAL, -1);
        xreal friction;
        if (trace.fraction == 1.0) friction = (xreal)pmove->movevars->edgefriction * pmove->movevars->friction;
        else friction = pmove->movevars->friction;
        friction *= pmove->friction;
        float control = speed < pmove->movevars->stopspeed ? pmove->movevars->stopspeed : speed;
        drop = (xreal)control * pmove->frametime * friction;
    }
    xreal newspeed = speed - drop;
    if (newspeed < 0.0f) newspeed = 0;
    newspeed /= speed;
    float n2 = (float)(newspeed * vel[2]);
    vel[0] = (float)(newspeed * vel[0]);
    vel[2] = n2;
    vel[1] = (float)(newspeed * vel[1]);
}

/* 1A2C30: PM_AirAccelerate (edx = wishdir): like PM_Accelerate with the wish speed capped at 30 */
void PM_AirAccelerate(float wishspeed, float accel, float *wishdir)
{
    if (pmove->dead) return;
    if (pmove->waterjumptime != 0.0f) return;
    float wishspd = wishspeed;
    if (!(wishspd <= 30.0f)) wishspd = 30.0f;
    xreal add = wishspd - (((xreal)wishdir[1] * pmove->velocity[1] + (xreal)wishdir[0] * pmove->velocity[0]) + (xreal)pmove->velocity[2] * wishdir[2]);
    float addspeed = (float)add;
    if (add <= 0.0f) return;
    xreal accelspeed = (xreal)pmove->friction * pmove->frametime * wishspeed * accel;
    if (!(accelspeed <= addspeed)) accelspeed = addspeed;
    for (int i = 0; i < 3; i++) pmove->velocity[i] = (float)(accelspeed * wishdir[i] + pmove->velocity[i]);
}

/* 1A2CF0: PM_WaterMove: swimming; sinks at 60 units/s without input.  The wish velocity's z stays unrounded,
 * as in the original. */
void PM_WaterMove(void)
{
    float wv0, wv1, start[3], dest[3];
    pmtrace_t trace;
    usercmd_t *cmd = &pmove->cmd;
    wv0 = pmove->forward[0] * cmd->forwardmove + pmove->right[0] * cmd->sidemove;
    wv1 = pmove->forward[1] * cmd->forwardmove + pmove->right[1] * cmd->sidemove;
    xreal wv2 = (xreal)pmove->forward[2] * cmd->forwardmove + (xreal)pmove->right[2] * cmd->sidemove;
    if (cmd->forwardmove == 0.0f && cmd->sidemove == 0.0f && cmd->upmove == 0.0f) wv2 -= 60.0f;
    else wv2 += cmd->upmove;
    xreal ws = xsqrt(((xreal)wv1 * wv1 + (xreal)wv0 * wv0) + wv2 * wv2);
    if (!(ws <= pmove->maxspeed)) {
        xreal scale = pmove->maxspeed / ws;
        wv0 = (float)(wv0 * scale);
        wv1 = (float)(wv1 * scale);
        wv2 = wv2 * scale;
        ws = pmove->maxspeed;
    }
    float wishspeed = (float)(ws * D(0.8));
    xreal v0 = (xreal)pmove->basevelocity[0] + pmove->velocity[0];
    xreal v1 = (xreal)pmove->basevelocity[1] + pmove->velocity[1];
    pmove->velocity[0] = (float)v0;
    pmove->velocity[1] = (float)v1;
    pmove->velocity[2] = pmove->basevelocity[2] + pmove->velocity[2];
    float t0 = (float)v0;
    float speed = (float)xsqrt(((xreal)pmove->velocity[2] * pmove->velocity[2] + v1 * v1) + (xreal)t0 * t0);
    xreal newspeed;
    if (speed != 0.0f) {
        newspeed = speed - (xreal)pmove->movevars->friction * pmove->friction * pmove->frametime * speed;
        if (newspeed < 0.0f) newspeed = 0;
        xreal ratio = newspeed / speed;
        pmove->velocity[0] = (float)(ratio * pmove->velocity[0]);
        pmove->velocity[1] = (float)(ratio * pmove->velocity[1]);
        pmove->velocity[2] = (float)(ratio * pmove->velocity[2]);
    } else newspeed = 0;
    if (wishspeed < F(0.1)) return;
    xreal add = wishspeed - newspeed;
    float addspeed = (float)add;
    if (add > 0.0f) {
        xreal len = xsqrt(((xreal)wv1 * wv1 + (xreal)wv0 * wv0) + wv2 * wv2);
        if (len != 0.0f) {
            xreal il = 1.0f / len;
            wv0 = (float)(wv0 * il);
            wv1 = (float)(wv1 * il);
            wv2 = wv2 * il;
        }
        xreal accelspeed = (xreal)pmove->movevars->accelerate * pmove->friction * pmove->frametime * wishspeed;
        if (!(accelspeed <= addspeed)) accelspeed = addspeed;
        pmove->velocity[0] = (float)(wv0 * accelspeed + pmove->velocity[0]);
        pmove->velocity[1] = (float)(wv1 * accelspeed + pmove->velocity[1]);
        pmove->velocity[2] = (float)(accelspeed * wv2 + pmove->velocity[2]);
    }
    dest[0] = pmove->frametime * pmove->velocity[0] + pmove->origin[0];
    dest[1] = pmove->frametime * pmove->velocity[1] + pmove->origin[1];
    dest[2] = pmove->frametime * pmove->velocity[2] + pmove->origin[2];
    start[0] = dest[0]; start[1] = dest[1];
    start[2] = (float)(((xreal)dest[2] + pmove->movevars->stepsize) + 1.0f);
    trace = pmove->PM_PlayerTrace(start, dest, PM_NORMAL, -1);
    if (!trace.startsolid && !trace.allsolid) {
        pmove->origin[0] = trace.endpos[0]; pmove->origin[1] = trace.endpos[1]; pmove->origin[2] = trace.endpos[2];
        return;
    }
    PM_FlyMove();
}

/* 1A3010: PM_AirMove */
void PM_AirMove(void)
{
    float wishvel[2], wishdir[3];
    float fmove = pmove->cmd.forwardmove, smove = pmove->cmd.sidemove;
    pmove->forward[2] = 0;
    pmove->right[2] = 0;
    VectorNormalize(pmove->forward);
    VectorNormalize(pmove->right);
    wishdir[2] = 0;
    wishvel[0] = smove * pmove->right[0] + fmove * pmove->forward[0];
    wishdir[0] = wishvel[0];
    wishvel[1] = smove * pmove->right[1] + fmove * pmove->forward[1];
    wishdir[1] = wishvel[1];
    xreal len = xsqrt((xreal)wishvel[1] * wishvel[1] + (xreal)wishvel[0] * wishvel[0]);
    if (len != 0.0f) {
        xreal il = 1.0f / len;
        wishdir[0] = (float)(wishvel[0] * il);
        wishdir[1] = (float)(wishvel[1] * il);
        wishdir[2] = (float)(il * 0.0f);
    }
    float wishspeed = (float)len;
    if (!(len <= pmove->maxspeed)) wishspeed = pmove->maxspeed;
    PM_AirAccelerate(wishspeed, pmove->movevars->airaccelerate, wishdir);
    pmove->velocity[0] = pmove->basevelocity[0] + pmove->velocity[0];
    pmove->velocity[1] = pmove->basevelocity[1] + pmove->velocity[1];
    pmove->velocity[2] = pmove->basevelocity[2] + pmove->velocity[2];
    PM_FlyMove();
}

#define CONTENTS_TRANSLUCENT -15
GLOBAL(float, pm_current_table[6][3]);   /* 3809D8: push directions of CONTENTS_CURRENT_0 .. _DOWN */

/* 1A3130: PM_CheckWater: water level 0..3 (feet, waist, eyes); currents push the base velocity */
int PM_CheckWater(void)
{
    float point[3];
    int truecont, u = pmove->usehull;
    point[0] = (float)(((xreal)pmove->player_maxs[u][0] + pmove->player_mins[u][0]) * 0.5 + pmove->origin[0]);
    point[1] = (float)(((xreal)pmove->player_maxs[u][1] + pmove->player_mins[u][1]) * 0.5 + pmove->origin[1]);
    point[2] = (float)(((xreal)pmove->player_mins[u][2] + pmove->origin[2]) + 1.0f);
    pmove->waterlevel = 0;
    pmove->watertype = CONTENTS_EMPTY;
    int cont = pmove->PM_PointContents(point, &truecont);
    if (cont <= CONTENTS_WATER && cont > CONTENTS_TRANSLUCENT) {
        pmove->watertype = cont;
        pmove->waterlevel = 1;
        u = pmove->usehull;
        point[2] = (float)(((xreal)pmove->player_maxs[u][2] + pmove->player_mins[u][2]) * 0.5 + pmove->origin[2]);
        cont = pmove->PM_PointContents(point, 0);
        if (cont <= CONTENTS_WATER && cont > CONTENTS_TRANSLUCENT) {
            point[2] = pmove->view_ofs[2] + pmove->origin[2];
            pmove->waterlevel = 2;
            cont = pmove->PM_PointContents(point, 0);
            if (cont <= CONTENTS_WATER && cont > CONTENTS_TRANSLUCENT) pmove->waterlevel = 3;
        }
        if (truecont <= -9 && truecont >= -14) {
            xreal scale = (xreal)pmove->waterlevel * 50.0;
            float *dir = pm_current_table[-9 - truecont];
            pmove->basevelocity[0] = (float)(scale * dir[0] + pmove->basevelocity[0]);
            pmove->basevelocity[1] = (float)(scale * dir[1] + pmove->basevelocity[1]);
            pmove->basevelocity[2] = (float)(scale * dir[2] + pmove->basevelocity[2]);
        }
    }
    return pmove->waterlevel > 1;
}

/* 1A32E0: PM_CategorizePosition: water level, then ground entity from a 2-unit trace down */
void PM_CategorizePosition(void)
{
    float point[3];
    pmtrace_t tr;
    PM_CheckWater();
    point[0] = pmove->origin[0];
    point[1] = pmove->origin[1];
    point[2] = pmove->origin[2] - 2.0f;
    if (!(pmove->velocity[2] <= 180.0f)) { pmove->onground = -1; return; }
    tr = pmove->PM_PlayerTrace(pmove->origin, point, PM_NORMAL, -1);
    if (tr.plane.normal[2] < D(0.7)) pmove->onground = -1;
    else pmove->onground = tr.ent;
    if (pmove->onground != -1) {
        pmove->waterjumptime = 0;
        if (pmove->waterlevel < 2 && !tr.startsolid && !tr.allsolid) {
            pmove->origin[0] = tr.endpos[0]; pmove->origin[1] = tr.endpos[1]; pmove->origin[2] = tr.endpos[2];
        }
    }
    if (tr.ent > 0) PM_AddToTouched(tr, pmove->velocity);
}

#define PM_CHECKSTUCK_MINTIME D(0.05)
#define IN_ATTACK 1
#define IN_JUMP 2
#define IN_DUCK 4
GLOBAL(float, rgv3tStuckTable[54][3]);   /* 5456D0 */
GLOBAL(int, rgStuckLast[][2]);           /* 545958 */
GLOBAL(float, rgStuckCheckTime[][2]);    /* 5459E0 */

/* PM_GetRandomStuckOffsets / PM_ResetStuckOffsets, inlined in the original */
static int PM_GetRandomStuckOffsets(int nIndex, int server, float *offset)
{
    int idx = rgStuckLast[nIndex][server]++ % 54;
    offset[0] = rgv3tStuckTable[idx][0]; offset[1] = rgv3tStuckTable[idx][1]; offset[2] = rgv3tStuckTable[idx][2];
    return idx;
}

/* 1A33F0: PM_CheckStuck: if the player is inside something, try the stuck table offsets (all of them at once on
 * the client, one per call and at most every 0.05 s on the server) and finally a small grid when pressing
 * attack, jump or duck inside another player.  Returns 1 while stuck. */
int PM_CheckStuck(void)
{
    float base[3], offset[3], test[3];
    pmtrace_t traceresult;
    int hitent = pmove->PM_TestPlayerPosition(pmove->origin, &traceresult);
    if (hitent == -1) { rgStuckLast[pmove->player_index][pmove->server] = 0; return 0; }
    base[0] = pmove->origin[0]; base[1] = pmove->origin[1]; base[2] = pmove->origin[2];
    if (!pmove->server && (hitent == 0 || pmove->physents[hitent].model)) {
        rgStuckLast[pmove->player_index][0] = 0;
        for (int nReps = 0; nReps < 54; nReps++) {
            PM_GetRandomStuckOffsets(pmove->player_index, pmove->server, offset);
            test[0] = offset[0] + base[0]; test[1] = offset[1] + base[1]; test[2] = offset[2] + base[2];
            if (pmove->PM_TestPlayerPosition(test, &traceresult) == -1) {
                rgStuckLast[pmove->player_index][pmove->server] = 0;
                pmove->origin[0] = test[0]; pmove->origin[1] = test[1]; pmove->origin[2] = test[2];
                return 0;
            }
        }
    }
    int idx = !pmove->server;
    int player = pmove->player_index;
    xreal fTime = pmove->Sys_FloatTime();
    xreal a = fTime - PM_CHECKSTUCK_MINTIME;
    if (a < rgStuckCheckTime[player][idx] || a == rgStuckCheckTime[player][idx]) return 1;
    rgStuckCheckTime[player][idx] = (float)fTime;
    pmove->PM_StuckTouch(hitent, &traceresult);
    int i = PM_GetRandomStuckOffsets(pmove->player_index, pmove->server, offset);
    test[0] = offset[0] + base[0]; test[1] = offset[1] + base[1]; test[2] = offset[2] + base[2];
    hitent = pmove->PM_TestPlayerPosition(test, 0);
    if (hitent == -1) {
        rgStuckLast[pmove->player_index][pmove->server] = 0;
        if (i >= 27) { pmove->origin[0] = test[0]; pmove->origin[1] = test[1]; pmove->origin[2] = test[2]; }
        return 0;
    }
    if ((pmove->cmd.buttons & (IN_JUMP | IN_DUCK | IN_ATTACK)) && pmove->physents[hitent].player) {
        for (float z = 0; z <= 72.0f; z += 18.0f)
            for (float x = -8.0f; x <= 8.0f; x += 8.0f)
                for (float y = -8.0f; y <= 8.0f; y += 8.0f) {
                    test[0] = x + base[0]; test[1] = y + base[1]; test[2] = z + base[2];
                    if (pmove->PM_TestPlayerPosition(test, 0) == -1) {
                        pmove->origin[0] = test[0]; pmove->origin[1] = test[1]; pmove->origin[2] = test[2];
                        return 0;
                    }
                }
    }
    return 1;
}

#define OBS_ROAMING 3
GLOBAL(int, pm_spectator_jump_enabled);   /* 7D6D4C: (unknown; must be set for the jump below) */
GLOBAL(int, iJumpSpectator);              /* 5D8EBC */
GLOBAL(float, vJumpOrigin[3]);            /* 543AA0 */
GLOBAL(float, vJumpAngles[3]);            /* 543A94 */

/* 1A3740: PM_SpectatorMove: free roaming (friction 1.5x, spectator max speed), or locked to the observed
 * player's physent */
void PM_SpectatorMove(void)
{
    float wishvel[3], wishdir[3];
    if (pmove->iuser1 == OBS_ROAMING) {
        if (pm_spectator_jump_enabled && iJumpSpectator) {
            pmove->origin[0] = vJumpOrigin[0]; pmove->origin[1] = vJumpOrigin[1]; pmove->origin[2] = vJumpOrigin[2];
            pmove->angles[0] = vJumpAngles[0]; pmove->angles[1] = vJumpAngles[1]; pmove->angles[2] = vJumpAngles[2];
            pmove->velocity[0] = vec3_origin[0]; pmove->velocity[1] = vec3_origin[1]; pmove->velocity[2] = vec3_origin[2];
            iJumpSpectator = 0;
            return;
        }
        xreal speed = xsqrt(((xreal)pmove->velocity[0] * pmove->velocity[0] + (xreal)pmove->velocity[1] * pmove->velocity[1]) + (xreal)pmove->velocity[2] * pmove->velocity[2]);
        if (!(speed >= 1.0f)) {
            pmove->velocity[0] = vec3_origin[0]; pmove->velocity[1] = vec3_origin[1]; pmove->velocity[2] = vec3_origin[2];
        } else {
            xreal friction = pmove->movevars->friction * 1.5;
            xreal control = speed >= pmove->movevars->stopspeed ? speed : (xreal)pmove->movevars->stopspeed;
            xreal newspeed = speed - control * pmove->frametime * friction;
            if (newspeed < 0.0f) newspeed = 0;
            newspeed /= speed;
            pmove->velocity[0] = (float)(newspeed * pmove->velocity[0]);
            pmove->velocity[1] = (float)(newspeed * pmove->velocity[1]);
            pmove->velocity[2] = (float)(newspeed * pmove->velocity[2]);
        }
        float smove = pmove->cmd.sidemove, fmove = pmove->cmd.forwardmove;
        VectorNormalize(pmove->forward);
        VectorNormalize(pmove->right);
        wishvel[0] = fmove * pmove->forward[0] + smove * pmove->right[0];
        wishdir[0] = wishvel[0];
        wishvel[1] = smove * pmove->right[1] + fmove * pmove->forward[1];
        wishdir[1] = wishvel[1];
        wishvel[2] = (float)(((xreal)smove * pmove->right[2] + (xreal)fmove * pmove->forward[2]) + pmove->cmd.upmove);
        wishdir[2] = wishvel[2];
        xreal len = xsqrt(((xreal)wishvel[1] * wishvel[1] + (xreal)wishvel[0] * wishvel[0]) + (xreal)wishvel[2] * wishvel[2]);
        if (len != 0.0f) {
            xreal il = 1.0f / len;
            wishdir[0] = (float)(wishvel[0] * il);
            wishdir[1] = (float)(wishvel[1] * il);
            wishdir[2] = (float)(il * wishvel[2]);
        }
        float wishspeed = (float)len;
        if (!(len <= pmove->movevars->spectatormaxspeed)) wishspeed = pmove->movevars->spectatormaxspeed;
        xreal add = wishspeed - ((((xreal)wishdir[2] * pmove->velocity[2]) + (xreal)wishdir[0] * pmove->velocity[0]) + (xreal)wishdir[1] * pmove->velocity[1]);
        float addspeed = (float)add;
        if (add <= 0.0f) return;
        xreal accelspeed = (xreal)pmove->movevars->accelerate * pmove->frametime * wishspeed;
        if (!(accelspeed <= addspeed)) accelspeed = addspeed;
        for (int i = 0; i < 3; i++) pmove->velocity[i] = (float)(wishdir[i] * accelspeed + pmove->velocity[i]);
        for (int i = 0; i < 3; i++) pmove->origin[i] = pmove->frametime * pmove->velocity[i] + pmove->origin[i];
    } else {
        if (pmove->iuser2 <= 0) return;
        int target;
        for (target = 0; target < pmove->numphysent; target++)
            if (pmove->physents[target].info == pmove->iuser2) break;
        if (target == pmove->numphysent) return;
        physent_t *pe = &pmove->physents[target];
        pmove->angles[0] = pe->angles[0]; pmove->angles[1] = pe->angles[1]; pmove->angles[2] = pe->angles[2];
        pmove->origin[0] = pe->origin[0]; pmove->origin[1] = pe->origin[1]; pmove->origin[2] = pe->origin[2];
        pmove->velocity[0] = vec3_origin[0]; pmove->velocity[1] = vec3_origin[1]; pmove->velocity[2] = vec3_origin[2];
    }
}

#define PM_VEC_VIEW 17.0f
#define PM_VEC_DUCK_VIEW 12.0f

/* 1A3A90: PM_FixPlayerCrouchStuck: nudges the player up to 36 units along z out of whatever holds them */
void PM_FixPlayerCrouchStuck(int direction)
{
    float test[3];
    if (pmove->PM_TestPlayerPosition(pmove->origin, 0) == -1) return;
    float d = (float)direction;
    test[0] = pmove->origin[0]; test[1] = pmove->origin[1]; test[2] = pmove->origin[2];
    for (int i = 0; i < 36; i++) {
        pmove->origin[2] = d + pmove->origin[2];
        if (pmove->PM_TestPlayerPosition(pmove->origin, 0) == -1) return;
    }
    pmove->origin[0] = test[0]; pmove->origin[1] = test[1]; pmove->origin[2] = test[2];
}

/* 1A3B20: PM_Duck (with PM_UnDuck inlined): ducking takes 0.4 s with a spline for the view height; unducking
 * on the ground raises the origin by the hull difference if there is room */
void PM_Duck(void)
{
    unsigned buttons = pmove->cmd.buttons;
    int nButtonPressed = (pmove->oldbuttons ^ buttons) & buttons;
    if (buttons & IN_DUCK) pmove->oldbuttons |= IN_DUCK;
    else pmove->oldbuttons &= ~IN_DUCK;
    if (pmove->dead) return;
    int inDuck = pmove->bInDuck;
    if (inDuck || (pmove->flags & FL_DUCKING)) {
        pmove->cmd.forwardmove = (float)(pmove->cmd.forwardmove * D(0.333));
        pmove->cmd.sidemove = (float)(pmove->cmd.sidemove * D(0.333));
        pmove->cmd.upmove = (float)(pmove->cmd.upmove * D(0.333));
    }
    if (buttons & IN_DUCK) {
        if ((nButtonPressed & IN_DUCK) && !(pmove->flags & FL_DUCKING)) {
            pmove->flDuckTime = 1000.0f;
            pmove->bInDuck = 1;
        }
        if (!pmove->bInDuck) return;
        xreal tx = (xreal)pmove->flDuckTime * D(0.001);
        double t = (double)tx;
        if (!(tx < D(0.6) || tx == D(0.6)) && pmove->onground != -1) {
            xreal time = 1.0 - (xreal)t;
            if (!(0.0 < time || 0.0 == time)) time = 0.0;
            xreal v = time * 2.5f;
            xreal s = 3.0f * (v * v) - (v * v * v + v * v * v);
            pmove->view_ofs[2] = (float)(s * -6.0f + (1.0f - s) * 17.0f);   /* (duck view - 18) and stand view */
            return;
        }
        pmove->usehull = 1;
        pmove->view_ofs[2] = PM_VEC_DUCK_VIEW;
        pmove->flags |= FL_DUCKING;
        pmove->bInDuck = 0;
        if (pmove->onground != -1) {
            for (int i = 0; i < 3; i++)
                pmove->origin[i] = (float)(pmove->origin[i] - ((xreal)pmove->player_mins[1][i] - pmove->player_mins[0][i]));
            PM_FixPlayerCrouchStuck(1);
            PM_CategorizePosition();
        }
        return;
    }
    if (!inDuck && !(pmove->flags & FL_DUCKING)) return;
    /* PM_UnDuck */
    float newOrigin[3];
    pmtrace_t trace;
    newOrigin[0] = pmove->origin[0]; newOrigin[1] = pmove->origin[1]; newOrigin[2] = pmove->origin[2];
    if (pmove->onground != -1)
        for (int i = 0; i < 3; i++)
            newOrigin[i] = (float)(((xreal)pmove->player_mins[1][i] - pmove->player_mins[0][i]) + newOrigin[i]);
    trace = pmove->PM_PlayerTrace(newOrigin, newOrigin, PM_NORMAL, -1);
    if (trace.startsolid) return;
    pmove->usehull = 0;
    trace = pmove->PM_PlayerTrace(newOrigin, newOrigin, PM_NORMAL, -1);
    if (trace.startsolid) { pmove->usehull = 1; return; }
    pmove->flags &= ~FL_DUCKING;
    pmove->bInDuck = 0;
    pmove->view_ofs[2] = PM_VEC_VIEW;
    pmove->flDuckTime = 0;
    pmove->origin[0] = newOrigin[0]; pmove->origin[1] = newOrigin[1]; pmove->origin[2] = newOrigin[2];
    PM_CategorizePosition();
}

#define MOVETYPE_NOCLIP 8
#define MAX_CLIMB_SPEED 200.0f
#define IN_FORWARD 8
#define IN_BACK 0x10
#define IN_MOVELEFT 0x200
#define IN_MOVERIGHT 0x400
void AngleVectors(const float *angles, float *forward, float *right, float *up);

/* 1A3E40: PM_LadderMove (edi = pLadder): climbing at 200 units/s along the ladder plane; jump pushes off at
 * 270.  (This build has no maxspeed or duck limit on the climb speed.) */
void PM_LadderMove(physent_t *pLadder)
{
    float modelmins[3], modelmaxs[3], ladderCenter[3], floor[3], vpn[3], v_right[3];
    float velocity[3], perp[3], lateral0, t2, c2;
    trace_t trace;
    if (pmove->movetype == MOVETYPE_NOCLIP) return;
    pmove->PM_GetModelBounds(pLadder->model, modelmins, modelmaxs);
    ladderCenter[2] = modelmaxs[2] + modelmins[2];
    ladderCenter[0] = (float)(((xreal)modelmaxs[0] + modelmins[0]) * 0.5f);
    ladderCenter[1] = (float)(((xreal)modelmaxs[1] + modelmins[1]) * 0.5f);
    ladderCenter[2] = ladderCenter[2] * 0.5f;
    pmove->movetype = MOVETYPE_FLY;
    floor[0] = pmove->origin[0]; floor[1] = pmove->origin[1]; floor[2] = pmove->origin[2];
    floor[2] = (float)(((xreal)pmove->player_mins[pmove->usehull][2] - 1.0f) + floor[2]);
    int onFloor = pmove->PM_PointContents(floor, 0) == CONTENTS_SOLID;
    pmove->gravity = 0;
    pmove->PM_TraceModel(pLadder, pmove->origin, ladderCenter, &trace);
    if (trace.fraction == 1.0) return;
    float forward = 0;
    xreal right = 0;
    AngleVectors(pmove->angles, vpn, v_right, 0);
    unsigned short buttons = pmove->cmd.buttons;
    if (buttons & IN_BACK) forward = -MAX_CLIMB_SPEED;
    if (buttons & IN_FORWARD) forward = forward + MAX_CLIMB_SPEED;
    if (buttons & IN_MOVELEFT) right = -MAX_CLIMB_SPEED;
    if (buttons & IN_MOVERIGHT) right = right + MAX_CLIMB_SPEED;
    if (buttons & IN_JUMP) {
        pmove->movetype = MOVETYPE_WALK;
        pmove->velocity[0] = trace.plane.normal[0] * 270.0f;
        pmove->velocity[1] = trace.plane.normal[1] * 270.0f;
        pmove->velocity[2] = trace.plane.normal[2] * 270.0f;
        return;
    }
    if (forward == 0.0f && right == 0.0f) {
        pmove->velocity[0] = 0; pmove->velocity[1] = 0; pmove->velocity[2] = 0;
        return;
    }
    float *n = trace.plane.normal;
    velocity[2] = vpn[2] * forward;
    velocity[0] = (float)(v_right[0] * right + (xreal)vpn[0] * forward);
    velocity[1] = (float)(v_right[1] * right + (xreal)vpn[1] * forward);
    velocity[2] = (float)(v_right[2] * right + velocity[2]);
    /* perp = (0, 0, 1) x normal */
    perp[0] = (float)((xreal)n[2] * 0.0f - n[1]);
    perp[1] = (float)(n[0] - (xreal)n[2] * 0.0f);
    perp[2] = (float)((xreal)n[1] * 0.0f - (xreal)n[0] * 0.0f);
    VectorNormalize(perp);
    xreal normal = ((xreal)n[2] * velocity[2] + (xreal)n[1] * velocity[1]) + (xreal)n[0] * velocity[0];
    xreal c0 = n[0] * normal, c1 = n[1] * normal;
    c2 = (float)(n[2] * normal);
    lateral0 = (float)(velocity[0] - c0);
    xreal lateral1 = velocity[1] - c1;
    xreal lateral2 = velocity[2] - c2;
    /* tmp = normal x perp */
    xreal t0 = (xreal)perp[2] * n[1] - (xreal)perp[1] * n[2];
    xreal t1 = (xreal)perp[0] * n[2] - (xreal)perp[2] * n[0];
    t2 = (float)((xreal)perp[1] * n[0] - (xreal)perp[0] * n[1]);
    float negnormal = (float)-normal;
    pmove->velocity[0] = (float)(-normal * t0 + lateral0);
    pmove->velocity[1] = (float)(negnormal * t1 + lateral1);
    pmove->velocity[2] = (float)((xreal)negnormal * t2 + lateral2);
    if (onFloor && normal > 0.0f) {
        pmove->velocity[0] = (float)((xreal)n[0] * MAX_CLIMB_SPEED + pmove->velocity[0]);
        pmove->velocity[1] = (float)((xreal)n[1] * MAX_CLIMB_SPEED + pmove->velocity[1]);
        pmove->velocity[2] = (float)((xreal)n[2] * MAX_CLIMB_SPEED + pmove->velocity[2]);
    }
}

#define CONTENTS_LADDER -16
#define FL_WATERJUMP 0x800

/* 1A4210: PM_Ladder: the ladder brush (from the move entities) the player is touching, if any */
physent_t *PM_Ladder(void)
{
    float test[3];
    for (int i = 0; i < pmove->nummoveent; i++) {
        physent_t *pe = &pmove->moveents[i];
        if (!pe->model || pmove->PM_GetModelType(pe->model) != 0 || pe->skin != CONTENTS_LADDER) continue;
        hull_t *hull = pmove->PM_HullForBsp(pe, test);
        test[0] = pmove->origin[0] - test[0];
        test[1] = pmove->origin[1] - test[1];
        test[2] = pmove->origin[2] - test[2];
        if (pmove->PM_HullPointContents(hull, hull->firstclipnode, test) != CONTENTS_EMPTY) return pe;
    }
    return 0;
}

/* 1A42E0: PM_WaterJump: counts down the water jump (at most 10 s) and keeps the horizontal jump velocity */
void PM_WaterJump(void)
{
    if (!(pmove->waterjumptime <= 10000.0f)) pmove->waterjumptime = 10000.0f;
    if (pmove->waterjumptime == 0.0f) return;
    xreal w = pmove->waterjumptime - (xreal)pmove->cmd.msec;
    pmove->waterjumptime = (float)w;
    if (w < 0.0f || !pmove->waterlevel) {
        pmove->waterjumptime = 0;
        pmove->flags &= ~FL_WATERJUMP;
    }
    pmove->velocity[0] = pmove->movedir[0];
    pmove->velocity[1] = pmove->movedir[1];
}

/* 1A4380: PM_AddGravity: a whole frame of gravity plus the base velocity's z */
void PM_AddGravity(void)
{
    float ent_gravity = pmove->gravity != 0.0f ? pmove->gravity : 1.0f;
    xreal v = pmove->velocity[2] - (xreal)ent_gravity * pmove->movevars->gravity * pmove->frametime;
    xreal bz = (xreal)pmove->basevelocity[2] * pmove->frametime;
    pmove->basevelocity[2] = 0;
    pmove->velocity[2] = (float)(v + bz);
    PM_CheckVelocity();
}

/* 1A43D0: PM_PushEntity (ecx = push, ebx = result): moves the player by push, stopping at what it hits */
pmtrace_t *PM_PushEntity(pmtrace_t *result, float *push)
{
    float end[3];
    end[0] = push[0] + pmove->origin[0];
    end[1] = pmove->origin[1] + push[1];
    end[2] = pmove->origin[2] + push[2];
    pmtrace_t trace = pmove->PM_PlayerTrace(pmove->origin, end, PM_NORMAL, -1);
    pmove->origin[0] = trace.endpos[0]; pmove->origin[1] = trace.endpos[1]; pmove->origin[2] = trace.endpos[2];
    if (trace.fraction < 1.0 && !trace.allsolid) PM_AddToTouched(trace, pmove->velocity);
    *result = trace;
    return result;
}

#define MOVETYPE_FLYMISSILE 9
#define MOVETYPE_BOUNCE 10
#define MOVETYPE_BOUNCEMISSILE 11
int VectorCompare(const float *v1, const float *v2);

/* 1A4490: PM_Physics_Toss: tossed / bouncing movement */
void PM_Physics_Toss(void)
{
    float move[3];
    pmtrace_t trace, trace2;
    PM_CheckWater();
    if (!(pmove->velocity[2] <= 0.0f)) pmove->onground = -1;
    if (pmove->onground != -1 && pmove->basevelocity[0] == vec3_origin[0] && pmove->basevelocity[1] == vec3_origin[1] &&
        pmove->basevelocity[2] == vec3_origin[2] && VectorCompare(vec3_origin, pmove->velocity))
        return;
    PM_CheckVelocity();
    if (pmove->movetype != MOVETYPE_FLY && pmove->movetype != MOVETYPE_BOUNCEMISSILE && pmove->movetype != MOVETYPE_FLYMISSILE)
        PM_AddGravity();
    for (int i = 0; i < 3; i++) pmove->velocity[i] = pmove->basevelocity[i] + pmove->velocity[i];
    PM_CheckVelocity();
    for (int i = 0; i < 3; i++) move[i] = pmove->frametime * pmove->velocity[i];
    for (int i = 0; i < 3; i++) pmove->velocity[i] = pmove->velocity[i] - pmove->basevelocity[i];
    PM_PushEntity(&trace, move);
    PM_CheckVelocity();
    if (trace.allsolid) {
        pmove->onground = trace.ent;
        pmove->velocity[0] = vec3_origin[0]; pmove->velocity[1] = vec3_origin[1]; pmove->velocity[2] = vec3_origin[2];
        return;
    }
    if (trace.fraction != 1.0f) {
        float backoff;
        if (pmove->movetype == MOVETYPE_BOUNCE) backoff = (float)(D(2.0) - pmove->friction);
        else if (pmove->movetype == MOVETYPE_BOUNCEMISSILE) backoff = 2.0f;
        else backoff = 1.0f;
        PM_ClipVelocity(pmove->velocity, trace.plane.normal, pmove->velocity, backoff);
        if (trace.plane.normal[2] > D(0.7)) {
            if ((xreal)pmove->movevars->gravity * pmove->frametime > pmove->velocity[2]) {
                pmove->onground = trace.ent;
                pmove->velocity[2] = 0;
            }
            float *v = pmove->velocity;
            xreal vel = ((xreal)v[0] * v[0] + (xreal)v[1] * v[1]) + (xreal)v[2] * v[2];
            if (vel < 900.0f || (pmove->movetype != MOVETYPE_BOUNCE && pmove->movetype != MOVETYPE_BOUNCEMISSILE)) {
                pmove->onground = trace.ent;
                pmove->velocity[0] = vec3_origin[0]; pmove->velocity[1] = vec3_origin[1]; pmove->velocity[2] = vec3_origin[2];
            } else {
                xreal scale = (1.0 - (xreal)trace.fraction) * pmove->frametime * D(0.9);
                move[0] = (float)(scale * v[0]); move[1] = (float)(scale * v[1]); move[2] = (float)(scale * v[2]);
                PM_PushEntity(&trace2, move);
            }
        }
    }
    PM_CheckWater();
}

/* 1A4740: PM_NoClip */
void PM_NoClip(void)
{
    float smove = pmove->cmd.sidemove, fmove = pmove->cmd.forwardmove;
    VectorNormalize(pmove->forward);
    VectorNormalize(pmove->right);
    xreal w0 = (xreal)smove * pmove->right[0] + (xreal)fmove * pmove->forward[0];
    xreal w1 = (xreal)smove * pmove->right[1] + (xreal)fmove * pmove->forward[1];
    float w2 = (float)(((xreal)smove * pmove->right[2] + (xreal)fmove * pmove->forward[2]) + pmove->cmd.upmove);
    float ft = pmove->frametime;
    pmove->origin[0] = (float)(w0 * ft + pmove->origin[0]);
    pmove->origin[1] = (float)(w1 * ft + pmove->origin[1]);
    pmove->origin[2] = (float)((xreal)ft * w2 + pmove->origin[2]);
    pmove->velocity[0] = 0; pmove->velocity[1] = 0; pmove->velocity[2] = 0;
}

/* 1A47F0: PM_PreventMegaBunnyJumping: above 1.2x maxspeed, a jump keeps only 80% of the capped speed */
void PM_PreventMegaBunnyJumping(void)
{
    xreal m = (xreal)pmove->maxspeed * F(1.2);
    float maxscaledspeed = (float)m;
    if (m <= 0.0f) return;
    float *v = pmove->velocity;
    xreal spd = xsqrt(((xreal)v[0] * v[0] + (xreal)v[1] * v[1]) + (xreal)v[2] * v[2]);
    if (spd <= maxscaledspeed) return;
    xreal fraction = maxscaledspeed / spd * D(0.8);
    v[0] = (float)(fraction * v[0]);
    v[1] = (float)(fraction * v[1]);
    v[2] = (float)(fraction * v[2]);
}

#define CONTENTS_SLIME -4
xreal Length(const float *v);
int atoi(const char *s);

/* 1A4870: PM_Jump.  This build has no texture categorizing, duck-jump block or long-jump cooldown here. */
void PM_Jump(void)
{
    char sample[260];
    if (pmove->dead) { pmove->oldbuttons |= IN_JUMP; return; }
    if (pmove->waterjumptime != 0.0f) {
        xreal w = pmove->waterjumptime - (xreal)pmove->cmd.msec;
        pmove->waterjumptime = (float)w;
        if (w < 0.0f) pmove->waterjumptime = 0;
        return;
    }
    if (pmove->waterlevel >= 2) {
        pmove->onground = -1;
        if (pmove->watertype == CONTENTS_WATER) pmove->velocity[2] = 100.0f;
        else if (pmove->watertype == CONTENTS_SLIME) pmove->velocity[2] = 80.0f;
        else pmove->velocity[2] = 50.0f;
        if (pmove->flSwimTime <= 0.0f) {
            pmove->flSwimTime = 1000.0f;
            switch (pmove->RandomLong(0, 3)) {
            case 0: pmove->PM_PlaySound(CHAN_BODY, "player/pl_wade1.wav", 1.0f, 0.8f, 0, 100); break;
            case 1: pmove->PM_PlaySound(CHAN_BODY, "player/pl_wade2.wav", 1.0f, 0.8f, 0, 100); break;
            case 2: pmove->PM_PlaySound(CHAN_BODY, "player/pl_wade3.wav", 1.0f, 0.8f, 0, 100); break;
            case 3: pmove->PM_PlaySound(CHAN_BODY, "player/pl_wade4.wav", 1.0f, 0.8f, 0, 100); break;
            }
        }
        return;
    }
    if (pmove->onground == -1) { pmove->oldbuttons |= IN_JUMP; return; }
    if (pmove->oldbuttons & IN_JUMP) return;
    pmove->onground = -1;
    PM_PreventMegaBunnyJumping();
    if (Length(pmove->velocity) > 150.0f) {
        sample[0] = 0;
        PM_GetStepSoundName(PM_MapTextureTypeStepType(pmove->chtexturetype), sample, 0x104);
        PM_PlayStepSound(1.0f, sample);
        pmove->flTimeStepSound = 300;
    }
    int cansuperjump = atoi(pmove->PM_Info_ValueForKey(pmove->physinfo, "slj")) == 1;
    if ((pmove->bInDuck || (pmove->flags & FL_DUCKING)) && cansuperjump && (pmove->cmd.buttons & IN_DUCK) &&
        pmove->flDuckTime > 0.0f && Length(pmove->velocity) > 50.0f) {
        pmove->punchangle[0] = -5.0f;
        pmove->velocity[0] = (float)((xreal)pmove->forward[0] * 350.0f * D(1.6));
        pmove->velocity[1] = (float)((xreal)pmove->forward[1] * 350.0f * D(1.6));
        pmove->velocity[2] = (float)xsqrt(2 * 800 * 56.0);
    } else
        pmove->velocity[2] = (float)xsqrt(2 * 800 * 45.0);
    if (pmove->fuser2 > 0.0f) {
        xreal flRatio = (100.0 - pmove->fuser2 * D(0.001) * 19.0) * D(0.01);
        pmove->velocity[2] = (float)(flRatio * pmove->velocity[2]);
    }
    pmove->fuser2 = 1315.789429f;
    PM_FixupGravityVelocity();
    pmove->oldbuttons |= IN_JUMP;
}

#define WJ_HEIGHT 8.0f

/* 1A4C10: PM_CheckWaterJump: jump out of water onto a ledge in front */
void PM_CheckWaterJump(void)
{
    float vecStart[3], vecEnd[3], flatforward[3], flatvelocity[3], step[3];
    pmtrace_t tr;
    if (pmove->waterjumptime != 0.0f) return;
    if (pmove->velocity[2] < -180.0f) return;
    flatvelocity[0] = pmove->velocity[0]; flatvelocity[1] = pmove->velocity[1]; flatvelocity[2] = 0;
    flatforward[0] = pmove->forward[0]; flatforward[1] = pmove->forward[1]; flatforward[2] = 0;
    VectorNormalize(flatforward);
    xreal curspeed = VectorNormalize(flatvelocity);
    if (curspeed != 0.0 &&
        ((xreal)flatforward[2] * flatvelocity[2] + (xreal)flatforward[1] * flatvelocity[1]) + (xreal)flatforward[0] * flatvelocity[0] < 0.0)
        return;
    vecStart[0] = pmove->origin[0]; vecStart[1] = pmove->origin[1];
    vecStart[2] = pmove->origin[2] + WJ_HEIGHT;
    for (int i = 0; i < 3; i++) { step[i] = flatforward[i] * 24.0f; vecEnd[i] = step[i] + vecStart[i]; }
    int savehull = pmove->usehull;
    pmove->usehull = 2;
    tr = pmove->PM_PlayerTrace(vecStart, vecEnd, PM_NORMAL, -1);
    if (tr.fraction < 1.0 && (tr.plane.normal[2] < 0 ? -(xreal)tr.plane.normal[2] : tr.plane.normal[2]) < D(F(0.1))) {
        vecStart[2] = (float)(((xreal)pmove->player_maxs[savehull][2] - WJ_HEIGHT) + vecStart[2]);
        for (int i = 0; i < 3; i++) vecEnd[i] = step[i] + vecStart[i];
        for (int i = 0; i < 3; i++) pmove->movedir[i] = vec3_origin[i] - tr.plane.normal[i] * 50.0f;
        tr = pmove->PM_PlayerTrace(vecStart, vecEnd, PM_NORMAL, -1);
        if (tr.fraction == 1.0) {
            pmove->waterjumptime = 2000.0f;
            pmove->velocity[2] = 225.0f;
            pmove->oldbuttons |= IN_JUMP;
            pmove->flags |= FL_WATERJUMP;
        }
    }
    pmove->usehull = savehull;
}

static const char *const pm_wade_sounds[4] = {"player/pl_wade1.wav", "player/pl_wade2.wav", "player/pl_wade3.wav", "player/pl_wade4.wav"};

/* 1A4EB0: PM_CheckFalling: landing sound and view punch, by fall speed */
void PM_CheckFalling(void)
{
    char sample[260];
    if (pmove->onground == -1) return;
    if (!pmove->dead && !(pmove->flFallVelocity < 250.0f)) {
        float fvol = 0.5f;
        if (pmove->waterlevel <= 0) {
            if (pmove->flFallVelocity > 580.0f) fvol = 1.0f;
            else if (pmove->flFallVelocity > 290.0f) fvol = 0.85f;
            else if (pmove->flFallVelocity < 350.0f) fvol = 0.0f;
        }
        if (fvol > 0.0) {
            sample[0] = 0;
            PM_GetStepSoundName(PM_MapTextureTypeStepType(pmove->chtexturetype), sample, 0x104);
            PM_PlayStepSound(fvol, sample);
            pmove->flTimeStepSound = 300;
            pmove->punchangle[2] = (float)(pmove->flFallVelocity * D(0.013));
            if (pmove->punchangle[0] > 8.0f) pmove->punchangle[0] = 8.0f;
        }
    }
    if (pmove->onground != -1) pmove->flFallVelocity = 0;
}

/* 1A5010: PM_PlayWaterSounds: a splash when entering or leaving water */
void PM_PlayWaterSounds(void)
{
    if (pmove->oldwaterlevel != 0) { if (pmove->waterlevel != 0) return; }
    else if (pmove->waterlevel == 0) return;
    unsigned k = pmove->RandomLong(0, 3);
    if (k <= 3) pmove->PM_PlaySound(CHAN_BODY, pm_wade_sounds[k], 1.0f, 0.8f, 0, 100);
}

#define FL_ONTRAIN 0x1000000

/* 1A5100: PM_CalcRoll (esi = velocity): view roll from sideways speed (unrounded result) */
xreal PM_CalcRoll(float *angles, float rollangle, float rollspeed, float *velocity)
{
    float forward[3], right[3], up[3];
    AngleVectors(angles, forward, right, up);
    xreal sidex = ((xreal)right[2] * velocity[2] + (xreal)right[1] * velocity[1]) + (xreal)right[0] * velocity[0];
    float side = (float)sidex;
    int sign = sidex < 0.0f ? -1 : 1;
    xreal a = side < 0 ? -(xreal)side : side;
    if (a < rollspeed) return a / rollspeed * rollangle * sign;
    return (xreal)sign * rollangle;
}

/* 1A5190: PM_CheckParameters (with PM_DropPunchAngle inlined): clamps the wish speed, decays the punch angle
 * and sets the view angles with roll */
void PM_CheckParameters(void)
{
    float v_angle[3];
    usercmd_t *cmd = &pmove->cmd;
    float spd = (float)xsqrt(((xreal)cmd->forwardmove * cmd->forwardmove + (xreal)cmd->upmove * cmd->upmove) + (xreal)cmd->sidemove * cmd->sidemove);
    float cm = pmove->clientmaxspeed;
    if (cm != 0.0) pmove->maxspeed = cm < pmove->maxspeed ? cm : pmove->maxspeed;
    if (spd != 0.0 && !(spd <= pmove->maxspeed)) {
        xreal ratio = pmove->maxspeed / (xreal)spd;
        cmd->forwardmove = (float)(ratio * cmd->forwardmove);
        cmd->sidemove = (float)(ratio * cmd->sidemove);
        cmd->upmove = (float)(ratio * cmd->upmove);
    }
    if ((pmove->flags & (FL_FROZEN | FL_ONTRAIN)) || pmove->dead) {
        cmd->forwardmove = 0; cmd->sidemove = 0; cmd->upmove = 0;
    }
    /* PM_DropPunchAngle */
    float *punch = pmove->punchangle;
    xreal len = VectorNormalize(punch);
    len = len - (D(0.5) * len + D(10.0)) * pmove->frametime;
    if (!(len > 0.0)) len = 0.0;
    punch[0] = (float)(len * punch[0]); punch[1] = (float)(len * punch[1]); punch[2] = (float)(len * punch[2]);
    if (!pmove->dead) {
        v_angle[0] = cmd->viewangles[0] + punch[0];
        v_angle[1] = cmd->viewangles[1] + punch[1];
        v_angle[2] = cmd->viewangles[2] + punch[2];
        pmove->angles[2] = (float)(PM_CalcRoll(v_angle, pmove->movevars->rollangle, pmove->movevars->rollspeed, pmove->velocity) * 4.0f);
        pmove->angles[0] = v_angle[0];
        pmove->angles[1] = v_angle[1];
    } else {
        pmove->angles[0] = pmove->oldangles[0];
        pmove->angles[2] = pmove->oldangles[2];
        pmove->angles[1] = pmove->oldangles[1];
    }
    if (pmove->dead) pmove->view_ofs[2] = -8.0f;
    if (pmove->angles[1] > 180.0f) pmove->angles[1] = pmove->angles[1] - 360.0f;
}

/* counts a millisecond timer down to 0 (compare on the unrounded difference, as the original) */
static void PM_ReduceTimer(float *t, int msec)
{
    if (*t > 0.0f) {
        xreal v = *t - (xreal)msec;
        *t = (float)v;
        if (v < 0.0f) *t = 0;
    }
}

/* 1A53A0: PM_ReduceTimers: step sound, duck, swim and stamina timers */
void PM_ReduceTimers(void)
{
    if (pmove->flTimeStepSound > 0) {
        pmove->flTimeStepSound -= pmove->cmd.msec;
        if (pmove->flTimeStepSound < 0) pmove->flTimeStepSound = 0;
    }
    PM_ReduceTimer(&pmove->flDuckTime, pmove->cmd.msec);
    PM_ReduceTimer(&pmove->flSwimTime, pmove->cmd.msec);
    PM_ReduceTimer(&pmove->fuser2, pmove->cmd.msec);
}

#define MOVETYPE_NONE 0
#define MOVETYPE_TOSS 6
#define DEAD_DEAD 2
GLOBAL(int, g_onladder);   /* 552C3C */

static void PM_SubtractBaseVelocity(void)
{
    pmove->velocity[0] = pmove->velocity[0] - pmove->basevelocity[0];
    pmove->velocity[1] = pmove->velocity[1] - pmove->basevelocity[1];
    pmove->velocity[2] = pmove->velocity[2] - pmove->basevelocity[2];
}

/* 1A5490: PM_PlayerMove (ecx = server): one usercmd of player movement */
void PM_PlayerMove(int server)
{
    physent_t *pLadder = 0;
    pmove->server = server;
    PM_CheckParameters();
    pmove->numtouch = 0;
    pmove->frametime = (float)((xreal)pmove->cmd.msec * D(0.001));
    PM_ReduceTimers();
    AngleVectors(pmove->angles, pmove->forward, pmove->right, pmove->up);
    /* PM_ShouldDoSpectMode, with an Xbox-only flag */
    if ((pmove->spectator || pmove->iuser1 > 0) &&
        (!pm_spectator_jump_enabled || pmove->iuser3 <= 0 || pmove->deadflag == DEAD_DEAD)) {
        PM_SpectatorMove();
        PM_CategorizePosition();
        return;
    }
    if (pmove->movetype != MOVETYPE_NOCLIP && pmove->movetype != MOVETYPE_NONE && PM_CheckStuck()) return;
    PM_CategorizePosition();
    pmove->oldwaterlevel = pmove->waterlevel;
    if (pmove->onground == -1) pmove->flFallVelocity = -pmove->velocity[2];
    g_onladder = 0;
    if (!pmove->dead && !(pmove->flags & FL_ONTRAIN)) {
        pLadder = PM_Ladder();
        if (pLadder) g_onladder = 1;
    }
    PM_UpdateStepSound();
    PM_Duck();
    if (!pmove->dead && !(pmove->flags & FL_ONTRAIN)) {
        if (pLadder) PM_LadderMove(pLadder);
        else if (pmove->movetype != MOVETYPE_WALK && pmove->movetype != MOVETYPE_NOCLIP) pmove->movetype = MOVETYPE_WALK;
    }
    switch (pmove->movetype) {
    case MOVETYPE_NONE:
        break;
    case MOVETYPE_NOCLIP:
        PM_NoClip();
        break;
    case MOVETYPE_TOSS:
    case MOVETYPE_BOUNCE:
        PM_Physics_Toss();
        break;
    case MOVETYPE_FLY:
        PM_CheckWater();
        if (pmove->cmd.buttons & IN_JUMP) { if (!pLadder) PM_Jump(); }
        else pmove->oldbuttons &= ~IN_JUMP;
        pmove->velocity[0] = pmove->basevelocity[0] + pmove->velocity[0];
        pmove->velocity[1] = pmove->basevelocity[1] + pmove->velocity[1];
        pmove->velocity[2] = pmove->basevelocity[2] + pmove->velocity[2];
        PM_FlyMove();
        PM_SubtractBaseVelocity();
        break;
    case MOVETYPE_WALK:
        if (pmove->waterlevel < 2) PM_AddCorrectGravity();
        if (pmove->waterjumptime != 0.0f) {
            PM_WaterJump();
            PM_FlyMove();
            PM_CheckWater();
            return;
        }
        if (pmove->waterlevel >= 2) {
            if (pmove->waterlevel == 2) PM_CheckWaterJump();
            if (pmove->velocity[2] < 0.0f && pmove->waterjumptime != 0.0f) pmove->waterjumptime = 0;
            if (pmove->cmd.buttons & IN_JUMP) PM_Jump();
            else pmove->oldbuttons &= ~IN_JUMP;
            PM_WaterMove();
            PM_SubtractBaseVelocity();
            PM_CategorizePosition();
            PM_PlayWaterSounds();
            return;
        }
        if (pmove->cmd.buttons & IN_JUMP) { if (!pLadder) PM_Jump(); }
        else pmove->oldbuttons &= ~IN_JUMP;
        if (pmove->onground != -1) {
            pmove->velocity[2] = 0;
            PM_Friction();
        }
        PM_CheckVelocity();
        if (pmove->onground == -1) PM_AirMove();
        else PM_WalkMove();
        PM_CategorizePosition();
        PM_SubtractBaseVelocity();
        PM_CheckVelocity();
        if (pmove->waterlevel < 2) PM_FixupGravityVelocity();
        if (pmove->onground != -1) pmove->velocity[2] = 0;
        PM_CheckFalling();
        PM_PlayWaterSounds();
        break;
    default:
        pmove->Con_DPrintf("Bogus pmove player movetype %i on (%i) 0=cl 1=sv\n", pmove->movetype, pmove->server);
        break;
    }
}

#define FL_ONGROUND 0x200

/* 1A5B20: PM_Move: the game's entry point for one usercmd */
void PM_Move(playermove_t *ppmove, int server)
{
    pmove = ppmove;
    PM_PlayerMove(server != 0);
    if (pmove->onground != -1) pmove->flags |= FL_ONGROUND;
    else pmove->flags &= ~FL_ONGROUND;
    if (!pmove->multiplayer && pmove->movetype == MOVETYPE_WALK) pmove->friction = 1.0f;
}

/* 1A5850: PM_CreateStuckTable: the 54 nudge offsets PM_CheckStuck tries */
void PM_CreateStuckTable(void)
{
    float x, y, z, zi[3];
    int idx = 0, i;
    for (i = 0; i < 54 * 3; i++) (&rgv3tStuckTable[0][0])[i] = 0;
#define STUCK(a, b, c) (rgv3tStuckTable[idx][0] = (a), rgv3tStuckTable[idx][1] = (b), rgv3tStuckTable[idx][2] = (c), idx++)
    for (z = -0.125f; z <= 0.125f; z += 0.125f) STUCK(0, 0, z);
    for (y = -0.125f; y <= 0.125f; y += 0.125f) STUCK(0, y, 0);
    for (x = -0.125f; x <= 0.125f; x += 0.125f) STUCK(x, 0, 0);
    for (x = -0.125f; x <= 0.125f; x += 0.25f)
        for (y = -0.125f; y <= 0.125f; y += 0.25f)
            for (z = -0.125f; z <= 0.125f; z += 0.25f) STUCK(x, y, z);
    zi[0] = 0.0f; zi[1] = 1.0f; zi[2] = 6.0f;
    for (i = 0; i < 3; i++) STUCK(0, 0, zi[i]);
    for (y = -2.0f; y <= 2.0f; y += 2.0f) STUCK(0, y, 0);
    for (x = -2.0f; x <= 2.0f; x += 2.0f) STUCK(x, 0, 0);
    for (i = 0; i < 3; i++) {
        z = zi[i];
        for (x = -2.0f; x <= 2.0f; x += 2.0f)
            for (y = -2.0f; y <= 2.0f; y += 2.0f) STUCK(x, y, z);
    }
#undef STUCK
}
