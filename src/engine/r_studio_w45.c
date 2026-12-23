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
