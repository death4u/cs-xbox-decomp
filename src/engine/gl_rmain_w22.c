/* gl_rmain_w22.c - the renderer's frame (GoldSrc gl_rmain.c: frustum, entities, view set-up, R_RenderView) and the
 * mathlib helpers it carries, agent w22. */
#include "r_w22.h"

/* 04BF60: PerpendicularVector (esi = dst, ecx = src): a unit vector perpendicular to src (ProjectPointOnPlane and
 * VectorNormalize inlined; the third component stays on the x87 stack into the length) */
void PerpendicularVector(vec3_t dst, const vec3_t src)
{
    int pos = 0;
    float minelem = 1.0f, tempvec[3];
    xreal inv_denom, d, n0, n1, d2, length, ilength;
    float n2, d0, d1;

    /* find the smallest magnitude axially aligned vector */
    if (__builtin_fabsf(src[0]) < 1.0)
        minelem = __builtin_fabsf(src[0]);
    if (__builtin_fabsf(src[1]) < minelem) {
        pos = 1;
        minelem = __builtin_fabsf(src[1]);
    }
    if (__builtin_fabsf(src[2]) < minelem)
        pos = 2;
    tempvec[0] = tempvec[1] = tempvec[2] = 0.0f;
    tempvec[pos] = 1.0f;

    /* project the point onto the plane defined by src */
    inv_denom = 1.0f / ((xreal)src[0] * src[0] + (xreal)src[1] * src[1] + (xreal)src[2] * src[2]);
    d = ((xreal)tempvec[1] * src[1] + (xreal)tempvec[2] * src[2] + (xreal)tempvec[0] * src[0]) * inv_denom;
    n0 = src[0] * inv_denom;
    n1 = src[1] * inv_denom;
    n2 = src[2] * inv_denom;
    dst[0] = d0 = tempvec[0] - n0 * d;
    dst[1] = d1 = tempvec[1] - n1 * d;
    d2 = tempvec[2] - n2 * d;
    dst[2] = d2;

    /* normalize the result */
    length = R_sqrt(d2 * d2 + (xreal)d1 * d1 + (xreal)d0 * d0);
    if (length != 0) {
        ilength = 1.0f / length;
        dst[0] = d0 * ilength;
        dst[1] = d1 * ilength;
        dst[2] = d2 * ilength;
    }
}

/* 04C0B0: RotatePointAroundVector (ecx = dir, ebx = point; dst, degrees on the stack) */
void RotatePointAroundVector(vec3_t dst, const vec3_t dir, const vec3_t point, float degrees)
{
    float m[3][3], im[3][3], zrot[3][3], tmpmat[3][3], rot[3][3];
    vec3_t vr, vup, vf;
    xreal a, s;
    int i;

    vf[0] = dir[0];
    vf[1] = dir[1];
    vf[2] = dir[2];
    PerpendicularVector(vr, dir);
    vup[0] = (xreal)vr[1] * vf[2] - (xreal)vr[2] * vf[1];   /* CrossProduct(vr, vf, vup) */
    vup[1] = (xreal)vr[2] * vf[0] - (xreal)vr[0] * vf[2];
    vup[2] = (xreal)vr[0] * vf[1] - (xreal)vr[1] * vf[0];

    m[0][0] = vr[0]; m[1][0] = vr[1]; m[2][0] = vr[2];
    m[0][1] = vup[0]; m[1][1] = vup[1]; m[2][1] = vup[2];
    m[0][2] = vf[0]; m[1][2] = vf[1]; m[2][2] = vf[2];
    for (i = 0; i < 3; i++) {   /* the inverse: the transpose */
        im[i][0] = m[0][i];
        im[i][1] = m[1][i];
        im[i][2] = m[2][i];
    }

    for (i = 0; i < 3; i++)
        zrot[i][0] = zrot[i][1] = zrot[i][2] = 0;
    zrot[2][2] = 1.0f;
    a = degrees * M_PI * (double)(1.0 / 180.0);
    zrot[0][0] = zrot[1][1] = R_cos(a);
    s = R_sin(a);
    zrot[0][1] = s;
    zrot[1][0] = -s;

    R_ConcatRotations(m, zrot, tmpmat);
    R_ConcatRotations(tmpmat, im, rot);
    for (i = 0; i < 3; i++)
        dst[i] = (xreal)rot[i][0] * point[0] + (xreal)rot[i][2] * point[2] + (xreal)rot[i][1] * point[1];
}

/* 04C320: R_CullBox (edi = mins, ebx = maxs): true if the box is completely outside the frustum */
int R_CullBox(const vec3_t mins, const vec3_t maxs)
{
    int i;
    for (i = 0; i < 4; i++)
        if (BoxOnPlaneSide(mins, maxs, &frustum[i]) == 2)
            return 1;
    return 0;
}

/* 04C350: R_RotateForEntity (eax = origin, ecx = e): the model matrix; stepping monsters are interpolated between
 * their last two positions over 0.2 s */
void R_RotateForEntity(const vec3_t origin, cl_entity_t *e)
{
    vec3_t modelpos, angles;
    xreal f = 0;
    int i;

    VectorCopy(origin, modelpos);
    VectorCopy(e->angles, angles);
    if (e->curstate.movetype) {
        /* don't do it if the goalstarttime hasn't updated in a while */
        if (cl_time < e->curstate.animtime + 0.2 && e->curstate.animtime != e->latched.prevanimtime)
            f = (cl_time - e->curstate.animtime) / (e->curstate.animtime - e->latched.prevanimtime);
        for (i = 0; i < 3; i++)
            modelpos[i] -= (e->latched.prevorigin[i] - e->origin[i]) * f;
        if (f > 0.0 && f < 1.5) {
            for (i = 0; i < 3; i++) {
                xreal d = e->latched.prevangles[i] - e->angles[i];
                if (i == 0)
                    d = (float)d;   /* the first difference goes through memory (it is still compared unrounded) */
                if (e->latched.prevangles[i] - e->angles[i] > 180)
                    d -= 360;
                else if (e->latched.prevangles[i] - e->angles[i] < -180)
                    d += 360;
                if (i == 0)
                    d = (float)d;
                if (i == 0)
                    f = 1.0 - f;
                angles[i] += d * f;
            }
        }
    }
    qglTranslatef(modelpos[0], modelpos[1], modelpos[2]);
    qglRotatef(angles[1], 0, 0, 1);
    qglRotatef(angles[0], 0, 1, 0);
    qglRotatef(angles[2], 1, 0, 0);
}

#define PLANE_ANYZ 5
/* 04DF80: MYgluPerspective: the projection as glFrustum */
void MYgluPerspective(double fovy, double aspect, double zNear, double zFar)
{
    xreal xmin, xmax, ymin, ymax;

    ymax = zNear * R_tan(fovy * (double)(M_PI / 360.0));
    ymin = -ymax;
    xmin = ymin * aspect;
    xmax = ymax * aspect;
    qglFrustum(xmin, xmax, ymin, ymax, zNear, zFar);
}

/* 04DFD0: CalcFov: the vertical field of view for a horizontal one on a width x height screen (result on the x87
 * stack) */
xreal CalcFov(float fov_x, float width, float height)
{
    xreal x;

    if (fov_x < 1 || fov_x > 179)
        fov_x = 90;   /* error, set to 90 */
    x = width / R_tan(fov_x * (float)(1.0f / 360) * M_PI);
    return R_atan(height / x) * 360.0f * (double)(1 / M_PI);
}

/* 04DAB0: R_SetFrustum: the four side planes of the view */
void R_SetFrustum(void)
{
    int i;
    float fovx = scr_fov_value, a, b, halfy;
    xreal fovy = CalcFov(fovx, glwidth, glheight);

    halfy = fovy * 0.5;
    a = 90 - fovx * 0.5;
    b = 90 - halfy;
    /* rotate VPN right by FOV_X/2 degrees, left, up by FOV_Y/2 degrees, down */
    RotatePointAroundVector(frustum[0].normal, vup, vpn, -a);
    RotatePointAroundVector(frustum[1].normal, vup, vpn, a);
    RotatePointAroundVector(frustum[2].normal, vright, vpn, b);
    RotatePointAroundVector(frustum[3].normal, vright, vpn, -b);
    for (i = 0; i < 4; i++) {
        int bits = 0;
        frustum[i].type = PLANE_ANYZ;
        frustum[i].dist = (xreal)r_origin[1] * frustum[i].normal[1] + (xreal)r_origin[0] * frustum[i].normal[0]
                        + (xreal)r_origin[2] * frustum[i].normal[2];
        if (frustum[i].normal[0] < 0) bits |= 1;   /* SignbitsForPlane */
        if (frustum[i].normal[1] < 0) bits |= 2;
        if (frustum[i].normal[2] < 0) bits |= 4;
        frustum[i].signbits = bits;
    }
}

#define GL_FOG_START 0x0B63
#define GL_FOG_END 0x0B64
#define GL_FOG_MODE 0x0B65
#define GL_FOG_COLOR 0x0B66
#define GL_LINEAR 0x2601
/* 04DC00: R_SetupFrame: per-frame view state; no cheats in multiplayer; underwater fog */
void R_SetupFrame(void)
{
    int i;
    float colors[4];

    for (i = 0; i < 13; i++)
        r_speeds_counters[i] = 0;
    /* don't allow cheats in multiplayer */
    if (cl_maxclients > 1) {
        if (r_lightmap.value != 0) Cvar_DirectSet(&r_lightmap, "0");
        if (gl_clear.value != 0) Cvar_DirectSet(&gl_clear, "0");
        if (r_novis.value != 0) Cvar_DirectSet(&r_novis, "0");
        if (r_fullbright.value != 0) Cvar_DirectSet(&r_fullbright, "0");
        if (chase_active.value != 0) Cvar_DirectSet(&chase_active, "0");
        if (v_lambert.value != 1.5) Cvar_DirectSet(&v_lambert, "1.5");
        if (gl_monolights.value != 0) Cvar_DirectSet(&gl_monolights, "0");
        if (gl_wireframe.value != 0) Cvar_DirectSet(&gl_wireframe, "0");
        if (r_dynamic.value != 1.0) Cvar_DirectSet(&r_dynamic, "1");
        if (gl_alphamin.value != 0.25) Cvar_DirectSet(&gl_alphamin, "0.25");
        if (!r_allow_drawentities_cheat && r_drawentities.value != 1.0) Cvar_DirectSet(&r_drawentities, "1.0");
    }
    R_AnimateLight();
    r_framecount++;
    /* build the transformation matrix for the given view angles */
    VectorCopy(r_refdef_vieworg, r_origin);
    AngleVectors(r_refdef_viewangles, vpn, vright, vup);
    /* current viewleaf */
    r_oldviewleaf = r_viewleaf;
    r_viewleaf = Mod_PointInLeaf(r_origin, cl_worldmodel);
    if (cl_waterlevel > 2 && !r_refdef_onlyClientDraws) {
        colors[0] = cshift_water.destcolor[0] * (double)(1.0 / 255);
        colors[1] = cshift_water.destcolor[1] * (double)(1.0 / 255);
        colors[2] = cshift_water.destcolor[2] * (double)(1.0 / 255);
        colors[3] = 1.0f;
        qglFogi(GL_FOG_MODE, GL_LINEAR);
        qglFogfv(GL_FOG_COLOR, colors);
        qglFogf(GL_FOG_START, 0);
        qglFogf(GL_FOG_END, 1536 - cshift_water.percent * 4);
        qglEnable(GL_FOG);
    }
    r_mirror_count[0] = 0;
    r_mirror_count[1] = 0;
    c_polys = 0;
    v_blend[0] = v_blend[1] = v_blend[2] = v_blend[3] = 0;
}

#define GL_DEPTH_BUFFER_BIT 0x100
#define GL_STENCIL_BUFFER_BIT 0x400
#define GL_COLOR_BUFFER_BIT 0x4000
#define GL_LEQUAL 0x203
#define GL_GEQUAL 0x206
/* 04E4C0: R_Clear: clears the buffers and picks the depth range (gl_ztrick alternates two halves of it) */
void R_Clear(void)
{
    if (r_mirroralpha.value != 1.0) {
        qglClear(gl_clear.value != 0 ? GL_COLOR_BUFFER_BIT | GL_STENCIL_BUFFER_BIT | GL_DEPTH_BUFFER_BIT
                                     : GL_STENCIL_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        gldepthmin = 0;
        gldepthmax = 0.5;
        qglDepthFunc(GL_LEQUAL);
    } else if (gl_ztrick.value != 0) {
        if (gl_clear.value != 0)
            qglClear(GL_COLOR_BUFFER_BIT);
        r_trickframe++;
        if (r_trickframe & 1) {
            gldepthmin = 0;
            gldepthmax = 0.49999f;
            qglDepthFunc(GL_LEQUAL);
        } else {
            gldepthmin = 1;
            gldepthmax = 0.5;
            qglDepthFunc(GL_GEQUAL);
        }
    } else {
        qglClear(gl_clear.value != 0 ? GL_COLOR_BUFFER_BIT | GL_STENCIL_BUFFER_BIT | GL_DEPTH_BUFFER_BIT
                                     : GL_STENCIL_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        gldepthmin = 0;
        gldepthmax = 1;
        qglDepthFunc(GL_LEQUAL);
    }
    qglDepthRange(gldepthmin, gldepthmax);
}
