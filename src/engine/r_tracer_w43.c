/* r_tracer_w43.c - drawing the tracers (GoldSrc r_part.c R_DrawTracers), agent w43 */
#define W42_DEFINES_R_DrawTracers
#include "r_w43.h"

/* 086AD0: R_DrawTracers: every active tracer as one additive quad (triangle API, sprites/dot.spr) from its position
 * to position + velocity * length, widened across its screen-space direction; a tracer that crosses the eye plane
 * is clipped first.  Then the tracers move: type 1 (sparks) fall and slow down and fade, type 2 float. */
void R_DrawTracers(void)
{
    vec3_t start, end, screenStart, screenEnd, tmp, normal;
    float frametime, gravity, vpnorg, scale, dist1, size, b;
    particle_t *p;
    int color;
    xreal len, dist2, frac, a, x;

    if (!r_active_tracers)
        return;
    gTracerColors[4][0] = Q_ftol((xreal)traceralpha.value * tracerred.value * 255.0f);
    gTracerColors[4][1] = Q_ftol((xreal)tracergreen.value * traceralpha.value * 255.0f);
    gTracerColors[4][2] = Q_ftol((xreal)tracerblue.value * traceralpha.value * 255.0f);
    R_FreeDeadParticles(&r_active_tracers);
    frametime = cl_time - cl_oldtime;
    if (!W43_TRI->SpriteTexture(cl_sprite_dot, 0))
        return;
    gravity = movevars.gravity * frametime;
    vpnorg = (xreal)vpn[2] * r_origin[2] + (xreal)vpn[1] * r_origin[1] + (xreal)vpn[0] * r_origin[0];
    x = 1.0 - frametime * 0.9;
    scale = x;
    if (x <= 0)
        scale = 0;
    W43_TRI->RenderMode(kRenderTransAdd);
    W43_TRI->CullFace(TRI_NONE);
    for (p = r_active_tracers; p; p = p->next) {
        color = p->color;
        if ((xreal)p->die - 0.1 > cl_time)
            len = (xreal)p->ramp * 0.1;
        else
            len = ((xreal)p->die - cl_time) * p->ramp;
        start[0] = p->org[0];
        start[1] = p->org[1];
        start[2] = p->org[2];
        end[0] = len * p->vel[0] + p->org[0];
        end[1] = len * p->vel[1] + p->org[1];
        end[2] = len * p->vel[2] + p->org[2];
        if (ScreenTransform(start, screenStart) || ScreenTransform(end, screenEnd)) {
            /* partly behind the eye: clip at the eye plane */
            dist1 = (xreal)vpn[2] * start[2] + (xreal)vpn[1] * start[1] + (xreal)vpn[0] * start[0] - vpnorg;
            dist2 = (xreal)vpn[2] * end[2] + (xreal)vpn[1] * end[1] + (xreal)vpn[0] * end[0] - vpnorg;
            if (dist1 <= 0 && dist2 <= 0)
                goto move;
            dist2 = dist2 - dist1;
            if (dist2 <= 0.01)
                goto move;
            frac = dist1 / dist2;
            x = ((xreal)end[0] - start[0]) * frac + start[0];
            if (dist1 <= 0) {
                start[0] = x;
                start[1] = ((xreal)end[1] - start[1]) * frac + start[1];
                start[2] = ((xreal)end[2] - start[2]) * frac + start[2];
            } else {
                end[0] = x;
                end[1] = ((xreal)end[1] - start[1]) * frac + start[1];
                end[2] = ((xreal)end[2] - start[2]) * frac + start[2];
            }
            ScreenTransform(start, screenStart);
            ScreenTransform(end, screenEnd);
        }
        ScreenTransform(start, screenStart);
        ScreenTransform(end, screenEnd);
        tmp[0] = screenEnd[0] - screenStart[0];
        tmp[1] = screenEnd[1] - screenStart[1];
        tmp[2] = 0;
        size = gTracerSize[p->type];
        VectorNormalize(tmp);
        /* the screen direction turned 90 degrees, back into world space through vright / vup */
        a = (xreal)size * tmp[0];
        normal[1] = a * vup[1];
        normal[2] = a * vup[2];
        x = -((xreal)size * tmp[1]);
        b = x;
        normal[0] = x * vright[0] + vup[0] * a;
        normal[1] = (xreal)vright[1] * b + normal[1];
        normal[2] = (xreal)vright[2] * b + normal[2];
        W43_TRI->Begin(TRI_QUADS);
        W43_TRI->Color4ub(gTracerColors[color][0], gTracerColors[color][1], gTracerColors[color][2],
                          (byte)p->packedColor);
        W43_TRI->Brightness(0);
        W43_TRI->TexCoord2f(0, 0);
        W43_TRI->Vertex3f(normal[0] + start[0], normal[1] + start[1], normal[2] + start[2]);
        W43_TRI->Brightness(1.0f);
        W43_TRI->TexCoord2f(0, 1.0f);
        W43_TRI->Vertex3f(normal[0] + end[0], normal[1] + end[1], normal[2] + end[2]);
        W43_TRI->Brightness(1.0f);
        W43_TRI->TexCoord2f(1.0f, 1.0f);
        W43_TRI->Vertex3f(end[0] - normal[0], end[1] - normal[1], end[2] - normal[2]);
        W43_TRI->Brightness(0);
        W43_TRI->TexCoord2f(1.0f, 0);
        W43_TRI->Vertex3f(start[0] - normal[0], start[1] - normal[1], start[2] - normal[2]);
        W43_TRI->End();
move:
        p->org[0] = frametime * p->vel[0] + p->org[0];
        p->org[1] = frametime * p->vel[1] + p->org[1];
        p->org[2] = frametime * p->vel[2] + p->org[2];
        if (p->type == pt_grav) {
            p->vel[2] = p->vel[2] - gravity;
            p->vel[0] = scale * p->vel[0];
            p->vel[1] = scale * p->vel[1];
            p->packedColor = Q_ftol(((xreal)p->die - cl_time) * 510.0);
            if (p->packedColor > 255)
                p->packedColor = 255;
        } else if (p->type == pt_slowgrav)
            p->vel[2] = gravity * 0.05;
    }
    W43_TRI->CullFace(TRI_FRONT);
    W43_TRI->RenderMode(0);
}
