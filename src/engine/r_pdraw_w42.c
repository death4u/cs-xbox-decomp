/* r_pdraw_w42.c - drawing and moving the particles (GoldSrc r_part.c R_DrawParticles), agent w42 */
#define W25_DEFINES_R_DrawParticles
#include "r_w42.h"

/* 0865D0: R_DrawParticles: every live particle as one textured triangle (GL_TRIANGLES, the particle texture, alpha
 * blended), scaled up with its distance; then each moves and ages by its type; then the tracers and the beams.
 * PORT: the GXM layer batches these triangles by state (docs/CARRYOVER.md "Renderer"); pt_blob is not drawn. */
void R_DrawParticles(void)
{
    vec3_t up, right;
    float frametime, time1, time2, time3, grav, dvel, scale;
    byte color[4];
    particle_t *p;
    const byte *pal;
    xreal s, ramp;

    GL_Bind(particletexture);
    qglEnable(GL_ALPHA_TEST);
    qglAlphaFunc(GL_GREATER, 0.05f);
    qglEnable(GL_BLEND);
    qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    qglBegin(GL_TRIANGLES);
    up[0] = vup[0] * 1.5f;
    up[1] = vup[1] * 1.5f;
    up[2] = vup[2] * 1.5f;
    right[0] = vright[0] * 1.5f;
    right[1] = vright[1] * 1.5f;
    right[2] = vright[2] * 1.5f;
    s = cl_time - cl_oldtime;
    frametime = s;
    time3 = s * 15.0f;
    time2 = frametime * 10.0f;
    time1 = frametime * 5.0f;
    grav = movevars.gravity * frametime * 0.05;
    dvel = frametime * 4.0f;
    R_FreeDeadParticles(&active_particles);
    for (p = active_particles; p; p = p->next) {
        if (p->type != pt_blob) {
            s = ((xreal)p->org[1] - r_origin[1]) * vpn[1] + ((xreal)p->org[2] - r_origin[2]) * vpn[2]
                + ((xreal)p->org[0] - r_origin[0]) * vpn[0];
            if (s < 20.0f)
                scale = 1.0f;
            else
                scale = s * 0.004 + 1.0;
            pal = host_basepal + p->color * 8;
            color[0] = pal[4];
            color[1] = pal[2];
            color[2] = pal[0];
            color[3] = 255;
            qglColor3ubv(color);   /* (colour[3] = 255 is set but unused) */
            qglTexCoord2f(0, 0);
            qglVertex3fv(p->org);
            qglTexCoord2f(1.0f, 0);
            qglVertex3f(up[0] * scale + p->org[0], up[1] * scale + p->org[1], up[2] * scale + p->org[2]);
            qglTexCoord2f(0, 1.0f);
            qglVertex3f(right[0] * scale + p->org[0], right[1] * scale + p->org[1], right[2] * scale + p->org[2]);
        }
        if (p->type != pt_clientcustom) {
            p->org[0] = frametime * p->vel[0] + p->org[0];
            p->org[1] = frametime * p->vel[1] + p->org[1];
            p->org[2] = frametime * p->vel[2] + p->org[2];
        }
        switch (p->type) {
        case pt_static:
            break;
        case pt_grav:
            p->vel[2] = p->vel[2] - grav * 20.0f;
            break;
        case pt_slowgrav:
            p->vel[2] = grav;
            break;
        case pt_fire:
            ramp = (xreal)time1 + p->ramp;
            p->ramp = ramp;
            if (ramp < 6.0f) {
                p->color = ramp3[Q_ftol(ramp)];
                p->packedColor = 0;
            } else
                p->die = -1.0f;
            p->vel[2] = grav + p->vel[2];
            break;
        case pt_explode:
            ramp = (xreal)time2 + p->ramp;
            p->ramp = ramp;
            if (ramp < 8.0f) {
                p->color = ramp1[Q_ftol(ramp)];
                p->packedColor = 0;
            } else
                p->die = -1.0f;
            s = (xreal)dvel + 1.0f;
            p->vel[0] = s * p->vel[0];
            p->vel[1] = s * p->vel[1];
            p->vel[2] = s * p->vel[2];
            p->vel[2] = p->vel[2] - grav;
            break;
        case pt_explode2:
            ramp = (xreal)time3 + p->ramp;
            p->ramp = ramp;
            if (ramp < 8.0f) {
                p->color = ramp2[Q_ftol(ramp)];
                p->packedColor = 0;
            } else
                p->die = -1.0f;
            p->vel[0] = p->vel[0] - frametime * p->vel[0];
            p->vel[1] = p->vel[1] - frametime * p->vel[1];
            p->vel[2] = p->vel[2] - frametime * p->vel[2];
            p->vel[2] = p->vel[2] - grav;
            break;
        case pt_blob:
        case pt_blob2:
            ramp = (xreal)time2 + p->ramp;
            p->ramp = ramp;
            if (ramp >= 9.0f)       /* (on the unrounded sum: a ramp rounded up to 9.0 reads past the table) */
                p->ramp = 0;
            p->color = ramp_blob[Q_ftol(p->ramp)];
            p->packedColor = 0;
            p->vel[0] = p->vel[0] - (xreal)p->vel[0] * frametime * 0.5;
            p->vel[1] = p->vel[1] - (xreal)p->vel[1] * frametime * 0.5;
            p->vel[2] = p->vel[2] - grav * 5.0f;
            p->type = RandomLong(0, 3) ? pt_blob : pt_blob2;
            break;
        case pt_vox_slowgrav:
            p->vel[2] = p->vel[2] - grav * 4.0f;
            break;
        case pt_vox_grav:
            p->vel[2] = p->vel[2] - grav * 8.0f;
            break;
        case pt_clientcustom:
            if (p->callback)
                p->callback(p, frametime);
            break;
        }
    }
    qglEnd();
    R_DrawTracers();
    R_DrawBeams();
    qglDisable(GL_BLEND);
    qglDisable(GL_ALPHA_TEST);
}
