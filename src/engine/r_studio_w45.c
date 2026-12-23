/* r_studio_w45.c - the engine's client studio renderer (GoldSrc r_studio.c, the engine_studio_api side), agent w45 */
#include "r_w45.h"
#include "r_studio_w16.h"

/* 08BF60: R_StudioCheckBBox (engine_studio_api StudioCheckBBox): the model's box (studiohdr bbmin / bbmax, else min /
 * max, else +-16) around the entity, widened by the 8 corners of the sequence's box rotated by rotationmatrix; culled
 * against the four frustum planes, or (single player, or r_cullsequencebox 0) only against the plane through the view
 * origin along vpn.  Returns 0 when culled. */
int R_StudioCheckBBox(void)
{
    vec3_t mins, maxs, p, out;
    const float *box;
    mstudioseqdesc_t *pseqdesc;
    mplane_t plane;
    int i, maxclients;

    box = 0;
    for (i = 0; i < 3; i++)
        if (vec3_origin[i] != pstudiohdr->bbmin[i]) {
            box = pstudiohdr->bbmin;
            break;
        }
    if (!box)
        for (i = 0; i < 3; i++)
            if (vec3_origin[i] != pstudiohdr->min[i]) {
                box = pstudiohdr->min;
                break;
            }
    if (!box)
        box = r_studio_defaultbox;
    mins[0] = (xreal)r_currententity->origin[0] + box[0];
    mins[1] = (xreal)box[1] + r_currententity->origin[1];
    mins[2] = (xreal)box[2] + r_currententity->origin[2];
    maxs[0] = (xreal)box[3] + r_currententity->origin[0];
    maxs[1] = (xreal)box[4] + r_currententity->origin[1];
    maxs[2] = (xreal)box[5] + r_currententity->origin[2];
    if (r_currententity->curstate.sequence >= pstudiohdr->numseq)
        r_currententity->curstate.sequence = 0;
    pseqdesc = (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + r_currententity->curstate.sequence;
    for (i = 0; i < 8; i++) {
        p[0] = (i & 1) ? pseqdesc->bbmin[0] : pseqdesc->bbmax[0];
        p[1] = (i & 2) ? pseqdesc->bbmin[1] : pseqdesc->bbmax[1];
        p[2] = (i & 4) ? pseqdesc->bbmin[2] : pseqdesc->bbmax[2];
        R_StudioTransformByRotation(p, out);
        if (out[0] < mins[0])
            mins[0] = out[0];
        if (out[0] > maxs[0])
            maxs[0] = out[0];
        if (out[1] < mins[1])
            mins[1] = out[1];
        if (out[1] > maxs[1])
            maxs[1] = out[1];
        if (out[2] < mins[2])
            mins[2] = out[2];
        if (out[2] > maxs[2])
            maxs[2] = out[2];
    }
    maxclients = sv_active ? svs_maxclients : cl_maxclients;
    if (maxclients == 1 || r_cullsequencebox.value == 0) {
        plane.normal[0] = vpn[0];
        plane.normal[1] = vpn[1];
        plane.normal[2] = vpn[2];
        plane.dist = (xreal)r_origin[2] * vpn[2] + (xreal)r_origin[1] * vpn[1] + (xreal)r_origin[0] * vpn[0];
        plane.type = 5;
        plane.signbits = (vpn[0] < 0) | ((plane.normal[1] < 0) << 1) | ((plane.normal[2] < 0) << 2);
        if (BoxOnPlaneSide(mins, maxs, &plane) == 2)
            return 0;
    } else {
        for (i = 0; i < 4; i++)
            if (BoxOnPlaneSide(mins, maxs, &frustum[i]) == 2)
                return 0;
    }
    return 1;
}

/* 08C3A0: R_StudioBuildNormalTable: for every vertex of the current submodel, the normal the first triangle command
 * that uses it gives it (-1 when none). */
void R_StudioBuildNormalTable(void)
{
    w45_mstudiomodel_t *psub = r_psubmodel;
    w45_mstudiomesh_t *pmesh;
    short *ptricmds;
    int i, j;

    for (i = 0; i < psub->numverts; i++)
        g_normaltable[i] = -1;
    for (j = 0; j < psub->nummesh; j++) {
        pmesh = (w45_mstudiomesh_t *)((byte *)pstudiohdr + psub->meshindex) + j;
        ptricmds = (short *)((byte *)pstudiohdr + pmesh->triindex);
        while ((i = *ptricmds++) != 0) {
            if (i < 0)
                i = -i;
            for (; i > 0; i--, ptricmds += 4)
                if (g_normaltable[ptricmds[0]] < 0)
                    g_normaltable[ptricmds[0]] = ptricmds[1];
        }
    }
}

/* 08C440: R_StudioGlowShell (eax = pstudioverts): kRenderFxGlowShell: the vertices pushed out along their normals by
 * renderamt / 20 and transformed by their bones into pxformverts, the chrome ages reset, the chrome origin circling
 * at r_glowshellfreq, the colour rendercolor. */
void R_StudioGlowShell(const float (*pstudioverts)[3], float (*pxformverts)[3])
{
    byte *pvertbone = (byte *)pstudiohdr + r_psubmodel->vertinfoindex;
    float (*pstudionorms)[3] = (float (*)[3])((byte *)pstudiohdr + r_psubmodel->normindex);
    float scale, *n;
    vec3_t tmp;
    int i;
    xreal t;

    scale = (xreal)r_currententity->curstate.renderamt * 0.05;
    for (i = 0; i < pstudiohdr->numbones; i++)
        g_chromeage[i] = 0;
    for (i = 0; i < r_psubmodel->numverts; i++) {
        n = pstudionorms[g_normaltable[i]];
        tmp[0] = (xreal)scale * n[0] + pstudioverts[i][0];
        tmp[1] = (xreal)scale * n[1] + pstudioverts[i][1];
        tmp[2] = (xreal)scale * n[2] + pstudioverts[i][2];
        R_StudioTransformVertex(pvertbone[i], tmp, pxformverts[i]);
    }
    t = (xreal)r_glowshellfreq.value * cl_time;
    g_chromeorigin[0] = R_cos(t) * 4000.0;
    g_chromeorigin[1] = R_sin(t) * 4000.0;
    g_chromeorigin[2] = R_cos(t * 0.33) * 4000.0;
    W43_TRI->Color4ub(r_currententity->curstate.rendercolor[0], r_currententity->curstate.rendercolor[1],
                      r_currententity->curstate.rendercolor[2], 255);
}

/* 08E720: R_StudioTransformVertex (eax = bone, ecx = in, edx = out): in by the bone's transform */
void R_StudioTransformVertex(int bone, const float *in, float *out)
{
    float (*m)[4] = bonetransform[bone];

    out[0] = (xreal)m[0][1] * in[1] + (xreal)m[0][0] * in[0] + (xreal)m[0][2] * in[2] + m[0][3];
    out[1] = (xreal)m[1][1] * in[1] + (xreal)m[1][0] * in[0] + (xreal)m[1][2] * in[2] + m[1][3];
    out[2] = (xreal)m[2][1] * in[1] + (xreal)m[2][0] * in[0] + (xreal)m[2][2] * in[2] + m[2][3];
}
