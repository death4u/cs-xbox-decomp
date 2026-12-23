/* r_part2_w42.c - particles: the network message (callers of FORCE-listed functions), agent w42 */
#include "r_w42.h"

/* MSG_ReadShort / MSG_ReadChar / MSG_ReadByte as R_ParseParticleEffect inlines them */
static int w42_readshort(void)
{
    int c;
    if (msg_readcount + 2 > net_message_cursize) {
        msg_badread = 1;
        return -1;
    }
    c = (short)(net_message_data[msg_readcount] + (net_message_data[msg_readcount + 1] << 8));
    msg_readcount += 2;
    return c;
}
static int w42_readchar(int sign)
{
    int c;
    if (msg_readcount + 1 > net_message_cursize) {
        msg_badread = 1;
        return -1;
    }
    c = sign ? (signed char)net_message_data[msg_readcount] : net_message_data[msg_readcount];
    msg_readcount++;
    return c;
}

/* 083750: R_ParseParticleEffect: svc_particle (origin, direction / 16, count (255 = 1024), colour) */
void R_ParseParticleEffect(void)
{
    vec3_t org, dir;
    int i, count, color;

    for (i = 0; i < 3; i++)
        org[i] = w42_readshort() * 0.125;
    for (i = 0; i < 3; i++)
        dir[i] = w42_readchar(1) * 0.0625;
    count = w42_readchar(0);
    color = w42_readchar(0);
    if (count == 255)
        count = 1024;
    R_RunParticleEffect(org, dir, color, count);
}


/* 084150: R_BulletImpactParticles: sparks plus up to 40 grey debris particles, fewer with distance from the view */
void R_BulletImpactParticles(const float *pos)
{
    int i, quantity, color;
    particle_t *p;
    xreal dx, dy, dz, dist, scale;
    float vx, vy;

    dx = pos[0] - r_origin[0];
    dy = pos[1] - r_origin[1];
    dz = pos[2] - r_origin[2];
    dist = R_sqrt(dx * dx + dy * dy + dz * dz);
    if (dist > 1000.0f)
        dist = 1000.0f;
    quantity = Q_ftol((1000.0f - dist) * 0.01f);
    if (!quantity)
        quantity = 1;
    color = 3 - quantity * 30 / 100;
    R_SparkStreaks(pos, 2, -200, 200);
    for (i = 0; i < quantity * 4; i++) {
        p = free_particles;
        if (!p)
            return;
        free_particles = p->next;
        p->next = active_particles;
        active_particles = p;
        VectorCopy(pos, p->org);
        W42_RAND(vx, -1.0f, 1.0f);
        W42_RAND(vy, -1.0f, 1.0f);
        p->vel[0] = vx;
        p->vel[1] = vy;
        W42_RAND(p->vel[2], -1.0f, 1.0f);
        W42_RAND(scale, 50.0f, 100.0f);
        p->vel[0] = scale * p->vel[0];
        p->vel[1] = scale * p->vel[1];
        p->vel[2] = scale * p->vel[2];
        p->color = 3 - color;
        p->packedColor = 0;
        p->type = pt_grav;
        p->die = cl_time + 0.5;
    }
}

/* 087AF0: R_Implosion: count tracers around end flying into it in life seconds */
void R_Implosion(const float *end, float radius, int count, float life)
{
    int i;
    float dist, factor, t0, t1;
    xreal t2, r;
    vec3_t start, vel;

    dist = radius * 0.01;
    if (count <= 0)
        return;
    factor = -1.0 / life;
    for (i = count; i; i--) {
        W42_RAND(r, -100.0f, 100.0f);
        t0 = r * dist;
        W42_RAND(r, -100.0f, 100.0f);
        t1 = r * dist;
        W42_RAND(r, 0.0f, 100.0f);
        t2 = r * dist;
        start[0] = t0 + end[0];
        start[1] = t1 + end[1];
        start[2] = t2 + end[2];
        vel[0] = factor * t0;
        vel[1] = factor * t1;
        vel[2] = factor * t2;
        R_TracerParticles(start, vel, life);
    }
}
