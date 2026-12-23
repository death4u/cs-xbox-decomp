/* r_pcolor_w43.c - the client dll's particle helpers (efx_api: R_AllocParticle, R_GetPackedColor, R_LookupColor),
 * agent w43 */
#include "r_w43.h"

/* 089D70: R_AllocParticle: a free particle to the head of the active list as a pt_clientcustom particle with the
 * client's callback, dying now (the callback keeps it alive), at the origin, palette colour 0 */
particle_t *R_AllocParticle(void (*callback)(particle_t *p, float frametime))
{
    particle_t *p = free_particles;

    if (!p) {
        Con_Printf("Not enough free particles\n");
        return 0;
    }
    free_particles = p->next;
    p->next = active_particles;
    active_particles = p;
    p->type = pt_clientcustom;
    p->die = cl_time;
    p->callback = callback;
    p->color = 0;
    p->deathfunc = 0;
    VectorCopy(vec3_origin, p->org);
    VectorCopy(vec3_origin, p->vel);
    p->packedColor = 0;
    p->ramp = 0;
    return p;
}

/* 089E00: R_GetPackedColor: no packed colours on the Xbox: always 0 */
void R_GetPackedColor(short *packed, short color)
{
    if (!packed) {
        Con_Printf("R_GetPackedColor called without packed!\n");
        return;
    }
    *packed = 0;
}

/* 089E20: R_LookupColor: the palette index nearest to r g b (squared distance weighted 0.3 r, 0.5 g, 0.2 b; the
 * first of equals), -1 when none is nearer than 999999.  The original's loop is unrolled 8 times and sums the three
 * terms in different orders (bit-exact distances need the same order). */
int R_LookupColor(byte r, byte g, byte b)
{
    const unsigned short *pal = (const unsigned short *)host_basepal;   /* b, g, r, pad as shorts */
    float bestdist = 999999.0f;
    int i, best = -1, dr, dg, db;
    xreal dist;

    for (i = 0; i < 256; i++, pal += 4) {
        dr = r - pal[2];
        dg = g - pal[1];
        db = b - pal[0];
        switch (i & 7) {
        case 0:
            dist = (xreal)dr * dr * 0.3f + (xreal)db * db * 0.2f + (xreal)dg * dg * 0.5f;
            break;
        case 6:
        case 7:
            dist = (xreal)dg * dg * 0.5f + (xreal)dr * dr * 0.3f + (xreal)db * db * 0.2f;
            break;
        default:
            dist = (xreal)db * db * 0.2f + (xreal)dg * dg * 0.5f + (xreal)dr * dr * 0.3f;
            break;
        }
        if (dist < bestdist) {
            best = i;
            bestdist = dist;
        }
    }
    return best;
}
