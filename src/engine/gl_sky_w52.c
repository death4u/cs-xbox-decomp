/* gl_sky_w52.c - the sky box (Quake 2's gl_warp.c sky: polygons clipped against the six box sides, their extent on each
 * side, then the sides' quads), agent w52 */
#include "r_w52.h"
#undef R_DrawSkyChain                       /* w31 / w28 call the originals in their tests; these are the definitions */
#undef R_ClearSkyBox
#undef DrawSkyPolygon
#undef ClipSkyPolygon
#undef MakeSkyVec
#undef R_DrawSkyBox
void R_DrawSkyChain(msurface_t *s);
void R_ClearSkyBox(void);

/* 058200: DrawSkyPolygon (edx = nump, eax = vecs): the box side the polygon faces most (by the sum of its vertices) and
 * the s / t extent of its vertices projected on that side */
void DrawSkyPolygon(int nump, float *vecs)
{
    xreal x, y, z, s, t, dv;
    float yf, zf, xf, ax, ay, az, sf;
    float *vp = vecs;
    int i, j, n4, axis;

    c_sky++;
    x = vec3_origin[0];
    yf = vec3_origin[1];
    y = yf;
    zf = vec3_origin[2];
    i = 0;
    if (nump >= 4) {                            /* the sum, unrolled by four (and rounded where the original stores) */
        n4 = ((unsigned)(nump - 4) >> 2) + 1;
        i = n4 * 4;
        do {
            x = x + vp[0];
            y = (xreal)yf + vp[1];
            zf = (xreal)zf + vp[2];
            xf = x + vp[3];
            y = y + vp[4];
            z = (xreal)zf + vp[5];
            xf = (xreal)xf + vp[6];
            yf = y + vp[7];
            zf = z + vp[8];
            x = (xreal)xf + vp[9];
            y = (xreal)yf + vp[10];
            yf = y;
            zf = (xreal)zf + vp[11];
            vp += 12;
        } while (--n4);
    }
    if (i < nump) {
        for (; i < nump; i++, vp += 3) {
            x = x + vp[0];
            y = y + vp[1];
            zf = (xreal)zf + vp[2];
        }
        yf = y;
    }
    ax = x < 0 ? -x : x;
    ay = y < 0 ? -y : y;
    az = zf < 0 ? -zf : zf;
    if (ax > ay && ax > az)
        axis = x < 0 ? 1 : 0;
    else if (ay > az && ay > ax)
        axis = yf < 0 ? 3 : 2;
    else
        axis = zf < 0 ? 5 : 4;

    for (i = 0; i < nump; i++, vecs += 3) {     /* project new texture coords */
        j = vec_to_st[axis][2];
        dv = j > 0 ? (xreal)vecs[j - 1] : -(xreal)vecs[-j - 1];
        j = vec_to_st[axis][0];
        if (j < 0)
            sf = (-1.0f / dv) * vecs[-j - 1];
        else
            sf = vecs[j - 1] / dv;
        j = vec_to_st[axis][1];
        if (j < 0)
            t = (-1.0f / dv) * vecs[-j - 1];
        else
            t = vecs[j - 1] / dv;
        s = sf;
        if (sf < skymins[0][axis])
            skymins[0][axis] = sf;
        if (t < skymins[1][axis])
            skymins[1][axis] = t;
        if (s > skymaxs[0][axis])
            skymaxs[0][axis] = sf;
        if (t > skymaxs[1][axis])
            skymaxs[1][axis] = t;
    }
}

/* 0584A0: ClipSkyPolygon: the polygon split by the six skyclip planes in turn, each piece then given to DrawSkyPolygon
 * (Quake 2's, with its "d < ON_EPSILON" for the back side) */
void ClipSkyPolygon(int nump, float *vecs, int stage)
{
    float dists[MAX_CLIP_VERTS], newv[2][MAX_CLIP_VERTS][3], d, e, *norm, *v;
    int sides[MAX_CLIP_VERTS + 1], newc[2], front, back, i, j;
    xreal dot;

    if (nump > MAX_CLIP_VERTS - 2)
        Sys_Error("ClipSkyPolygon: MAX_CLIP_VERTS");
    if (stage == 6) {                           /* fully clipped, so draw it */
        DrawSkyPolygon(nump, vecs);
        return;
    }
    front = back = 0;
    norm = skyclip[stage];
    for (i = 0, v = vecs; i < nump; i++, v += 3) {
        dot = (xreal)v[0] * norm[0] + (xreal)v[1] * norm[1] + (xreal)v[2] * norm[2];
        d = dot;
        if (dot > 0.1) {
            front = 1;
            sides[i] = 0;
        } else if (d < 0.1) {
            back = 1;
            sides[i] = 1;
        } else
            sides[i] = 2;
        dists[i] = d;
    }
    if (!front || !back) {                      /* not clipped */
        ClipSkyPolygon(nump, vecs, stage + 1);
        return;
    }
    /* clip it */
    sides[i] = sides[0];
    dists[i] = dists[0];
    vecs[i * 3] = vecs[0];
    vecs[i * 3 + 1] = vecs[1];
    vecs[i * 3 + 2] = vecs[2];
    newc[0] = newc[1] = 0;
    for (i = 0, v = vecs; i < nump; i++, v += 3) {
        switch (sides[i]) {
        case 0:
            newv[0][newc[0]][0] = v[0];
            newv[0][newc[0]][1] = v[1];
            newv[0][newc[0]][2] = v[2];
            newc[0]++;
            break;
        case 1:
            newv[1][newc[1]][0] = v[0];
            newv[1][newc[1]][1] = v[1];
            newv[1][newc[1]][2] = v[2];
            newc[1]++;
            break;
        case 2:
            newv[0][newc[0]][0] = v[0];
            newv[0][newc[0]][1] = v[1];
            newv[0][newc[0]][2] = v[2];
            newc[0]++;
            newv[1][newc[1]][0] = v[0];
            newv[1][newc[1]][1] = v[1];
            newv[1][newc[1]][2] = v[2];
            newc[1]++;
            break;
        }
        if (sides[i] == 2 || sides[i + 1] == 2 || sides[i + 1] == sides[i])
            continue;
        d = dists[i] / ((xreal)dists[i] - dists[i + 1]);
        for (j = 0; j < 3; j++) {
            e = ((xreal)v[j + 3] - v[j]) * d + v[j];
            newv[0][newc[0]][j] = e;
            newv[1][newc[1]][j] = e;
        }
        newc[0]++;
        newc[1]++;
    }
    /* continue */
    ClipSkyPolygon(newc[0], newv[0][0], stage + 1);
    ClipSkyPolygon(newc[1], newv[1][0], stage + 1);
}

/* 058970: R_DrawSkyChain (ecx = s): every sky polygon relative to the view, clipped into the box sides, then the box
 * (not with dev_overview where cheats are off and not spectating) */
void R_DrawSkyChain(msurface_t *s)
{
    float verts[MAX_CLIP_VERTS][3];
    glpoly_t *p;
    int i;

    if (dev_overview.value != 0.0f && (r_allow_drawentities_cheat || cls_spectator))
        return;
    c_sky = 0;
    for (; s; s = s->texturechain)
        for (p = s->polys; p; p = p->next) {
            for (i = 0; i < p->numverts; i++) {
                verts[i][0] = p->verts[i][0] - r_origin[0];
                verts[i][1] = p->verts[i][1] - r_origin[1];
                verts[i][2] = p->verts[i][2] - r_origin[2];
            }
            ClipSkyPolygon(p->numverts, verts[0], 0);
        }
    R_DrawSkyBox();
}

/* 058A40: R_ClearSkyBox: empty extents (mins 9999, maxs -9999) on all six sides */
void R_ClearSkyBox(void)
{
    int i;

    for (i = 0; i < 6; i++) {
        skymins[0][i] = skymins[1][i] = 9999.0f;
        skymaxs[0][i] = skymaxs[1][i] = -9999.0f;
    }
}

/* 058B40: MakeSkyVec (ecx = axis): one corner of a box side at r_farclip / sqrt(3) from the view, s and t clamped to
 * half a texel inside the 256-texel side */
void MakeSkyVec(float s, float t, int axis)
{
    vec3_t v, b;
    xreal w = (xreal)r_farclip * 0.57735002f, tt;
    int j, k;

    if (s < -1.0f)
        s = -1.0f;
    else if (s > 1.0f)
        s = 1.0f;
    if (t < -1.0f)
        t = -1.0f;
    else if (t > 1.0f)
        t = 1.0f;
    b[0] = s * w;
    b[1] = t * w;
    b[2] = w;
    for (j = 0; j < 3; j++) {
        k = st_to_vec[axis][j];
        v[j] = r_origin[j] + (k < 0 ? -(xreal)b[-k - 1] : (xreal)b[k - 1]);
    }
    s = ((xreal)s + 1.0f) * 0.5;                /* avoid bilerp seam */
    tt = ((xreal)t + 1.0f) * 0.5;
    if (s < 1.0 / 512)
        s = 1.0f / 512;
    else if (s > 511.0 / 512)
        s = 511.0f / 512;
    if (tt < 1.0 / 512)
        tt = 1.0f / 512;
    else if (tt > 511.0 / 512)
        tt = 511.0f / 512;
    qglTexCoord2f(s, 1.0 - tt);
    qglVertex3fv(v);
}

/* 058D10: R_DrawSkyBox: the box sides with any extent that face the view (vpn . axis >= -0.29), tinted by the screen
 * filter, multitexture and (unless bFogSkybox) fog off */
void R_DrawSkyBox(void)
{
    float color[3] = {1.0f, 1.0f, 1.0f}, v0, v1;
    xreal v2;
    int i, fog = 0;

    if (filterMode) {
        color[0] = filterBrightness * filterColor[0];
        color[1] = filterColor[1] * filterBrightness;
        color[2] = filterColor[2] * filterBrightness;
    }
    if (mtexenabled) {                          /* GL_DisableMultitexture */
        qglDisable(GL_TEXTURE_2D);
        GL_SelectTexture(gl_texture0);
        mtexenabled = 0;
    }
    if (!bFogSkybox && qglIsEnabled(GL_FOG) == 1) {
        fog = 1;
        qglDisable(GL_FOG);
    }
    for (i = 0; i < 6; i++) {
        if (!(skymins[0][i] < skymaxs[0][i]) || !(skymins[1][i] < skymaxs[1][i]))
            continue;
        v0 = v1 = 0;
        v2 = 0;
        switch (skyaxis[i]) {
        case 1: v0 = 1.0f; break;
        case -1: v0 = -1.0f; break;
        case 2: v1 = 1.0f; break;
        case -2: v1 = -1.0f; break;
        case 3: v2 = 1.0f; break;
        case -3: v2 = -1.0f; break;
        }
        if ((xreal)vpn[2] * v2 + (xreal)vpn[1] * v1 + (xreal)vpn[0] * v0 < -0.29289321999999995)
            continue;
        GL_Bind(skytexnums[skytexorder[i]]);
        qglColor3f(color[0], color[1], color[2]);
        qglBegin(GL_QUADS);
        MakeSkyVec(skymins[0][i], skymins[1][i], i);
        MakeSkyVec(skymins[0][i], skymaxs[1][i], i);
        MakeSkyVec(skymaxs[0][i], skymaxs[1][i], i);
        MakeSkyVec(skymaxs[0][i], skymins[1][i], i);
        qglEnd();
    }
    if (fog)
        qglEnable(GL_FOG);
}
