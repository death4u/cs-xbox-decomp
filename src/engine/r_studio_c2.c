/* r_studio_c2.c: drawing a studio model with the emulated OpenGL (hw: r_studio.c, 0x0907C0-0x09230F): the lights around it, the
 * sound and muzzle flash events of its sequence, the attachments and the meshes.  Models with a vertex buffer
 * (cl_dll/studio_mesh_c2.c) do not come here. */
#include "r_studio_c2.h"
#include "inline_d3d.h"

/* 0907C0: R_StudioDynamicLight: picks the three entity lights that are strongest at the entity */
void R_StudioDynamicLight(cl_entity_t *entArgument, alight_t *plight)
{
    cl_entity_t *ent = r_currententity;      /* sic: the arguments are not used */
    dlight_t *el = cl_elights;
    float strengths[MAXLOCALLIGHTS] = {0, 0, 0}, minstrength = 1000000.0f;     /* sic: not reset for the next light */
    int i, j, slot;
    (void)entArgument, (void)plight;
    numlights = 0;
    for (i = 0; i < 64; i++, el++) {
        if (!(el->die > cl_time) || !(el->radius > 0.0f)) continue;
        if ((el->key & 0xFFF) == ent->index) {
            int attachment = el->key >> 12 & 0xF;
            const float *origin = attachment ? ent->attachment[attachment - 1] : ent->origin;     /* sic: up to 15 of 4 */
            VectorCopy(origin, el->origin);
        }
        xreal dx = (xreal)ent->origin[0] - el->origin[0], dy = (xreal)ent->origin[1] - el->origin[1], dz = (xreal)ent->origin[2] - el->origin[2];
        xreal dist2 = dz * dz + dy * dy + dx * dx;
        float r2 = (xreal)el->radius * el->radius, strength;
        strength = dist2 > r2 ? (float)(r2 / dist2) : 1.0f;
        if (!(strength > 0.004)) continue;
        slot = numlights;
        if (numlights >= MAXLOCALLIGHTS) {   /* the place of a weaker one */
            slot = -1;
            for (j = 0; j < numlights; j++)
                if (strengths[j] < minstrength && strengths[j] < strength) {
                    minstrength = strengths[j];
                    slot = j;
                }
        }
        if (slot == -1) continue;
        strengths[slot] = strength;
        locallightR2[slot] = r2;
        locallight[slot] = el->origin;
        locallightcolor[slot][0] = lineargammatable[el->r << 2];
        locallightcolor[slot][1] = lineargammatable[el->g << 2];
        locallightcolor[slot][2] = lineargammatable[el->b << 2];
        if (slot >= numlights) numlights = slot + 1;
    }
}

/* 090A90: CL_LookupSound: the sound of a model event: from the precache list of the server, else loaded now */
void *CL_LookupSound(const char *name)
{
    int i;
    Con_Printf("CL_LookupSound: looking for sound \"%s\"\n", name);
    S_Play2D(name, 1);
    for (i = 0; i < 512; i++)
        if (cl_sound_precache[i] && !strcmp_((const char *)cl_sound_precache[i], name)) return cl_sound_precache[i];
    if (!sound_started || nosound.value) return NULL;
    return S_FindName(name, NULL);           /* S_PrecacheSound */
}

/* 090B10: R_StudioCalcAttachments: the attachment points in the world */
void R_StudioCalcAttachments(void)
{
    const mstudioattachment_t *attachment;
    int i, k;
    if (pstudiohdr->numattachments > 4) Sys_Error("Too many attachments on %s\n", r_currententity->model->name);
    attachment = (const mstudioattachment_t *)((const byte *)pstudiohdr + pstudiohdr->attachmentindex);
    for (i = 0; i < pstudiohdr->numattachments; i++, attachment++)
        for (k = 0; k < 3; k++) {
            const float *m = lighttransform[attachment->bone][k];
            r_currententity->attachment[i][k] = (xreal)m[0] * attachment->org[0] + (xreal)m[1] * attachment->org[1] + (xreal)m[2] * attachment->org[2] + m[3];
        }
}

/* 090BE0: R_StudioClientEvents: the muzzle flash's light and the client events of the frames since the last picture */
void R_StudioClientEvents(void)
{
    mstudioseqdesc_t *seq = SequenceDesc(pstudiohdr, r_currententity->curstate.sequence);
    const mstudioevent_t *event;
    float end, start;
    int i;
    if (cl_time == cl_oldtime) return;
    if (r_currententity->curstate.effects & EF_MUZZLEFLASH) {
        cl_entity_t *ent = r_currententity;
        dlight_t *el = CL_AllocElight(0);
        VectorCopy(ent->attachment[0], el->origin);
        el->radius = 16.0f;
        el->decay = 320.0f;
        el->r = 255;
        el->g = 192;
        el->die = cl_time + 0.05;
        el->b = 64;
        ent->curstate.effects &= ~EF_MUZZLEFLASH;
    }
    if (!seq->numevents) return;
    event = (const mstudioevent_t *)((const byte *)pstudiohdr + seq->eventindex);
    xreal frame = R_StudioEstimateFrame(seq);
    end = frame;
    start = frame - (xreal)r_currententity->curstate.framerate * seq->fps * host_frametime;
    if (r_currententity->latched.sequencetime == r_currententity->curstate.animtime && !(seq->flags & STUDIO_LOOPING)) start = -0.01f;
    for (i = 0; i < seq->numevents; i++, event++)
        if (event->event >= 5000 && (float)event->frame > start && (float)event->frame <= end) {
            g_fClientSide = 1;
            if (cl_funcs_pStudioEvent) cl_funcs_pStudioEvent(event, r_currententity);
            g_fClientSide = 0;
        }
}

/* 090D50: R_StudioRenderModel: a glow shell is drawn after the model */
void R_StudioRenderModel(void)
{
    VectorCopy(r_origin, g_ChromeOrigin);
    g_ForcedFaceFlags = 0;
    if (r_currententity->curstate.renderfx == FX_GLOW_SHELL) {
        r_currententity->curstate.renderfx = FX_NONE;
        R_StudioRenderFinal();
        g_ForcedFaceFlags = STUDIO_NF_CHROME;
        tri.SpriteTexture(cl_sprite_shell, 0);
        r_currententity->curstate.renderfx = FX_GLOW_SHELL;
    }
    R_StudioRenderFinal();
}

/* 090DD0: R_StudioRenderFinal */
void R_StudioRenderFinal(void)
{
    int i, bodypart, rendermode;
    R_StudioBeginRender();
    rendermode = g_ForcedFaceFlags ? RM_TRANS_ADD : r_currententity->curstate.rendermode;
    if (r_drawentities.value == 2.0f) R_StudioDrawBones();
    else if (r_drawentities.value == 3.0f) R_StudioDrawHulls();
    else
        for (i = 0; i < pstudiohdr->numbodyparts; i++) {
            /* R_StudioSetupModel */
            bodypart = i >= pstudiohdr->numbodyparts ? 0 : i;
            r_pbodypart = (mstudiobodyparts_t *)((byte *)pstudiohdr + pstudiohdr->bodypartindex) + bodypart;
            r_psubmodel = (mstudiomodel_t *)((byte *)pstudiohdr + r_pbodypart->modelindex) + r_currententity->curstate.body / r_pbodypart->base % r_pbodypart->nummodels;
            if (r_dointerp) r_currententity->trivial_accept = 0;      /* interpolation messes up the bounding boxes */
            GL_StudioSetRenderMode_inl(rendermode);
            if (!atismoothing || !ati_npatch.value || !r_currententity || r_currententity->player) R_StudioDrawPoints();
            qglDepthMask(1);
        }
    if (r_drawentities.value == 4.0f) {
        tri.RenderMode(RM_TRANS_ADD);
        R_StudioDrawHulls();
        tri.RenderMode(RM_NORMAL);
    }
    R_StudioEndRender(rendermode);
}

static inline float TransformAxis(const float *m, const float *v) { return (xreal)m[0] * v[0] + (xreal)m[1] * v[1] + (xreal)m[2] * v[2] + m[3]; }

/* 0910D0: R_StudioTransformVerts */
void R_StudioTransformVerts(void)
{
    const byte *bone = (const byte *)pstudiohdr + r_psubmodel->vertinfoindex;
    const vec3_t *vertex = (const vec3_t *)((const byte *)pstudiohdr + r_psubmodel->vertindex);
    vec3_t *out = pauxverts;
    int i, k;
    for (i = 0; i < r_psubmodel->numverts; i++)
        for (k = 0; k < 3; k++) out[i][k] = TransformAxis(bonetransform[bone[i]][k], vertex[i]);
}

/* 091180: R_StudioLightStrengths: the directions from the local lights to each vertex */
void R_StudioLightStrengths(void)
{
    const byte *bone = (const byte *)pstudiohdr + r_psubmodel->vertinfoindex;
    const vec3_t *vertex = (const vec3_t *)((const byte *)pstudiohdr + r_psubmodel->vertindex);
    int i;
    for (i = 0; i < r_psubmodel->numverts; i++) R_LightStrength(bone[i], vertex[i], lightpos[i]);
}

/* 0911E0: R_StudioChromeNormals: additive models: every normal has the blend value as light */
void R_StudioChromeNormals(int *lv, int flags, int count, int (*pchrome)[2], const vec3_t *normals, const byte *bones)
{
    const int color = r_blendalpha * 0x010101;
    int i;
    for (i = 0; i < count; i++) {
        lv[i] = color;
        if (flags & STUDIO_NF_CHROME) R_StudioChrome(pchrome[i], bones[i], normals[i]);
    }
}

/* the light of one normal, 0 .. 255 (R_StudioLighting of the PC engine) */
static inline xreal StudioLighting(int bone, int flags, const float *normal)
{
    xreal illum = r_ambientlight, lightcos, r;
    if ((flags & STUDIO_NF_FLATSHADE) && r_studioNoFlatShade != 1)
        illum += (xreal)r_shadelight * 0.8f;
    else {
        const float *light = bone == -1 ? r_plightvec : r_blightvec[bone];     /* sic: a byte is never -1 */
        lightcos = (xreal)light[0] * normal[0] + (xreal)light[2] * normal[2] + (xreal)light[1] * normal[1];
        if (lightcos > 1.0f) lightcos = 1.0f;
        r = v_lambert1;
        if (r < 1.0) {
            lightcos = (r - lightcos) / (r + 1.0f);
            if (lightcos > 0.0f) illum += lightcos * r_shadelight;
        } else {
            illum += r_shadelight;
            lightcos = (lightcos + (r - 1.0f)) / r;
            if (lightcos > 0.0f) illum -= lightcos * r_shadelight;
        }
        if (illum <= 0.0f) illum = 0.0f;
    }
    if (illum > 255.0f) illum = 255.0f;
    return illum;
}

/* 091250: R_StudioLightNormals */
void R_StudioLightNormals(int flags, int *lv, int count, int (*pchrome)[2], const vec3_t *normals, const byte *bones)
{
    int i;
    for (i = 0; i < count; i++) {
        int light = lightgammatable[Q_rint(StudioLighting(bones[i], flags, normals[i]) * 4.0f)] >> 2;
        if (flags & STUDIO_NF_CHROME) R_StudioChrome(pchrome[i], bones[i], normals[i]);
        lv[i] = ((r_icolormix[0] * light & 0xFFFFFF00) << 8) + (r_icolormix[1] * light & 0xFFFFFF00) + ((unsigned)(r_icolormix[2] * light) >> 8);
    }
}

/* the flags of the texture of a mesh */
static inline const mstudiotexture_t *MeshTexture(const studiohdr_t *ptexturehdr, const short *pskinref, const mstudiomesh_t *mesh)
{
    return (const mstudiotexture_t *)((const byte *)ptexturehdr + ptexturehdr->textureindex) + pskinref[mesh->skinref];
}

static inline int MeshFlags(const mstudiotexture_t *texture)
{
    int flags = texture->flags | g_ForcedFaceFlags;
    return r_fullbright.value >= 2.0f ? flags & ~(STUDIO_NF_FLATSHADE | STUDIO_NF_CHROME) : flags;
}

/* 091460: R_StudioLightMeshes: the normals of a mesh follow each other */
void R_StudioLightMeshes(const studiohdr_t *ptexturehdr, int *lv, const short *pskinref, const vec3_t *normals, const byte *bones)
{
    const mstudiomesh_t *mesh = (const mstudiomesh_t *)((const byte *)pstudiohdr + r_psubmodel->meshindex);
    int (*pchrome)[2] = chrome;
    int i;
    for (i = 0; i < r_psubmodel->nummesh; i++, mesh++) {
        const int count = mesh->numnorms, flags = MeshFlags(MeshTexture(ptexturehdr, pskinref, mesh));
        if (r_currententity->curstate.rendermode == RM_TRANS_ADD) R_StudioChromeNormals(lv, flags, count, pchrome, normals, bones);
        else R_StudioLightNormals(flags, lv, count, pchrome, normals, bones);
        bones += count;
        normals += count;
        lv += count;
        pchrome += count;
    }
}

/* 091560: R_StudioDrawShell: a mesh as glow shell: one normal for all triangles of a vertex, no light */
void R_StudioDrawShell(const short *cmd, float s, float t)
{
    int count;
    while ((count = *cmd++) != 0) {
        if (count < 0) {
            qglBegin(GL_TRIANGLE_FAN);
            count = -count;
        } else
            qglBegin(GL_TRIANGLE_STRIP);
        for (; count > 0; count--, cmd += 4) {
            const float *vertex = pauxverts[cmd[0]];
            const int *st = chrome[g_NormalIndex[cmd[0]]];
            qglTexCoord2f((xreal)st[0] * s, (xreal)st[1] * t);
            qglVertex3f(vertex[0], vertex[1], vertex[2]);
        }
        qglEnd();
    }
}

static inline int GammaChannel(int light, xreal add)
{
    int value = (int)(lineargammatable[light << 2] + add);
    return value > 1023 ? 255 : screengammatable[value] >> 2;
}

/* R_LightLambert of the PC engine: adds the local lights to the light value of a normal; light: from R_LightStrength */
static inline int LightLambert(vec4_t *light, const float *normal, unsigned src)
{
    xreal color[3] = {0, 0, 0};
    int i;
    if (!numlights) return src;
    for (i = 0; i < numlights; i++) {
        float *l = light[i], cosine = -((xreal)normal[0] * l[0] + (xreal)normal[1] * l[1] + (xreal)normal[2] * l[2]);
        if (!(cosine > 0.0f)) continue;
        if (l[3] == 0.0) {                   /* not computed yet */
            float dist2 = (xreal)l[2] * l[2] + (xreal)l[0] * l[0] + (xreal)l[1] * l[1];
            l[3] = dist2 > 0.0 ? (float)(locallightR2[i] / (xsqrt((xreal)dist2) * dist2)) : 1.0f;
        }
        xreal strength = (xreal)cosine * l[3];
        color[0] += locallightcolor[i][0] * strength;
        color[1] += locallightcolor[i][1] * strength;
        color[2] += locallightcolor[i][2] * strength;
    }
    if (color[0] == 0.0f && color[1] == 0.0f && color[2] == 0.0f) return src;
    return (GammaChannel(src >> 16 & 0xFF, color[0]) << 16) + (GammaChannel(src >> 8 & 0xFF, color[1]) << 8) + GammaChannel(src & 0xFF, color[2]);
}

/* ---- direct writes to the GPU's push buffer (D3DDevice_SetVertexData* and D3DDevice_DrawVerticesUP inlined): inline_d3d.h */
static inline DWORD FloatBits(float f) { union { float f; DWORD d; } u; u.f = f; return u.d; }

/* 091610: R_StudioDrawChromeMesh: vertices already transformed, texture coordinates from the chrome table */
void R_StudioDrawChromeMesh(const short *cmd, float s, float t, const vec3_t *normals)
{
    int count;
    while ((count = *cmd++) != 0) {
        if (count < 0) {
            qglBegin(GL_TRIANGLE_FAN);
            count = -count;
        } else
            qglBegin(GL_TRIANGLE_STRIP);
        for (; count > 0; count--, cmd += 4) {
            const float ts = (xreal)chrome[cmd[1]][0] * s, tt = (xreal)chrome[cmd[1]][1] * t;
            D3DDevice_SetVertexData2f_X(D3DVSDE_TEXCOORD0, ts, tt);
            D3DDevice_SetVertexDataColor_X(D3DVSDE_DIFFUSE_X, (r_blendalpha << 24) + LightLambert(lightpos[cmd[0]], normals[cmd[1]], pvlightvalues[cmd[1]]));
            D3DDevice_SetVertexData4f_X(D3DVSDE_VERTEX, pauxverts[cmd[0]][0], pauxverts[cmd[0]][1], pauxverts[cmd[0]][2], 1.0f);
        }
        qglEnd();
    }
}

#define FVF_MESH 0x142                       /* D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1 */
/* p4 (round 4, docs/cpu_p4.md): a strip vertex's position depends only on its vertex index (the vertex and its bone's
 * matrix, both fixed during one call), but the strips repeat each vertex ~2.7 times (real player and weapon models).
 * The transformed position (the floats the original writes) is kept per vertex index for the call: same values,
 * the transform done once per vertex. A stamp per call marks the valid entries */
static unsigned s_meshStamp, s_meshVertStamp[MAXSTUDIOVERTS];
static DWORD s_meshVert[MAXSTUDIOVERTS][3];
/* the same for the colour, per (vertex, normal) pair: LightLambert depends only on the vertex's light vectors, the
 * normal and that normal's base colour. Its one side effect, the lazily computed strength lightpos[v][i][3], is
 * written by the pair's first call already, so a repeat writes nothing new */
static unsigned s_meshColStamp[MAXSTUDIOVERTS];
static short s_meshColNormal[MAXSTUDIOVERTS];
static int s_meshCol[MAXSTUDIOVERTS];
/* 091990: R_StudioDrawMesh: transforms and lights the vertices while it writes them to the push buffer.
 * mirrored: the weapon in the left hand: the normals are mirrored too */
void R_StudioDrawMesh(const short *cmd, float s, float t, int mirrored, const vec3_t *normals)
{
    const byte *bone = (const byte *)pstudiohdr + r_psubmodel->vertinfoindex;
    const vec3_t *vertex = (const vec3_t *)((const byte *)pstudiohdr + r_psubmodel->vertindex);
    int strip, count, color;
    qglBegin(GL_TRIANGLE_STRIP);             /* only to make the OpenGL layer set its state */
    qglEnd();
    D3DDevice_SetVertexShader(FVF_MESH);
    if (++s_meshStamp == 0) {                /* (wrapped: forget every entry) */
        for (int i = 0; i < MAXSTUDIOVERTS; i++) s_meshVertStamp[i] = s_meshColStamp[i] = 0;
        s_meshStamp = 1;
    }
    while ((strip = *cmd++) != 0) {
        DWORD *put;
        count = strip < 0 ? -strip : strip;
        D3D_SetStateVB(D3D__pDevice, 0);
        put = D3DDevice_BeginInlineArray_X(strip < 0 ? 7 : 6, count, 6);   /* fan, strip; x y z, colour, s t */
        for (; count > 0; count--, cmd += 4, put += 6) {
            const float (*m)[4] = (const float (*)[4])bonetransform[bone[cmd[0]]];
            const unsigned ci = numlights ? (unsigned short)cmd[0] : MAXSTUDIOVERTS;   /* (no local light: LightLambert is the base colour) */
            if (ci < MAXSTUDIOVERTS && s_meshColStamp[ci] == s_meshStamp && s_meshColNormal[ci] == cmd[1])
                color = s_meshCol[ci];
            else {
                if (mirrored) {
                    vec3_t normal = {normals[cmd[1]][0], -normals[cmd[1]][1], normals[cmd[1]][2]};
                    color = LightLambert(lightpos[cmd[0]], normal, pvlightvalues[cmd[1]]);
                } else
                    color = LightLambert(lightpos[cmd[0]], normals[cmd[1]], pvlightvalues[cmd[1]]);
                if (ci < MAXSTUDIOVERTS) { s_meshColStamp[ci] = s_meshStamp; s_meshColNormal[ci] = cmd[1]; s_meshCol[ci] = color; }
            }
            const unsigned vi = (unsigned short)cmd[0];
            if (vi < MAXSTUDIOVERTS && s_meshVertStamp[vi] == s_meshStamp) {
                put[0] = s_meshVert[vi][0]; put[1] = s_meshVert[vi][1]; put[2] = s_meshVert[vi][2];
            } else {
                put[0] = FloatBits(TransformAxis(m[0], vertex[cmd[0]]));
                put[1] = FloatBits(TransformAxis(m[1], vertex[cmd[0]]));
                put[2] = FloatBits(TransformAxis(m[2], vertex[cmd[0]]));
                if (vi < MAXSTUDIOVERTS) {
                    s_meshVertStamp[vi] = s_meshStamp;
                    s_meshVert[vi][0] = put[0]; s_meshVert[vi][1] = put[1]; s_meshVert[vi][2] = put[2];
                }
            }
            put[3] = (r_blendalpha << 24) + color;
            put[4] = FloatBits((xreal)cmd[2] * s);
            put[5] = FloatBits((xreal)cmd[3] * t);
        }
        D3DDevice_EndInlineArray_X(put);
    }
}

static inline void BindMeshTexture(int index)
{
    const int palette = (index >> 16) - 1;
    currenttexture = gl_nobind.value ? gl_defaulttexnum : index & 0xFFFF;
    qglBindTexture(GL_TEXTURE_2D, currenttexture);
    if (palette >= 0) GL_SelectPalette(palette);
}

/* 091FB0: R_StudioDrawMeshes */
void R_StudioDrawMeshes(const studiohdr_t *ptexturehdr, const short *pskinref)
{
    const mstudiomesh_t *mesh = (const mstudiomesh_t *)((const byte *)pstudiohdr + r_psubmodel->meshindex);
    const vec3_t *normals = (const vec3_t *)((const byte *)pstudiohdr + r_psubmodel->normindex);
    int i, mirrored = 0;
    qglCullFace(GL_FRONT);
    if (r_righthand && !r_righthand->value && cl_viewent.index == r_currententity->index) {
        qglDisable(GL_CULL_FACE);
        mirrored = 1;
    }
    for (i = 0; i < r_psubmodel->nummesh; i++, mesh++) {
        const mstudiotexture_t *texture = MeshTexture(ptexturehdr, pskinref, mesh);
        const short *cmd = (const short *)((const byte *)pstudiohdr + mesh->triindex);
        const int flags = MeshFlags(texture);
        float s, t;
        c_polys += mesh->numtris;
        if (flags & STUDIO_NF_MASKED) {
            qglEnable(GL_ALPHA_TEST);
            qglAlphaFunc(GL_GREATER, 0.5f);
            qglDepthMask(1);
        }
        if (r_fullbright.value >= 2.0f) {
            tri.SpriteTexture(cl_sprite_white, 0);
            s = t = 1.0f / 256.0f;
        } else {
            s = 1.0 / (xreal)texture->width;
            t = 1.0 / (xreal)texture->height;
            if (!(g_ForcedFaceFlags & STUDIO_NF_CHROME)) BindMeshTexture(texture->index);
        }
        if (flags & STUDIO_NF_CHROME) {
            s = (xreal)s * (1.0 / 1024.0);
            t = (xreal)t * (1.0 / 1024.0);
            if (g_ForcedFaceFlags & STUDIO_NF_CHROME) R_StudioDrawShell(cmd, s, t);
            else R_StudioDrawChromeMesh(cmd, s, t, normals);
        } else
            R_StudioDrawMesh(cmd, s, t, mirrored, normals);
        if (flags & STUDIO_NF_MASKED) {
            qglAlphaFunc(GL_NOTEQUAL, 0.0f);
            qglDisable(GL_ALPHA_TEST);
        }
    }
    qglEnable(GL_CULL_FACE);
}

/* 092240: R_StudioDrawPoints: draws r_psubmodel */
void R_StudioDrawPoints(void)
{
    const byte *base = (const byte *)pstudiohdr;
    const byte *normbone = base + r_psubmodel->norminfoindex;
    const vec3_t *normals = (const vec3_t *)(base + r_psubmodel->normindex), *vertices = (const vec3_t *)(base + r_psubmodel->vertindex);
    const studiohdr_t *ptexturehdr = R_LoadTextures(r_model);
    const short *pskinref;
    const int skin = r_currententity->curstate.skin;
    r_blendalpha = (int)((xreal)r_blend * 255.0f);
    pskinref = (const short *)((const byte *)ptexturehdr + ptexturehdr->skinindex);
    if (skin != 0 && skin < ptexturehdr->numskinfamilies) pskinref += skin * ptexturehdr->numskinref;
    if (r_currententity->curstate.renderfx == FX_GLOW_SHELL) {
        BuildNormalIndexTable();
        BuildGlowShellVerts(vertices, pauxverts);
    } else
        R_StudioTransformVerts();
    R_StudioLightStrengths();
    R_StudioLightMeshes(ptexturehdr, pvlightvalues, pskinref, normals, normbone);
    R_StudioDrawMeshes(ptexturehdr, pskinref);
}
