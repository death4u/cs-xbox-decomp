/* r_bfollow_w45.c - a beam trail behind an entity (GoldSrc r_beam.c R_DrawBeamFollow), agent w45 */
#define W43_DEFINES_R_DrawBeamFollow
#include "r_w45.h"

/* 088B00: R_DrawBeamFollow (edi = pbeam): the trail is the beam's particle list.  While the beam follows its start
 * entity a particle is dropped at the source every 32 units (the beam then lives amplitude seconds longer); the trail
 * is drawn as quads (TRI_QUADS by the caller) from the source (or the newest point) through every particle, widened
 * along its screen-space normal, faded by each point's remaining life; then the points move by their velocity. */
void R_DrawBeamFollow(BEAM *pbeam)
{
    particle_t *particles, *pnew;
    vec3_t delta, last1, last2, tmp, screen, screenLast;
    float fraction, nwidth, a2, n0f, n1f, n2f, m0, m1, m2, frametime;
    xreal div, a0, a1, n0, n1, n2, w, d0, d1, len;
    double inv;

    R_FreeDeadParticles(&pbeam->particles);
    particles = pbeam->particles;
    pnew = 0;
    div = 0;
    if (pbeam->flags & FBEAM_STARTENTITY) {
        if (particles) {
            d0 = (xreal)particles->org[0] - pbeam->source[0];
            d1 = (xreal)particles->org[1] - pbeam->source[1];
            len = (xreal)particles->org[2] - pbeam->source[2];
            div = R_sqrt(d0 * d0 + d1 * d1 + len * len);
            if (div >= 32.0f && free_particles) {
                pnew = free_particles;
                free_particles = pnew->next;
            }
        } else {
            pnew = free_particles;
            if (!pnew)
                return;
            free_particles = pnew->next;
            div = 0;
        }
        if (pnew) {
            pnew->org[0] = pbeam->source[0];
            pnew->org[1] = pbeam->source[1];
            pnew->org[2] = pbeam->source[2];
            pnew->vel[0] = 0;
            pnew->vel[1] = 0;
            pnew->vel[2] = 0;
            pnew->die = pbeam->amplitude + cl_time;
            pbeam->die = pbeam->amplitude + cl_time;
            pnew->next = particles;
            pbeam->particles = pnew;
            particles = pnew;
        }
    }
    if (!particles)
        return;
    if (!pnew && div != 0) {
        delta[0] = pbeam->source[0];
        delta[1] = pbeam->source[1];
        delta[2] = pbeam->source[2];
        ScreenTransform(pbeam->source, screenLast);
        ScreenTransform(particles->org, screen);
    } else {
        if (!particles->next)
            return;
        delta[0] = particles->org[0];
        delta[1] = particles->org[1];
        delta[2] = particles->org[2];
        ScreenTransform(particles->org, screenLast);
        ScreenTransform(particles->next->org, screen);
        particles = particles->next;
    }
    tmp[0] = (xreal)screen[0] - screenLast[0];
    tmp[2] = 0;
    tmp[1] = (xreal)screen[1] - screenLast[1];
    VectorNormalize(tmp);
    a0 = (xreal)vup[0] * tmp[0];
    a1 = (xreal)vup[1] * tmp[0];
    a2 = (xreal)vup[2] * tmp[0];
    fraction = -tmp[1];
    n0f = (xreal)fraction * vright[0] + a0;
    n1 = (xreal)fraction * vright[1] + a1;
    n2 = (xreal)fraction * vright[2] + a2;
    w = pbeam->width;
    last1[0] = (xreal)n0f * w + delta[0];
    last1[1] = n1 * w + delta[1];
    last1[2] = n2 * w + delta[2];
    w = -w;
    last2[0] = (xreal)n0f * w + delta[0];
    last2[1] = n1 * w + delta[1];
    last2[2] = n2 * w + delta[2];
    inv = 1.0 / (xreal)pbeam->amplitude;
    fraction = ((xreal)pbeam->die - cl_time) * inv;
    while (particles) {
        W43_TRI->Brightness(fraction);
        W43_TRI->TexCoord2f(0, 0);
        W43_TRI->Vertex3fv(last1);
        W43_TRI->Brightness(fraction);
        W43_TRI->TexCoord2f(1, 0);
        W43_TRI->Vertex3fv(last2);
        ScreenTransform(particles->org, screen);
        d0 = (xreal)screen[0] - screenLast[0];
        d1 = (xreal)screen[1] - screenLast[1];
        len = R_sqrt(d1 * d1 + d0 * d0);
        if (len != 0) {
            len = 1.0f / len;
            d0 = d0 * len;
            d1 = d1 * len;
        }
        m0 = vup[0] * d0;
        m1 = vup[1] * d0;
        m2 = vup[2] * d0;
        d1 = -d1;
        n0 = vright[0] * d1 + m0;
        n1f = d1 * vright[1] + m1;
        n2f = d1 * vright[2] + m2;
        w = pbeam->width;
        last1[0] = w * n0 + particles->org[0];
        last1[1] = (xreal)n1f * w + particles->org[1];
        last1[2] = (xreal)n2f * w + particles->org[2];
        nwidth = -w;
        last2[0] = nwidth * n0 + particles->org[0];
        last2[1] = (xreal)n1f * nwidth + particles->org[1];
        last2[2] = (xreal)n2f * nwidth + particles->org[2];
        if (particles->next)
            fraction = ((xreal)particles->die - cl_time) * inv;
        else
            fraction = 0;
        W43_TRI->Brightness(fraction);
        W43_TRI->TexCoord2f(1, 1);
        W43_TRI->Vertex3fv(last2);
        W43_TRI->Brightness(fraction);
        W43_TRI->TexCoord2f(0, 1);
        W43_TRI->Vertex3fv(last1);
        particles = particles->next;
        screenLast[0] = screen[0];
        screenLast[1] = screen[1];
    }
    frametime = cl_time - cl_oldtime;
    for (particles = pbeam->particles; particles; particles = particles->next) {
        particles->org[0] = (xreal)frametime * particles->vel[0] + particles->org[0];
        particles->org[1] = (xreal)frametime * particles->vel[1] + particles->org[1];
        particles->org[2] = (xreal)frametime * particles->vel[2] + particles->org[2];
    }
}
